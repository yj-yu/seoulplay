#include "CityLife.h"
#include "Dispatch.h"
#include "extras.h"
#include <cassert>
#include <iostream>
#include "road_plan.h"
#include <fstream>
#include <filesystem>
#include <set>
using namespace Metro;
namespace fs = std::filesystem;

std::vector<uint8_t> readPack(const fs::path& path)
{
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f)
        return {};
    std::vector<uint8_t> bytes(size_t(f.tellg()));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    assert(f);
    return bytes;
}
std::shared_ptr<Tile> load(Key k)
{
    auto bytes = readPack(fs::path("Content/Seoul/Metro") / filename(k));
    auto t = std::make_shared<Tile>();
    if (!t->read(k, bytes.data(), bytes.size(), roadPlan()))
        return {};
    return t;
}
void audit()
{
    int count = 0, bldg = 0, estimated = 0, hero = 0;
    uint64_t tris = 0;
    std::set<int> bridges;
    using Border = std::array<int, 51>;
    std::map<Key, std::array<Border, 4>> edges;
    for (const auto& e : fs::directory_iterator("Content/Seoul/Metro"))
    {
        if (!e.path().filename().string().starts_with("m_") || e.path().extension() != ".bin")
            continue;
        auto bytes = readPack(e.path());
        int x, z;
        assert(sscanf(e.path().filename().string().c_str(), "m_%d_%d.bin", &x, &z) == 2);
        for (int i = 0; i < 64; i++)
        {
            Key k{x * 8 + i % 8, z * 8 + i / 8};
            Tile t;
            if (!t.read(k, bytes.data(), bytes.size(), roadPlan()))
            {
                Reader r{bytes.data(), bytes.size(), size_t(4 + i * 4)};
                auto off = r.dword();
                assert(r.dword() == off);
                continue;
            }
            hero += decorate(t);
            assert(!Tile{}.read(k, bytes.data(), 30));
            assert(index(k) == i && filename(k) == e.path().filename().string());
            auto& edge = edges[k];
            for (int j = 0; j < 51; j++)
            {
                int n = 0;
                for (int ix : {j, j + 2550, 51 * j, 51 * j + 50})
                    edge[n++][j] = int(std::round(t.height[ix] * 10)) * 256 + t.cover[ix];
            }
            count++;
            bldg += int(t.buildings.size());
            for (const auto& b : t.buildings)
                estimated += int(b.kind >> 7);
            for (const auto& r : t.roads)
                if (r.kind >= 16)
                    bridges.insert(r.flags);
            for (auto& m : t.meshes)
            {
                assert(m.indices.size() % 3 == 0);
                for (auto a : m.indices)
                    assert(a < m.vertices.size());
                for (auto& v : m.vertices)
                    assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
                tris += m.indices.size() / 3;
            }
        }
    }
    int seams = 0;
    for (const auto& [k, b] : edges)
    {
        if (auto next = edges.find({k.first + 1, k.second}); next != edges.end())
        {
            assert(b[3] == next->second[2]);
            ++seams;
        }
        if (auto next = edges.find({k.first, k.second + 1}); next != edges.end())
        {
            assert(b[1] == next->second[0]);
            ++seams;
        }
    }
    std::cout << count << " cells, " << seams << " matched edges, " << bldg << " buildings (" << estimated
              << " estimates), " << tris << " triangles, " << bridges.size() << " road bridges\n";
    std::cout << hero << " landmark cells\n";
    assert(hero == std::count_if(fs::directory_iterator("Content/Seoul/Metro"), fs::directory_iterator{},
                                 [](const auto& e) { return e.path().filename().string().starts_with("h_"); }));
    assert(count == 3476 && bldg == 659557 && estimated == 90379 && bridges.size() == 22 &&
           !bridges.contains(26));
}
void visit()
{
    for (auto s : sites)
    {
        auto p = position(s.lat, s.lon);
        assert(std::abs(latitude(p) - s.lat) < 1e-10 && std::abs(longitude(p) - s.lon) < 1e-10);
        Surface world;
        AfterRain::Run car;
        auto [i, j] = tileOf(p);
        for (int x = i - 1; x <= i + 1; x++)
            for (int z = j - 1; z <= j + 1; z++)
                if (auto tile = load({x, z}))
                    world.tiles[{x, z}] = tile;
        assert(world.spawn(p, car));
        const auto start = car.car;
        const auto bearing = car.yaw;
        for (int f = 0; f < 50; f++)
            car.advance({1, 0}, 1. / 60);
        assert((car.car - start).length() > 2.);
        assert(!car.interact());
        for (int f = 0; f < 60; f++)
            car.advance({0, 0, 0, false, true}, 1. / 60);
        assert(car.interact() && !car.driving);
        assert(car.interact() && car.driving);
        std::cout << s.name << " " << start.x << "," << -start.y << " angle " << bearing << " height "
                  << world.elevation(start) << "\n";
        if (i == tileOf(position(sites[2].lat, sites[2].lon)).first && s.lon == sites[2].lon)
        {
            for (int m = 270; m <= 880; m++)
            {
                Pos a{3418.3 - .59441 * m, -4810.8 + .80416 * m};
                assert(world.clear(a, 1.06));
                assert(!world.offRoad(a));
                assert(std::abs(world.elevation(a) - 17.85) < .02);
            }
            assert(!world.clear({start.x + 155, start.y}, 1.));
            // Drive the full central span with the same drivetrain and surface queries as the pawn.
            car.car = {3418.3 - .59441 * 264, -4810.8 + .80416 * 264};
            car.yaw = std::atan2(-.59441, .80416);
            car.velocity = 0;
            const auto startOfSpan = car.car;
            const auto axis = AfterRain::forward(car.yaw);
            int ticks = 0;
            while ((car.car - startOfSpan).length() < 610 && ++ticks <= 3600)
            {
                car.advance({car.velocity < 21. ? 1. : 0., 0}, 1. / 60);
                assert(world.clear(car.car, 1.06) && world.floorAt(car.car).road);
                assert(std::abs(world.elevation(car.car) - 17.85) < .02);
                assert(std::abs((car.car - startOfSpan).x * axis.y - (car.car - startOfSpan).y * axis.x) < .01);
            }
            assert(ticks <= 3600);
            std::cout << "Hannam crossing, " << (car.car - startOfSpan).length() << " m in " << ticks / 60.
                      << " seconds\n";
        }
    }
}
void assignments()
{
    AfterRain::Run sim;
    Dispatch task;
    for (int site = 0; site < SiteCount; ++site)
    {
        Surface world;
        auto p = position(sites[site].lat, sites[site].lon);
        auto add = [&](Pos q) {
            auto [a, b] = tileOf(q);
            for (int i = -1; i <= 1; i++)
                for (int j = -1; j <= 1; j++)
                {
                    Key k{a + i, b + j};
                    if (world.find(k))
                        continue;
                    if (auto t = load(k))
                    {
                        for (auto& mesh : t->meshes)
                            mesh = Mesh{};
                        world.tiles[k] = t;
                    }
                }
        };
        add(p);
        assert(world.spawn(p, sim));
        assert(task.begin(site, sim));
        const auto& road = task.job().guide;
        assert(!task.handOff(sim));
        for (auto pt : road)
        {
            add(pt);
            assert(world.clear(pt, 1.0));
            auto start = sim.car;
            int steps = std::max(1, int(std::ceil((pt - start).length() / .4)));
            for (int i = 1; i <= steps; ++i)
            {
                auto next = start + (pt - start) * (double(i) / steps);
                double h = world.heightAt(next, sim.carZ);
                if (std::abs(h - sim.carZ) > .45)
                    std::cerr << "grade break " << site << " at " << next.x << "," << next.y << " " << sim.carZ
                              << " -> " << h << "\n";
                assert(std::abs(h - sim.carZ) <= .45 && world.freeAt(next, 1.06, sim.carZ));
                sim.carZ = h;
                sim.car = next;
            }
            task.update(sim, 1. / 60);
        }
        assert((sim.car - task.job().door).length() < 13);
        assert(sim.interact());
        assert(world.clear(task.job().door, .57));
        sim.walker = task.job().door;
        sim.walkerZ = world.heightAt(sim.walker, sim.walkerZ);
        assert(task.handOff(sim) && !task.handOff(sim));
        assert(task.balance == 35000 * (site + 1));
        assert(task.count() == site + 1);
    }
    std::cout << "Validated dispatch from all " << SiteCount << " arrival points\n";
}
void sprints()
{
    for (int id = 0; id < Events; id++)
    {
        Surface world;
        Sprint race;
        Flow flow;
        AfterRain::Run sim;
        auto add = [&](Pos p) {
            auto [i, j] = tileOf(p);
            for (int x = -1; x <= 1; x++)
                for (int z = -1; z <= 1; z++)
                {
                    Key k{i + x, j + z};
                    if (world.find(k))
                        continue;
                    if (auto t = load(k))
                    {
                        for (auto& m : t->meshes)
                            m = Mesh{};
                        world.tiles[k] = t;
                    }
                }
        };
        auto& c = course(id);
        add(c.start);
        for (auto& gate : c.gates)
        {
            add(gate.p);
            assert(!world.offRoad(gate.p));
        }
        sim.map.surface = &world;
        sim.buses.clear();
        assert(race.begin(id, world, sim));
        flow.tick(world, sim, 0);
        assert(!flow.cars.empty());
        auto first = flow.cars.front().p;
        for (int f = 0; f < 60; f++)
        {
            flow.tick(world, sim, 1. / 60);
            race.advance(sim, {1, 0}, 1. / 60);
        }
        assert(!flow.cars.empty() && (flow.cars.front().p - first).length() > 1);
        assert((sim.car - c.start).length() == 0);
        flow.reset(world);
        for (int f = 0; f < 120 * 60 && !race.finished; f++)
        {
            Pos delta = race.goal().p - sim.car;
            double err = std::remainder(std::atan2(delta.x, delta.y) - sim.yaw, 6.2831853);
            race.advance(sim, {sim.velocity < 21 ? 1. : 0., std::clamp(err * 3., -1., 1.)}, 1. / 60);
        }
        assert(race.finished && race.record && race.elapsed == race.best[id]);
        std::cout << c.title << " " << race.passed << " gates in " << race.elapsed << " seconds\n";
    }
}

