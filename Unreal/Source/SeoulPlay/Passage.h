#pragma once
#include "HanFlight.h"

// White-naped cranes on a circuit over the Han. The same position history
// drives the handheld observer, the street flock and the light exclusion.
namespace Metro::Passage
{
using HanFlight::Score;
using HanFlight::Vec;

inline double length(Vec a)
{
    return std::hypot(a.x, a.y, a.z);
}
inline Vec unit(Vec a)
{
    return a * (1. / std::max(1.e-8, length(a)));
}
inline Vec cross(Vec a, Vec b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double product(Vec a, Vec b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

constexpr double season = 62.4;
constexpr int family = 3;

// One family crosses low in front of the stage and turns above the
// channel. The young bird leaves the formation on the updraft.
inline Vec path(int bird, double time)
{
    double a = (time - 5. - (bird == 1 ? .74 : bird == 2 ? 1.91 : 0.)) * Score::tau / season;
    double c = std::cos(a), s = std::sin(a);
    double drift = bird == 0 ? 1. : bird == 1 ? -1. : .1;
    double gust = std::pow(.5 + .5 * std::cos(a * 2. - .54), 7.);
    double climb = std::sin(a * 3. + .57 * bird);
    double span = 133. + drift * 4.8;
    if (bird == 2)
        span += 10. * std::cos(3. * a + .08);
    Vec point{(146. + 3.2 * drift) * s, 201. - span * c, 42. - 10. * c + 1.57 * drift + 2.3 * climb};
    point.x += bird == 2 ? -5.33 * gust : 0.;
    point.y += bird == 1 ? 7.12 * gust : 0.;
    point.z += bird == 2 ? -9.6 * gust : bird == 1 ? 7.74 * gust : 0.;
    return point;
}

struct Bird
{
    Vec position, front, right, up;
    double beat, scale;
    bool young;
    Bird(int id, double t)
    {
        position = path(id, t);
        Vec delta = path(id, t + .02) - path(id, t - .02);
        front = unit(delta);
        Vec side = unit({-front.y, front.x, 0.});
        double tilt = -.128 + .092 * std::sin(Score::tau * t / season * 3. + id);
        right = side * std::cos(tilt) + cross(front, side) * std::sin(tilt);
        up = cross(front, right);
        young = id == 2;
        scale = young ? .841 : id == 1 ? .953 : 1.;
        beat = t * Score::tau * (young ? 116. : 98.) / season + id * 2.761;
        position.z += .024 * std::cos(beat + .41);
    }
    Vec frame(Vec p) const { return position + (front * p.x + right * p.y + up * p.z) * scale; }
    Vec ring() const { return frame({-.691, -.06, -.117}); }
    Vec wing(double s, double u) const
    {
        double phase = beat + .075 * s;
        double shoulder = .116 + .44 * std::cos(phase);
        double forearm = .02 + .629 * std::cos(phase - .719);
        double wrist = -.124 + .872 * std::cos(phase - 1.367);
        Vec edge{.173, .068 * s, .067};
        auto bone = [&](double length, double sweep, double angle) {
            double portion = std::clamp(u, 0., length);
            u -= length;
            edge = edge + Vec{sweep, s * std::cos(angle), std::sin(angle)} * portion;
        };
        bone(.324, -.37, shoulder);
        bone(.326, .425, forearm);
        bone(.43, -.286, wrist);
        return edge;
    }
};
struct Vertex
{
    float x, y, z, r, g, b, light, nx, ny, nz, u, v, part;
};
struct Flock
{
    static constexpr Vec milk{.917, .902, .822}, white{.986, .976, .925}, silver{.535, .578, .627},
        pearl{.751, .794, .827}, ink{.079, .099, .13}, ash{.34, .395, .437}, nape{.851, .911, .934},
        mask{.759, .167, .152}, sand{.785, .535, .365}, feet{.43, .157, .124}, tip{.836, .668, .273};
    std::vector<Vertex> mesh;
    // Interpolate normals across the body, keeping the shafts and
    // rachides separate so overlapping feathers never shade as a slab.
    static Vertex sample(Vec p, Vec color, Vec n, double light = 0., double u = 0., double v = 0.,
                         double part = 0.)
    {
        return {float(p.x),     float(p.y),   float(p.z), float(color.x), float(color.y),
                float(color.z), float(light), float(n.x), float(n.y),     float(n.z),
                float(u),       float(v),     float(part)};
    }
    void tri(Vertex a, Vertex b, Vertex c)
    {
        mesh.push_back(a);
        mesh.push_back(b);
        mesh.push_back(c);
    }
    void panel(Vertex a, Vertex b, Vertex c, Vertex d)
    {
        tri(a, b, c);
        tri(a, c, d);
    }
    void tube(Vec p, Vec q, double r, double end, Vec tone, double light = 0., int sides = 9, double part = 0.)
    {
        auto axis = unit(q - p);
        auto a = unit(cross(axis, std::abs(axis.z) > .875 ? Vec{0., 1., 0.} : Vec{0., 0., 1.}));
        auto b = cross(axis, a);
        auto slope = axis * ((r - end) / length(q - p));
        auto vertex = [&](double u, double v) {
            double t = v * Score::tau;
            Vec d = a * std::cos(t) + b * std::sin(t);
            return sample(Score::mix(p, q, u) + d * (r + (end - r) * u), tone, unit(d + slope), light, u, v,
                          part);
        };
        auto s = vertex(0, 0), e = vertex(1, 0);
        for (int j = 1; j <= sides; ++j)
        {
            auto t = vertex(0, j / double(sides)), f = vertex(1, j / double(sides));
            panel(s, e, f, t);
            s = t;
            e = f;
        }
    }
    void oval(Vec c, Vec radii, Vec tone, double light = 0., int sides = 10, double part = 0.)
    {
        int rings = sides > 14 ? 13 : 7;
        auto lat = [&](double x, double a) {
            double w = std::cos(x);
            Vec d{w * std::cos(a), w * std::sin(a), std::sin(x)};
            Vec normal = unit({d.x / radii.x, d.y / radii.y, d.z / radii.z});
            auto dye = tone * (part == 2. ? 1. + .117 * d.z : 1.);
            return sample(c + Vec{radii.x * d.x, radii.y * d.y, radii.z * d.z}, dye, normal, light, d.x,
                          d.y + .37 * d.z, part);
        };
        for (int i = 0; i < rings; ++i)
        {
            double x0 = Score::tau * (.5 * i / rings - .25), x1 = x0 + Score::tau * .5 / rings;
            auto a = lat(x0, 0.), b = lat(x1, 0.);
            for (int j = 1; j <= sides; ++j)
            {
                double ang = j * Score::tau / sides;
                auto l = lat(x0, ang), r = lat(x1, ang);
                if (i != 0)
                    tri(a, l, r);
                if (i != rings - 1)
                    tri(a, r, b);
                a = l;
                b = r;
            }
        }
    }
    void vane(Vec root, Vec delta, double w, double bend, Vec tint, double turn = 1.)
    {
        // Draw two gently bowed surfaces meeting at a central ridge.
        Vec across = unit(cross(delta, {0., 0., 1.}));
        auto row = [&](double t) {
            double a = std::sin(t * 2.95 + .123);
            double wide = w * std::pow(a, .636);
            Vec centre = root + delta * t + Vec{.0, .0, bend * std::sin(t * 3.141593)};
            Vec tangent = delta + Vec{0., 0., bend * 3.141593 * std::cos(t * 3.141593)};
            Vec normal = unit(cross(across, tangent)) * turn;
            auto dye = tint * (.865 + .153 * t);
            double arch = .143 * wide;
            return std::array{sample(centre - across * wide, dye, unit(normal - across * .25), 0., -1., t, 1.),
                              sample(centre + normal * arch, dye, normal, 0., 0., t, 1.),
                              sample(centre + across * wide, dye, unit(normal + across * .25), 0., 1., t, 1.)};
        };
        auto old = row(0.);
        for (int j = 1; j <= 6; ++j)
        {
            auto next = row(j / 6.);
            for (int part = 0; part < 2; ++part)
                panel(old[part], old[part + 1], next[part + 1], next[part]);
            old = next;
        }
    }
    void flight(const Bird& bird, double side)
    {
        auto front = bird.wing(side, 0.);
        auto rear = front - Vec{.395, 0., 0.};
        for (int i = 1; i <= 27; ++i)
        {
            double q = i / 27.;
            Vec next = bird.wing(side, q * 1.055);
            double fan = Score::ramp((q - .53) * 2.11);
            double flow = .091 * std::sin(bird.beat - 1.38 * q);
            Vec stem = {-.485 + .177 * q + .19 * fan, side * (.069 + .142 * fan),
                        -.078 + flow + .141 * fan * std::cos(bird.beat - 1.75)};
            Vec back = next + stem * .747;
            Vec n = unit(cross(front - rear, next - front)) * side;
            Vec fill = Score::mix(pearl, ash, q);
            panel(sample(front, fill, n), sample(next, fill, n), sample(back, fill, n), sample(rear, fill, n));
            Vec dark = i >= 15 ? ink : Score::mix(ash, silver, q);
            vane(next, stem, .045, .052 - .087 * fan, dark * (.924 + .073 * std::cos(i * 5.13)));
            vane(next + Vec{0., 0., .004}, stem * .663, .049, .069, Score::mix(pearl, silver, q));
            vane(next - Vec{0., 0., .006}, stem * .715, .053, -.023, Score::mix(nape, silver, q), -1.);
            vane(next + Vec{0., 0., .003}, stem * .391, .051, .068, Score::mix(white, pearl, q));
            front = next;
            rear = back;
        }
    }
    void head(const Bird& bird)
    {
        auto neck = [&](double t) {
            return Vec{.218 + .537 * t, 0., .026 + .088 * t - .031 * std::sin(4.97 * t)};
        };
        auto ring = [&](double t, double theta) {
            double r = .035 + .074 * std::exp(-5.62 * t) + .017 * std::pow(t, 6.);
            Vec n = {0., std::sin(theta), std::cos(theta)};
            double stripe = Score::ramp((n.z - .28 + .168 * t) * 6.);
            Vec throat = bird.young ? Vec{.583, .448, .337} : Score::mix(ash, ink, Score::ramp(t * 1.48));
            Vec dye = Score::mix(throat, bird.young ? sand : nape, stripe);
            return sample(neck(t) + n * r, dye, n, 0., t, theta / Score::tau, 2.);
        };
        for (int i = 0; i < 15; i++)
        {
            double t = i / 15., q = (i + 1) / 15.;
            auto a = ring(t, 0), b = ring(q, 0);
            for (int j = 1; j <= 20; ++j)
            {
                double theta = j * Score::tau / 20.;
                auto c = ring(t, theta), d = ring(q, theta);
                panel(a, b, d, c);
                a = c;
                b = d;
            }
        }
        Vec top = neck(1.);
        oval(top, {.096, .058, .068}, bird.young ? sand : milk, 0., 20, 2.);
        auto bill = top + Vec{.057, 0., -.009};
        tube(bill, bill + Vec{.182, 0., -.017}, .029, .0027, tip, 0., 14, 3.);
        for (double side : {-1., 1.})
        {
            Vec eye = top + Vec{.028, .051 * side, .01};
            oval(eye, {.049, .01, .035}, bird.young ? feet : mask, 0., 12, 2.);
            oval(eye + Vec{-.002, .01 * side, .004}, {.011, .005, .01}, ink);
            oval(eye + Vec{.001, .0141 * side, .006}, {.002, .001, .002}, milk, .24, 7);
        }
    }
    void append(const Bird& bird, int id)
    {
        // Grey body with a white nape. The juvenile retains a tawny hood.
        size_t first = mesh.size();
        auto back = bird.young ? Vec{.58, .549, .517} : silver;
        oval({-.013, 0., .004}, {.365, .116, .138}, back, 0., 21, 2.);
        head(bird);
        for (double side : {-1., 1.})
        {
            for (int i = 0; i < 6; ++i)
            {
                double s = i / 5.;
                vane({-.119, side * .045 * s, .082 - s * .028},
                     {-.397 + .073 * s, side * (.094 * s + .002), -.117 + .056 * s}, .027, .038,
                     Score::mix(pearl, ash, s));
            }
            Vec knee{-.516, side * .047, -.092 + .017 * side};
            Vec hock{-.865, side * .073, -.099 + .025 * side};
            tube({-.243, side * .027, -.047}, knee, .026, .013, feet);
            tube(knee, hock, .014, .009, feet);
            for (int i = -1; i <= 1; ++i)
                tube(hock, hock + Vec{-.126, i * .027, i * .006}, .006, .0021, ink, 0., 5);
            flight(bird, side);
        }
        Vec p = {-.691, -.06, -.117};
        const Vec tags[] = {Vec{.725, 1., .714}, Vec{.333, .836, 1.}, Vec{1., .593, .151}};
        tube(p + Vec{-.024, 0., 0.}, p + Vec{.024, 0., 0.}, .018, .018, tags[id], .43, 12);
        for (size_t k = first; k < mesh.size(); ++k)
        {
            auto& v = mesh[k];
            auto q = bird.frame({v.x, v.y, v.z});
            v.x = float(q.x);
            v.y = float(q.y);
            v.z = float(q.z);
            auto n = bird.front * v.nx + bird.right * v.ny + bird.up * v.nz;
            v.nx = float(n.x);
            v.ny = float(n.y);
            v.nz = float(n.z);
        }
    }
    void fly(double t)
    {
        mesh.clear();
        if (mesh.capacity() < 74000)
            mesh.reserve(74000);
        for (int id = 0; id < family; ++id)
            append(Bird(id, t), id);
    }
};
// Projection from the dark side of the walkway. Keep each bird clear
// of on-axis glare and dim a second shell around the actual flight path.
// The fixed interval needs no per-bird positions.
struct Blackout
{
    enum Plan
    {
        Rehearsal,
        Tagged,
        Scheduled
    };
    Plan plan;
    std::array<Vec, family> birds{};
    double level = 1.;
    Blackout(Plan selected, double t) : plan(selected)
    {
        if (plan == Scheduled)
        {
            auto phase = std::fmod(t, season);
            if (phase < 0.)
                phase += season;
            level = 1. - Score::ramp((phase - 1.) / 1.4) * Score::ramp((11.8 - phase) / 1.4);
        }
        else
        {
            for (int i = 0; i < count(); ++i)
                birds[i] = Bird(i, t).position;
        }
    }
    int count() const { return plan == Scheduled ? 0 : plan == Tagged ? 3 : 2; }
    static Vec bearing(Vec p)
    {
        auto d = p - Vec{0., 17.62, 15.42};
        return d * (1. / std::max(1., d.y));
    }
    void shade(Score& score) const
    {
        std::array<Vec, family> rays{};
        for (int i = 0; i < count(); ++i)
            rays[i] = bearing(birds[i]);
        for (auto& lamp : score.lamps)
        {
            Vec q{lamp.x, lamp.y, lamp.z};
            auto ray = bearing(q);
            double value = level;
            for (int i = 0; i < count(); ++i)
            {
                Vec d = q - birds[i];
                Vec delta = ray - rays[i];
                double a = product(delta, delta);
                double distanceSquared = product(d, d);
                if (a < .022 && d.y > 0.)
                    value *= Score::ramp((a - .005) / .017);
                if (distanceSquared < 784.)
                    value *= Score::ramp((distanceSquared - 121.) / 663.);
            }
            lamp.r *= float(value);
            lamp.g *= float(value);
            lamp.b *= float(value);
        }
    }
};
} // namespace Metro::Passage
