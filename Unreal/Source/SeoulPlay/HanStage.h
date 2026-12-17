#pragma once
#include "StreetType.h"

// Handrails and walking surfaces use the same parametric rail as the
// walker. The theatre and both approaches are outside the road deck.
namespace Metro::HanStage
{
namespace Design
{
using namespace Furniture;
constexpr unsigned midnight = 0x1a2a30, ink = 0x293b42, steel = 0x6d8284, bone = 0xd5d1ba, sand = 0xb1a88b,
                   jade = 0x277473, brass = 0xc39354, copper = 0x96523a, oak = 0xae7450, bark = 0x674135,
                   lamp = 0xffddab, pearl = 0x98ecde;
constexpr double pi = 3.141592653589793;
struct Site
{
    Tile& tile;
    StreetType::Collection& signs;
    Mesh mesh;
    Builder b{mesh, {}};
    Site(Tile& block, StreetType::Collection& catalog) : tile(block), signs(catalog) {}

    Point at(double x, double y, double z = 0.) const { return b.at(float(x), float(y), float(z)); }
    Point world(Point p) const
    {
        auto q = place(p.x, -p.z);
        return {float(q.x - tile.east), float(-q.y - tile.south), float(p.h + height(p.x, -p.z))};
    }
    void face(Point a, Point c, Point d, Point e, unsigned dye, int surface = Metal)
    {
        mesh.quad(a, c, d, e, dye, 1, 1, float(surface));
    }
    void trim(Pos a, Pos c, double bottom, double top, unsigned dye, int surface = Metal)
    {
        face(at(a.x, a.y, bottom), at(c.x, c.y, bottom), at(c.x, c.y, top), at(a.x, a.y, top), dye, surface);
    }
    // Sweep a rectangular section between two posts. Width is in the
    // horizontal plane; depth follows the bank at the foot of the ramp.
    void beam(Pos a, Pos c, double w, double h0, double h1, double depth, unsigned dye = ink,
              int surface = Metal, bool caps = false)
    {
        Pos delta = c - a;
        auto side = Pos{-delta.y, delta.x} * (w * .5 / std::max(.0001, delta.length()));
        auto corners = [&](Pos p, double h) {
            return std::array<Point, 4>{at(p.x + side.x, p.y + side.y, h), at(p.x - side.x, p.y - side.y, h),
                                        at(p.x - side.x, p.y - side.y, h - depth),
                                        at(p.x + side.x, p.y + side.y, h - depth)};
        };
        auto s = corners(a, h0), t = corners(c, h1);
        for (int i = 0; i < 4; i++)
        {
            int j = (i + 1) % 4;
            face(s[i], s[j], t[j], t[i], dye, surface);
        }
        if (caps)
        {
            face(s[3], s[2], s[1], s[0], dye, surface);
            face(t[0], t[1], t[2], t[3], dye, surface);
        }
    }
    void block(Pos p, double w, double d, double lo, double hi, unsigned dye, int surface = Metal)
    {
        beam(p - Pos{w * .5, 0}, p + Pos{w * .5, 0}, d, hi, hi, hi - lo, dye, surface, true);
    }
    void boundary(Pos a, Pos c, double width)
    {
        auto p = place(a), q = place(c), d = q - p;
        double extent = d.length();
        auto center = (a + c) * .5;
        tile.barriers.push_back(
            {(p + q) * .5, d * (1. / extent), extent * .5 + .026, width * .5, height(center.x, center.y)});
    }
    void post(Pos p, double across = 0.)
    {
        block(p, .122, .132, .066, 1.068, ink);
        block(p, .18, .18, .087, .168, steel);
        block(p, .162, .168, .991, 1.069, brass);
        if (across)
            trim(p + Pos{-.029, across * .067}, p + Pos{.029, across * .067}, .231, .464, lamp, -8);
    }
    void fence(Pos a, Pos c, double side)
    {
        // Laminated top rail, recessed light, stainless tension cables.
        beam(a, c, .147, 1.145, 1.145, .085, oak, Timber, true);
        beam(a, c, .099, 1.065, 1.065, .042, midnight);
        trim(a, c, 1.01, 1.033, lamp, -8);
        beam(a, c, .146, .118, .118, .124, ink);
        for (int row = 0; row < 5; ++row)
        {
            double v = .271 + row * .151;
            trim(a, c, v, v + .014, steel);
        }
        post(a, side);
        if ((c - a).length() > 2.66)
            post((a + c) * .5, side);
        boundary(a, c, .157);
    }
    void span(double x)
    {
        if (tileOf(place(x + 1., spine(x + 1.))) != tile.key)
            return;
        for (int j = 0; j < 2; j++)
        {
            double t = x + j, s = t + 1.;
            double l = rim(t, -1), r = rim(t, 1), u = rim(s, -1), v = rim(s, 1);
            face(at(t, l, -.48), at(t, r, -.48), at(s, v, -.48), at(s, u, -.48), midnight);
            auto strip = [&](double y0, double y1, double a, double c, double z, unsigned tone, int finish) {
                face(at(t, y0 + a, z), at(s, y1 + a, z), at(s, y1 + c, z), at(t, y0 + c, z), tone, finish);
            };
            // Perpendicular timber boards over a steel tray and a tactile
            // brass line. The transverse grain runs right to the outside edge.
            face(at(t, l, -.012), at(s, u, -.012), at(s, v, -.012), at(t, r, -.012), ink);
            for (int n = 0; n < 5; n++)
            {
                double a = t + n * .2, c = a + .195;
                unsigned timber = 0x99684c + unsigned((int(a * 6 + 1980) * 31 + n * 7) % 16) * 0x010101u;
                face(at(a, rim(a, -1)), at(c, rim(c, -1)), at(c, rim(c, 1)), at(a, rim(a, 1)), timber, Timber);
            }
            strip(l, u, 0, .411, .009, steel, Stone);
            strip(l, u, .411, .465, .011, brass, Metal);
            strip(l, u, 1.07, 1.51, .008, sand, Stone);
            for (int i = 0; i < 4; i++)
                strip(l, u, 1.116 + .098 * i, 1.16 + .098 * i, .014, brass, Metal);
            strip(r, v, -.414, -.039, .009, steel, Stone);
            strip(r, v, -.47, -.416, .011, brass, Metal);
            for (int side : {-1, 1})
            {
                Pos a{t, rim(t, side)}, c{s, rim(s, side)};
                trim(a, c, -.52, .05, ink);
                trim(a + Pos{0, side * .005}, c + Pos{0, side * .005}, -.146, -.09, pearl, -8);
            }
        }
        for (int side : {-1, 1})
        {
            auto limit = [&](double t) { return Pos{t, rim(t, side) - side * .118}; };
            bool turn = x >= -30 && x < 30;
            if (turn)
            {
                fence(limit(x), limit(x + 1), -side);
                fence(limit(x + 1), limit(x + 2), -side);
            }
            else
                fence(limit(x), limit(x + 2), -side);
        }
    }
    void footing(double x)
    {
        // Inverted-Y supports rise out of the water every 20 metres.
        double y = spine(x);
        if (tileOf(place(x, y)) != tile.key)
            return;
        bool stageLeg = x > -27. && x < 29.;
        double bottom = 3.2 - height(x, y) - .5;
        auto column = [&](double v, double wide) {
            double u = bottom;
            auto pier = [&](double rise, double r0, double r1, unsigned tint) {
                b.ring(float(x), float(v), float(u), float(u + rise), float(r0), float(r1), tint, Metal, 16);
                u += rise;
            };
            pier(1.37, 1.55, 1.55, midnight);
            pier(.18, 1.55, 1.286, brass);
            pier(.38, 1.286, 1.003, ink);
            pier(-2.919 - u, 1.003, .844, steel);
            pier(.279, .863, .98, bone);
            for (int side : {-1, 1})
            {
                beam({x, v}, {x, v + side * wide}, .922, -1.821, -.523, .977, bone);
                beam({x, v}, {x, v + side * wide * .89}, 1.01, -2.668, -1.292, .186, brass);
            }
        };
        double back = rim(x, 1);
        if (stageLeg && back > y + 8.)
        {
            column(y + 2.45, 4.635);
            column(back - 4.88, 4.381);
        }
        else
            column(y, 2.63);
        beam({x, y - 2.874}, {x, back - .124}, 1.496, -.39, -.39, .441, ink, Metal, true);
    }
    void path()
    {
        for (int x = int(start); x < int(end); x += 2)
            span(x);
        for (int x = -302; x < 30; x += 20)
            footing(x);
        if (tile.key == stage)
        {
            for (int i = 0; i < 4; i++)
            {
                Pos p{end - .085, -2.882 + i * 1.441};
                fence(p, p + Pos{0, 1.441}, 0.);
            }
            trim({end, -3.}, {end, 3.}, -.488, .037, ink);
        }
    }
    // The two halves are swept like the wings of a crane. Parameter u
    // measures half-span, v travels upwards from the street to the river.
    Point feather(double u, double v, double drop = 0.)
    {
        double bend = u * u;
        double x = 15. * u * (1. - .081 * std::cos(pi * v));
        double y = 1.16 + 3.14 * bend + (10.78 - 3.9 * bend) * v;
        double z = 5.50 + 1.56 * std::sin(pi * v) - 1.34 * std::sin(std::abs(u) * pi) + 2.11 * bend +
                   1.42 * v * v * bend;
        return at(x, y, z - drop);
    }
    void canopy()
    {
        constexpr int bays = 96, panels = 16;
        for (int i = -bays / 2; i < bays / 2; ++i)
        {
            double left = 2. * i / bays, right = 2. * (i + 1) / bays;
            unsigned walnut = ((i + 48) * 43) % 13 * 0x020101u + 0x935335;
            unsigned tileColor = unsigned((i + 48) * 7 % 16) * 0x010101u + 0x355362;
            for (int j = 0; j < panels; ++j)
            {
                double v = double(j) / panels, w = double(j + 1) / panels;
                auto cell = [&](double a, double c, double t, double h, unsigned dye, int surface) {
                    face(feather(a, v, t), feather(c, v, h), feather(c, w, h), feather(a, w, t), dye, surface);
                };
                // Standing-seam photovoltaic roof above an insulated liner.
                cell(left, right, 0., 0., tileColor, Enamel);
                cell(right, left, .232, .232, midnight, Metal);
                if (!(i % 3))
                    cell(left, left + .0014, -.017, -.017, steel, Metal);
                if (j == 0 || j == panels - 1)
                {
                    double edge = j ? w : v;
                    auto lip = [&](double a, double c, unsigned dye, int surface) {
                        face(feather(left, edge, a), feather(right, edge, a), feather(right, edge, c),
                             feather(left, edge, c), dye, surface);
                    };
                    lip(-.03, .065, bone, Metal);
                    lip(.065, .145, ink, Metal);
                    lip(.145, .181, lamp, -8);
                    lip(.181, .32, brass, Metal);
                }
                if (i == -bays / 2)
                    cell(left, left, .31, 0., bone, Enamel);
                if (i == bays / 2 - 1)
                    cell(right, right, 0., .31, bone, Enamel);
                // Taper the underside. Longitudinal brass strips inside
                // every fourth rib carry the light along the actual bend.
                double a = left + .0034, c = right - .0034;
                double depth = .371 + .219 * std::sin(v * pi);
                double farDepth = .371 + .219 * std::sin(w * pi);
                auto soffit = [&](double lo, double hi, unsigned dye, int surface) {
                    face(feather(lo, v, depth), feather(hi, v, depth), feather(hi, w, farDepth),
                         feather(lo, w, farDepth), dye, surface);
                };
                auto web = [&](double u) {
                    face(feather(u, v, .225), feather(u, v, depth), feather(u, w, farDepth),
                         feather(u, w, .225), 0x71462e, Timber);
                };
                web(a);
                web(c);
                if ((i + 49) % 4 == 0)
                {
                    soffit(a, a + .005, walnut, Timber);
                    soffit(a + .005, c - .005, lamp, -8);
                    soffit(c - .005, c, walnut, Timber);
                }
                else
                    soffit(a, c, walnut, Timber);
                if (!j || j == panels - 1)
                {
                    double edge = j ? w : v;
                    face(feather(a, edge, .311), feather(c, edge, .311), feather(c, edge, .371),
                         feather(a, edge, .371), walnut, Timber);
                }
            }
        }
        for (double side : {-1., 1.})
            for (double y : {4.37, 9.23})
            {
                Pos base{side * 6.58, y};
                block(base, 1.05, .92, .0, .466, midnight);
                block(base, .867, .712, .46, .658, brass);
                block(base, .641, .567, .611, 2.84, ink);
                block(base, .67, .606, 2.6, 2.75, copper);
                // Three-way steel node and two braces under the wing.
                for (double u : {.092, .494, .841})
                {
                    Point tip = feather(side * u, y < 6. ? .238 : .744, .226);
                    Pos cap{tip.x, -tip.z};
                    beam(base, cap, .369, 2.86, tip.h, .354, bone, Enamel, true);
                    beam(base, cap, .292, 2.523, tip.h - .354, .071, brass, Metal, true);
                }
                boundary(base - Pos{0., .427}, base + Pos{0., .427}, 1.13);
            }
    }
    void island(double side)
    {
        // Salt-tolerant grasses and a sheltered bench between the V
        // columns. The inner slats look into the performance area.
        float x = float(6.58 * side);
        b.slab(x - .851f, x + .851f, 4.56f, 9.01f, .013f, .18f, .328f, midnight);
        b.slab(x - .813f, x + .813f, 4.65f, 8.92f, .18f, .658f, .338f, bone, Stone);
        b.slab(x - .847f, x + .847f, 4.68f, 8.89f, .639f, .697f, .351f, brass);
        b.slab(x - .789f, x + .789f, 4.72f, 8.85f, .684f, .72f, .272f, 0x31221d, Stone);
        for (double s : {-1., 1.})
        {
            for (int i = 0; i < 6; i++)
            {
                float middle = x + float(s) * (.859f + .082f * i);
                b.slab(middle - .036f, middle + .036f, 4.654f, 8.927f, .416f, .465f, .021f,
                       oak + (i % 3) * 0x060503, Timber);
            }
            double cx = x + 1.09 * s;
            for (double t : {4.97, 6.79, 8.61})
            {
                block({cx, t}, .415, .112, .018, .42, ink);
                block({cx, t}, .481, .17, .283, .317, brass);
            }
            trim({x + 1.278 * s, 4.74}, {x + 1.278 * s, 8.85}, .365, .389, lamp, -8);
        }
        boundary({x, 4.659}, {x, 8.913}, 2.71);
        uint32_t state = side < 0 ? 7768u : 98765u;
        auto roll = [&]() {
            state = state * 1664525u + 1013904223u;
            return double(state >> 8) / 16777216.;
        };
        for (int i = 0; i < 186; i++)
        {
            double theta = roll() * pi * 2.;
            double ht = .306 + .481 * roll();
            double reach = .145 + .26 * roll();
            Pos startPoint{x + (roll() - .5) * 1.264, 5.067 + 3.437 * roll()};
            for (int j = 0; j < 4; ++j)
            {
                double angle = theta + j * 2.395;
                Pos forward{std::cos(angle), std::sin(angle)};
                Pos across{-forward.y, forward.x};
                unsigned tint = j == 0 && i % 4 == 0 ? 0xb05139u
                                : j == 1             ? 0x838043u
                                : j == 2             ? 0x4f793au
                                                     : 0x2c604du;
                auto leaf = [&](double t, double edge) {
                    double width = (.021 + .013 * j) * (1. - .98 * std::pow(t, 2.5));
                    Pos p = startPoint + forward * (reach * t * t) + across * (edge * width);
                    return at(p.x, p.y, .688 + ht * (t - .163 * j * t * t * t));
                };
                for (int k = 0; k < 4; ++k)
                {
                    double lo = k * .25, hi = lo + .25;
                    face(leaf(lo, -1.), leaf(lo, 1.), leaf(hi, 1.), leaf(hi, -1.), tint, Foliage);
                }
            }
            if (!(i % 3))
            {
                double z = .813 + ht + .471 * roll();
                Pos p = startPoint + Pos{std::cos(theta), std::sin(theta)} * .19;
                beam(startPoint, p, .007, .7, z, .009, 0x95a05e, Foliage);
                Pos tip = p + (p - startPoint) * .59;
                for (double a : {0., 1.571})
                {
                    auto silk = [&](double t, double sign) {
                        Pos q = p + (tip - p) * (t * t) +
                                Pos{std::cos(a), std::sin(a)} * (sign * (.002 + .031 * std::sin(pi * t)));
                        return at(q.x, q.y, z + .217 * t);
                    };
                    for (int k = 0; k < 4; ++k)
                    {
                        double lo = k * .25, hi = lo + .25;
                        face(silk(lo, -1.), silk(lo, 1.), silk(hi, 1.), silk(hi, -1.),
                             side < 0 ? 0xd9947c : 0xe6cdab, Foliage);
                    }
                }
            }
        }
    }
    // Custom channel letters, read looking down the pier from either
    // side. Each stroke has a metal return, and its own inset lens.
    void letters(double direction)
    {
        double dx = -14.86;
        auto mark = [&](int slot, double x, double y, double w, double h) {
            double horizontal = (slot + .5 + (slot > 1 ? .24 : .0) - 3.12) * .697 + (x + w * .5 - 5.) * .064;
            Pos p{dx - direction * .128, 1.18 - direction * horizontal};
            double z = 3.64 - (y + h) * .061;
            block(p, .085, w * .064 + .011, z - .005, z + .061 * h + .005, brass);
            p.x -= direction * .045;
            trim(p - Pos{0, w * .032}, p + Pos{0, w * .032}, z, z + .061 * h, slot < 2 ? pearl : lamp, -8);
        };
        auto circle = [&](int slot, double x, double y, double r) {
            for (int i = 0; i < 28; ++i)
            {
                double a = pi * 2 * i / 28, c = pi * 2 * (i + 1) / 28;
                auto xy = [&](double u, double v, double d) {
                    double horizontal =
                        (slot + .5 + (slot > 1 ? .24 : .0) - 3.12) * .697 + (x + v * std::cos(u) - 5.) * .064;
                    return at(dx - direction * d, 1.18 - direction * horizontal,
                              3.64 - (y + v * std::sin(u)) * .061);
                };
                face(xy(a, r - .51, .173), xy(c, r - .51, .173), xy(c, r + .51, .173), xy(a, r + .51, .173),
                     slot < 2 ? pearl : lamp, -8);
                for (double k : {r - .55, r + .55})
                    face(xy(a, k, .112), xy(c, k, .112), xy(c, k, .173), xy(a, k, .173), brass, Metal);
            }
        };
        for (int i : {0, 1, 5})
        {
            mark(i, 7., .09, 1.12, 6.21);
            mark(i, 8., 2.52, 1.76, 1.01);
        }
        auto foot = [&](int i) {
            mark(i, 1.6, 6.85, 1.14, 3.07);
            mark(i, 2.74, 8.92, 5.7, 1.);
        };
        // 한 남
        mark(0, 1.65, .0, 3.51, .77);
        mark(0, .32, 1.34, 6.2, .88);
        circle(0, 3.42, 4.39, 1.586);
        foot(0);
        mark(1, .86, .41, 1.16, 5.07);
        mark(1, 2.02, 4.48, 4.38, 1.);
        mark(1, 1.73, 6.35, 6.4, .94);
        mark(1, 1.73, 7.29, 1.07, 1.73);
        mark(1, 7.06, 7.29, 1.07, 1.73);
        mark(1, 1.73, 9.02, 6.4, .93);
        // 수 변
        auto slash = [&](int slot, double a, double b0, double c, double d) {
            auto pt = [&](double x, double y, double pad) {
                double q = (slot + .5 + .24 - 3.12) * .697 + (x - 5.) * .064;
                return at(dx - direction * .173, 1.18 - direction * q, 3.64 - y * .061 + pad);
            };
            face(pt(a, b0, -.04), pt(c, d, -.04), pt(c, d, .04), pt(a, b0, .04), lamp, -8);
        };
        slash(2, 5., .84, .81, 4.63);
        slash(2, 5., .84, 9.19, 4.63);
        mark(2, 4.43, 0., 1.14, .99);
        mark(2, .26, 5.97, 9.48, 1.08);
        mark(2, 4.42, 7.05, 1.16, 2.95);
        for (double k : {.65, 4.34})
            mark(3, k, .44, 1.08, 5.37);
        mark(3, 1.73, 2.26, 2.61, .91);
        mark(3, 1.73, 4.88, 2.61, .93);
        mark(3, 7.93, .05, 1.08, 6.72);
        for (double k : {1.3, 3.68})
            mark(3, 5.96, k, 2., .84);
        foot(3);
        // 극 장
        for (double k : {.38, 6.39})
        {
            mark(4, 1.21, k, 7.47, .99);
            mark(4, 7.56, k + .99, 1.12, 2.59);
        }
        mark(4, .29, 4.66, 9.42, 1.);
        mark(5, .52, .49, 5.94, 1.01);
        slash(5, 3.42, 1.72, .56, 5.51);
        slash(5, 3.42, 1.72, 6.12, 5.38);
        circle(5, 5.11, 8.11, 1.58);
    }
    void entrance()
    {
        double x = -14.86;
        Pos root{x, 4.036};
        block(root, .717, .872, .007, .524, ink);
        block(root, .514, .564, .476, 4.14, midnight);
        block(root, .548, .587, .795, .908, brass);
        block(root, .571, .667, 4.096, 4.216, brass);
        block({x, 1.255}, .254, 5.41, 2.756, 3.965, ink, Enamel);
        block({x, 1.255}, .38, 5.484, 3.906, 4.038, brass);
        block({x, 1.255}, .33, 5.486, 2.693, 2.819, midnight);
        face(at(x - .055, -1.4, 2.689), at(x + .055, -1.4, 2.689), at(x + .055, 3.72, 2.689),
             at(x - .055, 3.72, 2.689), lamp, -8);
        for (double v : {.17, -.17})
            trim({x + v, 3.73}, {x + v, 3.751}, 1.06, 2.584, pearl, -8);
        boundary(root - Pos{0, .44}, root + Pos{0, .44}, .77);
        letters(1.);
        letters(-1.);
    }
    // A brass compass with a glazed face on a turned aluminium column.
    // Place the rim below the skyline, including from the wheelchair bay.
    void reader(double x, int number)
    {
        constexpr float y = 17.62f;
        float cx = float(x);
        double p = x;
        auto wheel = [&](float z0, float z1, float r0, float r1, unsigned tint, Finish material = Metal) {
            b.ring(cx, y, z0, z1, r0, r1, tint, material, 48);
        };
        wheel(.012f, .061f, .516f, .5f, steel);
        wheel(.061f, .098f, .5f, .413f, brass);
        wheel(.098f, .148f, .413f, .281f, ink);
        wheel(.148f, .866f, .281f, .178f, midnight, Enamel);
        wheel(.866f, .908f, .178f, .255f, brass);
        wheel(.908f, .973f, .255f, .396f, steel);
        wheel(.973f, 1.014f, .396f, .414f, ink);
        wheel(1.014f, 1.061f, .414f, .414f, oak, Timber);
        wheel(1.061f, 1.078f, .414f, .399f, brass);
        wheel(1.078f, 1.07f, .399f, .324f, ink);
        wheel(1.07f, 1.059f, .324f, .301f, brass);
        wheel(1.059f, 1.053f, .301f, .001f, midnight, Enamel);
        boundary({x - .214, y}, {x + .214, y}, .812);
        for (int j = 0; j < 3; ++j)
        {
            auto v = [&](double theta, double h) {
                double radius = .284 - (h - .148) * .143;
                return at(p + radius * std::cos(theta), y + radius * std::sin(theta), h);
            };
            double a = j * pi * 2. / 3. - pi / 2;
            face(v(a - .061, .189), v(a + .061, .189), v(a + .061, .83), v(a - .061, .83), pearl, -8);
        }
        for (int j = 0; j < 72; j++)
        {
            auto v = [&](double theta, double r, double z) {
                return at(x + r * std::cos(theta), y + r * std::sin(theta), z);
            };
            double a = j * pi / 36, c = a + pi / 36, startRow = j % 3 == 0 ? .334 : .362;
            face(v(a, .414, 1.004), v(c, .414, 1.004), v(c, .414, 1.018), v(a, .414, 1.018), pearl, -8);
            face(v(a, startRow, 1.081), v(a + .012, startRow, 1.081), v(a + .012, .39, 1.081), v(a, .39, 1.081),
                 lamp, -8);
            // Recessed low light and a matching bronze inlay on the deck.
            face(v(a, 1.591, .008), v(c, 1.591, .008), v(c, 1.657, .008), v(a, 1.657, .008), brass, Metal);
            if (j % 3)
                face(v(a, 1.48, .009), v(c, 1.48, .009), v(c, 1.525, .009), v(a, 1.525, .009), lamp, -8);
        }
        for (int k = 0; k < number; ++k)
        {
            double dx = (k - .5 * (number - 1)) * .099;
            face(at(x + dx - .02, y - .14, 1.067), at(x + dx + .02, y - .14, 1.067),
                 at(x + dx + .02, y + .14, 1.067), at(x + dx - .02, y + .14, 1.067), lamp, -8);
        }
    }
    void theatre()
    {
        canopy();
        entrance();
        for (auto s : {-1., 1.})
            island(s);
        for (int i = 0; i < 3; i++)
            reader((i - 1.) * 8., i + 1);
    }
    void assemble()
    {
        tile.promenade = true;
        path();
        if (tile.key == stage)
            theatre();
        auto& shell = tile.meshes[Solid];
        auto first = uint32_t(shell.vertices.size());
        shell.vertices.reserve(shell.vertices.size() + mesh.vertices.size());
        for (auto v : mesh.vertices)
        {
            v.p = world(v.p);
            shell.vertices.push_back(v);
        }
        shell.indices.reserve(shell.indices.size() + mesh.indices.size());
        for (auto i : mesh.indices)
            shell.indices.push_back(first + i);
    }
};
} // namespace Design

inline void install(Tile& tile, StreetType::Collection& signs)
{
    if ((tile.key == stage || tile.key == shore) && !tile.promenade)
        Design::Site(tile, signs).assemble();
}
} // namespace Metro::HanStage
