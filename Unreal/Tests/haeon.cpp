// Shared PC and UE geometry. Drive the actual street controller from a
// bus door, via the public ramp, to each seat bay and back around the stop.
#include "HaeonBench.h"
#include "RiverStops.h"
#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <set>

using namespace Metro;

int main()
{
    using namespace Haeon;
    auto site = std::make_shared<Tile>();
    std::ifstream f("Content/Seoul/Metro/" + filename(block), std::ios::binary);
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(f), {});
    assert(site->read(block, bytes.data(), bytes.size(), roadPlan()));
    std::ifstream tree("Content/Seoul/Metro/trees.grid", std::ios::binary);
    std::vector<uint8_t> trees(std::istreambuf_iterator<char>(tree), {});
    Mesh foliage;
    site->greenery(trees.data(), trees.size(), &foliage);
    StreetType::Collection signs;
    RiverStops::install(*site, signs);
    Mesh& shell = site->meshes[Solid];
    const size_t count = shell.indices.size(), offset = shell.vertices.size();
    const size_t first = signs.paint.vertices.size();
    Surface world;
    world.tiles[block] = site;
    assert(!site->clinic && !world.clear(place(0, 1.5), .32));
    Haeon::install(*site, signs);
    assert(site->clinic);
    const size_t n = shell.indices.size();
    const size_t barriers = site->barriers.size();
    Haeon::install(*site, signs);
    assert(n == shell.indices.size() && site->barriers.size() == barriers);
    assert(n - count >= 3 * 48000 && n - count <= 3 * 92000);
    for (size_t i = count; i < n; i++)
    {
        assert(shell.indices[i] >= offset && shell.indices[i] < shell.vertices.size());
        auto p = shell.vertices[shell.indices[i]].p;
        assert(std::isfinite(p.x + p.z + p.h) && p.h > level - 1. && p.h < level + 14.);
    }
    std::set<unsigned> ink;
    for (size_t i = first; i < signs.paint.vertices.size(); i += 4)
    {
        auto v = signs.paint.vertices[i];
        auto type = v.rgb >> 16;
        assert(v.u == float(StreetType::Stop) && type >= 24 && type <= 41);
        ink.insert(type);
        const auto& d = signs.paint.vertices[i + 1].p;
        auto along =
            local({site->east + d.x, -site->south - d.z}) - local({site->east + v.p.x, -site->south - v.p.z});
        if (type == 40)
            assert(along.y > 2.);
        else if (type == 41)
            assert(along.y < -2.);
        else if (type == 34 || type == 35)
            assert(along.x < -.72);
        else
            assert(along.x > .89);
    }
    assert(ink.size() == 16);

    // The UE mesh is authored by the same five chains. Sample a minute
    // with asymmetric signal levels and check the hinge axes do not stretch.
    const auto model = SeoulCast::Haptic::build();
    std::set<int> joints;
    for (auto v : model.vertices)
    {
        joints.insert(int(v.joint));
        auto e = v.normal;
        assert(std::abs(e.x * e.x + e.y * e.y + e.z * e.z - 1.f) < .0001f);
    }
    assert(model.indices.size() > 42000 * 3 && joints.size() == 17);
    for (size_t k = 0; k < model.indices.size(); k += 3)
    {
        auto a = model.vertices.at(model.indices[k]), b = model.vertices.at(model.indices[k + 1]),
             c = model.vertices.at(model.indices[k + 2]);
        assert(a.joint == b.joint && a.joint == c.joint);
        auto normal = (b.pos - a.pos).cross(c.pos - a.pos);
        assert(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z > 1.e-22f);
    }
    for (int i = 0; i < 3600; i++)
    {
        namespace Hand = SeoulCast::Haptic;
        auto pose = Hand::articulate(Hand::display(i / 60.));
        for (int finger = 0; finger < 5; finger++)
        {
            auto tip = Hand::tip(pose, finger);
            assert(tip.z > .11f && tip.z < .491f && std::abs(tip.x) < .236f);
            for (int j = 0; j < 3; j++)
            {
                auto k = Hand::link(finger, j);
                auto d = (j == 2 ? tip : pose[k + 1].offset) - pose[k].offset;
                assert(std::abs(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) -
                                Hand::digits[finger].lengths[j]) < 1.e-6f);
            }
        }
    }
    Haeon::demonstrator(*site);
    assert(shell.indices.size() == n + model.indices.size());
    for (size_t i = n; i < shell.indices.size(); i++)
    {
        auto p = shell.vertices.at(shell.indices[i]).p;
        double r = (local({site->east + p.x, -site->south - p.z}) - spindle).length();
        assert(r < .253 && p.h > level + 1.121 && p.h < level + 1.623);
    }
    AfterRain::Run sim;
    sim.buses.clear();
    sim.map.surface = &world;
    auto stop = RiverStops::stops[1];
    sim.walker = stop.landing();
    sim.walkerZ = world.elevation(sim.walker);
    int samples = 0;
    auto walk = [&](Pos target) {
        for (int i = 0; i < 260; i++)
        {
            auto d = target - sim.walker;
            if (d.length() < .024)
                return;
            auto z = sim.walkerZ;
            sim.advance({1, 0, std::atan2(d.x, d.y)}, 1. / 60.);
            assert(std::abs(z - sim.walkerZ) < .037);
            assert(world.freeAt(sim.walker, .32, sim.walkerZ));
            double floor;
            if (support(sim.walker, floor))
            {
                assert(std::abs(sim.walkerZ - floor) < .0001);
                assert(std::abs(world.foothold(sim.walker, sim.walkerZ) - floor) < .0001);
            }
            samples++;
        }
        auto p = local(sim.walker);
        std::cerr << "Blocked " << p.x << " " << p.y << " toward " << local(target).x << " " << local(target).y
                  << "\n";
        std::abort();
    };
    walk(stop.at(4.68, 1.38));
    walk(stop.at(4.68, 5.18));
    walk(place(0, -1.34));
    walk(place(0, 6.37));
    walk(place(nurse));
    walk(place(-2.85, 9.883));
    walk(place(2.815, 9.883));
    walk(place(cleaner));
    walk(place(0, 7.344));
    walk(place(0, -1.13));
    walk(stop.at(-4.73, 5.16));
    walk(stop.at(-4.73, 1.58));
    walk(stop.landing());
    for (auto p : {place(nurse), place(cleaner), place(0., 6.44)})
        assert(std::abs(world.foothold(p, level) - level) < .0001);
    assert(!world.clear(place(counter), .32));
    for (float side : {-1.f, 1.f})
    {
        assert(!world.clear(place(side * 4.52, 7.91), .32));
        assert(!world.clear(place(side * 3.38, 3.02), .32));
        assert(!world.clear(place(side * 5.42, 9.28), .32));
        for (double lateral : {.0, .762, 1.051})
            for (int i = -68; i < 2; ++i)
            {
                auto p = place(side * lateral, i * .01), next = place(side * lateral, (i + 1) * .01);
                assert(world.clear(p, .32, true));
                assert(std::abs(world.elevation(p) - world.elevation(next)) < .001);
            }
        for (int i = 0; i < 550; i++)
        {
            auto p = place(side * .905, i * .01);
            assert(world.freeAt(p, .34, world.elevation(p)));
            assert(std::abs(world.elevation(p) - (level + rise(float(i) * .01f))) < .0001);
        }
    }
    std::cout << "Verified " << (n - count) / 3 << " clinic triangles, " << ink.size() << " active panels and "
              << samples << " uninterrupted walking steps.\n";
}
