#pragma once
#include "MetroHills.h"

// Distant view in the same east/south/up metres as the walkable meshes.
// Read only the survey and building envelopes, never create a physics
// surface, mutate a streamed tile or change the radius of the street set.
namespace Metro::Vista
{
struct Building
{
    float east, south, roof, height;
    float axisX, axisY, halfWidth, finish;
};

// Ten metre cells retain a neighbourhood when its individual roofs
// become subpixel. The channels are filterable quantities, not type IDs.
struct LandUse
{
    struct Cell
    {
        uint8_t roof, leaf, river, road;
    };
    static_assert(sizeof(Cell) == 4);
    static constexpr int Width = 3800, Height = 3200;
    static constexpr float East = -19000.f, South = -15000.f;
    std::vector<Cell> image;
    LandUse() : image(Width * Height) {}
    Cell* get(int x, int y)
    {
        if (x < 0 || y < 0 || x >= Width || y >= Height)
            return nullptr;
        return &image[y * Width + x];
    }
    void survey(const Tile& tile)
    {
        int x = int(tile.east - East) / 10, z = int(tile.south - South) / 10;
        for (int j = 0; j < 50; ++j)
            for (int i = 0; i < 50; ++i)
            {
                auto* p = get(x + i, z + j);
                if (!p)
                    continue;
                unsigned cover = tile.cover[51 * j + i];
                p->leaf = cover == 1 ? 255 : cover == 2 ? 168 : cover == 11 ? 114 : 0;
                p->river = cover == 3 ? 255 : 0;
            }
    }
    void parcel(const Building& b)
    {
        float x = b.east - East, z = b.south - South;
        float half = std::sqrt(b.axisX * b.axisX + b.axisY * b.axisY);
        float dx = b.axisX / half, dy = b.axisY / half;
        float rx = std::abs(b.axisX) + std::abs(dy) * b.halfWidth;
        float rz = std::abs(b.axisY) + std::abs(dx) * b.halfWidth;
        auto roof = uint8_t(std::clamp(b.height * 1.6f, 1.f, 255.f));
        for (int j = int((z - rz - 4) * .1f); j <= int((z + rz + 4) * .1f); ++j)
            for (int i = int((x - rx - 4) * .1f); i <= int((x + rx + 4) * .1f); ++i)
            {
                float a = 10.f * i - x, c = 10.f * j - z;
                if (std::abs(a * dx + c * dy) > half + 2.5f || std::abs(a * dy - c * dx) > b.halfWidth + 2.5f)
                    continue;
                if (auto* p = get(i, j))
                    p->roof = std::max(p->roof, roof);
            }
    }
    void lane(Point a, Point b, float half, unsigned type)
    {
        float x = a.x - East, z = a.z - South;
        float dx = b.x - a.x, dz = b.z - a.z;
        int count = 1 + int(std::max(std::abs(dx), std::abs(dz)) * .14f);
        float energy = type < 2 ? 1.f : type <= 3 ? .74f : type == 4 ? .47f : .29f;
        for (int k = 0; k < count; ++k)
        {
            float f = (k + .5f) / count, s = x + f * dx, t = z + f * dz;
            for (int j = int(t * .1f) - 1; j <= int(t * .1f) + 1; ++j)
                for (int i = int(s * .1f) - 1; i <= int(s * .1f) + 1; ++i)
                {
                    float u = i * 10.f - s, v = j * 10.f - t;
                    float w = std::clamp((half + 6.2f - std::sqrt(u * u + v * v)) * .126f, 0.f, 1.f);
                    if (auto* p = get(i, j))
                        p->road = std::max(p->road, uint8_t(w * energy * 255));
                }
        }
    }
};
struct Part
{
    Key key{};
    int first = 0, end = 0;
    int start = 0;
    std::array<int, 5> stop{};
    float minHeight = 0, maxHeight = 0;
};
struct City
{
    Mesh land;
    LandUse ground;
    Hills hills;
    std::map<Key, Border> borders;
    std::vector<Building> houses;
    std::vector<Part> parts;
    uint32_t crossings = 0, footprints = 0, icons = 0;

