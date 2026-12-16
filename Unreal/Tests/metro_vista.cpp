#include "MetroVista.h"
#include "road_plan.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <set>
using namespace Metro;
namespace fs = std::filesystem;
int main()
{
    Vista::City vista;
    fs::path root = "Content/Seoul/Metro";
    std::set<std::string> present, read;
    for (const auto& e : fs::directory_iterator(root))
        present.insert(e.path().filename().string());
    bool ok = vista.load(roadPlan(), [&](const std::string& name) {
        std::vector<uint8_t> buf;
        if (present.count(name))
        {
            assert(read.insert(name).second);
            std::ifstream file(root / name, std::ios::binary | std::ios::ate);
            assert(file);
            buf.resize(size_t(file.tellg()));
            file.seekg(0);
            assert(file.read((char*)buf.data(), buf.size()));
        }
        return buf;
    });
    std::printf("Survey %zu tiles, %u parcels, %zu instances, %u arterial spans, %u landmark triangles\n",
                vista.parts.size(), vista.footprints, vista.houses.size(), vista.crossings, vista.icons);
    std::printf("Distant mesh %zu vertices, %zu triangles\n", vista.land.vertices.size(),
                vista.land.indices.size() / 3);
    assert(ok);
    for (auto& name : present)
        if (name.starts_with("m_") || name.starts_with("h_"))
            assert(read.count(name));
    assert(vista.parts.size() == 3476 && vista.footprints == 659557 && vista.houses.size() > 570000);
    assert(vista.icons > 10000 && vista.crossings > 20000);
    assert(vista.land.vertices.size() < 3000000 && vista.land.indices.size() < 9950000);
    int arches = 0;
    for (const auto& p : vista.parts)
    {
        int triangles = 0;
        for (int j = p.first; j < p.end; j += 3)
        {
            const auto& v = vista.land.vertices.at(vista.land.indices[j]);
            if ((v.rgb & 0xff000000u) != Hannam::Steel::tag)
                continue;
            assert(v.u == -10 && v.p.h <= p.maxHeight);
            ++triangles;
        }
        bool owner = false;
        for (auto span : Hannam::spans)
            owner |= p.key == span.owner();
        if (owner)
            ++arches;
        assert(owner ? (triangles > 350 && triangles < 540) : triangles == 0);
    }
    assert(arches == 3);
    // Compare both decoders face for face, including the new high-byte tags.
    size_t landmarks = 0;
    std::set<uint32_t> styles;
    for (const auto& p : vista.parts)
    {
        auto path = root / ("h_" + std::to_string(p.key.first) + "_" + std::to_string(p.key.second) + ".bin");
        const uint32_t lights = Landmarks::facadeLight(p.key);
        bool exists = fs::exists(path);
        assert(exists == (lights != 0));
        if (!exists)
            continue;
        assert(lights >= (2u << 24) && lights <= (13u << 24));
        styles.insert(lights);
        std::ifstream data(path, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(data)), {});
        Tile tile;
        tile.key = p.key;
        assert(tile.landmark(bytes.data(), bytes.size()));
        const auto& panes = tile.meshes[Office].vertices;
        for (size_t j = 0; j < panes.size(); j += 3)
        {
            auto& a = panes[j];
            auto& b = panes[j + 1];
            auto& c = panes[j + 2];
            assert(a.u != b.u || a.u != c.u || a.v != b.v || a.v != c.v);
            assert(a.p.h != b.p.h || a.p.h != c.p.h);
        }
        size_t solid = 0, office = 0;
        for (int i = p.first; i < p.end; ++i)
        {
            auto& v = vista.land.vertices.at(vista.land.indices[i]);
            if (v.u > -9.f)
            {
                assert(!(v.rgb >> 24));
                continue;
            }
            auto& face = v.u == -20.f ? tile.meshes[Office].vertices.at(office++)
                                      : tile.meshes[Solid].vertices.at(solid++);
            assert((v.rgb & 0xff000000u) == lights && v.rgb == face.rgb);
            assert(v.p.h == face.p.h && v.p.x == p.key.first * Size + face.p.x &&
                   v.p.z == p.key.second * Size + face.p.z);
            assert(std::isfinite(face.u + face.v));
        }
        assert(office == tile.meshes[Office].vertices.size() && solid == tile.meshes[Solid].vertices.size());
        landmarks += office + solid;
    }
    assert(landmarks == vista.icons * 3 && styles.size() == 12);
    std::map<Key, float> tops;
    int index = 0, building = 0;
    for (const auto& p : vista.parts)
    {
        assert(!tops.count(p.key));
        tops[p.key] = p.maxHeight;
        assert(p.first == index && p.end > p.first && p.end % 3 == 0);
        assert(p.start == building);
        float previous = 10000.f;
        for (size_t i = 0; i < p.stop.size(); ++i)
        {
            assert(p.stop[i] >= building);
            for (; building < p.stop[i]; ++building)
            {
                const auto& b = vista.houses.at(building);
                assert(b.height >= Vista::City::band[i] && b.height < previous);
                assert(b.halfWidth > 0 && std::hypot(b.axisX, b.axisY) > 0 && b.roof <= p.maxHeight);
                assert(std::isfinite(b.east + b.south + b.roof));
            }
            previous = Vista::City::band[i];
        }
        index = p.end;
    }
    assert(vista.hills.patches.size() > 1000);
    for (auto& p : vista.hills.patches)
    {
        assert(p.first == index && p.end > index && p.end % 3 == 0);
        for (int i = p.first; i < p.end; ++i)
        {
            auto q = vista.land.vertices.at(vista.land.indices[i]).p;
            assert(std::hypot(q.x - p.east, q.z - p.south) <= p.radius);
        }
        index = p.end;
    }
    assert(size_t(index) == vista.land.indices.size() && size_t(building) == vista.houses.size());
    for (auto i : vista.land.indices)
        assert(i < vista.land.vertices.size());
    for (const auto& v : vista.land.vertices)
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
    for (auto& s : sites)
        assert(tops.count(tileOf(position(s.lat, s.lon))));
    std::printf("Bukhansan %.1f Namsan tower %.1f Jamsil tower %.1f\n", tops.at({-1, -21}), tops.at({1, 3}),
                tops.at({21, 11}));
    assert(tops.at({-1, -21}) > 790 && tops.at({1, 3}) > 420 && tops.at({21, 11}) > 540);
}
