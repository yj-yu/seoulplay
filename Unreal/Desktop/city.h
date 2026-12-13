#pragma once
#include "ghost.h"
#include "Dispatch.h"
#include <future>
#include <set>
#include <chrono>
inline Pos place(int i)
{
    return position(sites[i].lat, sites[i].lon);
}
struct Block
{
    std::shared_ptr<Tile> tile;
    Mesh signs, trees;
    Geometry batches[Count + 2];
    V center;
    static std::shared_ptr<Block> decode(Key k)
    {
        const std::string base = "Content/Seoul/Metro/";
        static const auto plan = []() {
            auto buf = bytes("Content/Seoul/Metro/roadwork.bin");
            RoadPlan result;
            if (!result.read(buf.data(), buf.size()))
                throw std::runtime_error("Invalid road data");
            return result;
        }();
        auto data = bytes(base + filename(k), false);
        auto t = std::make_shared<Tile>();
        if (data.empty() || !t->read(k, data.data(), data.size(), plan))
            return {};
        static const auto trees = bytes(base + "trees.grid");
        auto block = std::make_shared<Block>();
        t->greenery(trees.data(), trees.size(), &block->trees);
        auto hero =
            bytes(base + "h_" + std::to_string(k.first) + "_" + std::to_string(k.second) + ".bin", false);
        if (!hero.empty() && !t->landmark(hero.data(), hero.size()))
            throw std::runtime_error("Invalid landmark");
        block->tile = t;
        block->center = {t->east + 250., t->south + 250., 120.};
        block->streetLevel();
        return block;
    }
    void streetLevel()
    {
        for (const auto& light : tile->signals)
        {
            int site = -1;
            for (int i = 0; i < DistrictStart; i++)
                if ((light.p - place(i)).length() < 220)
                    site = i;
            if (site < 0 || light.half < 3.5)
                continue;
            auto atCorner = [&](float x, float up) {
                Pos q = light.p + light.axis * 1.3 + Pos{light.axis.y, -light.axis.x} * x;
                return Point{float(q.x - tile->east), float(-q.y - tile->south), float(light.h + 6.92 + up)};
            };
            float v = float(16 + site) / 32;
            uint32_t first = signs.add(atCorner(-2.25f, 0), 0xffffff, .002f, v + .0308f);
            signs.add(atCorner(2.25f, 0), 0xffffff, .998f, v + .0308f);
            signs.add(atCorner(2.25f, 1.12f), 0xffffff, .998f, v + .0004f);
            signs.add(atCorner(-2.25f, 1.12f), 0xffffff, .002f, v + .0004f);
            signs.tri(first, first + 1, first + 2);
            signs.tri(first, first + 2, first + 3);
        }
        // Read signs in the direction an observer outside the building sees them.
        for (auto& b : tile->buildings)
        {
            if (b.h < 5 || b.h > 74 || (b.kind & 127) == 1)
                continue;
            double area = 0;
            auto a = b.ring.back();
            for (auto p : b.ring)
            {
                area += a.x * p.z - p.x * a.z;
                a = p;
            }
            int seq = b.id;
            for (auto p : b.ring)
            {
                auto prev = a;
                a = p;
                ++seq;
                float dx = p.x - prev.x, dz = p.z - prev.z, len = std::hypot(dx, dz);
                if (len < 4.3 || seq % 4 == 0)
                    continue;
                float sign = area > 0 ? 1.f : -1.f;
                float half = std::min(len * .45f, 4.5f);
                float x = (p.x + prev.x) * .5f + dz / len * sign * .13f;
                float z = (p.z + prev.z) * .5f - dx / len * sign * .13f;
                float h = tile->sample(x, z) + 3.12f;
                auto pt = [&](float d, float y) {
                    return Point{x - sign * d * dx / len, z - sign * d * dz / len, h + y};
                };
                float row = float((seq * 31 + b.id * 3) % 16);
                float rise = half * .39f;
                uint32_t i = signs.add(pt(-half, 0), 0xffffff, .002f, (row + .97f) / 32);
                signs.add(pt(half, 0), 0xffffff, .998f, (row + .97f) / 32);
                signs.add(pt(half, rise), 0xffffff, .998f, (row + .03f) / 32);
                signs.add(pt(-half, rise), 0xffffff, .002f, (row + .03f) / 32);
                signs.tri(i, i + 1, i + 2);
                signs.tri(i, i + 2, i + 3);
            }
        }
    }
    void upload()
    {
        for (int layer = 0; layer < Count; layer++)
            batches[layer].load(tile->meshes[layer], tile->east, tile->south);
        batches[Count].load(signs, tile->east, tile->south);
        batches[Count + 1].load(trees, tile->east, tile->south);
    }
};
struct CityStream
{
    using Entry = std::shared_ptr<Block>;
    Surface world;
    std::map<Key, Entry> resident;
    std::map<Key, std::future<Entry>> jobs;
    std::set<Key> missing;
    Key center{};
    int radius = 4;
    int range(Key p) const
    {
        return std::max(std::abs(center.first - p.first), std::abs(center.second - p.second));
    }
    void install(Key k, Entry block)
    {
        if (!block)
        {
            missing.insert(k);
            return;
        }
        if (resident.count(k) || range(k) > radius)
            return;
        block->upload();
        resident[k] = block;
        world.tiles[k] = block->tile;
    }
    void moveTo(Pos p)
    {
        center = tileOf(p);
        for (auto it = resident.begin(); it != resident.end();)
        {
            if (range(it->first) > radius)
            {
                world.tiles.erase(it->first);
                it = resident.erase(it);
            }
            else
                ++it;
        }
    }
    void prime(Pos p, int r = 1)
    {
        moveTo(p);
        for (int i = -r; i <= r; i++)
            for (int j = -r; j <= r; j++)
            {
                Key k{center.first + i, center.second + j};
                if (!resident.count(k) && !missing.count(k))
                    install(k, Block::decode(k));
            }
    }
    void pump(Pos p)
    {
        moveTo(p);
        for (auto it = jobs.begin(); it != jobs.end(); ++it)
            if (it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            {
                install(it->first, it->second.get());
                jobs.erase(it);
                break;
            }
        for (int d = 0; d <= radius && jobs.size() < 3; d++)
            for (int i = -d; i <= d && jobs.size() < 3; i++)
                for (int j = -d; j <= d && jobs.size() < 3; j++)
                {
                    Key k{center.first + i, center.second + j};
                    if (range(k) == d && !resident.count(k) && !missing.count(k) && !jobs.count(k))
                        jobs.emplace(k, std::async(std::launch::async, Block::decode, k));
                }
    }
};
struct Game
{
    CityStream city;
    AfterRain::Run sim;
    Sprint race;
    Flow flow;
    Ghost ghost;
    Dispatch dispatch;
    Camera camera;
    Pos drone;
    double altitude = 0, look = 0, pitch = .19, hold = 0, time = 0, flash = 0;
    int weather = 0, view = 0, site = 3, paint = 0, hover = 9;
    bool flying = false, paused = false, map = false, hide = false, brake = false, mute = false;
    fs::path save;
    Pos positionNow() const
    {
        return flying ? drone : sim.player();
    }
    void write() const
    {
        if (save.empty())
            return;
        std::ofstream out(save);
        out << paint << " " << weather << " " << mute << "\n";
        for (double t : race.best)
            out << t << "\n";
        out << dispatch.balance << " " << dispatch.stamps << "\n";
    }
    void read()
    {
        char* dir = SDL_GetPrefPath("SeoulPlay", "SeoulPlay");
        if (!dir)
            return;
        save = fs::path(reinterpret_cast<const char8_t*>(dir)) / "records.txt";
        SDL_free(dir);
        std::ifstream in(save);
        if (in >> paint >> weather >> mute)
        {
            paint = std::clamp(paint, 0, 5);
            weather = std::clamp(weather, 0, 2);
            for (auto& t : race.best)
                if (!(in >> t) || !(t > 0 && t < 86400))
                    t = 0;
            in >> dispatch.balance >> dispatch.stamps;
            dispatch.balance = std::clamp<int64_t>(dispatch.balance, 0, 1000000000000LL);
        }
    }
    void travel(int i, int event = -1)
    {
        auto& world = city.world;
        race.cancel();
        dispatch.cancel();
        flow.reset(world);
        flying = paused = map = false;
        site = i;
        hold = 0;
        pitch = .19;
        view = 0;
        city.prime(place(i));
        if (!world.spawn(place(i), sim))
            throw std::runtime_error("Failed to load " + std::string(sites[i].name));
        if (event >= 0 && !race.begin(event, world, sim))
            throw std::runtime_error("Course unavailable");
        ghost.start(save.parent_path(), race);
        look = sim.yaw;
        flow.tick(world, sim, 0);
    }
    void courier()
    {
        if (dispatch.active)
        {
            dispatch.cancel();
            return;
        }
        int id = site;
        travel(id);
        flow.reset(city.world);
        city.prime(assignment(id).guide.front());
        if (!dispatch.begin(id, sim))
            throw std::runtime_error("Dispatch start unavailable");
        look = sim.yaw;
        flow.tick(city.world, sim, 0);
    }
    void interact()
    {
        if (flying || race.active)
            return;
        if (dispatch.handOff(sim))
            write();
        else
            sim.interact();
    }
    void switchFlight()
    {
        if (race.active || dispatch.active)
            return;
        flying = !flying;
        if (flying)
        {
            drone = sim.player();
            altitude = city.world.elevation(drone) + 155;
            pitch = .5;
        }
        else
        {
            city.prime(sim.player());
            pitch = .19;
            look = sim.driving ? sim.yaw : sim.heading;
        }
    }
    void tick(AfterRain::Controls c, double up, double dt)
    {
        city.pump(positionNow());
        if (paused || map)
            return;
        time += dt;
        hold -= dt;
        flash = std::max(0., flash - dt * 2);
        if (flying)
        {
            auto next = drone + (forward(look) * c.gas + right(look) * c.turn) * ((c.boost ? 240 : 48) * dt);
            if (city.world.find(tileOf(next)))
                drone = next;
            altitude = std::clamp(altitude + up * (c.boost ? 180. : 48.) * dt, city.world.elevation(drone) + 2.,
                                  1450.);
            return;
        }
        brake = c.brake || c.gas * sim.velocity < 0;
        flow.tick(city.world, sim, dt);
        double old = sim.velocity;
        bool active = race.active;
        race.advance(sim, c, dt);
        if (active)
            ghost.step(race, sim);
        dispatch.update(sim, dt);
        if (active && race.finished)
            write();
        if (std::abs(old - sim.velocity) > 6)
            flash = 1;
        if (hold <= 0 && sim.driving)
        {
            look += std::remainder(sim.yaw - look, 6.28318530718) * (1 - std::exp(-dt * 6.8));
            pitch += (.19 - pitch) * (1 - std::exp(-dt * 4));
        }
    }
    void aim(double aspect)
    {
        V dir = at(forward(look)) * std::cos(pitch) - Up * std::sin(pitch);
        if (flying)
        {
            camera.view(at(drone, altitude), dir, aspect, 2.08);
            return;
        }
        Pos p = sim.player();
        double scale = 2.05 - .005 * std::abs(sim.velocity) - (sim.boosting ? .12 : 0.);
        double h = sim.ground(p);
        double dist = sim.driving ? (view == 1 ? 11. : 7.45) : (view == 1 ? 5.7 : 3.6);
        double focus = sim.driving ? 1.11 : 1.22;
        if (view == 2)
        {
            p = p + forward(look) * (sim.driving ? 1.83 : 0.);
            camera.view(at(p, h + (sim.driving ? 1.22 : 1.69)),
                        at(forward(look)) * std::cos(pitch - .13) - Up * std::sin(pitch - .13), aspect, 1.73);
            return;
        }
        for (double i = .5; i < dist; i += .5)
            if (!city.world.clear(p - forward(look) * i, .24, true))
            {
                dist = std::max(.36, i - .4);
                break;
            }
        V target = at(p, h + focus);
        V eye = target - dir * dist;
        eye.z = std::max(eye.z, sim.ground({eye.x, -eye.y}) + .42);
        camera.view(eye, (target - eye).norm() + Up * (sim.driving ? .091 : .08), aspect, scale);
    }
};
