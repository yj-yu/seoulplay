#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Deterministic gameplay shared by the UE pawn and the native regression tests.
// Metres, +x east, +y north, clockwise yaw measured from north in radians.
namespace AfterRain
{
struct Pos
{
    double x = 0, y = 0;
    Pos operator+(Pos b) const
    {
        return {x + b.x, y + b.y};
    }
    Pos operator-(Pos b) const
    {
        return {x - b.x, y - b.y};
    }
    Pos operator*(double s) const
    {
        return {x * s, y * s};
    }
    double length() const
    {
        return std::hypot(x, y);
    }
};
inline Pos forward(double yaw)
{
    return {std::sin(yaw), std::cos(yaw)};
}
inline Pos right(double yaw)
{
    return {std::cos(yaw), -std::sin(yaw)};
}
struct Box
{
    double x0, y0, x1, y1;
};
struct Controls
{
    double gas = 0, turn = 0, view = 0;
    bool boost = false, brake = false;
    double sprintScale = 1.;
};
constexpr double NoLevel = -1.e6;
struct Surface
{
    virtual ~Surface() = default;
    virtual bool clear(Pos p, double radius, bool buildingsOnly) const = 0;
    virtual double elevation(Pos p) const = 0;
    virtual bool offRoad(Pos p) const = 0;
    // Camera obstruction only. This never changes pedestrian or car movement.
    virtual double obstruction(Pos, Pos, double, double) const { return 0.; }
    // Height belongs to the moving actor. Two actors can occupy the same XY
    // on different decks without changing each other's collision queries.
    virtual bool freeAt(Pos p, double r, double) const
    {
        return clear(p, r, false);
    }
    virtual double heightAt(Pos p, double) const
    {
        return elevation(p);
    }
    virtual bool offRoadAt(Pos p, double) const
    {
        return offRoad(p);
    }
};
struct City
{
    const Surface* surface = nullptr;
    std::vector<Box> blocks;
    std::vector<Pos> poles;
    Box boundary{-263, -194, 209, 137};
    bool clear(Pos p, double r, bool buildingsOnly = false) const
    {
        if (surface)
            return surface->clear(p, r, buildingsOnly);
        if (p.x < boundary.x0 + r || p.y < boundary.y0 + r || p.x > boundary.x1 - r || p.y > boundary.y1 - r)
            return false;
        for (const Box& b : blocks)
        {
            if (p.x > b.x0 - r && p.x < b.x1 + r && p.y > b.y0 - r && p.y < b.y1 + r)
                return false;
        }
        if (!buildingsOnly)
            for (const auto& q : poles)
            {
                if (std::abs(p.x - q.x) < r + .18 && (p - q).length() < r + .18)
                    return false;
            }
        return true;
    }
    bool freeAt(Pos p, double r, double level) const
    {
        return surface ? surface->freeAt(p, r, level) : clear(p, r);
    }
    double height(Pos p, double level = NoLevel) const
    {
        if (surface)
            return surface->heightAt(p, level);
        for (const Box& b : blocks)
            if (p.x > b.x0 - 4 && p.x < b.x1 + 4 && p.y > b.y0 - 4 && p.y < b.y1 + 4)
                return .15;
        return 0;
    }
};
struct Traffic
{
    Pos p;
    double yaw, speed;
};
struct Run
{
    City map;
    Pos car{5.7, -37}, walker{7.66, -38.25};
    double yaw = 0, heading = 0, steer = 0, velocity = 0, slip = 0, roll = 0, energy = 1, walkSpeed = 0,
           stride = 0;
    bool driving = false, boosting = false;
    double carZ = NoLevel, walkerZ = NoLevel;
    double playerZ() const
    {
        return driving ? carZ : walkerZ;
    }
    double ground(Pos p) const
    {
        return map.height(p, playerZ());
    }
    int step = 1, credits = 0, completed = 0;
    double elapsed = 0, best = 0;
    std::vector<Traffic> buses{
        {{-2.15, 11}, 3.14159265, 8}, {{2.15, 68}, 0, 10}, {{-153.2, 61}, 3.14159265, 11}};
    Pos player() const
    {
        return driving ? car : walker;
    }
    Pos goal() const
    {
        switch (step)
        {
        case 1:
            return {10.25, -45.5};
        case 3:
            return {0, -3};
        case 4:
            return {-151, -2};
        case 5:
            return {-255, -7};
        case 6:
            return {-245, -46};
        default:
            return car;
        }
    }
    bool freeForCar(Pos p, double angle, double level = NoLevel) const
    {
        for (double d : {-1.27, 0., 1.27})
        {
            Pos q = p + forward(angle) * d;
            if (!map.freeAt(q, 1.06, level))
                return false;
            for (const auto& bus : buses)
                if (std::abs(bus.p.x - q.x) < 2.24 && std::abs(bus.p.y - q.y) < 5.74)
                    return false;
        }
        return true;
    }
    bool interact()
    {
        if (!driving && (step == 1 || step == 6) && (walker - goal()).length() < 2.6)
        {
            if (step == 1)
            {
                step = 2;
                return true;
            }
            credits += 35000;
            completed++;
            if (best == 0 || elapsed < best)
                best = elapsed;
            step = 1;
            return true;
        }
        if (driving)
        {
            if (std::abs(velocity) > 2)
                return false;
            for (double offset : {1.86, -1.86, 2.54, -2.54})
            {
                Pos candidate = car + right(yaw) * offset;
                if (!map.freeAt(candidate, .35, carZ))
                    continue;
                bool blocked = false;
                for (const auto& bus : buses)
                    if (std::abs(bus.p.x - candidate.x) < 1.67 && std::abs(bus.p.y - candidate.y) < 5.07)
                        blocked = true;
                if (blocked)
                    continue;
                walker = candidate;
                walkerZ = map.height(walker, carZ);
                heading = yaw;
                driving = false;
                boosting = false;
                velocity = slip = steer = walkSpeed = 0;
                return true;
            }
        }
        else if ((car - walker).length() < 4.6 && (!map.surface || std::abs(walkerZ - carZ) < 2.))
        {
            driving = true;
            if (step == 2)
            {
                step = 3;
                elapsed = 0;
            }
            return true;
        }
        return false;
    }
    void reset()
    {
        car = {5.7, -37};
        walker = {7.66, -38.25};
        driving = boosting = false;
        carZ = walkerZ = NoLevel;
        heading = yaw = velocity = slip = steer = walkSpeed = elapsed = stride = roll = 0;
        step = 1;
        energy = 1;
    }
    void advance(const Controls& c, double delta)
    {
        delta = std::clamp(delta, 0., .125);
        const int count = std::max(1, static_cast<int>(std::ceil(delta * 120)));
        for (int i = 0; i < count; i++)
            tick(c, delta / count);
    }

