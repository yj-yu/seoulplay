#pragma once
#include "Neon.h"

namespace Metro
{
struct Gate
{
    Pos p;
    double radius = 10;
};
struct Course
{
    int site;
    const char* title;
    double gold;
    Pos start;
    std::vector<Gate> gates;
};
// Anchored on surveyed road centrelines. Bridge gates alternate lanes.
inline const Course& course(int id)
{
    static const Course routes[] = {{2,
                                     "HANNAM  /  SLALOM",
                                     22,
                                     {3266.8, -4595.7},
                                     {{{3207.5, -4518.9}, 6},
                                      {{3144.6, -4418.7}, 5},
                                      {{3069.6, -4332.4}, 5},
                                      {{3009.7, -4236.1}, 5},
                                      {{2917.1, -4124.3}, 7}}},
                                    {3,
                                     "GANGNAM  /  EXPRESS",
                                     48,
                                     {4387.4, -7660.7},
                                     {{{4434.9, -7783}},
                                      {{4528.7, -8027.9}},
                                      {{4621.3, -8267.3}},
                                      {{4713.9, -8512.2}},
                                      {{4803.3, -8756.9}},
                                      {{4897.3, -8997.9}},
                                      {{4952, -9117.1}},
                                      {{5029.6, -9219}},
                                      {{5116.3, -9322.7}}}},
                                    {4,
                                     "YEOUIDO  /  SWITCH",
                                     34,
                                     {-4739.3, -5006.7},
                                     {{{-4654.8, -5112.2}},
                                      {{-4571.9, -5215.6}},
                                      {{-4409.1, -5418.2}},
                                      {{-4352, -5477.9}, 14},
                                      {{-4312.1, -5498.8}},
                                      {{-4218.5, -5490.4}},
                                      {{-4057.5, -5475.3}},
                                      {{-3909.7, -5462.0}}}},
                                    {0,
                                     "GWANGHWAMUN  /  SOUTH",
                                     47,
                                     {-81.4, 935.6},
                                     {{{-75.7, 675.2}},
                                      {{-81.8, 415.2}},
                                      {{-81.9, 152.8}},
                                      {{-78.9, -105.3}},
                                      {{-89.6, -226.9}},
                                      {{-128.2, -361.7}},
                                      {{-165.2, -482}},
                                      {{-204.1, -610.4}}}}};
    if (id == Neon::id)
    {
        static const Course circuit = []() {
            auto& path = Neon::road();
            Course c{3, "SEOUL 2035  /  SKYLINE", 104, Neon::world(path[0].p), {}};
            for (int lap = 0; lap < Neon::laps; lap++)
            {
                float last = 0;
                for (size_t i = 1; i < path.size(); i++)
                {
                    if (path[i].run - last < 34 || path.back().run - path[i].run < 22)
                        continue;
                    c.gates.push_back({Neon::world(path[i].p), 11.});
                    last = path[i].run;
                }
                c.gates.push_back({c.start, 11.});
            }
            return c;
        }();
        return circuit;
    }
    return routes[id];
}
constexpr int Events = 4, TotalEvents = Events + 1;
struct Sprint
{
    int id = 0, passed = 0, perfect = 0, streak = 0;
    bool active = false, finished = false, record = false, assisted = false;
    double elapsed = 0, pulse = 0;
    std::array<double, TotalEvents> best{};
    const Course& route() const
    {
        return course(id);
    }
    const Gate& goal() const
    {
        return route().gates.at(passed);
    }
    void cancel()
    {
        active = finished = record = assisted = false;
        passed = perfect = streak = 0;
        elapsed = pulse = 0;
    }
    bool begin(int event, Surface& world, AfterRain::Run& run)
    {
        cancel();
        id = event;
        Pos p = route().start;
        Pos d = goal().p - p;
        double angle = std::atan2(d.x, d.y);
        if (!run.freeForCar(p, angle) || world.offRoad(p))
            return false;
        run.car = p;
        run.carZ = world.elevation(p);
        run.heading = run.yaw = angle;
        run.velocity = run.slip = run.roll = run.steer = 0;
        run.driving = true;
        run.boosting = false;
        run.energy = 1;
        active = true;
        elapsed = -3;
        return true;
    }
    // Three red pairs, then all green at GO. A read-only view of the
    // countdown avoids another clock or a save/rewind field.
    int gridLights() const
    {
        if (!active || id != Neon::id || elapsed >= 4.)
            return 0;
        return elapsed >= 0 ? 4 : 4 - int(std::ceil(-elapsed));
    }
    // Advisory speed from the change of heading at the upcoming two gates.
    double limit() const
    {
        if (!active || id != Neon::id)
            return 56.;
        const auto& points = route().gates;
        double target = 56.;
        for (int j = passed; j <= passed + 1 && j + 1 < int(points.size()); j++)
        {
            Pos d = points[j].p - (j ? points[j - 1].p : route().start), next = points[j + 1].p - points[j].p;
            double angle =
                std::abs(std::remainder(std::atan2(d.x, d.y) - std::atan2(next.x, next.y), 6.2831853));
            target = std::min(target, std::clamp(52. - angle * 36., 29., 53.) + (j - passed) * 5.);
        }
        return target;
    }
    void advance(AfterRain::Run& run, AfterRain::Controls controls, double dt)
    {
        dt = std::clamp(dt, 0., .125);
        pulse = std::max(0., pulse - dt);
        if (active)
        {
            elapsed += dt;
            if (elapsed <= 0)
                return;
            dt = std::min(dt, elapsed);
        }
        Pos last = run.car;
        if (active && id == Neon::id)
            controls.turn *= 1. - std::clamp((run.velocity - 35.) * .036, 0., .55);
        run.advance(controls, dt);
        if (!active || !run.driving)
            return;
        // Segment-circle test so a gate cannot be missed between two frames.
        Pos delta = run.car - last, to = goal().p - last;
        double u = std::clamp((to.x * delta.x + to.y * delta.y) /
                                  std::max(.000001, delta.x * delta.x + delta.y * delta.y),
                              0., 1.);
        if ((to - delta * u).length() > goal().radius)
            return;
        // Crossing the inner part of a gate at speed restores a burst of boost.
        // Measure lateral error along the approach. The first contact itself lies on the rim.
        double miss = std::abs(to.x * delta.y - to.y * delta.x) / std::max(.00001, delta.length());
        if (miss < goal().radius * .58 && run.velocity > 16 && delta.length() > .00001)
        {
            ++perfect;
            ++streak;
            run.energy = std::min(1., run.energy + .19);
        }
        else
            streak = 0;
        pulse = .85;
        if (++passed == int(route().gates.size()))
        {
            active = false;
            finished = true;
            record = !assisted && (best[id] == 0 || elapsed < best[id]);
            if (record)
                best[id] = elapsed;
        }
    }
};

struct Flow
{
    // Each vehicle owns its current short segment, never a pointer into a streamed tile.
    struct Lane
    {
        Pos a, b, axis;
        double h0, h1, len, half;
        int kind, flags;
        bool divided() const
        {
            return kind < 5 && (flags & 2);
        }
        Pos center(double u) const
        {
            return a + axis * u;
        }
        double height(double u) const
        {
            return h0 + (h1 - h0) * (u / len);
        }
        int select(int preference, bool bus) const
        {
            int n = laneCount(float(half), divided());
            if (transitLane(kind, divided(), n))
                return bus ? 0 : 1 + preference % (n - 1);
            return preference % (divided() ? n : n / 2);
        }
        double side(int lane) const
        {
            int n = laneCount(float(half), divided());
            double spacing = half * 2 / n;
            return (divided() ? -half : 0.) + spacing * (.5 + lane % (divided() ? n : n / 2));
        }
        Pos point(double u, int lane) const
        {
            return center(u) + Pos{axis.y, -axis.x} * side(lane);
        }
    };
    struct Car
    {
        Lane path;
        Pos p;
        double along, h, yaw, speed, cruise, stopped = 0, roll = 0;
        int lane, paint;
        bool bus;
        double half() const
        {
            return bus ? 5. : 2.32;
        }
    };
    std::vector<Car> cars;
    uint32_t seed = 377;
    unsigned random32()
    {
        seed = 1664525u * seed + 1013904223u;
        return seed >> 8;
    }
    static double dot(Pos a, Pos b)
    {
        return a.x * b.x + a.y * b.y;
    }
    static Lane lane(const Tile& t, const Segment& s, bool flip)
    {
        Point a = flip ? s.b : s.a, b = flip ? s.a : s.b;
        Pos p{t.east + a.x, -t.south - a.z}, q{t.east + b.x, -t.south - b.z};
        double len = (q - p).length();
        return {p, q, (q - p) * (1. / len), a.h, b.h, len, s.half, s.kind, s.flags};
    }
    static bool next(const Surface& world, Car& c)
    {
        Lane out{};
        double best = -1;
        const Lane& prev = c.path;
        world.nearby(prev.b, 28, [&](const Tile& tile, float x, float z) {
            for (auto& s : tile.roads)
            {
                if (s.half < 3.1 || std::abs(s.a.x - x) > 26 || std::abs(s.a.z - z) > 26)
                    continue;
                for (bool flip : {false, true})
                {
                    if (flip && s.kind < 5 && (s.flags & 2))
                        continue;
                    Point a = flip ? s.b : s.a;
                    const bool portal =
                        (prev.kind >= 16 && s.flags >= 256) || (prev.flags >= 256 && s.kind >= 16);
                    if (std::abs(a.h - prev.h1) > 1.2)
                        continue;
                    if (!portal && (std::abs(a.x - x) > .16 || std::abs(a.z - z) > .16))
                        continue;
                    Lane l = lane(tile, s, flip);
                    double forward = dot(prev.axis, l.axis);
                    if (portal)
                    {
                        auto& deck = prev.kind >= 16 ? prev : l;
                        Pos diff = l.a - prev.b;
                        if (forward < .8 || std::abs(dot(deck.axis, diff)) > .16 ||
                            std::abs(diff.length() - deck.half * .5) > .2)
                            continue;
                    }
                    if (forward < -.2)
                        continue;
                    double score =
                        forward + (prev.kind == l.kind ? .22 : 0) - .015 * std::abs(l.half - prev.half);
                    if (score > best)
                    {
                        best = score;
                        out = l;
                    }
                }
            }
        });
        if (best <= -1)
            return false;
        c.along -= prev.len;
        if (out.flags == 515)
            c.speed = std::min(c.speed, 6.);
        // At width changes pick the nearest legal lane rather than wrapping.
        if (out.half != prev.half || out.kind != prev.kind || out.flags != prev.flags)
        {
            double closest = 1e9;
            int preferred = 0;
            for (int i = 0; i < 8; i++)
            {
                int candidate = out.select(i, c.bus);
                double gap = std::abs(out.side(candidate) - prev.side(c.lane));
                if (gap < closest)
                {
                    closest = gap;
                    preferred = candidate;
                }
            }
            c.lane = preferred;
        }
        c.path = out;
        return true;
    }
    void populate(const Surface& world, Pos eye, bool reset)
    {
        std::vector<Lane> candidates;
        world.nearby(eye, 305, [&](const Tile& t, float x, float z) {
            for (auto& s : t.roads)
            {
                if (s.half < 3.2 || s.kind == 4 || (s.kind < 5 && (s.flags & 1)))
                    continue;
                auto r = std::hypot(s.a.x - x, s.a.z - z);
                if (r < (reset ? 38 : 158) || r > 294)
                    continue;
                if (s.kind == 3 && random32() % 4)
                    continue;
                const bool two = s.kind >= 16 || !(s.flags & 2);
                candidates.push_back(lane(t, s, two && random32() % 2));
            }
        });
        for (int n = 0; n < 160 && cars.size() < 32 && !candidates.empty(); n++)
        {
            auto l = candidates[random32() % candidates.size()];
            int line = int(random32() % 13);
            bool bus = l.half > 5 && random32() % 7 == 0;
            line = l.select(line, bus);
            Pos p = l.point(0, line);
            bool clear = true;
            for (auto& c : cars)
                if ((c.p - p).length() < 19)
                {
                    clear = false;
                    break;
                }
            if (!clear || !world.clear(p, 1.3, true))
                continue;
            auto floor = world.floorAt(p, l.h0);
            if (!floor.road || std::abs(floor.h - l.h0) > 1.5)
                continue;
            double speed = (l.kind >= 16 || l.kind == 0 ? 14. : l.kind == 1 ? 11. : 7.) + random32() % 5;
            Car car{
                l,  p, 0, l.h0, std::atan2(l.axis.x, l.axis.y), speed, speed, 0, 0, line, int(random32() % 6),
                bus};
            // The first frame after a fast travel should already obey the signal phase.
            // Start queued vehicles at a safe approach speed and keep the crossing clear.
            for (const auto& light : signals)
            {
                if (light.lens(elapsed) != 0 || std::abs(light.h - car.h) > 3.4 || dot(light.axis, l.axis) < .8)
                    continue;
                Pos d = p - light.p;
                double forward = dot(d, light.axis);
                if (forward > -car.half() && forward < 44 &&
                    std::abs(d.x * light.axis.y - d.y * light.axis.x) < light.half + 1)
                {
                    clear = false;
                    break;
                }
                car.speed = std::min(car.speed, limitForSignal(light, car, l.axis, elapsed));
            }
            if (clear)
                cars.push_back(car);
        }
    }
    std::vector<Signal> signals;
    double refill = 0, elapsed = 0;
    static double limitForSignal(const Signal& light, const Car& car, Pos axis, double seconds)
    {
        if (light.lens(seconds) == 2 || std::abs(light.h - car.h) > 3.4 || dot(light.axis, axis) < .8)
            return car.cruise;
        Pos diff = light.p - car.p;
        double distance = dot(diff, light.axis) - car.half();
        if (distance < 0 || distance > 50 ||
            std::abs(diff.x * light.axis.y - diff.y * light.axis.x) > light.half + 1)
            return car.cruise;
        if (light.lens(seconds) == 1 && distance < car.speed * car.speed / 14.)
            return car.cruise;
        return std::min(car.cruise, std::max(0., (distance - .65) * .75));
    }
    void reset(Surface& world)
    {
        world.traffic.clear();
        cars.clear();
        seed = 377;
        refill = elapsed = 0;
        signals.clear();
    }
    void tick(Surface& world, const AfterRain::Run& run, double dt)
    {
        dt = std::clamp(dt, 0., .125);
        elapsed += dt;
        const Pos eye = run.player();
        if ((refill -= dt) <= 0)
        {
            signals.clear();
            world.nearby(eye, 455, [&](const Tile& t, float, float) {
                for (const auto& light : t.signals)
                    if ((light.p - eye).length() < 455)
                        signals.push_back(light);
            });
            populate(world, eye, cars.empty());
            refill = .72;
        }
        double carHeight = world.heightAt(run.car, run.carZ);
        for (auto& c : cars)
        {
            double target = c.cruise;
            Pos f = AfterRain::forward(c.yaw);
            for (auto& light : signals)
                target = std::min(target, limitForSignal(light, c, f, elapsed));
            auto yieldTo = [&](Pos p, double half, double h) {
                if (std::abs(h - c.h) > 2.8)
                    return;
                Pos v = p - c.p;
                double front = dot(v, f);
                if (front <= 0 || front > 38 || std::abs(v.x * f.y - v.y * f.x) > 2.32)
                    return;
                target = std::min(target, std::max(0., (front - c.half() - half - 1.4) * 1.25));
            };
            yieldTo(run.car, 2.4, carHeight);
            if (!run.driving)
                yieldTo(run.walker, .45, world.heightAt(run.walker, run.walkerZ));
            for (auto& o : cars)
                if (&c != &o)
                    yieldTo(o.p, o.half(), o.h);
            c.speed = std::clamp(target, c.speed - 10 * dt, c.speed + 3 * dt);
            if (target < 1.8)
                c.speed = target;
            c.stopped = c.speed < .1 ? c.stopped + dt : 0;
            c.along += c.speed * dt;
            c.roll += c.speed * dt / .355;
            while (c.along >= c.path.len)
            {
                if (!next(world, c))
                {
                    c.along = c.path.len;
                    c.speed = 0;
                    c.cruise = 0;
                    break;
                }
            }
            auto& l = c.path;
            c.h = l.height(c.along);
            Pos dest = l.point(c.along, c.lane);
            Pos move = dest - c.p;
            c.p = c.p + move * std::min(1., dt * (c.speed + 4) / std::max(.001, move.length()));
            Pos aim = dest + l.axis * 3 - c.p;
            double yaw = std::atan2(aim.x, aim.y);
            c.yaw += std::remainder(yaw - c.yaw, 6.28318530718) * (1 - std::exp(-dt * 10));
        }
        cars.erase(std::remove_if(cars.begin(), cars.end(),
                                  [&](auto& c) {
                                      double range = (c.p - eye).length();
                                      return range > 340 || (range > 52 && (c.stopped > 26 || c.cruise == 0)) ||
                                             !world.find(tileOf(c.p));
                                  }),
                   cars.end());
        world.traffic.clear();
        for (auto& c : cars)
            world.traffic.push_back({c.p, AfterRain::forward(c.yaw), c.h, c.half()});
    }
};
} // namespace Metro
