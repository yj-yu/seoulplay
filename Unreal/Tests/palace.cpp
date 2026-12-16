#include "PalaceGate.h"
#include "road_plan.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace Metro;

static std::vector<uint8_t> data(const std::string& name)
{
    std::ifstream stream("Content/Seoul/Metro/" + name, std::ios::binary);
    assert(stream);
    return {std::istreambuf_iterator<char>(stream), {}};
}

static Point normal(Point a, Point b, Point c)
{
    Point p{b.x - a.x, b.z - a.z, b.h - a.h};
    Point q{c.x - a.x, c.z - a.z, c.h - a.h};
    return {p.z * q.h - p.h * q.z, p.h * q.x - p.x * q.h, p.x * q.z - p.z * q.x};
}

static void passage(const Gates::Gate& g, const Surface& world)
{
    auto pos = [&](double along, double d) {
        return g.east ? Pos{g.x + d, -g.z + along} : Pos{g.x + along, -g.z - d};
    };
    auto walk = [&](double u) {
        for (int i = -36; i <= 36; ++i)
        {
            auto p = pos(u, i * .25);
            auto h = world.elevation(p);
            assert(world.clear(p, .4));
            assert(world.freeAt(p, .38, h));
            assert(std::isfinite(h));
        }
    };
    walk(0);
    for (double u : {-4., 4.})
    {
        assert(!world.clear(pos(u, 0), .21));
        assert(!world.clear(pos(u, g.face), .11, true));
        assert(world.clear(pos(u, -g.face - 1.45), .29, true));
    }
    if (g.cell == Key{-1, 1})
    {
        // Follow the inlaid path past the west parcel to the far pavement.
        for (int j = -74; j <= 404; j++)
        {
            const double d = j * .25;
            const double a = std::clamp((d - 31.) / 45., 0., 1.);
            const double bend = 8. * a * a * (3. - 2. * a);
            for (double shift : {-1.5, 0., 1.5})
            {
                auto p = pos(bend + shift, d);
                assert(world.clear(p, .40));
                assert(world.freeAt(p, .38, world.elevation(p)));
            }
        }
    }
    if (g.east)
    {
        // A direct path hits the outer wall. Turn around the north tip.
        assert(!world.clear(pos(0, 17.), .27, true));
        for (int i = 0; i < 30; ++i)
            assert(world.clear(pos(.5 * i, 10.), .34, true));
    }
    if (g.cell == Key{-1, -3})
    {
        walk(7.8);
        walk(-7.8);
        for (float u : {-7.8f, 0.f, 7.8f})
            for (int j = -10; j <= 10; ++j)
            {
                auto p = pos(u, j);
                assert(std::abs(world.elevation(p) - (36.19 + .031 * j)) < .08);
            }
        assert(!world.clear(pos(35, -1.1), .3, true));
    }
}

int main()
{
    auto& plan = roadPlan();
    for (const auto& g : Gates::survey)
    {
        Surface world;
        auto ptr = std::make_shared<Tile>();
        auto& t = *ptr;
        world.tiles[g.cell] = ptr;
        auto block = data(filename(g.cell));
        assert(t.read(g.cell, block.data(), block.size(), plan));
        auto hero = data("h_" + std::to_string(g.cell.first) + "_" + std::to_string(g.cell.second) + ".bin");
        assert(t.landmark(hero.data(), hero.size()));
        auto& mesh = t.meshes[Solid];
        size_t start = mesh.vertices.size();
        size_t offset = mesh.indices.size(), geometry = t.buildings.size();
        size_t roads = t.roads.size(), signals = t.signals.size();
        assert(world.clear({g.x, -g.z}, .25));
        // A clear path in the collision model also needs a clear render mesh.
        // A sill touching the centre line above the floor would hide both shoes.
        if (g.cell != Key{-1, -3})
        {
            for (size_t j = 0; j < offset; j += 3)
            {
                float lo = 1.e5f, hi = -1.e5f;
                bool floor = true;
                for (int i = 0; i < 3; ++i)
                {
                    auto p = mesh.vertices.at(mesh.indices.at(j + i)).p;
                    if (std::abs(p.h - (g.crown - 3.42f)) > .65f)
                        floor = false;
                    float u = g.east ? p.z + t.south - g.z : p.x + t.east - g.x;
                    float d = g.east ? p.x + t.east - g.x : p.z + t.south - g.z;
                    if (std::abs(d) > 7.)
                        floor = false;
                    lo = std::min(lo, u);
                    hi = std::max(hi, u);
                }
                assert(!floor || lo >= 0 || hi <= 0);
            }
        }
        Gates::finish(t);
        size_t count = (mesh.indices.size() - offset) / 3;
        assert(count > 1000 && count < 22000);
        assert(t.buildings.size() > geometry && t.roads.size() == roads && t.signals.size() == signals);
        int gold = 0;
        for (size_t j = offset; j < mesh.indices.size(); j += 3)
        {
            for (int i = 0; i < 3; ++i)
            {
                auto index = mesh.indices.at(i + j);
                assert(index >= start);
                const auto& v = mesh.vertices.at(index);
                assert(v.u >= 116 && v.u <= 117);
                assert(v.rgb >> 24 == 9);
                assert(v.p.h > 20 && v.p.h < 70);
            }
            auto a = mesh.vertices.at(mesh.indices[j]);
            auto b = mesh.vertices.at(mesh.indices[j + 1]);
            auto c = mesh.vertices.at(mesh.indices[j + 2]);
            Point n = normal(a.p, b.p, c.p);
            assert(std::hypot(n.x, n.z, n.h) > 1.e-6f);
            if ((a.rgb & 0xffffff) == Gates::Joinery::Leaf)
            {
                assert((g.east ? n.x : n.z) > 0.f);
                ++gold;
            }
        }
        assert(gold > 400);
        passage(g, world);
        std::printf("Gate %d,%d. %zu relief triangles, %d lettering and stud faces.\n", g.cell.first,
                    g.cell.second, count, gold);
    }
    Tile plain;
    plain.key = {1, 3};
    Gates::finish(plain);
    assert(plain.meshes[Solid].vertices.empty() && plain.buildings.empty());
    // Adjacent tiles share the entire border, including across the plaza.
    plain.key = {-1, -3};
    plain.height.fill(32.f);
    plain.gradeCourt();
    for (int i = 0; i <= 50; ++i)
        for (int p : {i, i + 2550, i * 51, i * 51 + 50})
            assert(plain.height[p] == 32.f);
    std::puts("Three inscribed gateways, five walkable vaults, one curved outer wall.");
}
