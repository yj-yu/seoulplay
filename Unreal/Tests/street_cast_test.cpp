// UE mesh conversion, street placement and facial/cloth pose reference.
#include "CastStreet.h"
#include "road_plan.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace SeoulCast;
using namespace SeoulCast::Scene;
std::vector<uint8_t> readFile(std::string path)
{
    std::ifstream input("Content/Seoul/" + path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}
static void checkPopulation()
{
    Street street;
    AfterRain::Run run;
    run.car = {10000, 10000};
    size_t actors = 0;
    for (unsigned i = 0; i < std::size(Locations::spots); ++i)
    {
        Metro::Surface world;
        auto spot = Locations::spots[i];
        run.walker = spot.arrival;
        auto key = Metro::tileOf(run.walker);
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
            {
                Metro::Key k = {key.first + x, key.second + y};
                auto raw = readFile("Metro/" + Metro::filename(k));
                auto tile = std::make_shared<Metro::Tile>();
                if (!raw.empty() && tile->read(k, raw.data(), raw.size(), roadPlan()))
                    world.tiles[k] = tile;
            }
        assert(world.find(key));
        run.walkerZ = world.elevation(run.walker);
        for (int j = 0; j < 8; ++j)
        {
            street.tick(world, run, 1. / 30., j % 2 == 0);
            bool contact = false, player = false;
            std::set<uint64_t> seen;
            for (const auto& v : street.visible)
            {
                assert(seen.insert(v.token).second);
                assert(v.look.person >= 9 && v.look.person <= Last && v.look.person != Robot);
                assert(std::isfinite(v.base) && std::isfinite(v.yaw));
                assert(v.distance <= 55.);
                if (v.token == Hero)
                    player = true;
                if (v.token >= SidewalkKey)
                {
                    assert(v.distance >= .65);
                    ++actors;
                }
                if (v.token == i + 9)
                {
                    assert((v.point - spot.resident).length() < .001);
                    contact = true;
                }
            }
            assert(player == (j % 2 == 0) && contact && street.visible.size() <= MaxPeople);
        }
        run.driving = true;
        street.tick(world, run, 1. / 60., true);
        for (const auto& v : street.visible)
            assert(v.token != Hero);
        run.driving = false;
    }
    assert(actors > 100);
    std::cout << "All 25 district placements, streamed cast, car entry, first-person suppression passed.\n";
}

int main()
{
    Library lib;
    assert(lib.heads.load(readFile("Cast/Heads.bin")));
    assert(lib.clothes.load(readFile("Cast/Wardrobe.bin")));
    auto gear = readFile("Cast/Equipment.bin");
    assert(lib.gear.load(gear));
    for (auto& item : lib.gear.items)
    {
        for (size_t i = 0; i < item.indices.size(); i += 3)
        {
            const auto& a = item.vertices[item.indices[i]];
            for (int j = 0; j < 3; ++j)
            {
                const auto& corner = item.vertices[item.indices[i + j]];
                // The section index comes from the first corner. A mixed
                // triangle would turn a piece of the frame translucent.
                assert(corner.finish == a.finish);
                Point n{float(corner.n.x), float(corner.n.y), float(corner.n.z)};
                assert(std::abs(dot(n, n) / (32767.f * 32767.f) - 1.f) < .001f);
            }
        }
    }
    for (size_t size : {size_t(0), size_t(7), gear.size() / 2, gear.size() - 1})
        assert(!lib.gear.load(std::span(gear).first(size)));
    for (int i : {0, 4, 8, 12})
    {
        gear[i] ^= 255;
        assert(!lib.gear.load(gear));
        gear[i] ^= 255;
    }
    size_t total[2]{};
    std::array<unsigned, Count> layers{};
    for (unsigned key = 9; key <= Last; ++key)
    {
        if (key == Robot)
            continue;
        auto look = costume(key, key);
        for (int detail : {0, 1})
        {
            Mesh mesh;
            mesh.build(lib, look, detail != 0);
            const bool fitted = headgear(key) <= Prop::Lens;
            const auto& lenses = mesh.panels[unsigned(Layer::Glass)];
            assert(!lenses.faces.empty() == fitted);
            for (const auto& node : lenses.vertices)
            {
                auto p = node.base.p;
                assert(p.x > .108f && p.x < .113f && std::abs(p.y) < .061f);
                assert(p.z > .010f && p.z < .059f && node.color.value < 20);
            }
            auto bones = pose(Motion::sample(.85, 1., 6.6, 2.85, 1., 1., look.outfit));
            Expression face = Expression::sample(1.42, key, false, true, .41);
            face.weight[Expression::Blink] = .9f;
            for (unsigned j = 0; j < Count; ++j)
            {
                auto& panel = mesh.panels[j];
                if (panel.vertices.empty())
                    continue;
                ++layers[j];
                assert(!panel.faces.empty() && panel.faces.size() % 3 == 0);
                for (int32_t index : panel.faces)
                    assert(index >= 0 && size_t(index) < panel.vertices.size());
                total[detail] += panel.vertices.size();
                size_t moved = 0;
                panel.animate(Layer(j), lib.heads.head, bones, face, .7f, [&](size_t id, const Sample& v) {
                    auto& vertex = panel.vertices[id];
                    assert(std::abs(dot(v.normal, v.normal) - 1.f) < .002f);
                    assert(std::abs(dot(v.tangent, v.tangent) - 1.f) < .002f);
                    assert(std::abs(dot(v.normal, v.tangent)) < .002f);
                    assert(dot(v.p, v.p) < 4.1f);
                    assert(v.u >= 0 && v.v >= 0 && v.u <= 1 && v.v <= 1);
                    if (dot(vertex.base.p - v.p, vertex.base.p - v.p) > 1.e-10f)
                        ++moved;
                });
                if (j == unsigned(Layer::Skin) || j == unsigned(Layer::Cloth))
                    assert(moved > 100);
                if (j == unsigned(Layer::Hair))
                    assert(moved == 0);
            }
        }
    }
    for (auto n : layers)
        assert(n > 0);
    assert(total[0] * 2 < total[1]);
    std::cout << "39 UE-ready surface sets. Vertices before/after street compaction " << total[1] << "/"
              << total[0] << "\n";
    checkPopulation();
}