  private:
    void tick(const Controls& c, double dt)
    {
        for (auto& bus : buses)
        {
            const double direction = std::cos(bus.yaw);
            const auto ahead = [&](Pos p) {
                const double d = (p.y - bus.p.y) * direction;
                return std::abs(p.x - bus.p.x) < 2.68 && d > 0 && d < 8.7;
            };
            if (!ahead(car) && (driving || !ahead(walker)))
                bus.p.y += direction * bus.speed * dt;
            if (bus.p.y > 143)
                bus.p.y = -201;
            if (bus.p.y < -201)
                bus.p.y = 143;
        }
        if (step >= 3)
            elapsed += dt;
        if (!driving)
        {
            Pos v = forward(c.view) * c.gas + right(c.view) * c.turn;
            const double mag = v.length();
            walkSpeed = mag > .01 ? (c.boost ? 6.6 * c.sprintScale : 2.42) : 0;
            if (walkSpeed > 0)
            {
                heading = std::atan2(v.x, v.y);
                stride += walkSpeed * dt * 2.85;
                const auto free = [&](Pos p) {
                    Pos diff = p - car;
                    bool body = std::abs(diff.x * std::cos(yaw) - diff.y * std::sin(yaw)) < 1.28 &&
                                std::abs(diff.x * std::sin(yaw) + diff.y * std::cos(yaw)) < 2.61;
                    for (const auto& bus : buses)
                        if (std::abs(bus.p.x - p.x) < 1.55 && std::abs(bus.p.y - p.y) < 5.1)
                            return false;
                    return (!body || std::abs(walkerZ - carZ) > 2.) && map.freeAt(p, .32, walkerZ);
                };
                Pos end = walker + v * (walkSpeed * dt / mag);
                if (free({end.x, walker.y}))
                    walker.x = end.x;
                if (free({walker.x, end.y}))
                    walker.y = end.y;
                walkerZ = map.height(walker, walkerZ);
            }
            return;
        }
        steer += (c.turn - steer) * (1 - std::exp(-dt * 9));
        boosting = c.boost && energy > (boosting ? .005 : .16) && velocity > 3 && c.gas > 0 && !c.brake;
        energy = std::clamp(energy + dt * (boosting ? -.42 : .125), 0., 1.);
        const double speed = std::abs(velocity);
        const double throttle = (c.gas * velocity < 0 ? 24. : 11.) * c.gas + (boosting ? 18. : 0.);
        velocity += dt * (c.brake ? 0. : throttle);
        double drag = (.03 + .0048 * speed) * speed + (c.brake ? 16. : (c.gas == 0 ? 2. : 0.));
        if (map.surface ? map.surface->offRoadAt(car, carZ) : map.height(car) > 0)
            drag += speed * 1.4;
        velocity = std::copysign(std::max(0., std::abs(velocity) - dt * drag), velocity);
        // Let drag dissipate excess speed after releasing boost. A hard reset
        // to the normal top speed can otherwise look like a collision.
        velocity = std::clamp(velocity, -9., boosting ? 56. : std::max(47., speed));
        const double angular =
            steer * std::clamp(velocity * .205, -1.96, 1.96) * (c.brake ? 1.43 : 1.) / (1. + speed * .021);
        slip = (slip - angular * velocity * dt) * std::exp(-dt * (c.brake ? 1.9 : 9.1));
        const double target = yaw + angular * dt;
        Pos candidate = car + (forward(target) * velocity + right(target) * slip) * dt;
        if (freeForCar(candidate, target, carZ))
        {
            yaw = target;
            car = candidate;
            carZ = map.height(car, carZ);
            roll += velocity * dt / .355;
        }
        else
        {
            velocity *= -.23;
            slip = 0;
        }
        if (step >= 3 && step <= 5 && (car - goal()).length() < 12)
            step++;
    }
};
} // namespace AfterRain
