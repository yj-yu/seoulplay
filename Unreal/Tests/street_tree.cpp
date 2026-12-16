#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <set>

using namespace Metro;
static std::vector<uint8_t> load(const std::string& name)
{
    std::ifstream file("Content/Seoul/Metro/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
static void check(const Mesh& m)
{
    assert(m.indices.size() % 3 == 0);
    for (auto& v : m.vertices)
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
    for (size_t i = 0; i < m.indices.size(); i += 3)
    {
        auto vertex = [&](size_t j) { return m.vertices.at(m.indices.at(i + j)).p; };
        auto a = vertex(0), b = vertex(1), c = vertex(2);
        float x = (b.z - a.z) * (c.h - a.h) - (b.h - a.h) * (c.z - a.z);
        float y = (b.h - a.h) * (c.x - a.x) - (b.x - a.x) * (c.h - a.h);
        float z = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
        assert(x * x + y * y + z * z > 1.e-12f);
    }
}
static void edge()
{
    Mesh grade;
    auto ramp = [](float x, float z) { return 3.f + x * .064f - z * .02f; };
    assert(Arbor::inlet(grade, {0, 0, 3}, .8f, .6f, ramp));
    assert(grade.vertices.size() == 9 && grade.indices.size() == 24);
    for (auto& v : grade.vertices)
    {
        assert(std::abs(v.p.h - ramp(v.p.x, v.p.z) - .012f) < .00001f);
        assert(v.u >= 79.f && v.u <= 81.f && v.v >= -1.f && v.v <= 1.f);
        assert(v.rgb & Mesh::Inlay);
    }
    // Narrow Gwangjin service lane. A smaller casting clears the 8 cm step.
    auto narrow = [](float x, float) { return x < -.61f ? .08f : 0.f; };
    assert(Arbor::inlet(grade, {0, 0, 0}, 1.f, 0.f, narrow));
    assert(grade.vertices.size() == 18 && std::abs(grade.vertices[9].p.x + .522f) < .001f);
    auto step = [](float x, float) { return x < -.38f ? .18f : 0.f; };
    assert(!Arbor::inlet(grade, {0, 0, 0}, 1.f, 0.f, step));
    assert(grade.vertices.size() == 18 && grade.indices.size() == 48 && grade.orderCasters() == 0);
    check(grade);
}
int main()
{
    edge();
    const auto grid = load("trees.grid");
    std::set<Key> visited;
    size_t roads = 0, parks = 0, sprays = 0, inlets = 0, nearVertices = 0, farVertices = 0;
    for (auto& site : sites)
    {
        auto id = tileOf(position(site.lat, site.lon));
        if (!visited.insert(id).second)
            continue;
        auto data = load(filename(id));
        Tile tile;
        assert(tile.read(id, data.data(), data.size(), roadPlan()));
        Mesh distant;
        std::vector<Arbor::Tree> forest;
        const auto existing = tile.meshes[Solid].vertices.size();
        tile.greenery(grid.data(), grid.size(), &distant, &forest);
        assert(existing == tile.meshes[Solid].vertices.size());
        assert(forest.size() == tile.trunks.size());
        assert(distant.indices.size() == Arbor::Tree::SkylineIndices * forest.size());
        assert(distant.vertices.size() == 8 * forest.size());
        check(distant);
        Mesh branches, leaves;
        for (size_t i = 0; i < forest.size(); ++i)
        {
            auto& tree = forest[i];
            auto& stem = tile.trunks[i];
            assert(stem.x == tree.foot.x && stem.z == tree.foot.z && stem.base == tree.foot.h);
            assert(stem.roadside == tree.street && std::abs(stem.radius - .019f * tree.height) < .00001f);
            auto start = leaves.vertices.size(), bottom = branches.vertices.size();
            tile.grow(tree, branches, leaves);
            if (tree.street)
                ++roads;
            else
                ++parks;
            size_t n = (tree.street ? Arbor::StreetArms : Arbor::ParkArms) + 2;
            sprays += n;
            assert(leaves.vertices.size() - start == 4 * n);
            for (size_t j = start; j < leaves.vertices.size(); ++j)
            {
                auto v = leaves.vertices[j];
                assert(v.u > tree.atlas && v.u < tree.atlas + .25f);
                assert(v.v >= 0.f && v.v < .7f);
                assert(v.p.h - tree.foot.h > 2.5f && v.p.h - tree.foot.h <= tree.height + .001f);
            }
            assert(branches.vertices[bottom].p.h < tree.foot.h);
            auto trunk = tree.spine(1.72f);
            assert(trunk.x == tree.foot.x && trunk.z == tree.foot.z);
            for (size_t j = bottom; j < branches.vertices.size(); ++j)
                if (branches.vertices[j].rgb & Mesh::Inlay)
                {
                    assert(tree.street && branches.vertices.size() == j + 9);
                    ++inlets;
                    break;
                }
        }
        check(branches);
        check(leaves);
        nearVertices += branches.vertices.size() + leaves.vertices.size();
        farVertices += distant.vertices.size();
        const auto solids = tile.meshes[Solid].indices.size();
        Mesh full;
        tile.greenery(grid.data(), grid.size(), &full);
        assert(full.indices == leaves.indices);
        assert(nearVertices >= farVertices);
        auto& built = tile.meshes[Solid];
        assert(built.vertices.size() == existing + branches.vertices.size());
        assert(built.indices.size() == solids + branches.indices.size());
        for (size_t i = 0; i < branches.indices.size(); ++i)
            assert(built.indices[solids + i] == existing + branches.indices[i]);
        for (size_t i = 0; i < full.vertices.size(); ++i)
        {
            const auto& a = full.vertices[i];
            const auto& b = leaves.vertices[i];
            assert(a.p.x == b.p.x && a.p.z == b.p.z && a.p.h == b.p.h && a.u == b.u && a.v == b.v &&
                   a.rgb == b.rgb);
        }
    }
    assert(roads > 100 && parks > 100 && inlets > roads / 2 && farVertices * 10 < nearVertices);
    std::cout << visited.size() << " sites, " << roads << " street / " << parks << " park trees, " << inlets
              << " fitted inlets, " << sprays << " sprays. " << nearVertices << " close and " << farVertices
              << " far vertices.\n";
}
