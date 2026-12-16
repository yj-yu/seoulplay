#include "CityLife.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace Metro;
static void countdown(Surface& city)
{
    Sprint s;
    AfterRain::Run player;
    player.map.surface = &city;
    player.buses.clear();
    assert(!s.gridLights() && s.begin(Neon::id, city, player));
    for (int j = 0; j < 3; ++j)
    {
        assert(s.gridLights() == 1 + j);
        for (int k = 0; k < 8; ++k)
            s.advance(player, {1, 0}, .125);
        assert(!player.velocity);
    }
    assert(s.gridLights() == 4);
    s.advance(player, {1, 0}, .1);
    assert(s.gridLights() == 4 && player.velocity > 0);
    // Rewinding the elapsed field must be enough to restore the lights.
    s.elapsed = -1.75;
    assert(s.gridLights() == 2);
    s.elapsed = 4;
    assert(!s.gridLights());
    s.elapsed = -3;
    s.id = 0;
    assert(!s.gridLights());
    s.id = Neon::id;
    s.cancel();
    assert(!s.gridLights());
}
static void checkPoint(Point p, const std::vector<Segment>& track)
{
    if (p.h < 33 || p.h > 52)
        return;
    for (auto& s : track)
    {
        if (std::abs(s.a.x - p.x) > 18 || std::abs(s.a.z - p.z) > 18)
            continue;
        float u = 0;
        if (dist2(p.x, p.z, s.a, s.b, u) > 10.45f * 10.45f)
            continue;
        float height = p.h - std::lerp(s.a.h, s.b.h, u);
        assert(height < .03f || height > 6.4f);
    }
}
int main()
{
    Surface city;
    auto t = std::make_shared<Tile>();
    Mesh boards;
    Neon::district(*t, boards);
    city.tiles[t->key] = t;
    assert(t->key == Neon::key && t->roads.size() == Neon::road().size());
    assert(course(Neon::id).gates.size() == 100 && Neon::laps == 2);
    assert(boards.indices.size() >= 42);
    size_t spans = 0;
    for (const auto& h : Neon::galleries)
    {
        Mesh glass, frame;
        Neon::Terraces{{frame, glass, Neon::terraceTag, 0, 0}}.crossing(h);
        assert(glass.indices.size() == 34 * 2 * 6);
        for (auto& v : frame.vertices)
            assert(v.p.h > 51.f && v.p.h < 74.f);
        spans += 1;
    }
    assert(spans == 4);
    int panels = 0, arrows = 0;
    size_t triangles = 0;
    float highest = 0;
    std::array<int, 3> lenses{};
    std::set<std::pair<int, int>> towers;
    for (auto layer : {Solid, Office})
    {
        auto& m = t->meshes[layer];
        triangles += m.indices.size() / 3;
        for (size_t i = 0; i < m.indices.size(); i += 3)
        {
            const auto& v = m.vertices.at(m.indices[i]);
            if ((v.rgb & 0xff000000u) != Neon::terraceTag)
                continue;
            auto a = v.p, b = m.vertices.at(m.indices[i + 1]).p, c = m.vertices.at(m.indices[i + 2]).p;
            Point r{b.x - a.x, b.z - a.z, b.h - a.h}, q{c.x - a.x, c.z - a.z, c.h - a.h};
            Point n{r.z * q.h - r.h * q.z, r.h * q.x - r.x * q.h, r.x * q.z - r.z * q.x};
            assert(n.x * n.x + n.z * n.z + n.h * n.h > 1.e-10f);
            if (layer == Office)
                ++panels;
            else if (v.u >= 128)
                ++lenses.at(int(v.u) - 128);
            else if (v.u == 123 && (v.rgb & 0xffffffu) == 0xffad39)
                ++arrows;
        }
        for (auto& v : m.vertices)
        {
            assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
            if ((v.rgb & 0xff000000u) != Neon::terraceTag)
                continue;
            highest = std::max(highest, v.p.h);
            if (layer == Office && v.p.h < .01)
                towers.emplace(int(std::round((v.p.x - 250) / 51)), int(std::round((v.p.z - 250) / 51)));
            checkPoint(v.p, t->roads);
        }
    }
    assert(towers.size() >= 32 && panels > 22000 && arrows > 144 && highest > 245.f);
    assert(triangles > 300000 && triangles < 460000);
    for (auto& span : Neon::galleries)
    {
        int hosts = 0;
        for (auto [x, z] : towers)
            hosts += span.meets(x, z);
        assert(hosts == 2);
    }
    for (auto n : lenses)
        assert(n == 40);
    countdown(city);
    std::printf(
        "%zu shaped towers, %zu concourses, %d signs, %zu triangles, %.1f m crown and six starter lights\n",
        towers.size(), spans, arrows / 8, triangles, highest);
}