    City()
    {
        land.vertices.reserve(2850000);
        land.indices.reserve(9200000);
        houses.reserve(660000);
        parts.reserve(3500);
    }

    // The longest edge defines the local frame even on a skew parcel.
    // Reduce a bounding box in both axes by its true plan area so the
    // courtyard in an L or U doesn't add a whole new block of mass.
    bool building(Reader& r, Part& part, std::vector<Point>& ring)
    {
        auto serial = r.word();
        float h = r.word() * .1f, base = r.dm();
        auto kind = r.byte(), flags = r.byte();
        unsigned count = r.word(), nt = r.word();
        if (count < 3 || count > 4096 || nt < 3 || nt % 3 || nt > count * 3 || !r.ok)
            return false;
        size_t bytes = 4 * count + nt * (count > 256 ? 2 : 1);
        if (r.i + bytes > r.n)
            return false;
        ++footprints;
        ring.clear();
        for (unsigned i = 0; i < count; ++i)
            ring.push_back({r.dm(), r.dm(), 0});
        r.i += nt * (count > 256 ? 2 : 1);
        if (h < 2.5f)
            return true;
        Point a = ring.back();
        float longest = 0, ux = 0, uy = 0;
        double twiceArea = 0;
        for (auto b : ring)
        {
            float x = b.x - a.x, y = b.z - a.z;
            float d = x * x + y * y;
            if (d > longest)
            {
                ux = x;
                uy = y;
                longest = d;
            }
            twiceArea += double(a.x) * b.z - double(a.z) * b.x;
            a = b;
        }
        if (longest < 1.f || std::abs(twiceArea) < 12.)
            return true;
        float inv = 1.f / std::sqrt(longest);
        ux *= inv;
        uy *= inv;
        float left = 1.e6f, bottom = 1.e6f, right = -1.e6f, top = -1.e6f;
        for (auto p : ring)
        {
            float u = p.x * ux + p.z * uy, v = p.z * ux - p.x * uy;
            left = std::min(left, u);
            right = std::max(right, u);
            bottom = std::min(bottom, v);
            top = std::max(top, v);
        }
        float length = right - left, width = top - bottom;
        if (length < 1.2f || width < 1.2f)
            return true;
        float fill = std::sqrt(std::clamp(float(std::abs(twiceArea)) * .5f / (length * width), .24f, 1.f));
        float u = (right + left) * .5f, v = (bottom + top) * .5f;
        float x = part.key.first * Size + u * ux - v * uy, z = part.key.second * Size + u * uy + v * ux;
        bool glass =
            (flags & 2) || (kind & 127) == 3 || h > 60 || (h > 18 && (kind & 127) != 1 && serial % 3 != 0);
        unsigned tint = (kind & 7) + 8 * ((flags >> 2) & 15) + (glass ? 128 : 0);
        part.maxHeight = std::max(part.maxHeight, base + h);
        houses.push_back({x, z, base + h, h, .5f * length * fill * ux, .5f * length * fill * uy,
                          .5f * width * fill, float(tint)});
        return true;
    }

