// Binary art, rig and animation regression tests. No GL or Unreal installation required.
#include "CastGeometry.h"
#include "CastFeatures.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace SeoulCast;

float squared(Point v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

int main()
{
    std::ifstream file("Content/Seoul/Cast/Heads.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> raw(std::istreambuf_iterator<char>(file), {});
    Art art;
    assert(art.load(raw));
    // Test corrupted counts, broken welds, truncation and an extra object.
    // A failed hot load must keep the previous good cast intact.
    for (size_t end : std::array<size_t, 5>{0, 7, 27, raw.size() / 2, raw.size() - 1})
        assert(!art.load(std::span(raw).first(end)));
    for (int offset : {0, 4, 12, 16, 24, 32, 34})
    {
        auto copy = raw;
        std::fill_n(copy.begin() + offset, 2, uint8_t(255));
        assert(!art.load(copy));
    }
    raw.push_back(0);
    assert(!art.load(raw));
    assert(art.head.detail.size() > art.head.street.size() * 2);
    assert(art.head.poses.size() == art.head.corners.size());
    for (auto index : art.head.street)
        assert(art.head.corners[index].kind != Tongue);
    std::set<unsigned> styles;
    unsigned heads = 0;
    for (unsigned i = 9; i <= Last; ++i)
    {
        const auto& actor = art.cast[i];
        if (i == Robot)
        {
            assert(actor.head.empty() && actor.hair.empty());
            continue;
        }
        assert(actor.look.id == i);
        auto f = features(i);
        assert(f.scatter > 0 && f.scatter <= 1 && f.growth >= 0 && f.growth <= 1);
        assert(f.lip > 0 && f.lip <= 1 && f.radius >= 0 && f.radius < 5);
        if (f.radius > 0)
            assert(f.u >= 300 && f.u <= 650 && std::abs(f.v) <= 220);
        styles.insert(actor.look.cut);
        auto skin = art.head.vertices(actor);
        auto hair = art.styles[actor.look.cut].vertices(actor);
        assert(!hair.empty() && !skin.empty());
        std::array<int, MaterialCount> material{};
        for (const auto* mesh : {&skin, &hair})
        {
            for (const auto& v : *mesh)
            {
                assert(v.kind >= 0 && v.kind < float(MaterialCount));
                assert(squared(v.p) < .36f && std::abs(squared(v.normal) - 1.f) < .001f);
                assert(v.u >= 0 && v.u <= 1 && v.v >= 0 && v.v <= 1);
                assert(v.ambient > .1 && v.ambient <= 1);
                ++material[int(v.kind)];
            }
        }
        for (int count : material)
            assert(count > 0);
        assert(*std::min_element(actor.faceAO.begin(), actor.faceAO.end()) < 174);
        for (unsigned j = 0; j < ActionCount; ++j)
        {
            Expression e;
            e.weight[j] = 1;
            unsigned moved = 0, tongue = 0;
            for (size_t p = 0; p < skin.size(); ++p)
            {
                Vertex v = e.apply(skin[p], art.head.poses[p]);
                float d = squared(v.p - skin[p].p);
                assert(std::abs(squared(v.normal) - 1.f) < .001f && d < .001f);
                if (d > 1.e-8f)
                {
                    ++moved;
                    tongue += v.kind == float(Tongue);
                }
            }
            assert(moved > 50);
            if (j == Expression::Open)
                assert(tongue > 50);
        }
        const auto& cut = art.styles[actor.look.cut];
        auto axes = TextureAxes::gather(hair.size(), cut.detail,
                                         [&](uint16_t j) -> const Vertex& { return hair[j]; });
        auto motion = HairMotion::sample(1.42, i, .85, 1., 6.6, 2.85);
        size_t roots = 0;
        for (size_t j = 0; j < hair.size(); ++j)
        {
            auto v = hair[j];
            assert(std::isfinite(squared(axes[j].across)) && std::isfinite(squared(axes[j].along)));
            if (v.u * 4096.f > 2220.f && v.v * 4096.f > 940.f && v.v * 4096.f < 1026.f)
            {
                assert(v.p.z > -.032f && v.p.z < .198f);
                ++roots;
            }
            auto d = motion.apply(v.p, actor.look.cut) - v.p;
            assert(squared(d) < .036f * .036f);
            if (v.p.z >= .109f || !HairMotion::loose(actor.look.cut))
                assert(squared(d) == 0.f);
        }
        assert(actor.look.cut == 5 ? roots == 0 : roots > 1000);
        ++heads;
    }
    assert(styles.size() == StyleCount && heads == Faces);
    int blinks = 0;
    float peak = 0.f;
    for (int i = 0; i < 1200; ++i)
    {
        double time = i / 120.;
        auto e = Expression::sample(time, 39, false, false, time);
        double speed = 7. * i / 1200.;
        auto sway = HairMotion::sample(time, 47, time * speed, 1., speed, 2.85);
        auto wrap = HairMotion::sample(time, 47, time * speed + 6.28318530718, 1., speed, 2.85);
        auto crown = Point{.008f, .042f, .142f};
        auto tip = Point{.004f, -.088f, -.188f};
        assert(squared(sway.apply(crown, 5) - crown) == 0.);
        assert(squared(sway.apply(tip, 5) - wrap.apply(tip, 5)) < 1.e-10f);
        assert(squared(sway.apply(tip, 5) - tip) < .036f * .036f);
        auto pose = Expression::sample(time, 39, true, true);
        assert(pose.weight[Expression::Blink] == 0 && pose.weight[Expression::Smile] > .5f);
        assert(pose.gazeX == 0 && pose.gazeY == 0);
        auto lips = Expression::sample(time, 39, false, false);
        lips.speak(Speech::sample({"목요일, 맞죠?", "그날 밤도요."}, time, 39));
        for (auto w : lips.weight)
            assert(std::isfinite(w) && w >= 0 && w <= 1);
        assert(lips.weight[Expression::Open] + lips.weight[Expression::Press] <= 1.0001f);
        auto glance = e;
        glance.attend(.18, -.11);
        assert(glance.gazeX < e.gazeX && glance.gazeY < e.gazeY);
        assert(glance.weight[Expression::Blink] >= e.weight[Expression::Blink]);
        for (float side : {-1.f, 1.f})
        {
            const auto uv = glance.eyeShift(side);
            const float u = uv[0] * 4096.f / 760.f, v = uv[1] * 4096.f / 760.f;
            assert(std::abs(u - side * .13f * v - glance.gazeX - side * .0037f) < 1.e-6f);
            assert(std::abs(v + side * .13f * u - glance.gazeY - side * .0038f) < 1.e-6f);
        }
        auto extreme = e;
        extreme.attend(-2., 1.57);
        assert(std::abs(extreme.gazeX) < .1f && std::abs(extreme.gazeY) < .05f);
        for (float w : e.weight)
            assert(w >= 0 && w <= 1);
        if (time > 3.15)
            assert(e.weight[Expression::Open] == 0 && e.weight[Expression::Round] == 0);
        peak = std::max(peak, e.weight[Expression::Open]);
        blinks += e.weight[Expression::Blink] > .82;
    }
    assert(peak > .75f && blinks > 4 && blinks < 64);
    std::cout << "Verified " << heads << " heads, " << styles.size()
              << " cuts, visibility, UVs, six blend channels, speech, blink timing, posing and rejected "
                 "damaged packs\n";
}
