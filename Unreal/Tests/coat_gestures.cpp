// A conservative frontal depth map (2 mm per cell) for the dressed
// torso, including worn straps. Test the moving palms against it in the
// chest's own coordinates. This deliberately excludes a hanging wrist.
#include "CastActing.h"
#include "Dispatch.h"
using Metro::assignment;
using Metro::DistrictStart;
using Metro::Pos;
using Metro::SiteCount;
#include "../Desktop/supper.h"
#include <fstream>
#include <cstdio>
#include <vector>
#include <iterator>
#include <cassert>

using namespace SeoulCast;
static inline float dot(Point a, Point b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
struct Cloth
{
    static constexpr int W = 240, H = 310;
    float depth[W * H]{};
    static Point chart(Point a) { return {a.x, a.y * 500 + W * .5f, (a.z - .913f) * 500}; }
    void add(Point a, Point b, Point c)
    {
        Point u = b - a, v = c - a;
        const float det = u.y * v.z - u.z * v.y;
        if (std::abs(det) < 1.e-6f || std::max({a.x, b.x, c.x}) <= 0.f)
            return;
        int l = std::max(0, int(std::ceil(std::min({a.y, b.y, c.y})))),
            r = std::min(W - 1, int(std::max({a.y, b.y, c.y})));
        int bottom = std::max(0, int(std::ceil(std::min({a.z, b.z, c.z})))),
            top = std::min(H - 1, int(std::max({a.z, b.z, c.z})));
        for (int z = bottom; z <= top; z++)
            for (int y = l; y <= r; y++)
            {
                float s = ((y - a.y) * v.z - (z - a.z) * v.y) / det;
                float t = (u.y * (z - a.z) - u.z * (y - a.y)) / det;
                if (s >= 0 && t >= 0 && s + t <= 1)
                    depth[z * W + y] = std::max(depth[z * W + y], a.x + s * u.x + t * v.x);
            }
    }
    float clearance(Point p) const
    {
        auto s = chart(p);
        int i = int(std::round(s.y)), j = int(std::round(s.z));
        return i < 0 || i >= W || j < 0 || j >= H || p.z < 1.01f || depth[j * W + i] < .012f
                   ? 1.f
                   : p.x - depth[j * W + i];
    }
    void piece(const Outfit& o, Cut cut)
    {
        std::vector<Point> pts;
        for (const auto& v : o.vertices)
            pts.push_back(chart(cut.at(v)));
        for (size_t k = 0; k < o.detail.size(); k += 3)
        {
            auto* ix = o.detail.data() + k;
            auto& a = o.vertices[ix[0]];
            if (a.type != 2 && a.joints[0] < 2)
                add(pts[ix[0]], pts[ix[1]], pts[ix[2]]);
        }
    }
};

// Work in the guest's coordinates. The slab begins 36 cm in front of
// the seat. Use the near edge of the stoneware and the top of the egg
// as a conservative bound on both place settings and the tea cups.
static void atTable(const Wardrobe& all, const Cloth& chest, unsigned id, Cut cut)
{
    const auto style = outfitFor(id);
    const auto seed = Encounters::seed(int(id));
    const auto size = Encounters::scale(seed);
    std::vector<ClothVertex> samples;
    for (auto v : all.sets[style].vertices)
        if ((v.type == 2 && v.position().z < .97f) || v.joints[0] == 6 || v.joints[0] == 11)
        {
            cut.fit(v);
            samples.push_back(v);
        }
    assert(samples.size() > 500);
    double lift = 0.;
    auto check = [&](double t, Speech::Cue cue) {
        auto walk = Motion::sample(0., 0., 0., 5.14, size, t, style, .565);
        Acting::Hands hands;
        Acting::dine(walk, hands, id, t, cue);
        auto bones = pose(walk);
        const auto& frame = bones[1];
        for (unsigned k = 0; k < 2; ++k)
        {
            auto hand = Acting::articulate(all.hands[style & 1], k, hands.palm[k], bool(style & 1));
            for (unsigned j = 0; j < hand.size(); ++j)
                bones[wrist(k) + j] = compose(bones[6 + k * 5], hand[j]);
        }
        for (const auto& v : samples)
        {
            const auto p = v.skin(bones).p;
            const double reach = p.x * size;
            const double height = .565 + (p.z - .946) * size;
            assert(reach < .36 || height > .815);
            assert(reach < .486 || height > .978);
            if (v.type != 2)
                continue;
            const auto d = p - frame.offset;
            assert(chest.clearance({dot(d, frame.axisX), dot(d, frame.axisY), dot(d, frame.axisZ)}) > .0f);
            lift = std::max(lift, height);
        }
    };
    Supper meal;
    meal.page = Supper::Bill;
    meal.guest = int(id);
    const auto& story = Supper::stories[id - DistrictStart];
    for (auto line : {story.news[0], story.news[1], meal.line({}), story.later[0], story.later[1]})
    {
        double duration = Speech::sample({line}, 0., seed).duration;
        for (double age = .0; age < duration + .2; age += .075)
        {
            auto cue = Speech::sample({line}, age, seed).cue;
            check(age + id * 1.7, cue);
            check(age + id * 1.7 + 3.8, cue);
        }
    }
    assert(lift > .93);
}

int main()
{
    Wardrobe all;
    std::ifstream file("Content/Seoul/Cast/Wardrobe.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(file), {});
    assert(all.load(data));
    float closest = 1.f;
    unsigned tests = 0;
    for (unsigned id = 9; id <= Last; ++id)
    {
        if (id == Robot)
            continue;
        const unsigned fit = outfitFor(id);
        const auto& skin = all.sets[fit];
        const auto cut = Cut::measure(Cut::forPerson(id));
        Cloth chest;
        chest.piece(skin, cut);
        if (auto kit = serviceFor(id); kit != Kit::None)
            chest.piece(all.sets[section(fit, kit)], cut);
        if (id < SiteCount)
            atTable(all, chest, id, cut);
        std::vector<ClothVertex> palms;
        for (const auto& v : skin.vertices)
            if (v.type == 2 && v.position().z < .844f)
                palms.push_back(v);
        assert(palms.size() > 500);
        for (unsigned phrase = 0; phrase < 6; phrase++)
            for (bool rain : {false, true})
                for (double accent : {0., .42, 1.})
                {
                    Speech::Cue cue{1., 1., accent, 0., phrase};
                    // Sweep the inward turn at full extension, when the
                    // fingertips are nearest the compression of the jacket.
                    if (Acting::manner(id, cue) != Acting::Style::Appeal)
                        continue;
                    auto walk = Motion::sample(0., 0., 0., 5.14, 1., phrase, fit);
                    Acting::stand(walk, id, phrase, 1.);
                    Acting::Hands hands;
                    Acting::tell(walk, hands, id, cue, rain);
                    auto bones = pose(walk, rain);
                    const auto& frame = bones[1];
                    for (unsigned k = 0; k < 2; ++k)
                    {
                        auto hand = Acting::articulate(all.hands[fit & 1], k, hands.palm[k], bool(fit & 1));
                        for (unsigned j = 0; j < hand.size(); ++j)
                            bones[wrist(k) + j] = compose(bones[6 + k * 5], hand[j]);
                    }
                    for (const auto& v : palms)
                    {
                        if (rain && v.p[1] > 0)
                            continue;
                        const auto delta = v.skin(bones).p - frame.offset;
                        Point p = {dot(delta, frame.axisX), dot(delta, frame.axisY), dot(delta, frame.axisZ)};
                        closest = std::min(closest, chest.clearance(p));
                    }
                    ++tests;
                }
    }
    std::printf("%u inward gestures, closest palm sample %.2f mm.\n", tests, closest * 1000.f);
    std::puts("Checked seated hands and cuffs over 125 supper lines.");
    assert(tests > 500 && closest > .001f && closest < .03f);
}