void overpasses()
{
    Surface world;
    auto tile = std::make_shared<Tile>();
    world.tiles[{0, 0}] = tile;
    tile->roads.push_back({{7, 10, .1f}, {13, 10, .1f}, 3, 1, 0});
    tile->roads.push_back({{10, 7, 6}, {10, 13, 6}, 3, 16, 1});
    Pos at{10, -10};
    assert(std::abs(world.heightAt(at, 0) - .1) < .001 && world.heightAt(at, 6) == 6);
    world.traffic.push_back({at, {0, 1}, 6, 2.4});
    assert(world.freeAt(at, 1, 0) && !world.freeAt(at, 1, 6));
    assert(!world.freeAt({15, -10}, 1, 6));
    Flow::Car car{};
    car.p = {0, -3};
    car.cruise = 12;
    Signal light{{0, 0}, {0, 1}, 4, 0, true};
    assert(Flow::limitForSignal(light, car, light.axis, 2) == car.cruise);
    assert(Flow::limitForSignal(light, car, light.axis, 19) < .1);
    car.h = 6;
    assert(Flow::limitForSignal(light, car, light.axis, 19) == car.cruise);
}

void approaches()
{
    Surface world;
    auto add = [&](Pos p) {
        auto [i, j] = tileOf(p);
        for (int x = -1; x <= 1; ++x)
            for (int z = -1; z <= 1; ++z)
            {
                Key k{x + i, z + j};
                if (world.find(k))
                    continue;
                if (auto t = load(k))
                {
                    for (auto& m : t->meshes)
                        m = Mesh{};
                    world.tiles[k] = t;
                }
            }
    };
    for (auto& l : Tile::links)
        add({l.x, -l.z});
    for (auto& l : Tile::loops)
        add({l.x, -l.z});
    int ramps = 0, loops = 0, arrivals = 0, departures = 0;
    for (auto& [id, t] : world.tiles)
    {
        for (auto& seg : t->roads)
        {
            if (seg.flags < 256 && seg.kind < 16)
                continue;
            if (seg.flags >= 256)
            {
                ramps += seg.flags == 259;
                loops += seg.flags == 515;
                auto lane = Flow::lane(*t, seg, false);
                int n = std::max(1, int(std::ceil(lane.len / .4)));
                for (int i = 0; i <= n; i++)
                {
                    double distance = lane.len * i / n;
                    for (int testLane = -1; testLane < laneCount(float(lane.half), true); ++testLane)
                    {
                        Pos p = testLane < 0 ? lane.center(distance) : lane.point(distance, testLane);
                        double h = lane.height(distance);
                        auto level = world.floorAt(p, h);
                        auto ground = world.find(tileOf(p));
                        assert(ground &&
                               ground->sample(float(p.x - ground->east), float(-p.y - ground->south)) < h);
                        assert(level.road && std::abs(level.h - h) < .2 && world.freeAt(p, 1.06, h));
                    }
                }
            }
            for (int flip = 0; flip <= int(seg.kind >= 16); ++flip)
            {
                Flow::Car car{};
                auto prev = Flow::lane(*t, seg, flip);
                car.path = prev;
                car.along = prev.len;
                assert(Flow::next(world, car));
                arrivals += prev.flags >= 256 && car.path.kind >= 16;
                departures += prev.kind >= 16 && car.path.flags >= 256;
            }
        }
    }
    assert(arrivals == 46 && departures == 46 && ramps == 799 && loops == 90);
    std::cout << arrivals << " bridge entries and " << departures << " exits linked, " << ramps + loops
              << " approach segments clear\n";
}

int main()
{
    std::cout << std::unitbuf;
    overpasses();
    approaches();
    audit();
    visit();
    sprints();
    assignments();
}
