#pragma once
#include "Wardrobe.h"

// Enlarged cutaway prosthesis for the Haeon fitting bench. The five
// independent cable pulls also drive the witness gestures. Local metres
// with x to the right, y towards the back wall and z up from the socket.
namespace SeoulCast::Haptic
{
constexpr float circle = 6.28318530718f;
constexpr int mount = 0, palm = 1, joints = 17;
constexpr int link(int finger, int bone)
{
    return 2 + 3 * finger + bone;
}
using Pose = std::array<Transform, joints>;
struct Signal
{
    float flex[5]{};
    float turn = 0, pitch = 0, roll = 0, spread = 1;
};
struct Digit
{
    Point socket;
    float lengths[3];
    float radius, tilt;
};
// First chain starts at the thumb's saddle. The four metacarpal heads
// follow the distal transverse arch rather than sharing a hinge line.
constexpr Digit digits[] = {{{-.057f, -.018f, .122f}, {.078f, .066f, .056f}, .0258f, -.957f},
                            {{-.065f, -.002f, .251f}, {.089f, .056f, .047f}, .0206f, -.115f},
                            {{-.018f, .003f, .264f}, {.096f, .061f, .051f}, .0219f, -.028f},
                            {{.031f, .000f, .254f}, {.091f, .058f, .048f}, .0202f, .084f},
                            {{.076f, -.008f, .234f}, {.071f, .043f, .042f}, .0171f, .19f}};
inline Transform rotate(Point axis, float a)
{
    float c = std::cos(a), s = std::sin(a);
    auto transform = [&](Point v, float k) { return v * c + axis.cross(v) * s + axis * ((1.f - c) * k); };
    return {transform({1, 0, 0}, axis.x), transform({0, 1, 0}, axis.y), transform({0, 0, 1}, axis.z), {}};
}
inline Transform attach(const Transform& a, Point p, const Transform& b = {})
{
    return {a.dir(b.axisX), a.dir(b.axisY), a.dir(b.axisZ), a.apply(p)};
}

inline Pose articulate(const Signal& state)
{
    Pose rig{};
    auto wrist = rotate({0, 0, 1}, state.turn);
    wrist = attach(wrist, {0, 0, .056f}, rotate({0, 1, 0}, state.roll));
    wrist = attach(wrist, {}, rotate({1, 0, 0}, state.pitch));
    wrist.offset = wrist.offset - wrist.axisZ * .056f;
    rig[palm] = wrist;
    for (int f = 0; f < 5; f++)
    {
        const auto& digit = digits[f];
        float grip = std::clamp(state.flex[f], 0.f, 1.f);
        float space = std::clamp(state.spread, 0.f, 1.f);
        auto head = attach(wrist, digit.socket);
        if (f == 0)
        {
            // Opposition moves the saddle across the palm before bending
            // the distal segment, not five parallel curls towards the camera.
            head = attach(head, {}, rotate({0, 0, 1}, .34f + grip * .94f));
            head = attach(head, {}, rotate({0, 1, 0}, digit.tilt + .41f * grip + .21f * (1 - space)));
            head = attach(head, {}, rotate({0, 0, 1}, .58f));
        }
        else
        {
            head =
                attach(head, {}, rotate({0, 1, 0}, digit.tilt * (.22f + .78f * space) * (1.f - grip * .91f)));
            head = attach(head, {}, rotate({0, 0, 1}, (2.25f - f) * .065f));
        }
        constexpr float flexion[] = {1.204f, 1.578f, 1.103f}, oppose[] = {.09f, .68f, .802f};
        for (int k = 0; k < 3; k++)
        {
            float bend = f == 0 ? oppose[k] * grip : flexion[k] * grip + .029f * (f - 1);
            auto part = attach(head, {}, rotate({1, 0, 0}, bend));
            rig[link(f, k)] = part;
            head = attach(part, {0, 0, digit.lengths[k]});
        }
    }
    return rig;
}
inline Signal display(double seconds)
{
    Signal s;
    float t = float(std::fmod(seconds, 12.)) * circle / 12.f;
    s.turn = .31f * std::sin(t) - .117f;
    s.pitch = .035f * std::cos(t);
    s.roll = .029f * std::sin(2.f * t);
    for (int i = 0; i < 5; i++)
    {
        float phase = t * 2.f - .32f * i;
        float press = std::max(.0f, -std::cos(phase));
        s.flex[i] = .045f + .036f * std::sin(phase) + .62f * press * press;
    }
    return s;
}
inline Point tip(const Pose& pose, int finger)
{
    return pose[link(finger, 2)].apply({0, 0, digits[finger].lengths[2]});
}

enum Material
{
    Ceramic,
    Alloy,
    Titanium,
    Gasket,
    Silicone,
    Sensor,
    Indicator,
    Copper,
    Glass,
    Recess
};
struct Vertex
{
    Point pos, normal;
    float kind, joint, shade;
};
struct Model
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

namespace Detail
{
struct Sculpt
{
    Model& model;
    int bone = mount;
    uint32_t vert(Point p, Point n, Material type, float shade = 1.f)
    {
        model.vertices.push_back({p, n, float(type), float(bone), shade});
        return uint32_t(model.vertices.size() - 1);
    }
    void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
    {
        model.indices.insert(model.indices.end(), {a, b, c, a, c, d});
    }
    // Loft a superelliptic section. Normals follow the profile derivative
    // around each section; radial faces are kept separate at turned lips.
    struct Section
    {
        float h, rx, ry;
        float y = 0, x = 0, shade = 1;
    };
    static Point section(const Section& s, float angle, float exponent)
    {
        float c = std::cos(angle), sine = std::sin(angle);
        float radius =
            exponent == 2.f
                ? 1.f
                : 1.f / std::pow(std::pow(std::abs(c), exponent) + std::pow(std::abs(sine), exponent),
                                 1.f / exponent);
        return {s.x + s.rx * c * radius, s.y + s.ry * sine * radius, s.h};
    }
    void loft(const Transform& frame, Section a, Section b, Material material, int steps = 32,
              float exponent = 2.f)
    {
        auto start = uint32_t(model.vertices.size());
        for (int i = 0; i < steps; i++)
        {
            const float angle = circle * i / steps;
            Point u = section(a, angle, exponent), v = section(b, angle, exponent), axis = v - u;
            for (auto s : {a, b})
            {
                Point tangent = section(s, angle + .001f, exponent) - section(s, angle - .001f, exponent);
                auto n = frame.dir(tangent.cross(axis)).unit();
                vert(frame.apply(section(s, angle, exponent)), n, material, s.shade);
            }
        }
        for (int i = 0; i < steps; i++)
        {
            auto left = start + 2 * i, right = start + 2 * ((i + 1) % steps);
            quad(left, right, right + 1, left + 1);
        }
    }
    void disk(const Transform& frame, float height, float rx, float ry, Material material, int steps = 32,
              float exponent = 2.f, bool reverse = false)
    {
        Point normal = frame.axisZ * (reverse ? -1.f : 1.f);
        auto center = vert(frame.apply({0, 0, height}), normal, material);
        for (int i = 0; i < steps; i++)
        {
            float a = circle * i / steps;
            vert(frame.apply(section({height, rx, ry}, a, exponent)), normal, material);
        }
        for (int i = 0; i < steps; i++)
        {
            auto a = center + 1 + i, b = center + 1 + (i + 1) % steps;
            model.indices.insert(model.indices.end(), {center, reverse ? b : a, reverse ? a : b});
        }
    }
    // Machined band, variable radius, with a fine highlight on each arris.
    void ring(const Transform& frame, float z, float top, float r, float t, Material type, int quality = 28)
    {
        loft(frame, {z, r, r}, {top, t, t}, type, quality);
    }
    void button(const Transform& frame, float radius, float h, Material type, float bevel, int steps = 24)
    {
        float inner = radius - bevel;
        ring(frame, 0, bevel, radius, radius, type, steps);
        ring(frame, bevel, h - bevel, radius, radius, type, steps);
        ring(frame, h - bevel, h, radius, inner, type, steps);
        disk(frame, h, inner, inner, type, steps);
    }
    // A lozenge with constant back and two chamfers forms a soft pad,
    // inspection window or moulded front plate.
    void inset(const Transform& frame, float w, float h, float d, Material type, int sides = 24,
               float exponent = 3.94f)
    {
        float rim = std::min({w * .312f, h * .374f, d * .62f});
        loft(frame, {0, w, h}, {d - rim, w, h}, type, sides, exponent);
        loft(frame, {d - rim, w, h}, {d, w - rim, h - rim}, type, sides, exponent);
        disk(frame, d, w - rim, h - rim, type, sides, exponent);
        disk(frame, 0, w, h, type, sides, exponent, true);
    }
    // Round-section braided hoses follow three-dimensional quadratic arcs.
    void cable(Point a, Point b, Point c, float radius, Material material, int span = 12, int sides = 8)
    {
        uint32_t root = uint32_t(model.vertices.size());
        Point across{1, 0, 0};
        for (int i = 0; i <= span; i++)
        {
            float t = float(i) / span, u = 1.f - t;
            Point center = a * (u * u) + b * (2 * t * u) + c * (t * t);
            Point axis = ((b - a) * u + (c - b) * t).unit();
            if (!i && std::abs(axis.x) > .88f)
                across = {0, 1, 0};
            Point tangent = axis.cross(across).unit();
            across = tangent.cross(axis).unit();
            for (int j = 0; j < sides; j++)
            {
                float angle = circle * j / sides;
                Point normal = across * std::cos(angle) + tangent * std::sin(angle);
                vert(center + normal * radius, normal, material, .85f + .15f * std::sin(t * 3.14159265f));
                if (i > 0)
                {
                    uint32_t l = root + (i - 1) * sides + j, r = root + (i - 1) * sides + (j + 1) % sides;
                    quad(l, r, r + sides, l + sides);
                }
            }
        }
    }
    static Transform front(Point at) { return {{1, 0, 0}, {0, 0, 1}, {0, -1, 0}, at}; }
    static Transform flank(Point at, float s) { return {{0, s, 0}, {0, 0, 1}, {s, 0, 0}, at}; }

