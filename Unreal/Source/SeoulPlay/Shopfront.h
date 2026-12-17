#pragma once
#include "StreetType.h"

namespace Metro::Shopfront
{
// All shops share a single batch per streamed tile. Two quads encode the
// glazing and the fascia. RGB is data (span, room, finish), not albedo.
inline void append(Mesh& rooms, Mesh& trim, Point a, Point b, float rise, unsigned type, unsigned seed)
{
    const float dx = b.x - a.x, dz = b.z - a.z;
    const float width = std::hypot(dx, dz);
    if (!std::isfinite(width) || width < 2.1f || width > 10.f || !std::isfinite(rise) || rise <= 0 ||
        type >= 16)
        return;
    auto point = [&](float along, float out, float up) {
        return Point{a.x + (along * dx - out * dz) / width, a.z + (along * dz + out * dx) / width, a.h + up};
    };
    auto data = (unsigned(std::round(width * 24.f)) << 16) | (type << 8) | ((seed * 67 + 83) & 255u);
    rooms.quad(point(0, 0, -3.18f), point(width, 0, -3.18f), b, a, data);
    rooms.quad(a, b, point(width, 0, rise), point(0, 0, rise), data, 1, 1, 2);

    // Thin, folded canopy with a recessed linear wash. The plinth stops
    // on either side of a level double door instead of blocking the threshold.
    auto lip = [&](float along, float up) { return point(along, .64f, up); };
    trim.quad(a, b, lip(width, 0), lip(0, 0), 0x1a252f);
    trim.quad(lip(0, 0), lip(width, 0), lip(width, .092f), lip(0, .092f), 0x827668);
    trim.quad(lip(0, -.038f), lip(width, -.038f), lip(width, -.014f), lip(0, -.014f), 0xffe4ae, 1, 1, -5);
    const unsigned bronze = type % 3 == 0 ? 0x967154 : 0x425263;
    for (float x : {.0f, width - .105f})
    {
        trim.quad(point(x, .12f, -3.18f), point(x + .105f, .12f, -3.18f), point(x + .105f, .12f, 0),
                  point(x, .12f, 0), bronze);
        for (float edge : {x, x + .105f})
            trim.quad(point(edge, -.13f, -3.18f), point(edge, .12f, -3.18f), point(edge, .12f, 0),
                      point(edge, -.13f, 0), 0x293341);
    }
    for (float left : {0.f, width * .5f + .947f})
    {
        float right = left + width * .5f - .947f;
        trim.quad(point(left, .063f, -3.18f), point(right, .063f, -3.18f), point(right, .063f, -2.94f),
                  point(left, .063f, -2.94f), 0x28323a);
    }
}

// The city pack carries footprints, not tenancy data. Pick a small
// number of viable ground-floor sites using the same road elevations
// and building outlines as the pedestrian. Build this per tile so
// loading a neighbour can never re-roll the street.
class Frontage
{
    static constexpr int Grid = 16;
    struct Address
    {
        float x, z;
        unsigned type;
        bool lettering;
    };
    struct Cell
    {
        std::vector<const Parcel*> plots;
        std::vector<const Segment*> roads;
        std::vector<Address> shops;
    };
    std::vector<Cell> blocks;
    const Tile& district;
    StreetType::Collection* boards;

    static int band(float x) { return std::clamp(int(std::floor(x * Grid / Size)), 0, Grid - 1); }

    template <typename F> void visit(float x0, float z0, float x1, float z1, F apply)
    {
        for (int z = band(z0); z <= band(z1); ++z)
            for (int x = band(x0); x <= band(x1); ++x)
                apply(blocks[z * Grid + x]);
    }

    Cell& nearby(float x, float z) { return blocks[band(z) * Grid + band(x)]; }

    bool clear(float x, float z)
    {
        constexpr float margin = .35f;
        for (const auto* plot : nearby(x, z).plots)
        {
            if (x < plot->x0 - margin || x > plot->x1 + margin || z < plot->z0 - margin ||
                z > plot->z1 + margin)
                continue;
            bool inside = false;
            auto prev = plot->ring.back();
            for (auto v : plot->ring)
            {
                float along;
                if (dist2(x, z, prev, v, along) < margin * margin)
                    return false;
                if ((prev.z > z) != (v.z > z) && x < (v.x - prev.x) * (z - prev.z) / (v.z - prev.z) + prev.x)
                    inside = !inside;
                prev = v;
            }
            if (inside)
                return false;
        }
        return true;
    }

    struct Face
    {
        Point a, b;
        float x, z, nx, nz, score, roof;
        unsigned type, seed;
    };
    std::vector<Face> choices;

    void place(const Face& f, Mesh& rooms, Mesh& trim)
    {
        // Preserve a familiar sign when possible. Rotate neighbours in a
        // dense block before reusing a storefront within forty metres.
        float spacing[16];
        std::fill_n(spacing, 16, 1600.f);
        bool overlap = false, space = true;
        visit(f.x - 40, f.z - 40, f.x + 40, f.z + 40, [&](const Cell& block) {
            for (const auto& neighbour : block.shops)
            {
                float dx = f.x - neighbour.x, dz = f.z - neighbour.z;
                float d = dx * dx + dz * dz;
                overlap |= d < 20.25f;
                if (neighbour.lettering && d < 104.f)
                    space = false;
                spacing[neighbour.type] = std::min(spacing[neighbour.type], d);
            }
        });
        if (overlap)
            return;
        unsigned type = f.type;
        for (unsigned j = 1; j < 16 && spacing[type] < 1600.f; ++j)
        {
            unsigned other = (f.type + 5 * j) & 15u;
            if (spacing[other] > spacing[type])
                type = other;
        }
        if (spacing[type] < 256.f)
            return;
        append(rooms, trim, f.a, f.b, std::hypot(f.b.x - f.a.x, f.b.z - f.a.z) * .195f, type, f.seed);
        const bool lettering = boards && boards->tenant(
            trim, f.a, f.b, f.roof, type, StreetType::Collection::variation(district.key, f.seed, type), space,
            [&](Point p) {
                return clear(p.x, p.z) && std::abs(district.sample(p.x, p.z) + 3.12f - p.h) < .38f;
            });
        nearby(f.x, f.z).shops.push_back({f.x, f.z, type, lettering});
    }

