#pragma once
#include "CastRetail.h"
#include "Shopfront.h"
#include <map>

namespace SeoulCast::Retail
{
// Keep lightweight addresses only for streamed tiles. Positions are
// in east/north metres, with a separate altitude, as in the simulation.
using AfterRain::Pos;
struct Window
{
    Pos center, normal;
    double height{}, half{};
    unsigned room{}, finish{};
    Pos axis() const { return {-normal.y, normal.x}; }
};
using Openings = std::vector<Window>;
using Blocks = std::map<Metro::Key, Openings>;

inline Openings remember(const Metro::Tile& tile, const Metro::Mesh& batch)
{
    Openings visible;
    visible.reserve(batch.vertices.size() / 8);
    for (size_t i = 0; i + 7 < batch.vertices.size(); i += 8)
    {
        const auto& v = batch.vertices[i];
        auto a = v.p, b = batch.vertices[i + 1].p;
        double dx = b.x - a.x, dz = b.z - a.z;
        double length = std::hypot(dx, dz);
        if (!std::isfinite(length) || length < 2.09)
            continue;
        const Pos mid{tile.east + .5 * (a.x + b.x), -tile.south - .5 * (a.z + b.z)};
        unsigned room = (v.rgb >> 8) & 255u;
        if (room < std::size(counters))
            visible.push_back({mid, {-dz / length, -dx / length}, a.h + 1.59, length * .5, room, v.rgb & 255u});
    }
    return visible;
}

struct View
{
    Window opening;
    Pos floor;
    double offset = 0., distance = 0., angle = 0., weight = 0.;
    // Row-vector, reversed-Z infinite projection. Coordinates reaching
    // the matrix are (right, up, forward) centimetres in UE camera space.
    struct Film
    {
        double sx{}, sy{}, dx{}, dy{};
    } film;
};

inline View choose(const Blocks& blocks, Pos eye, double altitude, Pos direction, double tilt, bool late)
{
    auto dot = [](Pos a, Pos b) { return a.x * b.x + a.y * b.y; };
    double best = 0.;
    View result;
    for (const auto& [address, shops] : blocks)
    {
        for (const auto& w : shops)
        {
            const auto& site = counters[w.room];
            if (late && !site.late)
                continue;
            Pos ray = eye - w.center;
            if (std::abs(ray.x) > 24. || std::abs(ray.y) > 24. || std::abs(altitude - w.height) > 6.)
                continue;
            const Pos right = w.axis();
            const double out = dot(ray, w.normal);
            if (out <= .09 || out >= 17.8)
                continue;
            double lateral = dot(ray, right);
            double excess = std::max(.0, std::abs(lateral) - w.half);
            double range = std::hypot(out, excess);
            if (range >= 17.8)
                continue;
            double limit = w.half - .54;
            double x = std::clamp(double(site.x), -limit, limit);
            double along = lateral - x;
            double z = out + Depth;
            const double above = altitude - (w.height - 1.59 + FrameCenter);
            double through = Depth / z;
            if (std::abs(x + along * through) > w.half + .61 ||
                std::abs(FrameCenter + above * through - 1.59) > 2.36)
                continue;
            auto ground = w.center + right * x - w.normal * Depth;
            double angle = std::atan2(-along, z);
            double distance = std::hypot(std::hypot(z, along), above);
            double facing = (dot(ground - eye, direction) * std::cos(tilt) - above * std::sin(tilt)) / distance;
            if (facing < .32)
                continue;
            double weight = Motion::ease((17.8 - range) / 4.) * Motion::ease((out - .09) * 6.) *
                            Motion::ease((1.33 - std::abs(angle)) * 4.6) * Motion::ease((facing - .32) * 3.);
            double score = weight * (.1 + facing * facing) / (distance * distance);
            if (score <= best)
                continue;
            best = score;
            result = {w,
                      ground,
                      x,
                      distance,
                      angle,
                      weight,
                      {z / HalfWidth, z / HalfHeight, along / HalfWidth, above / HalfHeight}};
        }
    }
    return result;
}

// All six faces stay in the actor's local frame, in metres. The same
// collar bone that carries both hands owns the book transform. The atlas
// has a guard around each cover for mip filtering at the edge of the spine.
struct Leaf
{
    Point p, normal, tangent;
    float u, v;
};
template <class Emit> void covers(unsigned room, const Shift& task, Emit emit)
{
    const auto& item = task.item;
    if (item.width <= 0.f)
        return;
    auto m = compose(pose(task.motion)[1], item.frame);
    constexpr Point directions[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int face = 0; face < 6; ++face)
    {
        const int d = face / 2;
        const float side = (face & 1) ? -1.f : 1.f;
        const auto front = directions[d] * side;
        const auto edge = directions[(d + 1) % 3] * side;
        const auto rise = directions[(d + 2) % 3];
        for (int j = 0; j < 4; ++j)
        {
            auto at = front;
            at += edge * ((j == 1 || j == 2) ? 1.f : -1.f);
            at += rise * (j >= 2 ? 1.f : -1.f);
            const float u = (float((room % 2) * 256) + 8.5f + (.5f - .5f * at.y) * 239.f) / 512.f;
            const float v = (float((room / 2) * 384) + 8.5f + (.5f - .5f * at.z) * 367.f) / 3072.f;
            const Point corner{.00465f * at.x, .5f * item.width * at.y, .5f * item.height * at.z};
            emit(Leaf{m.apply(corner), m.dir(front), m.dir(edge), u, v});
        }
    }
}
} // namespace SeoulCast::Retail