    void bearing(float z, float r, float extent, bool large)
    {
        // Through-pin and independent outer races. The black washer is
        // visible in the gap between the armour and the brass shoulder.
        auto pivot = flank({-extent, 0, z}, 1);
        int q = large ? 48 : 22;
        ring(pivot, 0, 2.f * extent, r, r, Recess, q);
        for (float s : {-1.f, 1.f})
        {
            auto f = flank({s * extent, 0, z}, s);
            ring(f, -.27f * r, .012f * r, .99f * r, 1.02f * r, Titanium, q);
            ring(f, .012f * r, .112f * r, 1.02f * r, .916f * r, Alloy, q);
            ring(f, .112f * r, .112f * r, .916f * r, .687f * r, Alloy, q);
            ring(f, .112f * r, .045f * r, .687f * r, .55f * r, Gasket, q);
            disk(f, .046f * r, .57f * r, .57f * r, Recess, q);
            button(attach(f, {0, 0, .044f * r}), r * .473f, r * .121f, large ? Copper : Titanium, r * .027f, q);
            disk(f, .168f * r, .239f * r, .239f * r, Recess, 6, 2.f);
            if (large)
                for (int i = 0; i < 12; i++)
                {
                    float a = circle * i / 12;
                    auto cut = attach(f, {r * .804f * std::cos(a), r * .804f * std::sin(a), .115f * r});
                    disk(cut, 0, r * .044f, r * .044f, i % 3 == 0 ? Indicator : Titanium, 8);
                }
        }
    }
    void finger(int index, int joint)
    {
        const Digit& digit = digits[index];
        bone = link(index, joint);
        float length = digit.lengths[joint], radius = digit.radius * (1.f - .111f * joint);
        bool tip = joint == 2, root = joint == 0;
        float base = .475f * radius, end = length - radius * (tip ? .73f : .38f);
        int q = 28;
        constexpr float round = 3.37f;
        bearing(0, radius * .761f, radius * .83f, false);
        Transform f{};
        // Black core carried through the knuckle, with a visible ribbed
        // boot along the flexor and separated nail and finger-pad shells.
        ring(f, 0, length - (tip ? radius * .34f : 0.f), radius * .677f, radius * .62f, Gasket, 18);
        loft(f, {base * .58f, .679f * radius, .736f * radius}, {base, radius, radius}, Titanium, q, round);
        loft(f, {base, radius, radius}, {base + .114f * radius, radius * .97f, radius * .981f}, Copper, q,
             round);
        float from = base + .113f * radius;
        float flankHeight = .33f * (end - from);
        loft(f, {from, .967f * radius, .98f * radius}, {from + flankHeight, .994f * radius, .951f * radius},
             Ceramic, q, round);
        loft(f, {from + flankHeight, .994f * radius, .951f * radius}, {end, .83f * radius, .856f * radius},
             Ceramic, q, round);
        loft(f, {end, .83f * radius, .856f * radius}, {end + .18f * radius, .704f * radius, .704f * radius},
             Alloy, q, round);
        auto pad = front({0, -radius * .836f, (end + base) * .5f});
        float h = (end - base) * .414f;
        inset(pad, radius * .68f, h, .19f * radius, Silicone, 24);
        if (tip)
        {
            // Far tips have rounded pressure pads, a raised nail and one
            // narrow light pipe tied to the associated tendon sensor.
            loft(f, {end + .178f * radius, .713f * radius, .707f * radius},
                 {length - .186f * radius, .58f * radius, .53f * radius}, Sensor, q);
            loft(f, {length - .187f * radius, .584f * radius, .536f * radius},
                 {length, .336f * radius, .29f * radius}, Silicone, q);
            disk(f, length, .336f * radius, .29f * radius, Silicone, q);
            inset(attach(pad, {0, .31f * h, .18f * radius}), radius * .343f, .057f * radius, .065f * radius,
                  Indicator, 16);
            auto nail = front({0, radius * 1.046f, .644f * length});
            inset(nail, radius * .677f, length * .231f, radius * .267f, Sensor, 22);
        }
        else
        {
            // Back flexure; short copper routes end at the distal axle.
            for (float s : {-1.f, 1.f})
            {
                float x = radius * .286f * s;
                cable({x, radius * .42f, 0}, {x, radius * 1.753f, .436f * length}, {x, radius * .464f, length},
                      radius * .092f, s < 0 ? Titanium : Copper, 9, 7);
                auto track = flank({s * radius * .889f, 0, .5f * (end + base)}, s);
                inset(track, .239f * radius, h * .833f, .128f * radius, Recess, 16);
                inset(attach(track, {0, 0, .124f * radius}), .053f * radius, h * .66f, .027f * radius,
                      root ? Indicator : Alloy, 12);
            }
        }
    }

