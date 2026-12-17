#include "road_plan.h"
#include "Signs.h"
#include "ListeningArcade.h"
#include "Podium.h"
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

std::array<size_t, 3> formats{};
std::array<size_t, 32> trades{};

void checkBoards(Tile& tile, const Mesh& windows)
{
    Mesh signs, trim, openings;
    StreetType::Collection street;
    streetLevel(&tile, signs, &openings, &trim, &street);
    // No change to the shopkeeper list or the seed used for their shift.
    assert(openings.indices == windows.indices && openings.vertices.size() == windows.vertices.size());
    auto same = [](const Vertex& a, const Vertex& b) {
        assert(a.p.x == b.p.x && a.p.z == b.p.z && a.p.h == b.p.h);
        assert(a.u == b.u && a.v == b.v && a.rgb == b.rgb);
    };
    const auto& paint = street.paint;
    assert(paint.vertices.size() % 4 == 0 && paint.indices.size() * 2 == 3 * paint.vertices.size());
    assert(paint.vertices.size() <= 12 * (windows.vertices.size() / 8));
    triangles(trim, 0);
    triangles(paint, 0);
    for (size_t i = 0; i < paint.vertices.size(); i += 4)
    {
        const auto& a = paint.vertices.at(i);
        const auto& b = paint.vertices.at(i + 1);
        const auto& c = paint.vertices.at(i + 2);
        const unsigned key = a.rgb >> 16;
        const float width = std::hypot(b.p.x - a.p.x, b.p.z - a.p.z);
        const float height = c.p.h - b.p.h;
        assert(key < 32 && width > .69f && a.p.h == b.p.h);
        assert(a.v == 1 && c.v == 0 && b.u == a.u + 1 && a.rgb == c.rgb);
        for (auto v : {a, b})
            assert(v.p.h - tile.sample(v.p.x, v.p.z) > 2.87f);
        if (a.u == float(StreetType::Fascia))
        {
            ++formats[2];
            assert(key < 16 && std::abs(width - 4 * height) < .0002);
            continue;
        }
        assert(a.u == float(StreetType::Blade) || a.u == float(StreetType::Stamp));
        bool tall = a.u == float(StreetType::Blade);
        assert(std::abs(width * (tall ? 4 : 1) - height) < .0005);
        ++formats[tall ? 0 : 1];
        ++trades.at(key);
        // The other side has readable lettering, reversed tangent and
        // a real housing with an air gap rather than coplanar faces.
        const auto& d = paint.vertices.at(i + 4);
        const auto& e = paint.vertices.at(i + 5);
        assert(a.u == d.u && a.rgb == d.rgb && b.p.h == d.p.h);
        float distance = std::hypot(b.p.x - d.p.x, b.p.z - d.p.z);
        assert(distance > .19f && distance < .25f);
        assert(std::abs(a.p.x - b.p.x + d.p.x - e.p.x) < .0002f);
        assert(std::abs(a.p.z - b.p.z + d.p.z - e.p.z) < .0002f);
        i += 4;
    }
    street.merge(openings);
    assert(openings.vertices.size() == windows.vertices.size() + paint.vertices.size());
    for (size_t i = 0; i < windows.vertices.size(); ++i)
        same(windows.vertices[i], openings.vertices.at(i));
    for (size_t i = 0; i < paint.indices.size(); ++i)
        assert(openings.indices.at(windows.indices.size() + i) == paint.indices[i] + windows.vertices.size());
}

void checkArcade(Tile& tile)
{
    Mesh windows;
    StreetType::Collection street;
    const size_t base = tile.meshes[Solid].indices.size();
    ListeningArcade::install(tile, windows, street);
    if (tile.key != ListeningArcade::cell)
    {
        assert(windows.vertices.empty() && street.paint.vertices.empty() &&
               tile.meshes[Solid].indices.size() == base);
        return;
    }
    assert(windows.vertices.size() == 7 * 8);
    triangles(windows, 0);
    triangles(street.paint, 0);
    triangles(tile.meshes[Solid], base);
    std::set<unsigned> names;
    for (size_t i = 0; i < street.paint.vertices.size(); i += 4)
    {
        const auto& a = street.paint.vertices.at(i);
        if (a.u == float(StreetType::Fascia))
            names.insert(a.rgb >> 16u);
    }
    assert((names == std::set<unsigned>{7, 16, 17, 19, 20, 21, 22}));
    for (size_t i = 0; i < windows.vertices.size(); i += 8)
    {
        auto a = windows.vertices[i].p, b = windows.vertices[i + 1].p;
        for (auto p : {a, b})
        {
            float gap = tile.sample(p.x, p.z) - p.h;
            assert(gap > 0 && gap < .99f);
        }
        if (((windows.vertices[i].rgb >> 8) & 255u) == 1)
        {
            Pos mid{tile.east + (a.x + b.x) * .5f, -tile.south - (a.z + b.z) * .5f};
            auto delta = mid - ListeningArcade::threshold;
            assert((delta - ListeningArcade::inward * 1.43).length() < .04);
        }
    }
    std::cout << (tile.meshes[Solid].indices.size() - base) / 3 << " arcade triangles. ";
}

