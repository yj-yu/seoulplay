#pragma once
#include "Metro.h"

// Visual terrain only, outside the surveyed cells. Start from the actual
// edge vertices, continue the local slope into a belt of foothills, and
// let synthetic relief take over well beyond the playable boundary.
namespace Metro::Vista
{
struct Border
{
    // Increasing x on north/south edges, increasing south on west/east.
    uint32_t north[51]{}, south[51]{}, west[51]{}, east[51]{};
    void keep(int x, int y, uint32_t id)
    {
        if (y == 0)
            north[x] = id;
        if (y == 50)
            south[x] = id;
        if (x == 0)
            west[y] = id;
        if (x == 50)
            east[y] = id;
    }
};

struct Hills
{
    struct Patch
    {
        float east, south, radius;
        int first, end;
    };
    std::vector<Patch> patches;
    static constexpr int Half = 370, Side = Half * 2 + 1, Blend = 24;
    static int metres(int i)
    {
        int v = i - Half;
        return v * 100 + 150 * (std::max(v - 250, 0) + std::min(v + 250, 0));
    }
    static float smooth(float x)
    {
        x = std::clamp(x, 0.f, 1.f);
        return x * x * (3.f - 2.f * x);
    }
    static float noise(float x, float y)
    {
        auto random = [](uint32_t a, uint32_t b) {
            uint32_t q = a * 0x9e3779b9U + b * 0x5bd1e995U;
            q = (q ^ (q >> 16)) * 0x7feb352dU;
            q = (q ^ (q >> 15)) * 0x846ca68bU;
            return float((q ^ (q >> 16)) >> 8) * (1.f / 16777216.f);
        };
        int i = int(std::floor(x)), j = int(std::floor(y));
        float u = smooth(x - i), v = smooth(y - j);
        return (1 - v) * ((1 - u) * random(i, j) + u * random(i + 1, j)) +
               v * ((1 - u) * random(i, j + 1) + u * random(i + 1, j + 1));
    }
    static float relief(float x, float y)
    {
        float w = smooth((x + 18000.f) * .00005f);
        float a = (x * .83f - y * .56f) * .00018f, b = (x * .56f + y * .83f) * .00025f;
        float swell = noise(a, b);
        float ridge = 1.f - std::abs(2.f * noise(2.1f * a + .3f, 2.6f * b) - 1.f);
        float crag = .6f * noise(5.4f * a, 4.9f * b) + .4f * noise(16.f * a, 13.4f * b);
        float height = 31.f + (132.f + 745.f * w) * swell * (.22f + .51f * ridge + .43f * crag);
        // Leave the western plain low. The valleys fade into the same
        // aerial perspective as the surrounding ridges.
        float channel = x < 0.f ? y + 5600.f - .59f * (x + 16500.f) : y + 2360.f - .41f * (x - 19000.f);
        float valley = smooth((std::abs(channel) - 520.f) / 3450.f);
        return 5.f + height * valley;
    }
    struct Sample
    {
        float height = 0;
        int layer = Blend;
        uint32_t id = 0;
        const Border* tile = nullptr;
    };
    void build(Mesh& mesh, const std::map<Key, Border>& borders)
    {
        std::vector<Sample> field(Side * Side);
        std::vector<int> queue;
        std::vector<float> hills(field.size());
        auto seed = [&](int k, uint32_t v) {
            auto& p = field[k];
            if (p.layer)
                queue.push_back(k);
            p.height = mesh.vertices[v].p.h;
            p.layer = 0;
            p.id = v;
        };
        for (const auto& [key, t] : borders)
        {
            int start = Half + key.first * 5 + (Half + key.second * 5) * Side;
            for (int k = 0; k <= 5; k++)
            {
                seed(start + k, t.north[k * 10]);
                seed(start + 5 * Side + k, t.south[k * 10]);
                seed(start + k * Side, t.west[k * 10]);
                seed(start + k * Side + 5, t.east[k * 10]);
            }
            for (int y = 0; y < 5; ++y)
                for (int x = 0; x < 5; ++x)
                    field[start + y * Side + x].tile = &t;
        }
        // Propagate the survey over a fixed band before adding relief.
        // Source cells are inside +/- 19 km, so the 2.4 km wave can
        // never reach the exterior of this grid.
        for (size_t i = 0; i < queue.size(); ++i)
        {
            int k = queue[i];
            const auto& p = field[k];
            if (p.layer + 1 == Blend)
                continue;
            for (int step : {-1, 1, -Side, Side})
            {
                auto& q = field[k + step];
                if (q.layer != Blend || q.tile)
                    continue;
                q.layer = p.layer + 1;
                q.height = p.height;
                queue.push_back(k + step);
            }
        }
        for (int j = 0; j < Side; j++)
            for (int i = 0; i < Side; i++)
            {
                auto& p = field[i + Side * j];
                if (p.layer && !p.tile)
                {
                    float a = smooth(float(p.layer) / Blend);
                    p.height = (1 - a) * p.height + a * relief(float(metres(i)), float(metres(j)));
                }
                hills[i + Side * j] = p.height;
            }
        for (int pass = 0; pass < 5; ++pass)
        {
            for (int k : queue)
                if (field[k].layer)
                    hills[k] =
                        .5f * field[k].height + .125f * (field[k - 1].height + field[k + 1].height +
                                                         field[k - Side].height + field[k + Side].height);
            for (int k : queue)
                field[k].height = hills[k];
        }
        for (int j = 0; j < Side; ++j)
            for (int i = 0; i < Side; ++i)
            {
                auto& s = field[i + j * Side];
                if (s.layer == 0 || s.tile)
                    continue;
                int x = metres(i), z = metres(j);
                int l = std::max(0, i - 1), r = std::min(Side - 1, i + 1);
                int b = std::max(0, j - 1), a = std::min(Side - 1, j + 1);
                float dx = (hills[l + j * Side] - hills[r + j * Side]) / (metres(r) - metres(l));
                float dy = (hills[i + b * Side] - hills[i + a * Side]) / (metres(a) - metres(b));
                s.id = mesh.add({float(x), float(z), s.height}, s.height > 50 ? 0x466643u : 0x6d8057u, dx, dy);
            }
        for (int j = 0; j < Side - 1; j += 10)
            for (int i = 0; i < Side - 1; i += 10)
            {
                int first = int(mesh.indices.size());
                for (int y = j; y < j + 10; ++y)
                    for (int x = i; x < i + 10; ++x)
                    {
                        int k = x + y * Side;
                        if (field[k].tile)
                            continue;
                        auto a = field[k].id, b = field[k + 1].id, c = field[k + Side + 1].id,
                             d = field[k + Side].id;
                        auto* north = y ? field[k - Side].tile : nullptr;
                        auto* west = x ? field[k - 1].tile : nullptr;
                        auto* east = field[k + 1].tile;
                        auto* south = field[k + Side].tile;
                        if (!(north || west || east || south))
                        {
                            mesh.tri(a, b, d);
                            mesh.tri(b, c, d);
                            continue;
                        }
                        // Stitch the 100 m exterior to each original 10 m
                        // sample. Do not conceal a crack with a vertical wall.
                        float h = .25f * (hills[k] + hills[k + 1] + hills[k + Side] + hills[k + Side + 1]);
                        auto centre = mesh.add({metres(x) + 50.f, metres(y) + 50.f, h}, 0x466643);
                        auto edge = [&](const uint32_t* row, int offset, uint32_t p, uint32_t q, bool reverse) {
                            if (!row)
                            {
                                mesh.tri(centre, p, q);
                                return;
                            }
                            for (int u = 0; u < 10; ++u)
                            {
                                uint32_t l = row[10 * offset + u], r = row[10 * offset + u + 1];
                                mesh.tri(centre, reverse ? r : l, reverse ? l : r);
                            }
                        };
                        edge(north ? north->south : nullptr, x % 5, a, b, false);
                        edge(east ? east->west : nullptr, y % 5, b, c, false);
                        edge(south ? south->north : nullptr, x % 5, c, d, true);
                        edge(west ? west->east : nullptr, y % 5, d, a, true);
                    }
                if (int(mesh.indices.size()) == first)
                    continue;
                float x = metres(i + 5), z = metres(j + 5);
                float radius =
                    float(std::max(metres(i + 10) - metres(i), metres(j + 10) - metres(j))) * .72f + 500.f;
                patches.push_back({x, z, radius, first, int(mesh.indices.size())});
            }
    }
};
} // namespace Metro::Vista