    void wrist()
    {
        bone = mount;
        Transform p{};
        ring(p, -.007f, .004f, .082f, .086f, Titanium, 64);
        ring(p, .004f, .011f, .086f, .083f, Alloy, 64);
        ring(p, .011f, .014f, .083f, .082f, Indicator, 64);
        ring(p, .014f, .027f, .082f, .064f, Ceramic, 64);
        ring(p, .027f, .03f, .064f, .054f, Alloy, 64);
        ring(p, .03f, .059f, .054f, .031f, Gasket, 64);
        for (int i = 0; i < 45; i++)
        {
            float a = circle * i / 45;
            Transform f = attach(rotate({0, 0, 1}, a), {});
            auto bolt = attach(f, {.0717f, 0, .0224f}, rotate({0, 1, 0}, .66f));
            disk(bolt, .0019f, i % 5 ? .0017f : .0029f, .00186f, i % 5 ? Titanium : Sensor, 8);
        }
        bone = palm;
        bearing(.056f, .032f, .061f, true);
        // Centre frame tapers down to the gimbal. Two ceramic rails separate
        // above it to reveal the tensioned lines and the repairable motor.
        constexpr int q = 44;
        loft(p, {.056f, .051f, .028f}, {.126f, .073f, .036f}, Titanium, q, 3.5f);
        loft(p, {.126f, .073f, .036f}, {.202f, .092f, .032f}, Gasket, q, 3.5f);
        loft(p, {.202f, .092f, .032f}, {.232f, .088f, .024f}, Recess, q, 3.5f);
        loft(p, {.232f, .088f, .024f}, {.248f, .046f, .017f}, Titanium, q, 3.5f);
        disk(p, .248f, .046f, .017f, Alloy, q, 3.5f);
        loft(p, {.072f, .058f, .031f}, {.081f, .065f, .036f}, Alloy, 52, 3.38f);
        loft(p, {.081f, .065f, .036f}, {.102f, .069f, .041f}, Ceramic, 52, 3.38f);
        loft(p, {.102f, .069f, .041f}, {.109f, .068f, .04f}, Copper, 52, 3.38f);
        loft(p, {.109f, .068f, .04f}, {.114f, .066f, .038f}, Titanium, 52, 3.38f);
        for (float s : {-1.f, 1.f})
        {
            auto blade = attach({}, {s * .05f, -.014f, .097f}, rotate({0, 1, 0}, s * .207f));
            loft(blade, {0, .013f, .022f}, {.041f, .024f, .029f}, Ceramic, 32, 3.01f);
            loft(blade, {.041f, .024f, .029f}, {.087f, .026f, .028f}, Ceramic, 32, 3.01f);
            loft(blade, {.087f, .026f, .028f}, {.115f, .017f, .017f}, Ceramic, 32, 3.01f);
            disk(blade, .115f, .017f, .017f, Alloy, 32, 3.01f);
            for (int i = 0; i < 6; i++)
            {
                float u = i * .0102f + .028f;
                auto grille = front(blade.apply({0, -.0275f, u}));
                inset(grille, .0134f, .0022f, .003f, i == 0 ? Sensor : Titanium, 12);
            }
            cable({.046f * s, -.006f, .09f}, {.125f * s, .021f, .139f}, {.083f * s, .01f, .22f}, .0048f, Alloy,
                  20, 12);
        }
        for (int i = 1; i < 5; i++)
        {
            Point to = digits[i].socket;
            float k = i - 2.5f;
            Point a = {k * .031f, -.032f, .126f};
            auto pad = attach({}, {to.x * .92f, .008f, to.z - .047f}, rotate({0, 1, 0}, .14f * k));
            loft(pad, {0, .019f, .019f}, {.034f, .023f, .018f}, Ceramic, 24, 3.6f);
            loft(pad, {.034f, .023f, .018f}, {.042f, .017f, .014f}, Titanium, 24, 3.6f);
            for (int strand = 0; strand < 3; strand++)
            {
                float x = (strand - 1) * .0071f;
                auto b = to + Point{x, -.009f, -.007f};
                Point mid{(a.x + to.x) * .51f + x, -.089f + std::abs(k) * .009f, .219f};
                cable(a + Point{x, 0, 0}, mid, b, .00244f, strand == 1 ? Copper : Alloy, 22, 9);
            }
            cable({k * .02f, .029f, .097f}, {to.x * .66f, .071f, .19f}, to + Point{0, .011f, 0}, .0064f,
                  Silicone, 18);
            cable({k * .02f, .032f, .098f}, {to.x * .66f, .085f, .19f}, to + Point{0, .014f, 0}, .0023f, Alloy,
                  18);
        }
    }

