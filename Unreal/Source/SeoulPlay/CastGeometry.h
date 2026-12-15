#pragma once
// Shared by the UE 5.6 and standalone renderers. Metres, X forward, Y right, Z up.
// The binary contains art only. No names, quest state or save-file indices.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <utility>
#include <vector>

namespace SeoulCast
{
constexpr unsigned ActionCount = 5;
constexpr unsigned Last = 48;
constexpr unsigned StyleCount = 8;
constexpr unsigned Faces = 39;
constexpr unsigned Robot = 45;
constexpr unsigned Player = 34;
constexpr unsigned Client = 39;
constexpr unsigned Shelter = 47;
constexpr float PositionScale = 1.f / 50000.f;
constexpr float MotionScale = 1.f / 6400.f;
enum Material : uint8_t
{
    Skin,
    Eye,
    Brow,
    Lash,
    Teeth,
    Mouth,
    Hair,
    Neck
};
struct Point
{
    float x{}, y{}, z{};
    Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
    Point operator*(float s) const { return {s * x, s * y, s * z}; }
    void operator+=(Point b)
    {
        x += b.x;
        y += b.y;
        z += b.z;
    }
    Point cross(Point b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    Point unit() const
    {
        float length = x * x + y * y + z * z;
        return length > 1.e-22f ? *this * (1.f / std::sqrt(length)) : Point{1, 0, 0};
    }
};
struct Delta
{
    int8_t move[3], slope[3];
};
using Blend = std::array<Delta, ActionCount>;
struct Corner
{
    uint16_t u, v, weld;
    uint8_t kind, ao;
};
struct Shape
{
    uint32_t id{};
    uint8_t skin{}, brow{}, cut{}, reserved{};
    uint32_t complexion{}, pigment{};
    bool operator==(const Shape&) const = default;
};
struct Packed
{
    int16_t x, y, z;
    Point point() const { return Point{float(x), float(y), float(z)} * PositionScale; }
};
static_assert(sizeof(Corner) == 8 && sizeof(Shape) == 16 && sizeof(Blend) == 30 && sizeof(Packed) == 6);

struct Vertex
{
    Point p, normal;
    float u{}, v{};
    float kind{}, ambient{};
};
struct Actor
{
    Shape look;
    std::vector<Packed> head, hair;
    std::vector<uint8_t> faceAO, hairAO;
};
struct Surface
{
    std::vector<Corner> corners;
    std::vector<Blend> poses;
    std::vector<uint16_t> detail, street;

    // Normals are area weighted across UV and material seams. Each actor
    // only needs its own packed position stream in the distribution.
    std::vector<Vertex> vertices(const Actor& actor) const
    {
        const auto& points = poses.empty() ? actor.hair : actor.head;
        const auto& ao = poses.empty() ? actor.hairAO : actor.faceAO;
        if (points.size() != corners.size() || ao.size() != points.size())
            return {};
        std::vector<Vertex> out(points.size());
        for (size_t i = 0; i < points.size(); ++i)
        {
            const auto& attr = corners[i];
            auto& v = out[i];
            v.p = points[i].point();
            v.u = attr.u / 65535.f;
            v.v = attr.v / 65535.f;
            v.kind = float(attr.kind);
            v.ambient = ao[i] / 255.f;
            if (attr.kind == Skin)
            {
                v.u += (actor.look.skin % 3) * (736.f / 4096.f);
                v.v += (actor.look.skin / 3) * (1392.f / 4096.f);
            }
            if (attr.kind == Neck)
            {
                v.u += (actor.look.skin % 3) * (500.f / 4096.f);
                v.v += (actor.look.skin / 3) * (176.f / 4096.f);
            }
            if (attr.kind == Brow)
            {
                v.u += (actor.look.brow % 2) * (384.f / 4096.f);
                v.v += (actor.look.brow / 2) * (384.f / 4096.f);
            }
        }
        for (size_t i = 0; i < detail.size(); i += 3)
        {
            auto a = detail[i], b = detail[i + 1], c = detail[i + 2];
            auto n = (out[b].p - out[a].p).cross(out[c].p - out[a].p);
            for (auto p : {a, b, c})
                out[corners[p].weld].normal += n;
        }
        for (size_t i = 0; i < points.size(); ++i)
            if (corners[i].weld == i)
                out[i].normal = out[i].normal.unit();
        for (size_t i = 0; i < points.size(); ++i)
            out[i].normal = out[corners[i].weld].normal;
        return out;
    }
};

struct Art
{
    Surface head;
    std::array<Surface, StyleCount> styles;
    std::array<Actor, Last + 1> cast;

    struct Cursor
    {
        std::span<const uint8_t> data;
        template <class T> bool take(T& t)
        {
            if (data.size() < sizeof t)
                return false;
            std::memcpy(&t, data.data(), sizeof t);
            data = data.subspan(sizeof t);
            return true;
        }
        template <class T> bool read(std::vector<T>& out, size_t count)
        {
            if (count > data.size() / sizeof(T))
                return false;
            out.resize(count);
            std::memcpy(out.data(), data.data(), count * sizeof(T));
            data = data.subspan(count * sizeof(T));
            return true;
        }
    };

