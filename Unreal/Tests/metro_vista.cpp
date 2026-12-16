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