    void rotor()
    {
        bone = palm;
        auto core = front({.004f, -.032f, .164f});
        // Copper winding, polished ceramic surround, engraved outer ticks.
        ring(core, 0, .018f, .055f, .057f, Titanium, 72);
        ring(core, .018f, .02f, .057f, .057f, Sensor, 72);
        ring(core, .02f, .031f, .057f, .052f, Ceramic, 72);
        ring(core, .031f, .034f, .052f, .049f, Alloy, 72);
        ring(core, .034f, .034f, .049f, .041f, Titanium, 72);
        ring(core, .034f, .032f, .041f, .039f, Copper, 72);
        ring(core, .032f, .025f, .039f, .039f, Gasket, 72);
        disk(core, .0249f, .04f, .04f, Recess, 64);
        for (int i = 0; i < 48; i++)
        {
            float a = circle * i / 48;
            auto spoke = attach(core, {}, rotate({0, 0, 1}, a));
            bool longMark = i % 4 == 0;
            float x = longMark ? .045f : .0466f;
            inset(attach(spoke, {x, 0, .034f}), longMark ? .003f : .0016f, .00081f, .00052f,
                  longMark ? Indicator : Alloy, 8);
            inset(attach(spoke, {.0324f, 0, .024f}), .0056f, .00133f, .0035f, i % 4 ? Copper : Alloy, 10);
        }
        ring(core, .025f, .03f, .029f, .027f, Alloy, 54);
        ring(core, .03f, .03f, .027f, .024f, Indicator, 54);
        ring(core, .03f, .034f, .024f, .021f, Titanium, 54);
        ring(core, .034f, .034f, .021f, .017f, Alloy, 54);
        ring(core, .034f, .0377f, .017f, .014f, Glass, 54);
        ring(core, .0377f, .0389f, .014f, .009f, Glass, 54);
        disk(core, .0389f, .009f, .009f, Recess, 46);
        disk(core, .0391f, .0054f, .0054f, Sensor, 46);
        auto cover = front({.002f, .047f, .166f});
        inset(cover, .061f, .053f, .014f, Ceramic, 36, 2.76f);
        for (int i = -2; i <= 2; i++)
        {
            inset(front({.002f + i * .015f, .048f, .165f}), .003f, .028f - .0075f * std::abs(i), .003f, Sensor,
                  12);
        }
    }
};
} // namespace Detail

inline Model build()
{
    Model model;
    Detail::Sculpt sculpt{model};
    sculpt.wrist();
    sculpt.rotor();
    for (int finger = 0; finger < 5; finger++)
        for (int bone = 0; bone < 3; bone++)
            sculpt.finger(finger, bone);
    return model;
}
} // namespace SeoulCast::Haptic
