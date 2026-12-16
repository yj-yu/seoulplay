#pragma once
#include "Metro.h"

// Close-range work on the three gatehouses. The landmark file continues
// to carry their silhouettes and the distant city never needs this trim.
namespace Metro::Gates
{
#include "PalaceScript.inl"

struct Eaves
{
    // Ends of the colonnade and front of its jambs, sill, projecting
    // beam and soffit. Dimensions in metres on the SPH1 survey grid.
    int columns;
    float end, front, sill, spring, reach, width;
};
struct Gate
{
    Key cell;
    float x, z;
    bool east;
    float face, crown, radius;
    Eaves first, second;
};

inline constexpr Gate survey[] = {{{-1, -3},
                                   -104.33f,
                                   -1046.07f,
                                   false,
                                   5.75f,
                                   39.40f,
                                   2.80f,
                                   {7, 14.40f, 4.42f, 44.40f, 48.36f, 5.95f, 16.94f},
                                   {6, 10.50f, 3.47f, 51.32f, 54.24f, 4.95f, 13.43f}},
                                  {{-1, 1},
                                   -238.24f,
                                   723.39f,
                                   false,
                                   6.49f,
                                   49.32f,
                                   2.69f,
                                   {6, 9.50f, 4.51f, 53.20f, 57.16f, 6.29f, 11.88f},
                                   {6, 8.50f, 3.60f, 60.00f, 62.96f, 5.25f, 11.00f}},
                                  {{5, -2},
                                   2791.74f,
                                   -516.25f,
                                   true,
                                   6.02f,
                                   31.32f,
                                   2.60f,
                                   {6, 9.00f, 4.32f, 34.28f, 38.16f, 5.90f, 11.22f},
                                   {6, 8.00f, 3.50f, 40.92f, 43.76f, 5.06f, 10.34f}}};

struct Joinery
{
    Mesh& mesh;
    float x, z;
    bool east;
    float side;
    static constexpr uint32_t Ink = 0x231f20, Ochre = 0xd79a46, Leaf = 0xffdb85, Pine = 0x245d50,
                              Jade = 0x508779, Cinnabar = 0xb74530, Blue = 0x29596d, Ivory = 0xe9d3a3,
                              Umber = 0x603528;
    Point local(float u, float d, float h) const
    {
        // Turning around the court preserves winding and reading order.
        return east ? Point{x + side * d, z - side * u, h} : Point{x + side * u, z + side * d, h};
    }
    void patch(Point a, Point b, Point c, Point d, uint32_t color) const
    {
        // The mouldings are solid wood or individually cut stones. The
        // 116..117 UV range excludes them from continuous wall courses.
        mesh.quad(a, b, c, d, 0x09000000u | color, 1, 1, 116);
    }
    void face(float u0, float u1, float bottom, float top, float d, uint32_t color) const
    {
        patch(local(u0, d, bottom), local(u0, d, top), local(u1, d, top), local(u1, d, bottom), color);
    }
    // A beam recessed into the face behind it needs no unseen back.
    void timber(float u, float half, float back, float front, float low, float high, uint32_t color) const
    {
        Point a = local(u - half, front, low), b = local(u - half, front, high),
              c = local(u + half, front, high), d = local(u + half, front, low), e = local(u - half, back, low),
              f = local(u - half, back, high), g = local(u + half, back, high), k = local(u + half, back, low);
        patch(a, b, c, d, color);
        patch(e, f, b, a, color);
        patch(d, c, g, k, color);
        patch(b, f, g, c, color);
        patch(a, d, k, e, color);
    }
    void diamond(float u, float d, float y, float w, float h, uint32_t color) const
    {
        patch(local(u - w, d, y), local(u, d, y + h), local(u + w, d, y), local(u, d, y - h), color);
    }

    template <size_t N>
    void board(const uint32_t (&letters)[N], float depth, float center, float w, float h, int nx, int ny) const
    {
        timber(0, w + .126f, depth - .12f, depth + .018f, center - h - .121f, center + h + .121f, Umber);
        face(-w - .092f, w + .092f, center - h - .089f, center + h + .089f, depth + .037f, Ochre);
        timber(0, w + .058f, depth + .027f, depth + .079f, center - h - .055f, center + h + .055f, Ink);
        const float sx = (2 * w - .08f) / (nx * 84), sy = (2 * h - .12f) / (ny * 84);
        for (auto gold : letters)
        {
            float x0 = (gold >> 24) * sx, y0 = ((gold >> 16) & 255u) * sy;
            float x1 = ((gold >> 8) & 255u) * sx, y1 = (gold & 255u) * sy;
            face(x0 - w + .04f, x1 - w + .04f, center + h - .06f - y1, center + h - .06f - y0, depth + .102f,
                 Leaf);
        }
        for (float s : {-1.f, 1.f})
            for (float t : {-1.f, 1.f})
                diamond((w + .055f) * s, depth + .118f, center + (h + .052f) * t, .067f, .068f, Leaf);
    }

