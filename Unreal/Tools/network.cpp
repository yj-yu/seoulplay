// Bake the driveable road network from the same graded strips as the renderer.
// Work in decimetres at file boundaries, metres in geometry and path cost calculations.
#include "Dispatch.h"
#include "network_world.h"
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <set>
#include <queue>
using namespace Metro;

struct Node
{
    Pos p;
    double z, half;
    bool raised;
    std::vector<std::pair<int, int>> arcs;
};
struct Shape
{
    Pos offset;
    const Parcel* parcel;
};
struct Cell
{
    std::vector<Shape> walls;
    std::vector<int> nodes;
};
int cell(int x, int y)
{
    return (x + 3000) * 8192 + (y + 3000);
}
int block(double x)
{
    return int(std::floor(x / 16.));
}
std::unordered_map<int, Cell> cells;
Surface city;
std::vector<Node> nodes;
void load()
{
    loadNetworkWorld(city);
    for (auto& [key, tile] : city.tiles)
    {
        for (auto& wall : tile->buildings)
        {
            Pos o{tile->east, -tile->south};
            for (int x = block(o.x + wall.x0 - 2); x <= block(o.x + wall.x1 + 2); x++)
                for (int y = block(o.y - wall.z1 - 2); y <= block(o.y - wall.z0 + 2); y++)
                    cells[cell(x, y)].walls.push_back({o, &wall});
        }
    }
}
bool clearPoint(Pos p)
{
    auto& area = cells[cell(block(p.x), block(p.y))];
    for (auto& obj : area.walls)
    {
        double x = p.x - obj.offset.x, y = obj.offset.y - p.y;
        auto& b = *obj.parcel;
        constexpr double r = 1.45;
        if (x < b.x0 - r || y < b.z0 - r || x > b.x1 + r || y > b.z1 + r)
            continue;
        bool in = false;
        auto a = b.ring.back();
        for (auto q : b.ring)
        {
            float along;
            if (dist2(x, y, q, a, along) < r * r)
                return false;
            if ((a.z > y) != (q.z > y) && x < (a.x - q.x) * (y - q.z) / (a.z - q.z) + q.x)
                in = !in;
            a = q;
        }
        if (in)
            return false;
    }
    return true;
}
int add(Pos p, double z, double half, bool raised)
{
    p = {std::round(p.x * 10) * .1, std::round(p.y * 10) * .1};
    auto* tile = city.find(tileOf(p));
    if (!tile)
        return -1;
    if (!raised)
    {
        float u = p.x - tile->east, v = -p.y - tile->south;
        if (tile->wet(u, v))
            return -1;
        z = std::max(z, tile->sample(u, v) + .09);
    }
    z = std::round(z * 10) * .1;
    auto& column = cells[cell(block(p.x), block(p.y))].nodes;
    for (int n : column)
        if ((nodes[n].p - p).length() < .04 && std::abs(z - nodes[n].z) < .64)
        {
            nodes[n].half = std::max(nodes[n].half, half);
            return n;
        }
    if (!clearPoint(p))
        return -1;
    int id = int(nodes.size());
    nodes.push_back({p, z, half, raised, {}});
    column.push_back(id);
    return id;
}
bool clearEdge(const Node& a, const Node& b, double length)
{
    if (std::abs(a.z - b.z) > .65 + length * .2)
        return false;
    int steps = int(std::ceil(length / 1.25));
    for (int k = 1; k < steps; k++)
    {
        auto p = a.p + (b.p - a.p) * (double(k) / steps);
        if (!clearPoint(p))
            return false;
    }
    return true;
}
void connect(int a, int b, int cost)
{
    for (auto& e : nodes[a].arcs)
        if (e.first == b)
        {
            e.second = std::min(cost, e.second);
            return;
        }
    nodes[a].arcs.emplace_back(b, cost);
}
void roads()
{
    std::map<int, int> count;
    for (auto& [k, t] : city.tiles)
        for (auto& s : t->roads)
        {
            count[s.kind]++;
            if (s.kind == 4 || s.half < 2.35)
                continue;
            bool raised = s.kind >= 16 || (s.flags & 1);
            auto endpoint = [&](Point v) { return add({t->east + v.x, -t->south - v.z}, v.h, s.half, raised); };
            int a = endpoint(s.a), b = endpoint(s.b);
            if (a < 0 || b < 0 || a == b)
                continue;
            double d = (nodes[a].p - nodes[b].p).length();
            if (!clearEdge(nodes[a], nodes[b], d))
                continue;
            int cost = std::max(1, int(std::ceil(10 * d * (s.kind == 3 ? 1.35 : s.kind == 2 ? 1.12 : 1.))));
            connect(a, b, cost);
            if (s.kind >= 16 || !(s.flags & 2))
                connect(b, a, cost);
        }
    for (auto& [kind, n] : count)
        std::cerr << kind << ":" << n << " ";
    std::cerr << "\n" << nodes.size() << " points\n";
}
// Complete short gaps between clipped tile borders, intersecting carriageways and
// offset ramp ends. Forbid jumps from a viaduct onto the streets below it.
void stitch()
{
    int count = 0;
    for (int i = 0; i < int(nodes.size()); i++)
    {
        auto& a = nodes[i];
        int x = block(a.p.x), y = block(a.p.y);
        for (int dx = -1; dx <= 1; dx++)
            for (int dy = -1; dy <= 1; dy++)
            {
                auto found = cells.find(cell(x + dx, y + dy));
                if (found == cells.end())
                    continue;
                for (int j : found->second.nodes)
                {
                    if (j <= i)
                        continue;
                    auto& b = nodes[j];
                    auto delta = b.p - a.p;
                    double dist = delta.length();
                    if (dist < .05 || dist > std::min(10., (a.half + b.half) * .72) ||
                        std::abs(a.z - b.z) > .68)
                        continue;
                    auto parallel = [&](int u, int v) {
                        auto& point = nodes[u];
                        for (auto [id, cost] : point.arcs)
                        {
                            if (id == v)
                                return true;
                            Pos d = nodes[id].p - point.p;
                            if (std::abs(d.x * delta.x + d.y * delta.y) > .94 * d.length() * dist)
                                return true;
                        }
                        return false;
                    };
                    if (dist > 1.25 && parallel(i, j) && parallel(j, i))
                        continue;
                    if (!clearEdge(a, b, dist))
                        continue;
                    bool ok = true;
                    for (int k = 1; k <= 3; k++)
                    {
                        auto s = city.floorAt(a.p + delta * (.25 * k), a.z + (b.z - a.z) * .25 * k);
                        if (!s.road || std::abs(s.h - a.z) > .94)
                        {
                            ok = false;
                            break;
                        }
                    }
                    if (!ok)
                        continue;
                    int cost = int(std::ceil(dist * 14)) + 70;
                    connect(i, j, cost);
                    connect(j, i, cost);
                    ++count;
                }
            }
    }
    std::cerr << "Stitched " << count << " links\n";
}
std::vector<bool> reach(int start, bool reverse)
{
    std::vector<std::vector<int>> graph(nodes.size());
    for (int i = 0; i < int(nodes.size()); i++)
        for (auto [j, c] : nodes[i].arcs)
            graph[reverse ? j : i].push_back(reverse ? i : j);
    std::vector<bool> seen(nodes.size());
    std::vector<int> stack{start};
    seen[start] = true;
    while (!stack.empty())
    {
        int n = stack.back();
        stack.pop_back();
        for (int j : graph[n])
            if (!seen[j])
            {
                seen[j] = true;
                stack.push_back(j);
            }
    }
    return seen;
}
int main(int argc, char** argv)
{
    if (argc != 2)
        return 1;
    load();
    std::cerr << city.tiles.size() << " tiles\n";
    roads();
    stitch();
    Pos center = assignment(3).guide.front();
    int seed = 0;
    for (int i = 1; i < int(nodes.size()); i++)
        if ((nodes[i].p - center).length() < (nodes[seed].p - center).length())
            seed = i;
    auto out = reach(seed, false), in = reach(seed, true);
    std::vector<int> remap(nodes.size(), -1);
    unsigned n = 0;
    for (int i = 0; i < int(nodes.size()); i++)
        if (out[i] && in[i])
            remap[i] = int(n++);
    std::cerr << "Core " << n << " points\n";
    if (n < 1000 || n >= (1 << 20))
        return 1;
    std::ofstream file(argv[1], std::ios::binary);
    auto put = [&](uint32_t value, int bytes = 4) {
        for (int i = 0; i < bytes; i++)
            file.put(char((value >> (8 * i)) & 255));
    };
    put(0x314e5053);
    put(n);
    for (int i = 0; i < int(nodes.size()); i++)
        if (remap[i] >= 0)
        {
            auto& a = nodes[i];
            put(int(std::round(a.p.x * 10)));
            put(int(std::round(a.p.y * 10)));
            put(int(std::round(a.z * 10)), 2);
            std::vector<unsigned> arcs;
            for (auto [j, c] : a.arcs)
                if (remap[j] >= 0)
                {
                    if (c >= 4096)
                        std::abort();
                    arcs.push_back(unsigned(remap[j]) | (unsigned(c) << 20));
                }
            if (arcs.size() > 255 || arcs.empty())
                std::abort();
            put(arcs.size(), 1);
            for (auto edge : arcs)
                put(edge);
        }
    file.close();
    return file ? 0 : 1;
}
