#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Folded aluminium brow with a floating wire rim. The construction is
// in millimetres relative to the fitted bridge, converted to metres for
// the same head matrix used by the flexible nose pads and the temples.
namespace SeoulCast::Optic
{
struct Point
{
    double x, y, z;
    Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
    Point operator*(double t) const { return {x * t, y * t, z * t}; }
    Point cross(Point b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    Point norm() const
    {
        double d = std::hypot(x, y, z);
        return *this * (1. / std::max(.0000001, d));
    }
};

enum Finish
{
    Carbon,
    Brass,
    Silver,
    Seal,
    Amber,
    Porcelain,
    Glass
};
struct Vertex
{
    float x, y, z, nx, ny, nz, u, v, finish;
};
struct Frame
{
    static constexpr double tau = 6.283185307179586;
    static constexpr int slices = 96;
    static constexpr double curvature = 97.4;
    std::vector<Vertex> mesh;
    int solid = 0;
    static Vertex emit(Point p, Point n, Finish f, double u = 0., double v = 0.)
    {
        return {float(p.x * .001), float(p.y * .001), float(p.z * .001), float(n.x), float(n.y),
                float(n.z),        float(u),          float(v),          float(f)};
    }
    void quad(Vertex a, Vertex b, Vertex c, Vertex d) { mesh.insert(mesh.end(), {a, b, c, c, d, a}); }
    static Point edge(double angle)
    {
        auto bend = [](double x, double exponent) { return std::copysign(std::pow(std::abs(x), exponent), x); };
        double s = std::sin(angle);
        double u = bend(std::cos(angle), .72) * 26.2 * (.986 + .059 * s);
        double v = bend(s, s > 0 ? .597 : .83) * 18.42 + u * .081 - .8;
        return {0, u, v};
    }
    static Point lens(Point uv, int sign)
    {
        double y = uv.y, z = uv.z;
        double offset = (y * y + .91 * z * z) * .5 / curvature;
        return {114.73 - offset - .089 * y, (33.5 + y) * sign, 34.5 + z};
    }
    static Point outward(Point uv, int sign)
    {
        return Point{1., sign * (uv.y / curvature + .089), .91 * uv.z / curvature}.norm();
    }
    // Section axes follow the tangent. Use a continuous reference normal
    // along each edge to keep the machined chamfer from twisting.
    template <class Line>
    void tube(int count, Line line, Point axis, double radius, double height, Finish f, int around = 8)
    {
        around = std::clamp(around, 3, 12);
        auto ring = [&](double t) {
            std::array<Vertex, 13> result{};
            Point p = line(t), T = (line(std::min(1., t + .00016)) - line(std::max(0., t - .00016))).norm();
            Point b = T.cross(axis).norm(), a = b.cross(T);
            for (int i = 0; i < around; i++)
            {
                double u = std::cos(i * tau / around), v = std::sin(i * tau / around);
                result[i] = emit(p + a * (radius * u) + b * (height * v),
                                 (a * (height * u) + b * (radius * v)).norm(), f);
            }
            result[around] = result[0];
            return result;
        };
        auto last = ring(0.);
        for (int j = 1; j <= count; j++)
        {
            auto next = ring(double(j) / count);
            for (int i = 0; i < around; i++)
                quad(last[i], last[i + 1], next[i + 1], next[i]);
            last = next;
        }
    }
    void bulb(Point p, Point radius, Finish f, int sides = 12)
    {
        auto vertex = [&](int i, int j) {
            double u = i * tau / sides, v = j * (tau / 16.);
            Point a = {std::cos(v) * std::cos(u), std::cos(v) * std::sin(u), std::sin(v)};
            Point normal = {a.x / radius.x, a.y / radius.y, a.z / radius.z};
            return emit(p + Point{a.x * radius.x, a.y * radius.y, a.z * radius.z}, normal.norm(), f);
        };
        for (int j = -4; j < 4; ++j)
            for (int i = 0; i < sides; i++)
            {
                Vertex a = vertex(i, j), b = vertex(i + 1, j), c = vertex(i + 1, j + 1), d = vertex(i, j + 1);
                if (j > -4)
                    mesh.insert(mesh.end(), {a, b, c});
                if (j < 3)
                    mesh.insert(mesh.end(), {a, c, d});
            }
    }
    void frame(int s)
    {
        auto rim = [s](double t) { return lens(edge(t * tau), s); };
        tube(slices, rim, {1, 0, 0}, 1.08, .686, Brass);
        tube(
            48, [&](double t) { return rim(.02 + t * .468) + Point{-.57, 0, .767}; }, {1, 0, 0}, 1.326, 1.16,
            Carbon);
        tube(
            42, [&](double t) { return rim(.042 + t * .414) + Point{.974, 0, .95}; }, {1, 0, 0}, .31, .245,
            Silver);
        // Lamb's foot pads and the bridge saddle.
        bulb({101., s * 9.28, 28.2}, {3.7, 1.32, 5.55}, Seal);
        tube(
            14,
            [=](double t) {
                return Point{113.56 - 12.56 * t, s * (7.63 + 1.65 * t - 1.46 * std::sin(tau * .5 * t)),
                             37.06 - 8.88 * t};
            },
            {0., 1., 0.}, .716, .716, Brass);
        bulb({100.42, 8.69 * s, 28.17}, {1.86, .814, 2.62}, Silver);
        // An inset amber channel, a dark collector and its folding pivot.
        auto arm = [=](double t) {
            return Point{108.61 - 116.4 * t, s * (60.3 + 20. * (1. - std::exp(-6.8 * t))),
                         39. + 2.35 * (1. - t) - 15. * std::pow(t, 11.)};
        };
        tube(46, arm, {0, 0, 1}, 1.81, 1.035, Carbon);
        tube(24, [&](double t) { return arm(.24 * t) + Point{0., .686 * s, 0.}; }, {0, 0, 1}, 3., 1.12, Silver);
        tube(
            28, [&](double t) { return arm(.22 * t) + Point{.24, 1.76 * s, 0.}; }, {0, 0, 1}, 1.26, .36,
            Carbon);
        tube(
            15, [&](double t) { return arm(.03 + .125 * t) + Point{.54, 2.02 * s, .0}; }, {0, 0, 1}, .42, .26,
            Amber);
        bulb({108.38, 60. * s, 41.41}, {1.83, 2.45, 2.91}, Brass);
        bulb({108.07, 60.5 * s, 41.55}, {2.39, 2.44, 1.49}, Carbon);
        bulb({110.46, 60.5 * s, 41.55}, {.37, 1.18, 1.12}, Porcelain);
        for (int i = 0; i < 3; i++)
            bulb(arm(.255 + i * .017) + Point{.16, s * 1.07, .0}, {.46, .18, 1.08}, Brass, 8);
    }

