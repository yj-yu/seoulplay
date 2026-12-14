#pragma once

// The final two columns of the city atlas holds the outdoor art and civic displays.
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
    Audit = 20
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
} // namespace Civic