    void terrain(const Tile& t, Part& part)
    {
        // Match the foreground's 10 m samples along every tile boundary.
        // Between those seams, retain one vertex per 50 m and the smooth
        // large-scale slopes. Border fans close the finer edge exactly.
        const uint32_t colors[] = {0xa7a49d, 0x496341, 0x729154, 0x326f82, 0xa47b62, 0x788e5a,
                                   0x989587, 0x769558, 0xbfb595, 0x837465, 0x859164, 0x929454,
                                   0x9f937b, 0x995b49, 0x606465, 0x526e3e};
        auto& border = borders[t.key];
        auto vertex = [&](int i, int j) {
            int k = i + 51 * j;
            float h = t.height[k];
            auto code = t.cover[k];
            part.minHeight = std::min(part.minHeight, h);
            part.maxHeight = std::max(part.maxHeight, h);
            int l = std::max(0, i - 2), r = std::min(50, i + 2);
            int b = std::max(0, j - 2), a = std::min(50, j + 2);
            float sx = (t.height[l + 51 * j] - t.height[r + 51 * j]) / (10.f * (r - l));
            float sy = (t.height[i + 51 * b] - t.height[i + 51 * a]) / (10.f * (a - b));
            // u is always in the terrain range, other values distinguish
            // the bridge and landmark triangles in this same index buffer.
            auto id = land.add({t.east + 10.f * i, t.south + 10.f * j, h}, colors[code < 16 ? code : 0],
                               std::clamp(sx, -3.f, 3.f), std::clamp(sy, -3.f, 3.f));
            border.keep(i, j, id);
            return id;
        };
        uint32_t grid[11][11];
        for (int j = 0; j <= 10; ++j)
            for (int i = 0; i <= 10; ++i)
                grid[j][i] = vertex(i * 5, j * 5);
        for (int j = 0; j < 10; ++j)
            for (int i = 0; i < 10; ++i)
            {
                auto a = grid[j][i], b = grid[j][i + 1], c = grid[j + 1][i + 1], d = grid[j + 1][i];
                if (i && j && i < 9 && j < 9)
                {
                    land.tri(a, b, d);
                    land.tri(b, c, d);
                    continue;
                }
                auto centre = vertex(i * 5 + 2, j * 5 + 2);
                auto segment = [&](uint32_t start, uint32_t end, int x, int z, int dx, int dz, bool seam) {
                    if (seam)
                        for (int k = 1; k < 5; ++k)
                        {
                            auto q = vertex(x + k * dx, z + k * dz);
                            land.tri(centre, start, q);
                            start = q;
                        }
                    land.tri(centre, start, end);
                };
                segment(a, b, i * 5, j * 5, 1, 0, j == 0);
                segment(b, c, i * 5 + 5, j * 5, 0, 1, i == 9);
                segment(c, d, i * 5 + 5, j * 5 + 5, -1, 0, j == 9);
                segment(d, a, i * 5, j * 5 + 5, 0, -1, i == 0);
            }
    }

    bool arterials(Reader& r, const Tile& t, unsigned lines)
    {
        for (unsigned j = 0; j < lines; ++j)
        {
            auto type = r.byte(), flags = r.byte();
            float half = r.word() * .05f;
            auto count = r.word();
            if (count < 2 || !r.ok || r.i + 6 * count > r.n)
                return false;
            if (type > 5)
            {
                r.i += 6 * count;
                continue;
            }
            Point p{};
            float along = 0;
            for (unsigned k = 0; k < count; ++k)
            {
                Point q{t.east + r.dm(), t.south + r.dm(), r.dm()};
                if (k)
                    ground.lane(p, q, half, type);
                if (k && type <= 3 && half >= 4.f && ((flags & 1) || type <= 1))
                {
                    float dx = q.x - p.x, dy = q.z - p.z;
                    float length = std::sqrt(dx * dx + dy * dy);
                    if (length > .1f)
                    {
                        float u = half * dy / length, v = -half * dx / length;
                        auto edge = [&](Point pt, float side) {
                            return Point{pt.x + side * u, pt.z + side * v, pt.h + .32f};
                        };
                        // A slight lift keeps the deck above coarser slopes.
                        land.quad(edge(p, -1), edge(q, -1), edge(q, 1), edge(p, 1), 0x4e5358, length, 1,
                                  10.f + along);
                        ++crossings;
                    }
                }
                if (k)
                    along += std::hypot(q.x - p.x, q.z - p.z);
                p = q;
            }
        }
        return r.ok;
    }