    bool load(std::span<const uint8_t> bytes)
    {
        Cursor c{bytes};
        uint32_t magic{}, groups{};
        if (!c.take(magic) || magic != 0x32485053u || !c.take(groups) || groups != StyleCount + 1)
            return false;
        Art next;
        for (unsigned group = 0; group < groups; ++group)
        {
            struct Counts
            {
                uint32_t tag, vertices, detail, street, members;
            } header{};
            if (!c.take(header) || header.tag != group || !header.vertices || header.vertices > 65535 ||
                !header.detail || header.detail % 3 || header.detail > header.vertices * 9 || !header.street ||
                header.street % 3 || header.street > header.detail || !header.members ||
                header.members > Faces || (!group && header.members != Faces))
                return false;
            auto& part = group ? next.styles[group - 1] : next.head;
            if (!c.read(part.corners, header.vertices) || (!group && !c.read(part.poses, header.vertices)) ||
                !c.read(part.detail, header.detail) || !c.read(part.street, header.street))
                return false;
            for (const auto& v : part.corners)
                if (v.weld >= header.vertices || part.corners[v.weld].weld != v.weld || v.kind > Neck ||
                    (v.kind == Hair) != (group != 0))
                    return false;
            for (auto list : {&part.detail, &part.street})
                for (auto idx : *list)
                    if (idx >= header.vertices)
                        return false;
            for (uint32_t i = 0; i < header.members; ++i)
            {
                Shape look{};
                if (!c.take(look) || look.id < 9 || look.id > Last || look.id == Robot || look.skin >= 6 ||
                    look.brow >= 4 || look.cut >= StyleCount || look.reserved)
                    return false;
                auto& a = next.cast[look.id];
                if (group && (look.cut != group - 1 || look != a.look))
                    return false;
                auto& p = group ? a.hair : a.head;
                if (!p.empty() || !c.read(p, header.vertices) ||
                    !c.read(group ? a.hairAO : a.faceAO, header.vertices))
                    return false;
                a.look = look;
            }
        }
        for (unsigned i = 9; i <= Last; ++i)
            if (i != Robot && next.cast[i].hair.empty())
                return false;
        if (!c.data.empty())
            return false;
        *this = std::move(next);
        return true;
    }
};

// Rendering clocks only. A blink closes faster than it opens. Two independent
// rhythms give a short syllable, a longer vowel and occasional lip rounding.
struct Expression
{
    enum Channel
    {
        Blink,
        Open,
        Smile,
        Round,
        Brows
    };
    std::array<float, ActionCount> weight{};
    float gazeX{}, gazeY{};
    static Expression sample(double time, unsigned seed, bool posing, bool smiling, double speech = -1.)
    {
        auto soften = [](double x) {
            x = std::clamp(x, 0., 1.);
            return x * x * (3. - 2. * x);
        };
        double offset = double(seed % 373) * .091;
        double t = time + offset;
        double phase = std::remainder(t, 3.21 + .136 * (seed % 13));
        double lid = soften(1. - std::abs(phase) / (phase > 0 ? .142 : .084));
        double pulse = speech >= 0. ? soften(speech * 10.) * soften((3.15 - speech) * 6.) : 0.;
        double vowel = .5 + .5 * std::sin(20.4 * speech + 1.24 * std::sin(8.7 * speech));
        double round = soften(.5 + .65 * std::cos(speech * 11.4));
        Expression e;
        e.weight[Blink] = posing ? 0.f : float(lid + (1. - lid) * (.044 + .026 * std::sin(t * .87)));
        e.weight[Open] = float(pulse * (.08 + .87 * vowel) * (.92 + .08 * std::sin(speech * 5.7)));
        e.weight[Smile] = smiling ? float(.76 + .08 * std::sin(t * 2.7) - .27 * pulse) : .025f;
        e.weight[Round] = float(.69 * round * pulse * (1. - .4 * vowel));
        e.weight[Brows] = float(
            (.074 + .054 * std::sin(t * 1.25) + pulse * (.24 + .21 * std::sin(speech * 4.4))) * (1. - lid));
        if (!posing)
        {
            e.gazeX = float(.0025 * std::tanh(std::sin(t * 2.07) * 7.) + .0015 * std::sin(t * 4.7));
            e.gazeY = float(.0019 * std::tanh(std::sin(t * 1.26) * 6.));
        }
        return e;
    }

    Vertex apply(const Vertex& neutral, const Blend& shape) const
    {
        Vertex v = neutral;
        for (size_t j = 0; j < weight.size(); ++j)
        {
            auto& d = shape[j];
            auto point = [](const int8_t* x) { return Point{float(x[0]), float(x[1]), float(x[2])}; };
            v.p += point(d.move) * (MotionScale * weight[j]);
            v.normal += point(d.slope) * (weight[j] / 63.f);
        }
        v.normal = v.normal.unit();
        if (v.kind == float(Eye))
        {
            v.u += gazeX * (768.f / 4096.f);
            v.v += gazeY * (768.f / 4096.f);
        }
        return v;
    }
};
} // namespace SeoulCast