    void arch(float u, float depth, float base, float radius, float floor) const
    {
        // The inside radius just overlaps the facets of the old six-sided
        // vault. The return at the inner edge reveals the weight of each block.
        constexpr int count = 15;
        for (int i = 0; i < count; ++i)
        {
            float a = (i + .014f) * 3.14159265f / count, b = (i + .986f) * 3.14159265f / count;
            bool key = i == count / 2;
            float inner = radius * (key ? .862f : .948f);
            float outer = radius + (key ? .846f : .514f);
            float front = depth + (key ? .315f : .132f + .012f * (i % 3));
            auto at = [&](float angle, float r, float d) {
                return local(u + std::cos(angle) * r, d, base + std::sin(angle) * r);
            };
            Point p = at(a, inner, front), q = at(b, inner, front), s = at(b, outer, front),
                  t = at(a, outer, front);
            patch(p, q, s, t, key ? 0xe4d8bc : 0xc9c1b3 + (i * 11 % 5) * 0x040404u);
            Point r = at(a, inner, depth - .28f), l = at(b, inner, depth - .28f),
                  v = at(a, outer, depth - .04f), w = at(b, outer, depth - .04f);
            patch(q, p, r, l, 0x948e84);
            patch(p, t, v, r, 0xb2aba0);
            patch(s, q, l, w, 0xb2aba0);
            patch(t, s, w, v, 0xbdb6a9);
        }
        for (float sign : {-1.f, 1.f})
        {
            int courses = std::max(2, int((base - floor) / .57f));
            float step = (base - floor - .15f) / courses;
            for (int j = 0; j < courses; ++j)
            {
                timber(u + sign * (radius + .19f), .32f, depth - .076f, depth + .117f, floor + j * step,
                       floor + (j + 1) * step - .017f, j % 2 ? 0xb7b1a3 : 0xc9c2b5);
            }
            timber(u + sign * (radius + .24f), .427f, depth - .092f, depth + .22f, base - .176f, base + .038f,
                   0xd9d0bf);
        }
        float middle = base + radius + .193f;
        diamond(u, depth + .338f, middle, .225f, .268f, 0xa99984);
        diamond(u, depth + .353f, middle, .146f, .183f, 0xe2d8c3);
    }