    void glass(int sign)
    {
        constexpr int rings = 10;
        auto vertex = [&](int i, int j) {
            auto uv = edge(tau * i / slices) * (double(j) / rings);
            return emit(lens(uv, sign), outward(uv, sign), Glass, uv.y / 26.2, uv.z / 18.42);
        };
        for (int j = 0; j < rings; j++)
            for (int i = 0; i < slices; i++)
            {
                auto a = vertex(i, j), b = vertex(i, j + 1), c = vertex(i + 1, j + 1), d = vertex(i + 1, j);
                mesh.insert(mesh.end(), {a, b, c});
                if (j)
                    mesh.insert(mesh.end(), {c, d, a});
            }
    }
    Frame()
    {
        mesh.reserve(64000);
        for (int s : {-1, 1})
            frame(s);
        auto brow = [](double t) {
            double a = 2. * t - 1.;
            return Point{116.45 - 2.94 * a * a, 7.98 * a, 42.43 - 2.21 * a * a};
        };
        tube(26, brow, {0, 0, 1}, 1.45, 1.04, Brass, 12);
        tube(
            24,
            [](double t) {
                double a = 2. * t - 1.;
                return Point{115.33 - 1.79 * a * a, 14.27 * a, 48.94 - .891 * a * a};
            },
            {0, 0, 1}, .77, .66, Carbon);
        for (int s : {-1, 1})
            bulb({114.21, 10.22 * s, 48.48}, {1.13, 2.18, 1.27}, Silver);
        solid = int(mesh.size());
        glass(-1);
        glass(1);
    }
};
} // namespace SeoulCast::Optic