    bool landmark(Reader& r, const Tile& t, Part& part)
    {
        if (r.dword() != 0x31485053)
            return false;
        while (r.i < r.n)
        {
            auto count = r.dword(), layer = r.byte();
            if ((layer != Solid && layer != Office) || !count || count % 3 || count > 1500000 ||
                r.i + count * (layer == Office ? 13 : 9) > r.n)
                return false;
            for (unsigned i = 0; i < count; ++i)
            {
                Point p{t.east + r.signedWord() * .04f, t.south + r.signedWord() * .04f, r.signedWord() * .04f};
                auto red = r.byte(), green = r.byte(), blue = r.byte();
                if (layer == Office)
                    r.i += 4;
                part.maxHeight = std::max(part.maxHeight, p.h);
                auto id = land.add(p, (red << 16) | (green << 8) | blue, layer == Office ? -20.f : -10.f);
                land.indices.push_back(id);
            }
            icons += count / 3;
        }
        return r.ok;
    }

    // Highest roofs remain visible longest. Partition each cell by
    // projected size so a distant neighbourhood stays a handful of draws.
    static constexpr std::array<float, 5> band{90.f, 50.f, 24.f, 12.f, 0.f};
    bool cell(Reader r, const RoadPlan& plan, std::vector<Point>& ring, const std::vector<uint8_t>& hero)
    {
        Tile t;
        t.key = {r.signedWord(), r.signedWord()};
        t.east = t.key.first * Size;
        t.south = t.key.second * Size;
        Part part{};
        part.key = t.key;
        part.first = int(land.indices.size());
        part.start = int(houses.size());
        auto nb = r.word(), nl = r.word();
        if (r.i + 3 * t.height.size() > r.n)
            return false;
        for (size_t i = 0; i < t.height.size(); i++)
        {
            t.height[i] = r.dm();
            t.cover[i] = uint8_t(r.byte());
        }
        if (auto it = plan.cuts.find(t.key); it != plan.cuts.end())
            for (auto [node, h] : it->second)
                t.height[node] = std::min(t.height[node], h);
        terrain(t, part);
        ground.survey(t);
        for (unsigned b = 0; b < nb; ++b)
            if (!building(r, part, ring))
                return false;
        for (auto i = size_t(part.start); i < houses.size(); ++i)
            ground.parcel(houses[i]);
        auto first = houses.begin() + part.start;
        for (size_t i = 0; i < band.size(); ++i)
        {
            first = std::partition(first, houses.end(), [&](const Building& b) { return b.height >= band[i]; });
            part.stop[i] = int(first - houses.begin());
        }
        if (!arterials(r, t, nl) || !r.ok || r.i != r.n)
            return false;
        if (!hero.empty())
        {
            Reader landmarkData{hero.data(), hero.size()};
            if (!landmark(landmarkData, t, part))
                return false;
        }
        part.end = int(land.indices.size());
        parts.push_back(part);
        return true;
    }

    template <class Read> bool load(const RoadPlan& plan, Read read)
    {
        std::vector<Point> ring;
        // The source survey extends 38 cells to either side of City Hall.
        // Open each 4 km pack only once, including its outlying ridges.
        for (int z = -4; z <= 4; ++z)
            for (int x = -5; x <= 4; ++x)
            {
                auto bytes = read(filename({8 * x, 8 * z}));
                if (bytes.empty())
                    continue;
                Reader r{bytes.data(), bytes.size()};
                if (r.dword() != 0x314d5053 || r.n < 264)
                    return false;
                auto start = r.dword();
                for (int i = 0; i < 64; ++i)
                {
                    auto end = r.dword();
                    if (start < 264 || end < start || end > r.n)
                        return false;
                    if (start == end)
                        continue;
                    Key key{8 * x + i % 8, 8 * z + i / 8};
                    Reader slice{bytes.data(), end, start};
                    Reader header = slice;
                    if (header.signedWord() != key.first || header.signedWord() != key.second)
                        return false;
                    // Access bundled monuments separately from procedural buildings.
                    auto hero =
                        read("h_" + std::to_string(key.first) + "_" + std::to_string(key.second) + ".bin");
                    if (!cell(slice, plan, ring, hero))
                        return false;
                    start = end;
                }
            }
        hills.build(land, borders);
        borders.clear();
        return !parts.empty() && !houses.empty() && !land.indices.empty();
    }
};
} // namespace Metro::Vista
