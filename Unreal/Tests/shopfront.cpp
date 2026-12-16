#include "road_plan.h"
#include "Signs.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace Metro;
namespace fs = std::filesystem;

namespace
{
std::array<size_t, 16> shops{};
size_t parcels = 0;
size_t bays = 0;
size_t most = 0;
size_t candidates = 0;

void triangles(const Mesh& geo, size_t from)
{
    for (size_t i = from; i < geo.indices.size(); i += 3)
    {
        auto point = [&](size_t j) {
            auto id = geo.indices.at(i + j);
            assert(id < geo.vertices.size());
            return geo.vertices[id].p;
        };
        auto a = point(0), b = point(1), c = point(2);
        auto area = [](float x, float y, float z, float w) { return std::abs(x * w - y * z); };
        float m = area(b.x - a.x, b.z - a.z, c.x - a.x, c.z - a.z);
        m += area(b.x - a.x, b.h - a.h, c.x - a.x, c.h - a.h);
        m += area(b.z - a.z, b.h - a.h, c.z - a.z, c.h - a.h);
        assert(std::isfinite(m) && m > .00001f);
    }
}

void check(Tile& tile)
{
    const Tile* before = &tile;
    Mesh legacy, windows, signs;
    streetLevel(before, legacy);
    Mesh& trim = tile.meshes[Solid];
    const size_t oldVertices = trim.vertices.size(), oldIndices = trim.indices.size();
    streetLevel(&tile, signs, &windows);
    const size_t count = windows.vertices.size() / 8;
    assert(windows.vertices.size() == 8 * count && windows.indices.size() == 12 * count);
    assert(trim.vertices.size() == oldVertices + 44 * count);
    assert(windows.vertices.size() <= tile.buildings.size() * 16);
    triangles(windows, 0);
    triangles(trim, oldIndices);
    // Preserve every transport sign and upper-storey billboard.
    size_t other = 0;
    for (size_t i = 0; i < legacy.vertices.size(); i += 4)
    {
        auto& old = legacy.vertices[i];
        int row = int(old.v * 32);
        if (row >= 16)
        {
            for (size_t j = i; j < i + 4; ++j)
            {
                const auto &a = legacy.vertices[j], &b = signs.vertices.at(other++);
                assert(a.p.x == b.p.x && a.p.h == b.p.h && a.p.z == b.p.z);
                assert(a.v == b.v && a.u == b.u && a.rgb == b.rgb);
            }
        }
        else
            ++candidates;
    }
    assert(other == signs.vertices.size());
    std::array<std::vector<Point>, 16> previously;
    for (size_t k = 0; k < windows.vertices.size(); k += 8)
    {
        const auto& a = windows.vertices.at(k);
        const auto& b = windows.vertices.at(k + 1);
        const auto& fascia = windows.vertices.at(k + 4);
        float dx = b.p.x - a.p.x, dz = b.p.z - a.p.z;
        float width = std::hypot(dx, dz);
        assert(width >= 3.86f && width <= 9.001f);
        assert(std::abs(width * 24 - float(a.rgb >> 16)) <= .501f);
        unsigned row = (a.rgb >> 8) & 255u;
        assert(std::abs(fascia.p.h - a.p.h - 3.18f) < .0001f);
        // A store must face a road on its own level and have a level
        // entrance clear of neighbouring walls, even in concave blocks.
        float x = (a.p.x + b.p.x) * .5f, z = (a.p.z + b.p.z) * .5f;
        float nx = -dz / width, nz = dx / width;
        assert(std::abs(tile.sample(x, z) - fascia.p.h + 3.12f) < .001f);
        for (auto p : previously.at(row))
            assert(std::hypot(p.x - x, p.z - z) >= 15.999f);
        previously[row].push_back({x, z, 0});
        bool facing = false;
        for (const auto& road : tile.roads)
        {
            if (road.kind >= 16 || (road.flags & 1))
                continue;
            float u;
            float d = std::sqrt(dist2(x, z, road.a, road.b, u));
            if (d < road.half + .16f || d > road.half + 24.001f)
                continue;
            auto p = road.a, q = road.b;
            if (std::abs(p.h + u * (q.h - p.h) - tile.sample(x, z)) > 1.46 + .1 * (d - road.half))
                continue;
            float dot = (p.x + u * (q.x - p.x) - x) * nx + (p.z + u * (q.z - p.z) - z) * nz;
            if (dot >= .239f * d)
            {
                facing = true;
                break;
            }
        }
        assert(facing);
        for (size_t j = 0; j < 8; ++j)
        {
            const auto& v = windows.vertices[k + j];
            assert(a.rgb == v.rgb);
            assert(v.u == (j >= 4 ? 2.f : 0.f) + (j % 4 == 1 || j % 4 == 2 ? 1.f : 0.f));
            assert(v.v == (j % 4 < 2 ? 1.f : 0.f));
        }
        ++shops.at(row);
    }
    bays += count;
    most = std::max(most, count);
    parcels += tile.buildings.size();
}
} // namespace

int main(int argc, char** argv)
{
    Mesh geometry, trim;
    for (float width : {0.f, .471f, 12.f})
        Shopfront::append(geometry, trim, {0, 0, 0}, {width, 0, 0}, 1, 7, 91);
    Shopfront::append(geometry, trim, {0, 0, 0}, {5, 0, 0}, 1, 16, 91);
    assert(geometry.vertices.empty() && trim.vertices.empty());

    bool full = argc == 2 && std::string(argv[1]) == "--all";
    std::set<Key> todo;
    for (const auto& site : sites)
        todo.insert(tileOf(position(site.lat, site.lon)));
    if (full)
        for (int x = -64; x <= 64; ++x)
            for (int y = -64; y <= 64; ++y)
                todo.emplace(x, y);
    std::string last;
    std::vector<uint8_t> data;
    size_t loaded = 0;
    for (auto key : todo)
    {
        if (last != filename(key))
        {
            last = filename(key);
            std::ifstream binary(fs::path("Content/Seoul/Metro") / last, std::ios::binary);
            data.assign(std::istreambuf_iterator<char>(binary), {});
        }
        Tile tile;
        if (data.empty() || !tile.read(key, data.data(), data.size(), roadPlan()))
            continue;
        ++loaded;
        check(tile);
    }
    for (auto n : shops)
        assert(n > 0);
    assert(loaded >= (full ? 2600u : 25u));
    std::cout << loaded << " distinct tiles, " << parcels << " buildings, " << bays
              << " projected windows in 16 styles, max " << most << " per tile. Previously " << candidates
              << " signs. Road signs preserved.\n";
}
