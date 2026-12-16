#include "CastCut.h"
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <cassert>
#include <iterator>
#include <cstring>

using namespace SeoulCast;

static float dot(Point a, Point b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static float length(Point p)
{
    return std::sqrt(dot(p, p));
}
// Compare the encoded sleeve cap and the outer panel against the same
// shoulder field, including both sides and the two underlying builds.
static void yokes(const Wardrobe& clothes)
{
    unsigned checks = 0;
    float error = 0.;
    for (unsigned item : {10u, 11u, 12u, 13u})
    {
        unsigned front[2]{}, sleeve[2]{};
        for (const auto& v : clothes.sets[item].vertices)
        {
            const auto p = v.position();
            const unsigned side = p.y > 0;
            const float y = std::abs(p.y);
            if (v.type != 0 || p.z < 1.28f || p.z > 1.44f || y < .115f || y > .24f || v.dye < 230)
                continue;
            const unsigned arm = side ? 10 : 5;
            float influence = 0.;
            for (int j = 0; j < 4; j++)
                if (v.joints[j] == arm)
                    influence = v.weights[j] / 255.f;
            auto step = [](float t) {
                t = std::clamp(t, 0.f, 1.f);
                return t * t * (3.f - 2.f * t);
            };
            float cap = step((p.z - 1.354f) / .117f) * (.36f + .55f * step((.232f - y) / .099f));
            float field = step((y - .088f) / .139f) * (1.f - cap);
            error = std::max(error, std::abs(influence - field));
            ++checks;
            if (v.dye < 255)
                ++front[side];
            else
                ++sleeve[side];
        }
        for (int i = 0; i < 2; ++i)
            assert(front[i] > 80 && sleeve[i] > 80);
    }
    assert(checks > 13000 && error < .003f);
    std::printf("Matched %u cap and flap vertices, worst bone error %.6f.\n", checks, error);
}

// Measure the bideltoid breadth on the actual sleeve panels. Use a
// band below the jacket yoke to exclude hoods, hats and collars.
static void breadth(const Wardrobe& clothes)
{
    float narrow = 1.f, broad = 0.f;
    for (unsigned id = 9; id <= Last; ++id)
    {
        if (id == Robot)
            continue;
        const auto pattern = Cut::measure(Cut::forPerson(id));
        float left = 0.f, right = 0.f;
        for (const auto& v : clothes.sets[outfitFor(id)].vertices)
        {
            auto p = pattern.at(v);
            if (p.z <= 1.305f || p.z > 1.355f)
                continue;
            left = std::min(left, p.y);
            right = std::max(right, p.y);
        }
        assert(left < -.193f && right > .193f);
        float width = right - left;
        assert(width > .399f && width < .58f);
        narrow = std::min(narrow, width);
        broad = std::max(broad, width);
    }
    assert(broad - narrow > .14f);
}

// Compare the inverse-transpose normal at the transitions to the
// derivative of the actual fitted surface, including the sloped cap.
static void directions()
{
    for (unsigned g = 0; g < Cut::Count; ++g)
    {
        const auto pattern = Cut::measure(g);
        for (float side : {-1.f, 1.f})
            for (float height : {1.091f, 1.183f, 1.255f, 1.416f, 1.459f, 1.475f})
                for (float y : {.112f, .157f, .201f, .239f, .282f, .33f})
                {
                    ClothVertex vertex{};
                    vertex.joints[0] = side < 0 ? 5 : 10;
                    Point p{.060f, side * y, height};
                    auto x = Point{.8f, -.42f, .34f}.unit(), t = Point{.12f, .79f, .4f}.unit();
                    Point n = x.cross(t).unit();
                    auto sample = [&](Point v) {
                        auto q = p + v * .0005f;
                        pattern.adjust(vertex, q);
                        return q;
                    };
                    const auto dx = (sample(x) - sample(x * -1.f)) * 1000.f;
                    const auto dt = (sample(t) - sample(t * -1.f)) * 1000.f;
                    auto q = p;
                    pattern.adjust(vertex, q, &n);
                    assert(dot(n, dx.cross(dt).unit()) > .99999f);
                    if (!g)
                        assert(length(q - p) == 0.f);
                }
    }
}

int main()
{
    std::ifstream input("Content/Seoul/Cast/Wardrobe.bin", std::ios::binary);
    assert(input.good());
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(input), {});
    Wardrobe all;
    assert(all.load(data));

    yokes(all);
    breadth(all);
    directions();
    int grades[Cut::Count]{};
    for (unsigned id = 9; id <= Last; ++id)
    {
        unsigned g = Cut::forPerson(id);
        if (id == Robot || (id >= Player && id < Client))
            assert(!g);
        else
        {
            assert(g > 0 && g < Cut::Count);
            ++grades[g];
        }
    }
    unsigned points = 0, locked = 0, faces = 0, turned = 0, bad = 0;
    float low = 1., far = 0.;
    for (unsigned g = 1; g < Cut::Count; g++)
    {
        auto cut = Cut::measure(g);
        assert(grades[g] > 1);
        for (unsigned item = 0; item < Sections; item++)
        {
            const auto& slot = all.sets[item];
            auto mesh = slot.vertices;
            std::vector<Point> posed(mesh.size());
            for (size_t i = 0; i < mesh.size(); i++)
            {
                const auto& a = slot.vertices[i];
                auto& b = mesh[i];
                Point p = a.position(), n = a.normal();
                cut.adjust(a, p, &n);
                cut.fit(b);
                ++points;
                posed[i] = p;
                assert(length(p - b.position()) < .000046);
                assert(length(n - b.normal()) < .000049);
                assert(std::memcmp(&a.u, &b.u, sizeof(a) - offsetof(ClothVertex, u)) == 0);
                assert(b.p[2] == a.p[2]);
                if (a.type == 2 || a.position().z < .294 || a.position().z > 1.497)
                {
                    assert(length(b.position() - a.position()) == 0.);
                    ++locked;
                }
                far = std::max(far, length(p - a.position()));
            }
            for (size_t k = 0; k < slot.detail.size(); k += 3)
            {
                auto ix = slot.detail.data() + k;
                Point a = slot.vertices[ix[0]].position(), b = slot.vertices[ix[1]].position(),
                      c = slot.vertices[ix[2]].position();
                Point x = posed[ix[0]], y = posed[ix[1]], z = posed[ix[2]];
                Point N = (b - a).cross(c - a), K = (y - x).cross(z - x);
                if (length(N) < 1.e-7f)
                    continue;
                ++faces;
                float cos = dot(N.unit(), K.unit());
                low = std::min(low, cos);
                if (cos < .39)
                {
                    if (bad++ < 8)
                        std::printf("grade %u item %u cos %.3f k %zu height %.3f joints %u %u %u\n", g, item,
                                    cos, k, x.z, slot.vertices[ix[0]].joints[0], slot.vertices[ix[1]].joints[0],
                                    slot.vertices[ix[2]].joints[0]);
                    if (cos < 0.)
                        ++turned;
                }
            }
        }
    }
    assert(low > .78f && !bad && !turned && far < .07f && far > .05f);
    std::printf("%u fits, %u points, %u locked, %.3f m max, %u faces, min %.3f, %u bad, %u flipped.\n",
                (Cut::Count - 1) * Sections, points, locked, far, faces, low, bad, turned);
}