    // Short projecting arms stacked under a purlin. The ends carry a
    // second colour below their centre, visible from the walking camera.
    void bracket(float u, float rear, float reach, float y, bool main) const
    {
        float d = rear;
        float w = main ? .166f : .125f;
        for (int j = 0; j < 3; ++j)
        {
            float top = y - .836f + j * .282f;
            float next = rear + (reach - rear) * (.38f + j * .293f);
            uint32_t stain = j == 1 ? Blue : Pine;
            timber(u, .31f + j * .109f, rear - .13f, next - .15f, top - .08f, top + .081f, stain);
            timber(u, w, d - .204f, next, top + .06f, top + .267f, j == 1 ? Jade : Cinnabar);
            face(u - w, u + w, top + .126f, top + .216f, next + .011f, Ivory);
            diamond(u, next + .025f, top + .171f, w * .6f, .09f, stain);
            d = next;
        }
    }
    void tier(const Eaves& span, float plaque) const
    {
        float y = span.spring, d = span.reach;
        float gap = span.end * 2 / (span.columns - 1);
        float lintel = span.front - .22f;
        for (int i = 0; i < span.columns; ++i)
        {
            float u = -span.end + i * gap;
            // Grain, recessed doors and framing behind the colonnade.
            if (i > 0)
            {
                float back = span.front - .465f;
                for (int panel = 1; panel < 4; ++panel)
                {
                    float center = u - gap + gap * panel / 4;
                    if (std::abs(center) > plaque)
                        timber(center, .047f, back - .312f, back, span.sill + .095f, y - .81f, Umber);
                }
                for (float rail : {span.sill + .3f, span.sill + .88f, y - .98f})
                {
                    timber(u - .5f * gap, .5f * gap, back - .28f, back + .024f, rail, rail + .086f, Umber);
                }
            }
            if (std::abs(u) > plaque)
            {
                timber(u, .446f, lintel - .28f, span.front + .105f, y - 1.13f, y - .91f, Jade);
                timber(u, .403f, lintel - .28f, span.front + .118f, y - 1.164f, y - 1.1f, Ochre);
                diamond(u, span.front + .123f, y - 1.019f, .16f, .101f, Pine);
            }
        }
        timber(0, span.end + .58f, lintel - .37f, lintel + .107f, y - .896f, y - .397f, Pine);
        timber(0, span.end + .63f, lintel - .2f, lintel + .17f, y - .937f, y - .871f, Cinnabar);
        for (int j = 0; j <= 2 * (span.columns - 1); ++j)
        {
            float u = -span.end + j * .5f * gap;
            if (std::abs(u) <= plaque)
                continue;
            bracket(u, lintel + .08f, d, y, j % 2 == 0);
        }
        // A shallow ornamental frieze and exposed rafter ends. These
        // sit in front of the old moulding without enclosing any rooms.
        timber(0, span.width + .013f, d - .378f, d + .052f, y - .115f, y + .135f, Pine);
        face(-span.width, span.width, y - .089f, y - .049f, d + .069f, Ivory);
        face(-span.width, span.width, y + .055f, y + .086f, d + .068f, Ochre);
        int n = int(span.width / .37f);
        float step = span.width / n;
        for (int i = -n; i < n; i++)
        {
            float x0 = (i + .5f) * step;
            float up = .68f * std::pow(std::abs(x0) / span.width, 2.3f);
            float tip = d + .87f - .25f * up;
            float y0 = y + .132f + up;
            // The sloping underside of the fan of rafters meets the edge tiles.
            float w = .108f;
            auto a = local(x0 - w, d - .47f, y + .064f), b = local(x0 + w, d - .47f, y + .064f),
                 c = local(x0 + w, tip, y0 - .075f), e = local(x0 - w, tip, y0 - .075f);
            patch(a, e, c, b, i % 2 ? Blue : Pine);
            face(x0 - w, x0 + w, y0 - .079f, y0 + .096f, tip, Cinnabar);
            diamond(x0, tip + .013f, y0 + .007f, .09f, .079f, Ivory);
            diamond(x0, tip + .023f, y0 + .007f, .048f, .047f, Pine);
        }
    }
    // Supply the existing foot, vehicle and camera queries with the
    // actual piers. The central vaults and the side passages stay open.
    void piers(Tile& tile, const Gate& g) const
    {
        auto block = [&](Point a, Point b, Point c, Point d) {
            Parcel p{};
            p.kind = 1;
            p.ring = {a, b, c, d};
            for (auto& point : p.ring)
            {
                p.x0 = std::min(p.x0, point.x);
                p.x1 = std::max(p.x1, point.x);
                p.z0 = std::min(p.z0, point.z);
                p.z1 = std::max(p.z1, point.z);
            }
            tile.buildings.push_back(std::move(p));
        };
        auto wall = [&](float a, float b, float l, float r) {
            block(local(a, l, 0), local(b, l, 0), local(b, r, 0), local(a, r, 0));
        };
        bool light = g.cell == Key{-1, -3};
        float reach = g.face + (light ? .22f : .34f);
        for (float s : {-1.f, 1.f})
        {
            if (light)
            {
                wall(s * 2.66f, s * 5.94f, -reach, reach);
                wall(s * 9.66f, s * 24.f, -reach, reach);
                wall(s * 24.f, s * 64.f, -3.6f, -.4f);
            }
            else
            {
                wall(s * (g.radius - .14f), s * (east ? 14.4f : 15.9f), -reach, reach);
                if (!east)
                    wall(s * 15.3f, s * (s < 0 ? 25.3f : 29.3f), -3.8f, 2.2f);
            }
        }
        if (!east)
            return;
        // Heunginjimun has a curved outer bastion. Keep its north end
        // open so a visitor can walk around the turn into the courtyard.
        auto radial = [&](int i, float radius) {
            float angle = (15 - i) * 3.14159265f / 15;
            return local(radius * std::cos(angle), g.face + radius * std::sin(angle), 0);
        };
        for (int i = 0; i < 12; ++i)
            block(radial(i, 9.8f), radial(i, 13.f), radial(i + 1, 13.f), radial(i + 1, 9.8f));
    }

    void build(const Gate& g) const
    {
        bool light = g.cell == Key{-1, -3};
        arch(0, g.face, g.crown, g.radius, g.crown - 3.72f);
        if (light)
            for (float x0 : {-7.8f, 7.8f})
                arch(x0, g.face, 39.12f, 2.f, 35.48f);
        tier(g.first, light && side > 0 ? 1.93f : -1.f);
        tier(g.second, !light && side > 0 ? 1.28f : -1.f);
        if (side < 0)
            return;
        if (light)
            board(Light, 4.59f, 46.98f, 1.647f, .698f, 3, 1);
        else if (!east)
            board(Rites, 3.77f, 61.46f, .408f, .98f, 1, 3);
        else
            board(Benevolence, 3.66f, 42.36f, .708f, 1.078f, 2, 2);
    }
};

inline void finish(Tile& cell)
{
    for (const auto& g : survey)
    {
        if (cell.key != g.cell)
            continue;
        Joinery view{cell.meshes[Solid], g.x - cell.east, g.z - cell.south, g.east, 1.f};
        view.piers(cell, g);
        view.build(g);
        view.side = -1.f;
        view.build(g);
        return;
    }
}
} // namespace Metro::Gates