size_t newShops = 0, lobbies = 0, posters = 0, busiest = 0;
std::array<size_t, 8> operators{};
void checkRow(Tile& tile, const Mesh& original)
{
    Mesh windows = original;
    StreetType::Collection street;
    ListeningArcade::install(tile, windows, street);
    size_t old = windows.vertices.size(), start = street.paint.vertices.size();
    size_t previous = tile.meshes[Solid].indices.size();
    Podium::install(tile, windows, street);
    // Existing counters still precede the new ones in the same order.
    assert(windows.vertices.size() >= old);
    for (size_t j = 0; j < original.vertices.size(); ++j)
    {
        const auto& a = windows.vertices[j];
        const auto& b = original.vertices[j];
        assert(a.rgb == b.rgb && a.p.x == b.p.x && a.p.z == b.p.z && a.p.h == b.p.h && a.u == b.u &&
               a.v == b.v);
    }
    assert((windows.vertices.size() - old) % 8 == 0);
    newShops += (windows.vertices.size() - old) / 8;
    const auto& print = street.paint;
    triangles(windows, old * 3 / 2);
    triangles(print, start * 3 / 2);
    triangles(tile.meshes[Solid], previous);
    busiest = std::max(busiest, (tile.meshes[Solid].indices.size() - previous) / 3);
    auto threshold = [&](Point a, Point b) {
        float span = std::hypot(b.x - a.x, b.z - a.z);
        assert(span > 5.2f && span < 10.01f && a.h == b.h);
        for (float t : {0.f, .25f, .5f, .75f, 1.f})
        {
            float x = a.x + t * (b.x - a.x), z = a.z + t * (b.z - a.z);
            float gap = tile.sample(x, z) - a.h;
            assert(gap > -.014f && gap < .92f);
        }
    };
    for (size_t i = old; i < windows.vertices.size(); i += 8)
    {
        const auto& a = windows.vertices.at(i);
        assert(((a.rgb >> 8) & 255u) < 16u && a.u == 0 && a.v == 1);
        threshold(a.p, windows.vertices.at(i + 1).p);
    }
    size_t halls = 0, plaques = 0, ads = 0;
    for (size_t i = start; i < print.vertices.size(); i += 4)
    {
        const auto& a = print.vertices.at(i);
        const auto& b = print.vertices.at(i + 1);
        const auto& c = print.vertices.at(i + 2);
        assert(a.u + 1 == b.u && a.v == 1 && c.v == 0 && a.rgb == b.rgb && a.rgb == c.rgb);
        float width = std::hypot(b.p.x - a.p.x, b.p.z - a.p.z), height = c.p.h - b.p.h;
        if (a.u == float(StreetType::Lobby))
        {
            ++halls;
            ++operators.at((a.rgb >> 8) & 255u);
            threshold(a.p, b.p);
            assert(std::abs(width - float(a.rgb >> 16u) / 16) < .032f);
            assert(std::abs(height - 5.94f) < .0002f);
        }
        else if (a.u == float(StreetType::Tenant))
        {
            ++plaques;
            assert(a.rgb >> 16u < 8 && std::abs(width - 4 * height) < .0003f);
        }
        else if (a.u == float(StreetType::Poster))
        {
            ++ads;
            assert(a.rgb >> 16u < 8 && std::abs(width * 4 - height) < .0004f);
        }
        else
        {
            assert(a.u == float(StreetType::Blade) || a.u == float(StreetType::Stamp));
            assert((a.rgb >> 16u) < 16);
        }
    }
    assert(halls == plaques && ads <= halls && halls <= tile.buildings.size());
    lobbies += halls;
    posters += ads;
    if (tile.key == ListeningArcade::cell)
        assert(halls > 10 && ads > 0);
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
    checkBoards(tile, windows);
    checkArcade(tile);
    checkRow(tile, windows);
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
    for (auto n : formats)
        assert(n > 0);
    if (full)
        for (auto n : trades)
            assert(n > 0);
    for (auto n : operators)
        assert(n > 0);
    std::cout << newShops << " infill windows, " << lobbies << " lobbies, " << posters
              << " posters, busiest tile adds " << busiest << " triangles. ";
    std::cout << formats[0] << " double-sided blade signs, " << formats[1] << " hanging badges, " << formats[2]
              << " upper-floor names. ";
    assert(loaded >= (full ? 2600u : 25u));
    std::cout << loaded << " distinct tiles, " << parcels << " buildings, " << bays
              << " projected windows in 16 styles, max " << most << " per tile. Previously " << candidates
              << " signs. Road signs preserved.\n";
}