  public:
    explicit Frontage(const Tile& tile, StreetType::Collection* street = nullptr, float reach = 24.f)
        : blocks(Grid * Grid), district(tile), boards(street)
    {
        for (const auto& plot : tile.buildings)
            visit(plot.x0 - .35f, plot.z0 - .35f, plot.x1 + .35f, plot.z1 + .35f,
                  [&](Cell& c) { c.plots.push_back(&plot); });
        for (const auto& road : tile.roads)
        {
            if (road.kind >= 16 || (road.flags & 1))
                continue;
            const auto& a = road.a;
            const auto& b = road.b;
            float span = road.half + reach;
            visit(std::min(a.x, b.x) - span, std::min(a.z, b.z) - span, std::max(a.x, b.x) + span,
                  std::max(a.z, b.z) + span, [&](Cell& c) { c.roads.push_back(&road); });
        }
    }

    // Reuse the footprint index on the sides of commercial towers. Only
    // open a second row toward an arterial at pedestrian height, never
    // toward a viaduct. Allow a deeper forecourt than at the small shops.
    bool approach(const StreetType::Frame& f, float radius)
    {
        bool facing = false;
        Point p = f.at(0, 0, 0);
        for (const auto* s : nearby(p.x, p.z).roads)
        {
            float t;
            float dist = std::sqrt(dist2(p.x, p.z, s->a, s->b, t));
            float edge = dist - s->half;
            if (edge > radius)
                continue;
            float h = s->a.h + t * (s->b.h - s->a.h);
            if (std::abs(p.h - h) > 1.62f + .135f * std::abs(edge))
                continue;
            if (edge < .5f)
                return false;
            if (s->half < 4.8f)
                continue;
            float dx = s->a.x + t * (s->b.x - s->a.x) - p.x;
            float dz = s->a.z + t * (s->b.z - s->a.z) - p.z;
            facing |= dz * f.x - dx * f.z > dist * .32f;
        }
        return facing;
    }
    bool pavement(Point p)
    {
        if (!clear(p.x, p.z))
            return false;
        for (const auto* s : nearby(p.x, p.z).roads)
        {
            float t;
            float d2 = dist2(p.x, p.z, s->a, s->b, t);
            if (d2 < s->half * s->half && std::abs(district.sample(p.x,p.z) - (s->a.h+t*(s->b.h-s->a.h))) < 2.f)
                return false;
        }
        return true;
    }

    void consider(Point a, Point b, unsigned type, unsigned seed, float roof = 0)
    {
        float x = (a.x + b.x) * .5f, z = (a.z + b.z) * .5f;
        float dx = b.x - a.x, dz = b.z - a.z;
        float width = std::hypot(dx, dz);
        if (width < 4.16f)
            return;
        float nx = -dz / width, nz = dx / width;
        float h = a.h - 3.12f;
        float best = 0;
        for (const auto* s : nearby(x, z).roads)
        {
            float t;
            float d = std::sqrt(dist2(x, z, s->a, s->b, t));
            float setback = d - s->half;
            if (setback > 24.f)
                continue;
            float elevation = s->a.h + t * (s->b.h - s->a.h);
            if (std::abs(h - elevation) > 1.45f + .1f * std::abs(setback))
                continue;
            if (setback < .17f)
                return;
            float toward =
                ((s->a.x + t * (s->b.x - s->a.x) - x) * nx + (s->a.z + t * (s->b.z - s->a.z) - z) * nz) / d;
            if (toward < .24f)
                continue;
            float value = 1.46f * toward + .084f * width + .10f * std::min(7.f, s->half) -
                          .046f * std::abs(setback - 3.4f);
            best = std::max(value, best);
        }
        if (best < 1.07f || !clear(x + nx * 2.23f, z + nz * 2.23f))
            return;
        // Check both jambs, the full level sill and the space for
        // someone at the entrance, including on concave footprints.
        for (float t : {-.47f, 0.f, .47f})
        {
            float px = x + dx * t, pz = z + dz * t;
            if (std::abs(district.sample(px, pz) - h) > .38f || !clear(px + nx * .84f, pz + nz * .84f))
                return;
        }
        choices.push_back({a, b, x, z, nx, nz, best, roof, type, seed});
    }

    void finish(Mesh& rooms, Mesh& trim)
    {
        if (choices.empty())
            return;
        auto lower = [](const Face& a, const Face& b) { return a.score < b.score; };
        const auto& front = *std::max_element(choices.begin(), choices.end(), lower);
        place(front, rooms, trim);
        // A second opening is reserved for a distinct street at a corner.
        const Face* corner = nullptr;
        for (const auto& side : choices)
        {
            if (side.score < 1.91f || std::abs(side.nx * front.nx + side.nz * front.nz) > .42f)
                continue;
            if (std::hypot(side.x - front.x, side.z - front.z) < 7.12f)
                continue;
            if (!corner || side.score > corner->score)
                corner = &side;
        }
        if (corner)
            place(*corner, rooms, trim);
        choices.clear();
    }
};
} // namespace Metro::Shopfront
