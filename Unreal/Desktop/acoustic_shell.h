#pragma once
#include "gl.h"
#include "resonance.h"

// Acoustic shell, built in local east, south, up metres. Sweep each rail
// around its actual centreline so the whole silhouette survives reflection.
namespace AcousticShell
{
enum Surface
{
    Slate,
    Brass,
    Patina,
    Cedar,
    Gold,
    Blue,
    Porcelain,
    Velvet,
    Grille,
    Scale,
    Milk,
    Transducer,
    Needle,
    Panel,
    Projector
};
constexpr unsigned brass = 0xc99858, light = 0xffddb0, green = 0x317278, cool = 0x91ebe9, black = 0x182433,
                   dark = 0x363641, wood = 0xb26c3c, foil = 0xeac08a;
constexpr double Tau = 6.283185307179586;
inline V radial(double a)
{
    return {std::sin(a), -std::cos(a), 0};
}
inline Point p(V x)
{
    return {float(x.x), float(x.y), float(x.z)};
}
struct Forge
{
    Mesh& mesh;
    void quad(V a, V b, V c, V d, Surface s, unsigned rgb, float key = 0)
    {
        // Store metric coordinates in XYZ, the material and index in U,
        // then leave the V component free for the arch and panel textures.
        mesh.quad(p(a), p(b), p(c), p(d), rgb, .25f, 1, float(s) * 16.f + key);
    }
    template <class F>
    void sweep(F knot, int count, double width, double depth, Surface s, unsigned rgb, float key = 0)
    {
        auto loop = [&](int i) {
            V c = knot(double(i) / count), dir = knot((i + .005) / count) - knot((i - .005) / count);
            V a = Up.cross(dir).norm();
            if (a.dot(a) < .5)
                a = {1, 0, 0};
            V b = dir.cross(a).norm() * (depth * .5);
            a = a * (width * .5);
            return std::array<V, 4>{c + a + b, c - a + b, c - a - b, c + a - b};
        };
        auto prev = loop(0);
        for (int j = 1; j <= count; ++j)
        {
            auto next = loop(j);
            for (int k = 0; k < 4; k++)
            {
                int l = (k + 1) % 4;
                quad(prev[k], prev[l], next[l], next[k], s, rgb, key);
            }
            if (j == 1 && (knot(0) - knot(1)).dot(knot(0) - knot(1)) > .000001)
                quad(prev[0], prev[1], prev[2], prev[3], s, rgb, key);
            if (j == count && (knot(0) - knot(1)).dot(knot(0) - knot(1)) > .000001)
                quad(next[3], next[2], next[1], next[0], s, rgb, key);
            prev = next;
        }
    }
    void beam(V a, V b, double width, double depth, Surface s, unsigned rgb, float key = 0)
    {
        sweep([&](double u) { return a + (b - a) * u; }, 1, width, depth, s, rgb, key);
    }
    void ring(V centre, double r, double w, double depth, Surface s, unsigned rgb, int n = 160, float key = 0)
    {
        sweep([&](double u) { return centre + radial(Tau * u) * r; }, n, w, depth, s, rgb, key);
    }
    // Turn a section from its radius and height into a continuous surface.
    void lathe(V centre, double r0, double r1, double z0, double z1, Surface s, unsigned rgb, int n = 84,
               float key = 0)
    {
        auto start = radial(0);
        for (int j = 1; j <= n; j++)
        {
            auto end = radial(Tau * j / n);
            quad(centre + start * r0 + Up * z0, centre + end * r0 + Up * z0, centre + end * r1 + Up * z1,
                 centre + start * r1 + Up * z1, s, rgb, key);
            start = end;
        }
    }
};

inline void turntable(Forge f, V p, int id)
{
    // An enamel horn above a suspended magnetic turntable, with a circular
    // scale around the foot and a cut brass twelve-tone rim.
    unsigned dye[] = {0xac5251, 0x196669, 0xf2b869};
    unsigned paint = dye[id];
    auto circle = [&](double r, double h, double w, double d, Surface s, unsigned tint) {
        f.ring(p + Up * h, r, w, d, s, tint, 64, float(id));
    };
    circle(.61, .01, .062, .02, Patina, black);
    circle(.546, .022, .018, .014, Brass, foil);
    circle(.642, .009, .013, .014, Transducer, paint);
    f.lathe(p, .478, .416, 0, .068, Patina, dark);
    circle(.418, .082, .022, .029, Brass, brass);
    circle(.352, .101, .044, .026, Gold, light);
    constexpr int steps = 16;
    auto r = [](double u) { return .14 + .21 * std::pow(std::abs(2. * u - 1.), 2.7); };
    auto z = [](double u) { return .104 + .742 * u; };
    for (int i = 0; i < steps; i++)
    {
        double a = double(i) / steps, b = double(i + 1) / steps;
        f.lathe(p, r(a), r(b), z(a), z(b), Patina, green, 48);
    }
    for (int j = 0; j < 28; j++)
    {
        double phase = j * Tau / 28;
        f.sweep([&](double u) { return p + radial(phase + u * .531) * (r(u) + .012) + Up * z(u); }, steps, .025,
                .023, j % 7 == 0 ? Gold : Brass, j % 7 == 0 ? light : brass);
    }
    f.lathe(p, .37, .537, .818, .91, Brass, brass);
    circle(.534, .945, .036, .069, Patina, black);
    circle(.55, .925, .01, .024, Transducer, paint);
    circle(.549, .976, .018, .018, Brass, foil);
    f.lathe(p, .538, .01, .977, .977, Grille, black, 72, float(id));
    for (int i = 0; i < 48; i++)
    {
        auto u = radial(i * Tau / 48);
        f.beam(p + Up * .979 + u * (i % 4 == 0 ? .405 : .45), p + Up * .979 + u * .501,
               i % 4 == 0 ? .013 : .008, .006, i % 4 == 0 ? Milk : Brass, i % 4 == 0 ? light : brass);
    }
    for (double r0 : {.362, .388, .12})
        circle(r0, .985, .009, .014, Brass, foil);
    circle(.294, .994, .015, .014, Transducer, paint);
    f.lathe(p, .125, .015, .985, 1.042, Porcelain, paint, 48);
    // A retractable crown of tuned brass pins around the listening plate.
    for (int j = 0; j < 72; j++)
    {
        double a = j * Tau / 72.;
        V root = p + radial(a) * .325 + Up * .982;
        V end = root + Up * (.06 + .126 * (.5 + .5 * std::sin(a * 5 + .716 * id)));
        f.beam(root, end, .012, .016, Needle, foil, float(id));
    }
}
inline void terrace(Forge f)
{
    // Body of the raised floor and its acoustic isolation joint.
    f.lathe({}, 6.42, 6.42, -1.7, -.021, Patina, black, 192);
    f.ring(Up * .055, 6.29, .148, .178, Brass, brass);
    f.ring(Up * .142, 6.25, .081, .047, Blue, cool);
    f.ring(Up * .254, 6.404, .27, .215, Patina, green);
    f.ring(Up * .383, 6.367, .326, .048, Brass, brass);
    f.ring(Up * 1.001, 6.38, .075, .054, Brass, brass);
    f.ring(Up * .969, 6.362, .028, .015, Gold, light);
    for (int i = 0; i < 48; ++i)
    {
        V q = radial(i * Tau / 48.);
        f.beam(q * 6.38 + Up * .31, q * 6.38 + Up * 1.03, .028, .035, Brass, brass);
        f.ring(q * 6.38 + Up * .39, .034, .022, .078, Patina, dark, 10);
    }
    for (int i = 0; i < 3; ++i)
        turntable(f, at(Resonance::head[i]), i);
}
inline void vault(Forge f)
{
    // Thin arches carry a roof oculus. The span directly in front of the
    // entrance stays clear from the handrail to the curved top light.
    for (int i = 0; i < 14; i++)
    {
        double a = .702 + (Tau - 1.404) * i / 13.;
        V q = radial(a), side = Up.cross(q);
        auto spine = [&](double u) {
            double t = u * 1.43;
            return q * (6.57 - .55 * std::pow(u, 3.)) + Up * (.29 + 5.86 * std::sin(t)) +
                   side * (.29 * u * std::sin(3. * a));
        };
        for (int j = -2; j <= 2; j++)
        {
            auto flute = [&](double u) {
                return spine(u) + q * (j == 0 ? -.036 : 0.) + side * (j * (.031 + .164 * std::pow(u, 5.)));
            };
            f.sweep(flute, 20, .024, .036, j == 0 ? Brass : Patina, j == 0 ? foil : green);
        }
        f.beam(q * 6.5 + Up * .4, q * 6.5 + Up * 1.87, .141, .118, Patina, black);
        f.beam(q * 6.416 + Up * .49, q * 6.416 + Up * 1.58, .037, .032, Gold, light);
    }
    for (int j = 0; j < 6; j++)
    {
        double r = 6.37 - .104 * j;
        auto cable = [&](double t) {
            return radial(Tau * t) * r + Up * (6.146 + .14 * std::sin(4. * Tau * t) + .084 * j);
        };
        f.sweep(cable, 184, .069, .068, j == 1 ? Gold : Brass, j == 1 ? light : brass);
    }
    // Segmented lattice of ribs and copper strings. The arch is open
    // above the listener so an animal swimming overhead remains visible.
    for (int j = 0; j < 88; j++)
    {
        double phase = Tau * j / 88;
        f.sweep(
            [&](double t) {
                return radial(phase + .061 * t) * (6.51 - 1.05 * t) +
                       Up * (5.83 + .14 * std::sin(phase * 4) + .68 * std::sin(t * 1.39));
            },
            7, .045, .055, j % 11 == 0 ? Gold : Cedar, j % 11 == 0 ? light : wood);
    }
    // Back wall of the lift. Half-round cedar screens and brass nosings
    // give a warm contrast to the blue water on the opposite side.
    for (int i = 0; i < 83; i++)
    {
        double a = Tau * .5 + (i - 41) * .01317;
        V q = radial(a);
        double r = 6.16 + .08 * std::sin(7. * a);
        double high = 4.54 + 1.19 * std::cos(3.57 * (a - Tau * .5));
        f.beam(q * 6.26 + Up * .07, q * 6.26 + Up * high, .145, .152, Velvet, black);
        f.beam(q * r + Up * .08, q * r + Up * high, .052, .065, i % 5 == 0 ? Brass : Cedar,
               i % 5 == 0 ? brass : wood);
        f.beam(q * r + Up * high, q * r + Up * (high + .051), .082, .081, Gold, light);
    }
    for (int side : {-1, 1})
    {
        double x = side * 1.36;
        f.beam({x, 5.81, 0}, {x, 5.81, 3.22}, .189, .199, Brass, brass);
        f.beam({x, 5.663, .08}, {x, 5.663, 3.06}, .072, .034, Gold, light);
        f.beam({x * .51, 5.827, 0}, {x * .51, 5.827, 3.05}, 1.35, .11, Patina, 0x135059);
        f.beam({x * .09, 5.743, .89}, {x * .09, 5.743, 1.85}, .038, .04, Brass, foil);
    }
    f.beam({-1.47, 5.775, 3.323}, {1.47, 5.775, 3.323}, .294, .768, Patina, black);
    f.quad({1.405, 5.618, 2.976}, {-1.405, 5.618, 2.976}, {-1.405, 5.618, 3.67}, {1.405, 5.618, 3.67}, Panel,
           light);
    f.beam({-1.46, 5.592, 2.974}, {1.46, 5.592, 2.974}, .024, .024, Gold, light);
}
inline Mesh build()
{
    Mesh m;
    Forge f{m};
    terrace(f);
    vault(f);
    return m;
}
inline Mesh pavement()
{
    Mesh m;
    Forge f{m};
    f.quad({-6.44, 6.44, 0}, {6.44, 6.44, 0}, {6.44, -6.44, 0}, {-6.44, -6.44, 0}, Slate, 0x20262c);
    return m;
}
} // namespace AcousticShell
