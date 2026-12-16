#include "Spire.h"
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

static void crossing()
{
    Surface world;
    for (int east = 21; east <= 22; ++east)
        for (int south = 11; south <= 12; ++south)
        {
            Key k{east, south};
            auto t = std::make_shared<Tile>();
            auto bytes = data(filename(k));
            assert(t->read(k, bytes.data(), bytes.size(), roadPlan()));
            if (k == Architecture::Spire::cell)
            {
                auto pack = data("h_21_11.bin");
                assert(Architecture::install(*t, pack.data(), pack.size()));
            }
            world.tiles[k] = t;
        }
    const Pos centre{10985.55, -5991.30};
    // The western edge terminates against an existing parcel. Verify the
    // clear span to that edge, as well as the full north/south passage.
    for (double lane : {-6., .0, 6.})
        for (int i = -178; i <= 178; ++i)
        {
            double d = i * .25;
            auto walk = [&](Pos p) {
                p = p + centre;
                auto h = world.elevation(p);
                assert(std::isfinite(h) && h < 21.);
                assert(world.clear(p, .38) && world.freeAt(p, .38, h));
            };
            walk({lane, d});
            if (d > -28)
                walk({d, lane});
        }
    for (float x : {-1.f, 1.f})
        for (float z : {-1.f, 1.f})
        {
            assert(!world.clear(centre + Pos{x * 16., z * 16.}, .38, true));
            assert(!world.clear(centre + Pos{x * 16., z * 7.25}, .38, true));
            assert(world.clear(centre + Pos{x * 7.25, z * 7.25}, .38, true));
        }
}

int main()
{
    crossing();
    using Architecture::Envelope;
    using Architecture::Spire;
    Tile tile;
    const auto block = data(filename(Spire::cell));
    const auto pack = data("h_21_11.bin");
    assert(tile.read(Spire::cell, block.data(), block.size(), roadPlan()));
    const auto walls = tile.buildings.size(), roads = tile.roads.size(), lights = tile.signals.size();
    const auto firstWall = tile.meshes[Solid].indices.size();
    const auto firstGlass = tile.meshes[Office].indices.size();
    // A truncated survey must not leave a new tower behind.
    assert(!Architecture::install(tile, pack.data(), pack.size() - 1));
    assert(firstWall == tile.meshes[Solid].indices.size() && firstGlass == tile.meshes[Office].indices.size());
    assert(Architecture::install(tile, pack.data(), pack.size()));
    assert(walls + 4 == tile.buildings.size() && roads == tile.roads.size() && lights == tile.signals.size());
    size_t total = 0, panes = 0;
    float peak = 0;
    bool east = false, west = false, brass = false, guide = false;
    for (auto layer : {Solid, Office})
    {
        const auto& mesh = tile.meshes[layer];
        const auto first = layer == Solid ? firstWall : firstGlass;
        for (size_t j = first; j < mesh.indices.size(); j += 3)
        {
            Point p[3];
            for (int k = 0; k < 3; ++k)
            {
                auto& v = mesh.vertices.at(mesh.indices.at(j + k));
                assert(std::isfinite(v.u) && std::isfinite(v.v));
                assert((v.rgb >> 24) == 3);
                if (layer == Solid)
                {
                    brass |= v.u == float(Envelope::Brass);
                    guide |= v.u == float(Envelope::Guide);
                }
                p[k] = v.p;
                auto dx = v.p.x + tile.east - 10985.55f, dz = v.p.z + tile.south - 5991.3f;
                assert(std::abs(dx) < 38. && std::abs(dz) < 38.);
                assert(v.p.h >= 14 && v.p.h <= 580);
                peak = std::max(peak, v.p.h);
                if (v.p.h > 519)
                {
                    assert(std::abs(dx) > .48f);
                    east |= dx > 0;
                    west |= dx < 0;
                }
            }
            auto q = normal(p[0], p[1], p[2]);
            assert(q.x * q.x + q.z * q.z + q.h * q.h > 1.e-10f);
            if (layer == Office)
            {
                if (p[0].h >= Spire::height(0) && p[0].h < Spire::top && p[1].h < Spire::top &&
                    p[2].h < Spire::top)
                    ++panes;
                assert(p[0].h != p[2].h);
            }
            ++total;
        }
    }
    assert(east && west && brass && guide && peak == 580);
    assert(panes == 2 * Spire::bays * Spire::levels);
    assert(total > 129000 && total < 160000);
    std::printf("Jamsil: %zu triangles, %zu facade bays, two open sails, height %.1f m above datum\n", total,
                panes / 2, peak);
}
