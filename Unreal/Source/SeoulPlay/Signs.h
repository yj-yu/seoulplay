#pragma once
#include "Shopfront.h"
#include <optional>
namespace Metro
{
inline void streetLevel(const Tile* tile, Mesh& signs, Mesh* windows, Mesh* trim,
                        StreetType::Collection* street = nullptr)
{
    for (const auto& light : tile->signals)
    {
        int site = -1;
        for (int i = 0; i < DistrictStart; i++)
            if ((light.p - position(sites[i].lat, sites[i].lon)).length() < 220)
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
    std::optional<Shopfront::Frontage> frontage;
    if (windows && trim)
        frontage.emplace(*tile, street);
    // Read signs in the direction an observer outside the building sees them.
    for (auto& b : tile->buildings)
    {
        if (Haeon::owns(tile->key, b.id) || b.h < 5 || b.h > 145 || (b.kind & 127) == 1)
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
            if (len < 4.3 || (!frontage && seq % 4 == 0))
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
            if (frontage)
            {
                frontage->consider(pt(-half, 0), pt(half, 0), unsigned(row), unsigned(seq), b.base + b.h);
                if (seq % 4 == 0)
                    continue;
            }
            if (len > 13 && b.h > 19 && seq % 5 == 0)
            {
                row = 25.f + float((b.id + seq / 5) % 6);
                half = std::min(10.f, len * .44f);
                rise = half * .5f;
                h += 6.f;
            }
            else if (frontage)
                continue;
            uint32_t i = signs.add(pt(-half, 0), 0xffffff, .002f, (row + .97f) / 32);
            signs.add(pt(half, 0), 0xffffff, .998f, (row + .97f) / 32);
            signs.add(pt(half, rise), 0xffffff, .998f, (row + .03f) / 32);
            signs.add(pt(-half, rise), 0xffffff, .002f, (row + .03f) / 32);
            signs.tri(i, i + 1, i + 2);
            signs.tri(i, i + 2, i + 3);
        }
        if (frontage)
            frontage->finish(*windows, *trim);
    }
}

inline void streetLevel(const Tile* tile, Mesh& signs)
{
    streetLevel(tile, signs, nullptr, nullptr);
}
inline void streetLevel(Tile* tile, Mesh& signs, Mesh* windows)
{
    streetLevel(tile, signs, windows, &tile->meshes[Solid]);
}
} // namespace Metro
