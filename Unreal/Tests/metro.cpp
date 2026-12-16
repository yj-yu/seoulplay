#include "CityLife.h"
#include "Dispatch.h"
#include "Rival.h"
#include "PhoneHud.h"
#include "Motor.h"
#include "Signs.h"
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
// Check actual indexed triangles, including short connectors and ramps.
// Use the emission order to avoid a quadratic scan over large tiles.
static bool covers(const Mesh& mesh, size_t start, size_t count, float x, float z)
{
    auto side = [&](Point a, Point b) { return (b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x); };
    for (size_t i = start; i < start + count; i += 3)
    {
        auto a = mesh.vertices.at(mesh.indices.at(i)).p;
        auto b = mesh.vertices.at(mesh.indices.at(i + 1)).p;
        auto c = mesh.vertices.at(mesh.indices.at(i + 2)).p;
        float u = side(a, b), v = side(b, c), w = side(c, a);
        if (std::abs(u + v + w) < .00001f)
            continue;
        if (std::min({u, v, w}) >= -.0005f || std::max({u, v, w}) <= .0005f)
            return true;
    }
    return false;
}
static void pavement(const Tile& tile)
{
    auto& m = tile.meshes[Asphalt];
    size_t index = 0;
    for (const auto& r : tile.roads)
    {
        while (index < m.indices.size() && m.vertices.at(m.indices[index]).rgb != 0x454c57)
            index += 6;
        size_t count = r.half > 3 ? 12 : 6;
        for (float t : {.1f, .5f, .9f})
            assert(covers(m, index, count, r.a.x + (r.b.x - r.a.x) * t, r.a.z + (r.b.z - r.a.z) * t));
        index += count;
    }
    if (tile.key != Key{8, 15})
        return;
    // Half-metre samples through all four stop lines. Exclude the four
    // sidewalk corners outside the 36 m and 28 m carriageways.
    for (int i = -64; i <= 64; ++i)
        for (int j = -64; j <= 64; ++j)
        {
            if (std::abs(i) > 36 && std::abs(j) > 28)
                continue;
            assert(covers(m, 0, m.indices.size(), 377 + .5f * (.93358f * i + .35837f * j),
                          105 + .5f * (-.35837f * i + .93358f * j)));
        }
    std::set<int> lights;
    int guides = 0;
    for (const auto& v : tile.meshes[Solid].vertices)
    {
        if (v.u == -12)
            lights.insert(int(v.v));
        guides += v.u < -13 && v.u > -17;
    }
    assert(lights.contains(0) && lights.contains(18) && guides > 0);
}
// Audit the actual indexed parcel strips before adding the surveyed landmarks.
static void elevations(const Tile& t, std::array<unsigned, 7>& counts)
{
    size_t next[2]{};
    for (const auto& b : t.buildings)
    {
        bool glass = (b.h > 18 && (b.kind & 127) != 1 && b.id % 3 != 0) || (b.flags & 2) ||
                     (b.kind & 127) == 3 || b.h > 60;
        const auto& walls = t.meshes[glass ? Office : Wall].vertices;
        const auto plan = Elevation::Plan::choose(t.key, b, glass);
        ++counts.at(plan.finish);
        auto& at = next[glass];
        float u = float(plan.variant);
        for (size_t j = 0; j < b.ring.size(); ++j)
        {
            Point a = b.ring[j], c = b.ring[(j + 1) % b.ring.size()];
            if (std::hypot(c.x - a.x, c.z - a.z) < .05f)
                continue;
            assert(walls.at(at).u == u && walls.at(at + 3).u == u);
            for (size_t i = 0; i < 4; ++i)
                assert(walls.at(at + i).rgb == plan.paint());
            u = walls[at + 1].u;
            assert(walls[at + 2].u == u && u > walls[at].u && std::fmod(u, .25f) == 0);
            at += 4;
        }
    }
    assert(next[0] == t.meshes[Wall].vertices.size() && next[1] == t.meshes[Office].vertices.size());
}

