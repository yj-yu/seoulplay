#pragma once
#include "StreetType.h"

// N42 night service on the two separate carriageways of Gangnam-daero.
// Measured local stations in the Metro road frame. Board on the right.
// The clinic bay is an on-request stop in both directions.
namespace Metro::RiverStops
{
constexpr Pos crossing{4377., -7605.}, north{-.35837, .93358}, east{.93358, .35837};
struct Platform
{
    int id;
    double along, edge, grade;
    int sign() const { return id < 4 ? 1 : -1; }
    bool terminal() const { return id == 3 || id == 4; }
    Pos curb() const { return crossing + north * along + east * edge; }
    Pos axis() const
    {
        auto a = north + east * grade;
        return a * (sign() / a.length());
    }
    Pos outward() const
    {
        auto d = axis();
        return {d.y, -d.x};
    }
    Pos at(double x, double y) const { return curb() + axis() * x + outward() * y; }
    static constexpr float callX = 3.47f, callY = 2.72f;
    Pos kiosk() const { return at(callX, callY); }
    Pos landing() const { return at(1.32, 1.88); }
    Key tile() const { return tileOf(at(0., 3.18)); }
    double face() const
    {
        auto r = outward();
        return std::atan2(-r.x, -r.y);
    }
};
constexpr Platform stops[] = {{0, 34., 18.315, 0.},     {1, 337., 25.47, .03},    {2, 691., 25.35, -.001},
                              {3, 1447., 24.06, .001},  {4, 50., -18.31, 0.},     {5, 331., -20.20, .01},
                              {6, 731., -10.56, -.008}, {7, 1446., -15.16, -.004}};

constexpr double callRadius = 2.42;
inline int closest(Pos p, double radius)
{
    if (std::abs(p.x - 4130.) > 325. + radius || std::abs(p.y + 6890.) > 775. + radius)
        return -1;
    int id = -1;
    for (const auto& s : stops)
    {
        double distance = (p - s.kiosk()).length();
        if (distance < radius)
        {
            id = s.id;
            radius = distance;
        }
    }
    return id;
}

namespace Detail
{
using namespace Furniture;
constexpr unsigned steel = 0x667877, blue = 0x244766, cream = 0xe7dfcf, ink = 0x132432, bronze = 0xb58953,
                   silver = 0xbcc1bb, wood = 0xb5733d, stripe = 0x2268bb;

struct Works
{
    Tile& tile;
    const Platform& place;
    StreetType::Collection& signs;
    StreetType::Frame f;
    Mesh local;
    Mesh& m;
    Builder b{local, {}};
    Works(Tile& t, const Platform& stop, StreetType::Collection& plates)
        : tile(t), place(stop), signs(plates), m(t.meshes[Solid])
    {
        Pos a = stop.curb();
        Pos d = stop.axis();
        f = {{float(a.x - t.east), float(-a.y - t.south), 0}, float(d.x), float(-d.y)};
        auto board = f.at(0, 3.2f, 0);
        f.origin.h = tile.sample(board.x, board.z) + .032f;
    }
    void block(float x, float y, float w, float depth)
    {
        tile.barriers.push_back({place.at(x, y), place.axis(), .5 * w, .5 * depth, f.origin.h});
    }
    void face(Point a, Point u, Point v, Point d, unsigned dye, Finish finish = Metal) const
    {
        m.quad(a, u, v, d, dye, 1, 1, float(finish));
    }
    void slab(float x, float y, float w, float d, float z0, float z1, float radius, unsigned color,
              Finish finish = Metal)
    {
        b.slab(x - w * .5f, x + w * .5f, -y - d * .5f, -y + d * .5f, z0, z1, radius, color, finish);
    }
    void light(float x, float y, float width, float depth, float z)
    {
        m.quad(f.at(x - width * .5f, y - depth * .5f, z), f.at(x + width * .5f, y - depth * .5f, z),
               f.at(x + width * .5f, y + depth * .5f, z), f.at(x - width * .5f, y + depth * .5f, z), 0xffe9c2,
               1, 1, -5);
    }
    void endSign(float x, float y, float width, float z, float h, unsigned pattern, int dir)
    {
        auto l = f.at(x, y + dir * width * .5f, z);
        auto r = f.at(x, y - dir * width * .5f, z);
        signs.print(l, r, h, StreetType::Stop, pattern, place.id * 256u + 91);
    }
    void print(float x, float y, float width, float z, float h, unsigned pattern, int dir)
    {
        signs.print(f.at(x - dir * width * .5f, y, z), f.at(x + dir * width * .5f, y, z), h, StreetType::Stop,
                    pattern, place.id * 256u + 91);
    }
    // Continuous folded shell. A shallow crown at the front drains into a
    // curled aluminium gutter which doubles as the rear head restraint.
    static float rise(float s)
    {
        float t = std::max(0.f, (s - .68f) / .32f);
        return 3.155f + .264f * std::sin(s * 3.14159265f) - .668f * t * t;
    }
    void wing(float x0, float x1, float thick, float below, unsigned shell, unsigned lining, Finish finish)
    {
        auto step = [&](float t, float x, float z) {
            float y = .74f + 3.42f * t;
            return f.at(x, y, rise(t) + z - below);
        };
        for (int i = 0; i < 22; i++)
        {
            float a = i / 22.f, c = (i + 1) / 22.f;
            auto l = step(a, x0, 0), r = step(a, x1, 0), v = step(c, x1, 0), d = step(c, x0, 0);
            auto ll = step(a, x0, thick), rr = step(a, x1, thick), vv = step(c, x1, thick),
                 dd = step(c, x0, thick);
            face(l, r, v, d, lining, finish);
            face(dd, vv, rr, ll, shell);
            face(ll, l, d, dd, shell);
            face(r, rr, vv, v, shell);
            if (!i)
                face(ll, rr, r, l, shell);
            if (i == 21)
                face(d, v, vv, dd, shell);
        }
    }
    void canopy()
    {
        wing(-3.78f, 3.78f, .125f, 0, blue, cream, Enamel);
        for (float v : {-3.8f, 3.8f})
            wing(v - .03f, v + .03f, .18f, .027f, silver, ink, Metal);
        for (int i = 0; i < 21; i++)
        {
            float v = -3.62f + .362f * i;
            wing(v - .025f, v + .025f, .045f, .044f, bronze, (i % 2) ? bronze : ink, Metal);
        }
        // Vertical fins and an open middle make the shelter readable
        // from the shop side without screening the approaching bus.
        for (float x : {-3.52f, -1.91f, .77f, 3.48f})
        {
            slab(x, 3.81f, .124f, .172f, -.39f, 3.02f, .041f, steel);
            slab(x, 3.81f, .202f, .25f, -.35f, .245f, .043f, ink);
            slab(x, 3.81f, .177f, .21f, .245f, .306f, .022f, bronze);
            slab(x, 3.72f, .041f, .022f, .385f, 2.433f, .01f, cream, Enamel);
            block(x, 3.81f, .19f, .26f);
        }
        tile.bulbs.push_back(f.at(.25f, 2.44f, 3.08f));
        for (float y : {1.46f, 2.66f})
        {
            float z = rise((y - .74f) / 3.42f) - .124f;
            slab(0, y, 7.302f, .122f, z, z + .081f, .052f, ink);
            light(0, y, 7.181f, .075f, z - .005f);
        }
        // Long station blade, readable from across either carriageway.
        slab(0, .826f, 3.651f, .182f, 2.416f, 3.148f, .069f, ink);
        slab(0, 4.054f, 3.651f, .183f, 2.354f, 3.091f, .068f, ink);
        print(0, .727f, 3.52f, 2.465f, .637f, place.id, -1);
        print(0, 4.153f, 3.52f, 2.402f, .637f, place.id, 1);
        for (float x : {-1.41f, 1.41f})
            f.sleeve(m, x - .04f, x + .04f, .769f, .851f, 3.127f, 3.228f, silver);
        for (int dir : {-1, 1})
        {
            float end = dir * 3.58f;
            slab(end, 1.82f, .132f, 1.452f, 2.435f, 3.19f, .042f, ink);
            endSign(end + .073f * dir, 1.82f, 1.374f, 2.476f, .668f, 16 + (dir == 1), dir);
            endSign(end - .073f * dir, 1.82f, 1.374f, 2.476f, .668f, place.id % 4 == 1 ? 23 : 22, -dir);
            light(end, 1.82f, .076f, 1.264f, 2.43f);
            f.sleeve(m, end - .039f, end + .039f, 1.33f, 1.386f, 3.157f, 3.323f, steel);
            f.sleeve(m, end - .039f, end + .039f, 2.241f, 2.305f, 3.157f, 3.419f, steel);
        }
    }
    void seats()
    {
        for (int i = 0; i <= 20; ++i)
        {
            float x = -1.747f + .117f * i;
            f.sleeve(m, x - .026f, x + .026f, 3.781f, 3.872f, .247f, 2.73f, i % 3 ? 0x9c6035 : 0xab713e,
                     Timber);
        }
        for (float x : {-1.74f, .56f})
        {
            slab(x, 3.318f, .103f, .476f, -.36f, .415f, .04f, steel);
            slab(x, 3.318f, .18f, .518f, -.31f, .123f, .048f, ink);
        }
        for (int i = 0; i < 6; i++)
        {
            slab(-.59f, 3.058f + .106f * i, 2.746f, .098f, .409f, .47f, .029f, i % 3 ? wood : 0x995a30, Timber);
            slab(-.59f, 3.608f + i * .022f, 2.746f, .071f, .512f + .09f * i, .592f + .09f * i, .027f,
                 i % 2 ? wood : 0xc18145, Timber);
        }
        for (int i = 0; i < 4; i++)
        {
            float x = -1.927f + i * .885f;
            slab(x, 3.41f, .065f, .135f, .449f, .702f, .027f, steel);
            slab(x, 3.31f, .071f, .473f, .692f, .731f, .03f, bronze);
        }
        block(-.59f, 3.39f, 2.808f, .778f);
        slab(-.59f, 3.097f, 2.445f, .159f, .344f, .412f, .029f, ink);
        light(-.59f, 3.097f, 2.31f, .105f, .336f);
        // Pull the small framed ad between two rails.
        for (float anchor : {-3.48f, -1.96f})
        {
            f.sleeve(m, anchor - .109f, anchor + .109f, 3.792f, 3.853f, .87f, .94f, bronze);
            f.sleeve(m, anchor - .109f, anchor + .109f, 3.792f, 3.853f, 1.32f, 1.39f, bronze);
        }
        slab(-2.711f, 3.843f, 1.433f, .169f, .737f, 1.524f, .062f, ink);
        print(-2.711f, 3.752f, 1.361f, .796f, .673f, place.id % 4 == 1 ? 23 : 22, -1);
        print(-2.711f, 3.934f, 1.361f, .796f, .673f, place.id % 4 == 1 ? 23 : 22, 1);
        block(-2.711f, 3.843f, 1.45f, .18f);
    }
    void console()
    {
        // Backlit neighbourhood map and the accessible request post.
        slab(2.107f, 3.839f, 2.49f, .185f, .592f, 2.478f, .065f, ink);
        for (int dir : {-1, 1})
            print(2.107f, 3.839f + dir * .103f, 2.398f, .64f, 1.784f, 8 + place.id, dir);
        block(2.107f, 3.839f, 2.49f, .19f);
        float x = Platform::callX, y = Platform::callY;
        block(x, y, .606f, .29f);
        slab(x, y, .609f, .315f, -.359f, .131f, .081f, steel);
        slab(x, y, .543f, .247f, .084f, 1.523f, .074f, blue);
        slab(x, y, .561f, .274f, 1.499f, 1.568f, .058f, bronze);
        slab(x, y, .886f, .233f, 1.13f, 1.594f, .07f, ink);
        for (int dir : {-1, 1})
        {
            float side = y + .131f * dir;
            print(x, side, .813f, 1.164f, .398f, place.terminal() ? 21 : 18, dir);
            f.sleeve(m, x - .168f, x + .168f, side - .021f, side + .021f, .783f, 1.078f, steel);
            f.sleeve(m, x - .109f, x + .109f, side - .035f, side + .035f, .828f, 1.038f, bronze, Enamel);
            for (float v : {-.053f, 0.f, .053f})
                f.sleeve(m, x + v - .007f, x + v + .007f, side - .044f, side + .044f, .884f, .98f, ink);
        }
        // Wheelchair manoeuvring strip and two fields of raised studs.
        for (float end : {-2.64f, 1.37f})
            for (int i = 0; i < 5; ++i)
                for (int j = 0; j < 4; ++j)
                {
                    float a = end + i * .139f, v = 1.37f + j * .139f;
                    auto p = f.at(a, v, 0);
                    float z = tile.sample(p.x, p.z) - f.origin.h + .057f;
                    f.sleeve(m, a - .066f, a + .066f, v - .066f, v + .066f, z - .049f, z, 0xd8a333, Stone);
                    for (float dx : {-.029f, .029f})
                        for (float dy : {-.029f, .029f})
                            f.sleeve(m, a + dx - .013f, a + dx + .013f, v + dy - .013f, v + dy + .013f, z,
                                     z + .008f, 0xf0c456, Enamel);
                }
    }
    void draw()
    {
        canopy();
        seats();
        console();
        auto base = uint32_t(m.vertices.size());
        for (auto& v : local.vertices)
        {
            v.p = f.at(v.p.x, v.p.z, v.p.h);
            m.vertices.push_back(v);
        }
        for (auto i : local.indices)
            m.indices.push_back(base + i);
    }
};
} // namespace Detail

inline void install(Tile& t, StreetType::Collection& signs)
{
    for (const auto& s : stops)
        if (t.key == s.tile())
            Detail::Works(t, s, signs).draw();
}
} // namespace Metro::RiverStops
