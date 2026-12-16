#include "Rival.h"
#include "road_plan.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace Metro;

// Mirror the capture driver and the slower gamepad test. Load only the
// physical tiles covered by the event. None of the lap times below are
// scripted and the opponent still uses the same tyres as the player.
static Surface pavement(int id)
{
    Surface world;
    if (id == Neon::id)
    {
        auto t = std::make_shared<Tile>();
        Mesh signs;
        Neon::district(*t, signs);
        world.tiles[Neon::key] = t;
        return world;
    }
    auto add = [&](Pos p) {
        auto home = tileOf(p);
        for (int x = -1; x <= 1; ++x)
            for (int z = -1; z <= 1; ++z)
            {
                Key k{home.first + x, home.second + z};
                if (world.find(k))
                    continue;
                std::ifstream input("Content/Seoul/Metro/" + filename(k), std::ios::binary);
                if (!input)
                    continue;
                std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(input), {}};
                auto t = std::make_shared<Tile>();
                assert(t->read(k, bytes.data(), bytes.size(), roadPlan()));
                for (auto& m : t->meshes)
                    m = Mesh{};
                world.tiles[k] = t;
            }
    };
    add(course(id).start);
    for (auto& g : course(id).gates)
        add(g.p);
    return world;
}

static void runEvent(Surface& surface, int id, bool fast)
{
    Rival rival;
    AfterRain::Run player;
    player.map.surface = &surface;
    player.buses.clear();
    Sprint race;
    assert(race.begin(id, surface, player) && rival.begin(id, surface));
    assert(rival.ahead(race, player));
    double closest = 1.e6;
    bool passed = false;
    for (int frame = 0; frame < 60 * 125 && rival.clock.active; ++frame)
    {
        constexpr double step = 1. / 60.;
        if (race.active)
        {
            auto delta = race.goal().p - player.car;
            auto error = std::remainder(std::atan2(delta.x, delta.y) - player.yaw, 6.2831853);
            auto turn = std::clamp(error * (fast ? 2. : 3.), -1., 1.);
            auto limit = fast ? race.limit() : 21.;
            auto gas = player.velocity < limit ? 1. : fast && player.velocity > limit + 2 ? -1. : 0.;
            race.advance(player, {gas, turn}, step);
        }
        rival.tick(race, step);
        assert(!surface.offRoadAt(rival.car.car, rival.car.carZ));
        if (!race.active || !rival.clock.active)
            continue;
        auto d = rival.car.car - player.car;
        closest = std::min(closest, d.length());
        assert(rival.clearOf(player));
        passed |= !rival.ahead(race, player);
    }
    assert(rival.clock.finished && closest > 3.);
    if (fast && id != Neon::id)
        assert(passed);
    if (!fast)
        assert(!passed);
    std::printf("%s, %d gates, closest %.2f m, %s pace\n", course(id).title, rival.clock.passed, closest,
                fast ? "race" : "cruise");
}

int main()
{
    for (int id = 0; id < TotalEvents; ++id)
    {
        auto world = pavement(id);
        runEvent(world, id, false);
        runEvent(world, id, true);
    }
    // A deliberate crossover during a non-contact time trial must not
    // put a car through the camera, including at different headings.
    Rival rival;
    AfterRain::Run player;
    rival.car.car = player.car;
    rival.car.yaw = player.yaw = 0;
    rival.car.carZ = player.carZ = 0;
    assert(!rival.clearOf(player));
    rival.car.car = player.car + Pos{2.6, 0};
    assert(rival.clearOf(player));
    rival.car.yaw = 1.57079632679;
    assert(!rival.clearOf(player));
    rival.car.carZ = 3;
    assert(rival.clearOf(player));
}