void audit()
{
    std::array<unsigned, 7> counts{};
    size_t paved = 0;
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
            elevations(t, counts);
            pavement(t);
            paved += t.roads.size();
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
    for (auto n : counts)
        assert(n > 0);
    std::cout << paved << " road segments with asphalt at 10%, 50%, 90% of centerline\n";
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
        if (site >= DistrictStart)
        {
            int index = 0;
            while (index < 25 && leads[index].site != site)
                index++;
            assert(index < 25);
            task.book.restore(index, index / 5, 0);
            auto old = task.balance;
            assert(task.begin(site, sim, true));
            for (int i = 0; i < 2; i++)
            {
                auto target = task.marker();
                assert(world.clear(target, 1.0));
                sim.car = target;
                sim.carZ = sim.map.height(target);
                sim.velocity = 25;
                task.update(sim, .1);
                if (task.slow() || task.stop())
                    assert(task.scans == i);
                sim.velocity = 0;
                for (int f = 0; f < 11; f++)
                    task.update(sim, .1);
                assert(task.scans == i + 1);
            }
            sim.driving = false;
            sim.walker = task.job().door;
            sim.walkerZ = sim.map.height(sim.walker);
            assert(task.handOff(sim) && !task.handOff(sim));
            assert(task.book.done == index + 1 && task.balance == old + 25000);
            task.balance = old;
        }
    }
    std::set<std::string> endings;
    for (int mask = 0; mask < 32; mask++)
    {
        Casebook b;
        for (int n = 0; n < 25; n++)
        {
            assert(!b.ended() && !b.decide() && b.index() == n);
            ++b.done;
            Casebook copy;
            copy.restore(b.done, b.choices, b.press);
            assert(copy.decide() == b.decide());
            if (b.decide())
                assert(b.choose((mask >> b.choices) & 1));
        }
        assert(b.ended() && b.press == mask && !b.choose(true));
        endings.insert(b.ending());
    }
    assert(endings.size() == 3);
    std::cout << "25 investigation sites, 50 field markers and 32 decision paths verified\n";
    std::cout << "Validated dispatch from all " << SiteCount << " arrival points\n";
}
void controls()
{
    Phone::Pad pad;
    Phone::Hud hud;
    Surface world;
    AfterRain::Run sim;
    Sprint race;
    Dispatch job;
    Phone::Garage garage;
    Motor mixer;
    sim.driving = true;
    for (auto size : {std::pair{800, 450}, std::pair{2560, 1080}, std::pair{2532, 1170}})
    {
        pad.resize(size.first, size.second);
        for (auto page :
             {Phone::Page::Garage, Phone::Page::Cup, Phone::Page::Menu, Phone::Page::Map, Phone::Page::Road})
        {
            pad.open(page);
            hud.paint(pad, {sim, world, race, job, garage, 3, 3, false, {}, 0});
            assert(!hud.list.empty() && !pad.hits.empty());
            for (auto button : pad.hits)
            {
                auto mid = button.area.middle();
                assert(mid.x >= 0 && mid.x <= pad.w && mid.y >= 0 && mid.y <= pad.h);
                if (page == Phone::Page::Garage)
                    assert(pad.hit(mid) == button.key);
            }
        }
        Phone::Fingers fingers{};
        for (auto& hit : pad.hits)
            if (hit.key.action == Phone::Act::Gas)
                fingers[0] = {hit.area.middle() * pad.scale, true};
        fingers[1] = {(pad.stick + Pos{45, 0}) * pad.scale, true};
        auto input = pad.step(fingers, true, 36, .016).input;
        assert(input.gas == 1 && input.turn > .5);
        fingers[0].at.y -= 40 * pad.scale;
        assert(pad.step(fingers, true, 36, .016).input.boost);
        pad.open(Phone::Page::Menu);
        assert(pad.step(fingers, true, 36, .016).input.gas == 0);
        assert(pad.step({}, true, 36, .016).tap.action == Phone::Act::Idle);
    }
    std::array<float, 4096> out{};
    mixer.render(sim, race, true, false, false, false, out.data(), 2048);
    assert(std::any_of(out.begin(), out.end(), [](float v) { return std::abs(v) > .001; }));
    for (float v : out)
        assert(std::isfinite(v) && std::abs(v) <= 1);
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
        sim.velocity = 55;
        sim.advance({1, 0}, 1. / 60);
        assert(sim.velocity > 54 && sim.velocity < 55);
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
        Rival rival;
        assert(rival.begin(id, world));
        rival.clock.elapsed = race.elapsed;
        assert(rival.ahead(race, sim));
        for (int f = 0; f < 120 * 60 && !race.finished; f++)
        {
            Pos delta = race.goal().p - sim.car;
            double err = std::remainder(std::atan2(delta.x, delta.y) - sim.yaw, 6.2831853);
            race.advance(sim, {sim.velocity < 21 ? 1. : 0., std::clamp(err * 3., -1., 1.)}, 1. / 60);
            rival.tick(race, 1. / 60);
        }
        assert(rival.clock.finished && rival.ahead(race, sim));
        assert(rival.comparison && rival.split > 0 && race.perfect > 0);
        Phone::Garage garage;
        Dispatch job;
        assert(!garage.equip(1, job));
        assert(garage.award(race, job) == 15000 && garage.award(race, job) == 0);
        assert(garage.equip(1, job) && job.balance == 0 && garage.has(1));
        race.elapsed = c.gold;
        assert(garage.award(race, job) == 25000 && garage.award(race, job) == 0);
        assert(garage.equip(0, job) && garage.equip(1, job) && job.balance == 25000);
        assert(!garage.equip(-1, job) && !garage.equip(6, job));
        race.elapsed = race.best[id];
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
    Flow::Lane boulevard{};
    boulevard.kind = 1;
    boulevard.flags = 2;
    boulevard.half = 8.875;
    for (int i = 0; i < 13; i++)
    {
        assert(boulevard.select(i, true) == 0);
        assert(boulevard.select(i, false) > 0 && boulevard.select(i, false) < 5);
    }
    Signal light{{0, 0}, {0, 1}, 4, 0, true};
    for (int offset = 0; offset < 36; offset++)
    {
        auto first = light;
        first.offset = offset;
        auto cross = first;
        cross.eastWest = false;
        int green = 0, amber = 0, clearance = 0;
        for (int i = 0; i < 72; ++i)
        {
            int a = first.lens(.5 * i), b = cross.lens(.5 * i);
            assert(a == 0 || b == 0);
            green += a == 2;
            amber += a == 1;
            clearance += !a && !b;
        }
        assert(green == 27 && amber == 6 && clearance == 6);
    }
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
    controls();
    sprints();
    assignments();
}
