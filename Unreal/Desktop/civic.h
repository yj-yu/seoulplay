#pragma once

// The final two columns of the city atlas hold the outdoor art and civic displays.
// Inset two texels so a live notice never samples the next outcome.
namespace Civic
{
enum Display
{
    Print = 10,
    Notice = 12,
    Name = 14,
    Forecast = 16,
    Diner = 18,
    Audit = 20,
    Station = 22
};
inline void face(Mesh& signs, Point a, Point b, Point c, Point d, Display display, int y, int height)
{
    float top = (y + 2.f) / 4096.f, bottom = (y + height - 2.f) / 4096.f;
    float l = float(display) + .004f, r = float(display) + .996f;
    auto k = signs.add(a, 0xffffff, l, bottom);
    signs.add(b, 0xffffff, r, bottom);
    signs.add(c, 0xffffff, r, top);
    signs.add(d, 0xffffff, l, top);
    signs.tri(k, k + 1, k + 2);
    signs.tri(k, k + 2, k + 3);
}

// Use the best street-facing wall near a station. Leave windows on the
// other faces clear and reserve the bottom floors for shop signs.
inline void gallery(const Tile& tile, Mesh& m, Mesh& signs)
{
    int district = -1;
    Pos focus{};
    double range = 510.;
    for (int i = 0; i < SiteCount; ++i)
    {
        Pos p = position(sites[i].lat, sites[i].lon);
        double d = (p - Pos{tile.east + 250., -tile.south - 250.}).length();
        if (d < range)
        {
            range = d;
            district = i;
            focus = Pos{p.x - tile.east, -p.y - tile.south};
        }
    }
    if (district < 0)
        return;
    // At Gangnam the display faces the pedestrian plaza.
    if (tile.key == Key{8, 15})
        focus = {412, 72};
    struct WallFace
    {
        Point a{}, b{};
        float base = 0;
        int id = 0;
        double score = 0;
    };
    WallFace best;
    for (auto& b : tile.buildings)
    {
        if (b.h < 33 || b.ring.size() < 3 || (b.kind & 127) == 1)
            continue;
        float area = 0;
        auto a = b.ring.back();
        for (auto p : b.ring)
        {
            area += a.x * p.z - p.x * a.z;
            a = p;
        }
        for (auto p : b.ring)
        {
            auto left = area > 0 ? p : a, right = area > 0 ? a : p;
            a = p;
            float dx = right.x - left.x, dz = right.z - left.z, len = std::hypot(dx, dz);
            if (len < 11 || len > 95)
                continue;
            Pos mid{(left.x + right.x) * .5, (left.z + right.z) * .5};
            Pos d = focus - mid;
            double dist = d.length();
            if (dist > 205 || dist < 16)
                continue;
            double front = (d.y * dx - d.x * dz) / (len * dist);
            if (front < .56)
                continue;
            double score = front * std::min({16.f, len, (b.h - 13) * .6f}) / (50. + dist);
            if (score > best.score)
                best = {left, right, b.base, b.id, score};
        }
    }
    if (best.score <= 0)
        return;
    float dx = best.b.x - best.a.x, dz = best.b.z - best.a.z, len = std::hypot(dx, dz);
    dx /= len;
    dz /= len;
    auto at = [&](float side, float y, float out) {
        return Point{(best.a.x + best.b.x) * .5f + dx * side - dz * out,
                     (best.a.z + best.b.z) * .5f + dz * side + dx * out, best.base + y};
    };
    float w = std::min({8.f, (len - 4.8f) * .5f, (best.a.h - best.base - 13.8f) / 3.5f});
    float low = 12.8f, high = low + 3.5f * w;
    auto panel = [&](float l, float r, float a, float b, float depth, uint32_t shade, float u = 0.f) {
        m.quad(at(l, a, depth), at(r, a, depth), at(r, b, depth), at(l, b, depth), shade, 1, 1, u);
    };
    // The frame surrounds an open aperture. A full backing plate only
    // centimetres from the print flickered at street viewing distances.
    panel(-w - .32f, w + .32f, low - .42f, low, .74f, 0x142735);
    panel(-w - .32f, w + .32f, high, high + .42f, .74f, 0x142735);
    panel(-w - .32f, -w, low, high, .74f, 0x142735);
    panel(w, w + .32f, low, high, .74f, 0x142735);
    for (float s : {-1.f, 1.f})
    {
        float x = s * (w + .32f);
        m.quad(at(x, low - .42f, 0), at(x, low - .42f, .74f), at(x, high + .42f, .74f), at(x, high + .42f, 0),
               0x536572);
        panel(x - .09f, x + .09f, low, high, .77f, 0x9baea7, -8.f);
    }
    for (float y : {low - .42f, high + .42f})
        m.quad(at(-w - .32f, y, 0), at(w + .32f, y, 0), at(w + .32f, y, .74f), at(-w - .32f, y, .74f),
               0x657572);
    face(signs, at(-w, low, .74f), at(w, low, .74f), at(w, high, .74f), at(-w, high, .74f), Print,
         ((district + best.id) % 2) * 896, 896);
}

// Planted sun shades on the upper floors of a subset of commercial towers.
// Keep the existing parcel and street level intact. Geometry is baked once
// when streaming a block, including the leaves used in the shadow pass.
inline void terraces(const Tile& tile, Mesh& steel, Mesh& trees, const Mesh& signs)
{
    std::vector<Point> prints;
    for (const auto& v : signs.vertices)
        if (v.u >= float(Print) && v.u < float(Print + 1))
            prints.push_back(v.p);
    int remaining = 36;
    for (const auto& b : tile.buildings)
    {
        if (b.h < 29 || b.id % 3 == 0 || (b.kind & 127) == 1 || b.ring.size() < 3)
            continue;
        // Keep the district's art installation visible from the pavement.
        bool galleryWall = false;
        for (auto mark : prints)
            if (mark.x >= b.x0 - 1 && mark.x <= b.x1 + 1 && mark.z >= b.z0 - 1 && mark.z <= b.z1 + 1)
                galleryWall = true;
        if (galleryWall)
            continue;
        float area = 0;
        auto prev = b.ring.back();
        for (auto p : b.ring)
        {
            area += prev.x * p.z - p.x * prev.z;
            prev = p;
        }
        int faces = 0;
        for (auto p : b.ring)
        {
            auto a = area > 0 ? p : prev, c = area > 0 ? prev : p;
            prev = p;
            float dx = c.x - a.x, dz = c.z - a.z, length = std::hypot(dx, dz);
            if (length < 14 || length > 82)
                continue;
            dx /= length;
            dz /= length;
            float span = std::min(21.f, length - 5.6f);
            float left = (length - span) * .5f;
            float floor = 11.1f + 3.3f * ((b.id + faces) % 4);
            auto at = [&](float u, float out, float y) {
                return Point{a.x + (left + u) * dx - out * dz, a.z + (left + u) * dz + out * dx,
                             b.base + floor + y};
            };
            // Tapered return bays and folded champagne metal, with deep
            // shade below the projecting planter and a louvred trellis above.
            auto edge = [&](float u, float v, float out, float lo, float hi, uint32_t tint) {
                steel.quad(at(u, out, lo), at(v, out, lo), at(v, out, hi), at(u, out, hi), tint);
            };
            steel.quad(at(0, 0, 0), at(span, 0, 0), at(span, 2.1f, 0), at(0, 2.1f, 0), 0x71543b);
            steel.quad(at(0, 0, .73f), at(span, 0, .73f), at(span, 2.1f, .73f), at(0, 2.1f, .73f), 0x36392d);
            edge(0, span, 2.1f, 0, .73f, 0x435158);
            edge(0, span, 2.14f, .04f, .22f, 0xc1ab85);
            for (float end : {0.f, span})
                steel.quad(at(end, 0, 0), at(end, 2.1f, 0), at(end, 2.1f, .73f), at(end, 0, .73f), 0x746350);
            int bays = int(span / 2.3f);
            for (int i = 0; i <= bays; i++)
            {
                float u = span * i / bays;
                steel.quad(at(u, .12f, 5.4f), at(u, 2.25f, 4.8f), at(u, 2.25f, 5.05f), at(u, .12f, 5.65f),
                           0xbda988);
                if (i % 3 == 0 || i == bays)
                    edge(u - .08f, u + .08f, 1.84f, .73f, 5.01f, 0x97836c);
                if (i == bays)
                    break;
                float q = u + span / (2 * bays);
                float height = 2.5f + .48f * ((i * 7 + b.id) % 5);
                float start = .25f * ((b.id + i) % 3);
                for (float turn : {-.63f, .63f})
                {
                    auto k = trees.add(at(q - 1.65f, 1.38f - turn, .7f), 0xffffff, start + .002f, .72f);
                    trees.add(at(q + 1.65f, 1.38f + turn, .7f), 0xffffff, start + .248f, .72f);
                    trees.add(at(q + 1.65f, 1.38f + turn, height), 0xffffff, start + .248f, .002f);
                    trees.add(at(q - 1.65f, 1.38f - turn, height), 0xffffff, start + .002f, .002f);
                    trees.tri(k, k + 1, k + 2);
                    trees.tri(k, k + 2, k + 3);
                }
            }
            edge(0, span, 2.25f, 4.8f, 5.05f, 0xd1c4a7);
            if (--remaining == 0)
                return;
            if (++faces == 3)
                break;
        }
    }
}

} // namespace Civic
