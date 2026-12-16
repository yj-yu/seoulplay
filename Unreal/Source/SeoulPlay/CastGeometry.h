#pragma once
// Shared by the UE 5.6 and standalone renderers. Metres, X forward, Y right, Z up.
// The binary contains art only. No names, quest state or save-file indices.
#include "KoreanSpeech.h"
#include "CastContours.h"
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
constexpr unsigned ActionCount = 6;
constexpr unsigned Commuter = 49;
constexpr unsigned CommuterCount = 24;
constexpr unsigned FieldCast = Commuter + CommuterCount;
constexpr unsigned FieldCount = 23;
constexpr unsigned Last = FieldCast + FieldCount - 1;
constexpr unsigned StyleCount = 8;
constexpr unsigned Faces = Last - 9; // Keys start at nine, with a mechanical actor at 45.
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
    Neck,
    Tongue,
    Tear,
    Bristle,
    MaterialCount
};
struct Point
{
    float x{}, y{}, z{};
    Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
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
constexpr Point headPivot{.039f, 0, 1.582f};
struct Delta
{
    int8_t move[3], slope[3];
};
using Blend = std::array<Delta, ActionCount>;
struct Corner
{
    uint16_t u, v, weld;
    // On hair, ao stores shared pigment coverage at the root. A solid
    // 255 in legacy packs keeps the original dye. Light visibility is
    // independent of pigment and comes from Actor::faceAO or hairAO.
    uint8_t kind, ao;
};
struct Shape
{
    uint32_t id{};
    uint8_t skin{}, brow{}, cut{}, reserved{};
    uint32_t complexion{}, pigment{};
    bool operator==(const Shape&) const = default;
};
// Eyebrow fibres use a stable per-strand sample in the shared pigment byte.
// Rotate the distribution for each actor so the same roots do not turn pale.
// A solid 255 is the unvaried value in the older packs.
inline float browSample(const Corner& hair, const Shape& actor)
{
    return hair.ao == 255 ? .46f : float((unsigned(hair.ao) + 89u * actor.id) % 255u) / 255.f;
}
struct Packed
{
    int16_t x, y, z;
    Point point() const { return Point{float(x), float(y), float(z)} * PositionScale; }
};
static_assert(sizeof(Corner) == 8 && sizeof(Shape) == 16 && sizeof(Blend) == 36 && sizeof(Packed) == 6);

struct Vertex
{
    Point p, normal;
    float u{}, v{};
    float kind{}, ambient{}, collar{};
};
// Area-weighted texture axes. Share the accumulation between the UE
// sections and the desktop renderer. The latter needs both axes for a
// continuous anisotropic lobe across each curved strip of hair.
struct TextureAxes
{
    Point across{}, along{};

    template <class Index, class Get>
    static std::vector<TextureAxes> gather(size_t count, const std::vector<Index>& faces, Get vertex)
    {
        std::vector<TextureAxes> result(count);
        for (size_t i = 0; i < faces.size(); i += 3)
        {
            const Vertex& a = vertex(faces[i]);
            const Vertex& b = vertex(faces[i + 1]);
            const Vertex& c = vertex(faces[i + 2]);
            float s = b.u - a.u, t = b.v - a.v, q = c.u - a.u, r = c.v - a.v;
            float det = s * r - t * q;
            if (std::abs(det) < 1.e-12f)
                continue;
            Point one = b.p - a.p, two = c.p - a.p;
            float sign = det < 0 ? -1.f : 1.f;
            Point x = (one * r - two * t) * sign, y = (two * s - one * q) * sign;
            for (size_t j = i; j < i + 3; ++j)
            {
                auto& axes = result[faces[j]];
                axes.across += x;
                axes.along += y;
            }
        }
        return result;
    }
};

struct Actor
{
    Shape look;
    std::vector<Packed> head, hair;
    std::vector<uint8_t> faceAO, hairAO;
    // The file stores only the affected eye loops. A contiguous channel
    // is expanded once for the GPU and the UE vertex deformation path.
    std::vector<Delta> blink;
};
// Five additional deformations share the head topology. Their order
// matches expressions.py and the paired byte streams in face_pose.glsl.
enum Accent : unsigned
{
    Knit,
    Worry,
    Cheek,
    Frown,
    Dimple,
    AccentCount
};
using Inflection = std::array<Delta, AccentCount>;
struct MuscleMap
{
    uint32_t signature{};
    std::vector<Inflection> poses;
    bool load(std::span<const uint8_t> bytes);
    bool matches(const std::vector<Corner>& corners) const
    {
        if (poses.size() != corners.size())
            return false;
        uint32_t key = 2166136261u;
        for (auto octet : std::as_bytes(std::span(corners)))
            key = (key ^ uint32_t(octet)) * 16777619u;
        return key == signature;
    }
};

struct Surface
{
    MuscleMap muscles;
    std::vector<Corner> corners;
    std::vector<Blend> poses;
    std::vector<uint16_t> detail, street;

    // The upper loop is welded to the face. The lower loop used to
    // stop at the cut edge of the source mesh, above some of the collars.
    // Diffuse the two constraints through the actual triangles once at
    // load time. Both render LODs and all head shapes share the weights.
    std::vector<float> neck;
    void bindNeck()
    {
        neck.assign(corners.size(), 0.f);
        std::vector<uint16_t> border(corners.size());
        std::vector<uint8_t> fixed(corners.size());
        for (auto c : corners)
            if (c.kind == Skin)
                fixed[c.weld] = 1;
        std::vector<std::array<uint16_t, 3>> strip;
        for (size_t j = 0; j < detail.size(); j += 3)
        {
            if (corners[detail[j]].kind != Neck)
                continue;
            std::array<uint16_t, 3> tri{};
            for (int k = 0; k < 3; ++k)
                tri[k] = corners[detail[j + k]].weld;
            // Each interior edge occurs twice and cancels. An open rim
            // leaves the two neighbours on the boundary.
            for (int k = 0; k < 3; ++k)
                border[tri[k]] ^= tri[(k + 1) % 3] ^ tri[(k + 2) % 3];
            strip.push_back(tri);
        }
        std::vector<uint16_t> interior;
        std::vector<float> sum(corners.size()), count(corners.size());
        for (auto tri : strip)
            for (auto i : tri)
            {
                if (fixed[i])
                    continue;
                if (border[i])
                {
                    neck[i] = 1.f;
                    fixed[i] = 1;
                    continue;
                }
                if (count[i] == 0.f)
                {
                    interior.push_back(i);
                    neck[i] = .5f;
                }
                count[i] += 2.f;
            }
        for (int pass = 0; pass < 72; ++pass)
        {
            for (auto i : interior)
                sum[i] = 0.f;
            for (auto tri : strip)
            {
                const auto a = tri[0], b = tri[1], c = tri[2];
                sum[a] += neck[b] + neck[c];
                sum[b] += neck[c] + neck[a];
                sum[c] += neck[a] + neck[b];
            }
            for (auto i : interior)
                neck[i] = sum[i] / count[i];
        }
    }

    static void fitNeck(Vertex& v, float u)
    {
        // Tuck the lower edge inside the rib-knit lining. The jaw stays
        // rigid and the throat gradually transfers to the shoulder frame.
        const float x = v.p.x + .028f, y = v.p.y;
        float r = std::max(.001f, std::sqrt(x * x + y * y));
        Point rim{.035f * x / r + .003f - headPivot.x, .042f * y / r, 1.416f - headPivot.z};
        v.p += (rim - v.p) * (u * u);
        v.collar = u * u * (3.f - 2.f * u);
        v.ambient *= 1.f - .47f * u * u;
        // The throat transfers its weight to the upper body around the
        // garment opening. Leave the shared jaw seam and lower rim fixed.
        // A tilted head can otherwise drag the front of the neck through
        // a bound T-shirt or into the knot of a tie.
        if (u > 0.f && u < 1.f)
        {
            auto ease = [](float t) {
                t = std::clamp(t, 0.f, 1.f);
                return t * t * (3.f - 2.f * t);
            };
            float z = v.p.z + headPivot.z;
            float sit = ease((1.506f - z) / .054f) * ease(u / .35f);
            float flare = ease((z - 1.416f) / .033f);
            float dx = v.p.x + headPivot.x - .0105f;
            float forward = dx / .044f, across = v.p.y / .048f;
            float length = std::max(.1f, std::sqrt(forward * forward + across * across));
            float ratio = .84f * sit * flare * (1.f / length - 1.f);
            v.p.x += ratio * dx;
            v.p.y += ratio * v.p.y;
            v.collar += (.997f - v.collar) * sit;
            v.ambient *= 1.f - .16f * sit;
        }
    }

    // Normals are area weighted across UV and material seams. Each actor
    // only needs its own packed position stream in the distribution.
    std::vector<Vertex> vertices(const Actor& actor) const
    {
        const auto& points = poses.empty() ? actor.hair : actor.head;
        const auto& ao = poses.empty() ? actor.hairAO : actor.faceAO;
        if (points.size() != corners.size() || ao.size() != points.size())
            return {};
        std::vector<Vertex> out(points.size());
        const auto profile = Contours::forPerson(actor.look.id);
        for (size_t i = 0; i < points.size(); ++i)
        {
            const auto& attr = corners[i];
            auto& v = out[i];
            v.p = points[i].point();
            if (!poses.empty())
                profile.sculpt(v.p.x, v.p.y, v.p.z);
            else
                Contours::fringe(v.p.x, v.p.y, v.p.z, actor.look.id, actor.look.cut);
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
                if (!neck.empty())
                    fitNeck(v, neck[attr.weld]);
                v.u += (actor.look.skin % 3) * (500.f / 4096.f);
                v.v += (actor.look.skin / 3) * (176.f / 4096.f);
            }
            if (attr.kind == Brow)
            {
                v.v = Contours::browUV(v.u, v.v, actor.look.brow, actor.look.skin < 3);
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

    bool load(std::span<const uint8_t> bytes, std::span<const uint8_t> hair = {})
    {
        // SPH3 and SPH4 keep all cuts inline. SPH5 pairs its face and lid
        // data with a separate SPG1 groom pack. Avoid concatenating both
        // allocations on startup, particularly during an editor reload.
        Cursor faces{bytes}, grooms{hair};
        uint32_t magic{}, groups{};
        if (!faces.take(magic) || !faces.take(groups) || groups != StyleCount + 1)
            return false;
        const bool separate = magic == 0x35485053u;
        std::array<uint8_t, 16> edition{};
        if (separate)
        {
            uint32_t label{}, cuts{};
            if (!grooms.take(label) || label != 0x31475053u || !grooms.take(cuts) || cuts != StyleCount ||
                !grooms.take(edition))
                return false;
        }
        else if ((magic != 0x33485053u && magic != 0x34485053u) || !hair.empty())
            return false;
        Art next;
        unsigned limit = Last;
        for (unsigned group = 0; group < groups; ++group)
        {
            Cursor& c = separate && group ? grooms : faces;
            struct Counts
            {
                uint32_t tag, vertices, detail, street, members;
            } header{};
            if (!c.take(header) || header.tag != group || !header.vertices || header.vertices > 65535 ||
                !header.detail || header.detail % 3 || header.detail > header.vertices * 9 || !header.street ||
                header.street % 3 || header.street > header.detail || !header.members || header.members > Faces)
                return false;
            if (!group)
            {
                if (header.members == Faces - FieldCount)
                    limit = FieldCast - 1;
                else if (header.members != Faces)
                    return false;
            }
            auto& part = group ? next.styles[group - 1] : next.head;
            if (!c.read(part.corners, header.vertices) || (!group && !c.read(part.poses, header.vertices)) ||
                !c.read(part.detail, header.detail) || !c.read(part.street, header.street))
                return false;
            for (const auto& v : part.corners)
                if (v.weld >= header.vertices || part.corners[v.weld].weld != v.weld ||
                    v.kind >= MaterialCount || (v.kind == Hair) != (group != 0))
                    return false;
            for (auto list : {&part.detail, &part.street})
                for (auto idx : *list)
                    if (idx >= header.vertices)
                        return false;
            for (uint32_t i = 0; i < header.members; ++i)
            {
                Shape look{};
                if (!c.take(look) || look.id < 9 || look.id > limit || look.id == Robot || look.skin >= 6 ||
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
        for (unsigned i = 9; i <= limit; ++i)
            if (i != Robot && next.cast[i].hair.empty())
                return false;
        if (separate)
        {
            std::array<uint8_t, 16> expected{};
            if (!grooms.data.empty() || !faces.take(expected) || expected != edition)
                return false;
        }
        if (magic == 0x34485053u || separate)
        {
            uint32_t count{};
            std::vector<uint16_t> indices;
            if (!faces.take(count) || !count || count > next.head.poses.size() || !faces.read(indices, count))
                return false;
            for (size_t i = 0; i < count; ++i)
                if (indices[i] >= next.head.poses.size() || (i && indices[i] <= indices[i - 1]))
                    return false;
            for (unsigned i = 9; i <= limit; ++i)
            {
                if (i == Robot)
                    continue;
                auto& lids = next.cast[i].blink;
                lids.resize(next.head.poses.size());
                for (uint16_t j : indices)
                    if (!faces.take(lids[j]))
                        return false;
            }
        }
        if (!faces.data.empty())
            return false;
        // A hot reload can briefly pair an old, complete 63-head pack with
        // a newer executable. Retain valid fitted head and hair pairs until
        // the new art arrives. Never allow holes in the file's own range.
        if (limit < Last)
        {
            for (unsigned id = FieldCast; id <= Last; ++id)
            {
                next.cast[id] = next.cast[Commuter + (id - FieldCast) % CommuterCount];
                next.cast[id].look.id = id;
            }
        }
        next.head.bindNeck();
        *this = std::move(next);
        return true;
    }
};

inline bool MuscleMap::load(std::span<const uint8_t> bytes)
{
    Art::Cursor c{bytes};
    uint32_t magic{}, size{}, channels{}, count{}, key{};
    if (!c.take(magic) || magic != 0x31585053u || !c.take(size) || !size || size > 65535 || !c.take(channels) ||
        channels != AccentCount || !c.take(count) || !count || count > size || !c.take(key))
        return false;
    std::vector<uint16_t> index;
    if (!c.read(index, count))
        return false;
    std::vector<Inflection> next(size);
    for (unsigned i = 0; i < count; ++i)
    {
        const auto at = index[i];
        if (at >= size || (i && at <= index[i - 1]) || !c.take(next[at]))
            return false;
    }
    if (!c.data.empty())
        return false;
    signature = key;
    poses.swap(next);
    return true;
}

// Secondary motion is evaluated from the same clock and stride as the gait.
// Use the steady-state response of a damped oscillator to base acceleration.
// It can be evaluated out of order for the light, photo, replay and colour
// passes, without integrating twice or carrying velocity through a teleport.
struct HairMotion
{
    Point ends{}, part{}, flutter{};

    static bool loose(unsigned cut) { return cut != 0 && cut != 3 && cut != 6; }

    static Point bind(Point p, unsigned cut)
    {
        if (!loose(cut))
            return {};
        auto ease = [](float t) {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3.f - 2.f * t);
        };
        // The fringe moves a few millimetres. Only the free skirt of a
        // long cut or bob can swing past the ear. Anchor the crown.
        bool longCut = cut == 4 || cut == 5 || cut == 7;
        float len = longCut ? ease((.038f - p.z) / .196f) : 0.f;
        float front = ease((p.x - .038f) / .062f) * ease((.109f - p.z) / .063f);
        float w = len * (1.f + (cut == 7 ? .32f : 0.f));
        return {w, front * (1.f - len), w * std::clamp(p.y / .074f, -1.f, 1.f)};
    }

    Point apply(Point p, unsigned cut) const
    {
        auto w = bind(p, cut);
        p += ends * w.x;
        p += part * w.y;
        p += flutter * w.z;
        return p;
    }

    static HairMotion sample(double clock, unsigned seed, double stride, double gait, double speed,
                             double cadence, bool damp = false, double nod = 0., double tilt = 0.)
    {
        double omega = std::clamp(speed * cadence, 0., 26.);
        double move = std::clamp(gait, 0., 1.);
        auto response = [&](double ratio, double phase) {
            double a = 1. - ratio * ratio;
            double b = (damp ? 1.16 : .88) * ratio;
            return move * ratio * ratio * (a * std::sin(phase) - b * std::cos(phase)) / (a * a + b * b);
        };
        double wind = std::sin(1.63 * clock + .23 * (seed % 29)) + .37 * std::sin(3.1 * clock);
        double side = response(omega / 8.8, stride), hop = response(omega / 5.1, 2. * stride);
        double fast = response(omega / 14., stride);
        double lean = std::clamp(tilt, -.12, .12), pitch = std::clamp(nod, -.13, .13);
        double k = damp ? .62 : 1.;
        auto mm = [k](double x, double y, double z) {
            return Point{float(k * .001 * x), float(k * .001 * y), float(k * .001 * z)};
        };
        return {mm(-4. * move + 3.6 * hop + 1.6 * wind + 40. * pitch,
                   11. * side + 3.8 * wind - 78. * lean, 3.2 * hop + 1.3 * side * side),
                mm(1.2 * hop + .56 * wind + 13. * pitch, 2.85 * fast + 1.15 * wind - 19. * lean,
                   1.1 * hop + .46 * wind),
                mm(3.8 * side - 1.3 * wind, 1.7 * hop + .84 * wind, .84 * side + .51 * wind)};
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
        Brows,
        Press
    };
    std::array<float, ActionCount> weight{};
    float gazeX{}, gazeY{}, convergence{.0037f};
    std::array<float, AccentCount> accents{};
    float bias{};
    std::array<float, AccentCount> muscles(float y) const
    {
        std::array<float, AccentCount> out = accents;
        float side = std::clamp(0.5f + y * 24.f, 0.f, 1.f);
        const float pull = bias * (2.f * side * side * (3.f - 2.f * side) - 1.f);
        const float open = 1.f - weight[Blink];
        out[Knit] *= 1.f + .38f * pull;
        out[Worry] *= 1.f - .53f * pull;
        out[Cheek] *= open * (1.f + .23f * pull);
        out[Frown] *= 1.f - .22f * pull;
        out[Dimple] *= 1.f + .8f * pull;
        return out;
    }

    float tongueTip{}, tongueBack{};
    HairMotion hair;
    // Head basis in upper-body space. Its transpose cancels the
    // head turn at the sternum, including the roll of a listening pose.
    std::array<Point, 3> collar{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    Point counter(Point p, float blend) const
    {
        auto project = [&](Point a) { return a.x * p.x + a.y * p.y + a.z * p.z; };
        Point target{project(collar[0]), project(collar[1]), project(collar[2])};
        p += (target - p) * blend;
        return p;
    }
    // The eye atlas spans 60 mm horizontally and 54 mm vertically per
    // UV unit. Rotate the iris over a 12 mm eyeball, countering head
    // motion until the target moves outside a comfortable visual field.
    void attend(double yaw, double pitch)
    {
        const double h = std::clamp(yaw, -.32, .32);
        const double v = std::clamp(pitch, -.185, .17);
        gazeX -= float(.197 * std::sin(h));
        gazeY += float(.215 * std::sin(v));
        weight[Blink] += (1.f - weight[Blink]) * float(std::clamp(.024 - v * .63, 0., .158));
    }

    // An observer a few steps away needs less vergence than a listener
    // just across the table. Use eye separation in the unscaled head
    // frame. The yaw projection keeps the gaze stable on oblique shots.
    void focus(double distance, double yaw)
    {
        const double span = .0315 * std::max(0., std::cos(yaw));
        convergence = float(.197 * std::sin(std::atan2(span, std::max(.61, distance))));
    }

    static Expression sample(double time, unsigned seed, bool posing, bool smiling, double speech = -1.)
    {
        auto soften = [](double x) {
            x = std::clamp(x, 0., 1.);
            return x * x * (3. - 2. * x);
        };
        double offset = double(seed % 373) * .091;
        double t = time + offset;
        double cycle = 3.21 + .136 * (seed % 13);
        double phase = std::remainder(t + .13 * std::sin(.79 * t), cycle);
        // The upper and lower rims meet briefly before opening. A held
        // closure also reads as a blink at lower rendering frame rates.
        double gap = std::max(0., std::abs(phase) - .013);
        double lid = soften(1. - gap / (phase > 0 ? .136 : .075));
        double pulse = speech >= 0. ? soften(speech * 10.) * soften((3.15 - speech) * 6.) : 0.;
        // Let the jaw settle between groups of syllables. Give each speaker
        // their own tempo and allow a smile to precede a spoken response.
        double tempo = .925 + (seed % 12) * .014;
        double voice = tempo * speech;
        double pause = soften((std::abs(voice - 1.38) - .054) * 7.5);
        double vowel = (.5 + .5 * std::sin(20.4 * voice + 1.24 * std::sin(8.7 * voice))) * pause;
        double round = soften(.5 + .65 * std::cos(voice * 11.4)) * pause;
        double ease = .5 + .5 * std::sin(t * 1.32 + .14 * std::sin(t * 3.1));
        Expression e;
        e.weight[Blink] = posing ? 0.f : float(lid + (1. - lid) * (.021 + .032 * ease));
        e.weight[Open] = float(pulse * (.022 + .894 * vowel) * (.90 + .10 * std::sin(voice * 5.7)));
        e.weight[Smile] = smiling ? float(.63 + .13 * ease - .23 * pulse)
                                  : float(.035 + .104 * ease + pulse * .047 * (1. - round));
        e.weight[Round] = float(.54 * round * pulse * (1. - .43 * vowel));
        e.weight[Brows] =
            float((.042 + .08 * ease + pulse * (.185 + .174 * std::sin(voice * 4.4))) * (1. - lid));
        if (!posing)
        {
            // Fixations and short saccades, with an occasional look aside
            // during the pause. Resting eyes converge again independently.
            double aside = soften((std::sin(t * .827) - .877) * 8.) * (seed & 1 ? 1. : -1.);
            e.gazeX = float(.0036 * std::tanh(std::sin(t * 2.07) * 9.) + .0012 * std::sin(t * 4.7) +
                            .017 * aside + .013 * (1. - pause) * pulse);
            e.gazeY = float(.0026 * std::tanh(std::sin(t * 1.26) * 8.) - .005 * std::abs(aside));
        }
        return e;
    }

    void speak(const Speech::Pose& pose)
    {
        weight[Open] = pose.jaw;
        tongueTip = pose.tongueTip;
        tongueBack = pose.tongueBack;
        weight[Round] = pose.round;
        weight[Press] = pose.press;
        weight[Smile] = std::clamp(
            weight[Smile] * (1.f - .57f * pose.round - .35f * pose.press) + .34f * pose.spread, 0.f, 1.f);
        auto& lid = weight[Blink];
        lid = lid + (1.f - lid) * pose.blink;
        weight[Brows] = std::min(.85f, weight[Brows] + pose.brow * (1.f - lid));
        gazeX += .015f * pose.glance;
        gazeY -= .012f * std::abs(pose.glance);
    }

    std::array<float, 2> eyeShift(float side) const
    {
        // The two UV islands tilt in opposite directions. Invert the local
        // 60/54 mm Jacobian so a horizontal look does not part the eyes
        // vertically. Neutral convergence is about 0.22 mm per eye.
        const float s = side > 0 ? 1.f : -1.f;
        const float x = gazeX + s * convergence;
        const float y = gazeY + s * .0038f;
        constexpr float unit = 760.f / 4096.f / (1.f + .13f * .13f);
        return {(x + s * .13f * y) * unit, (y - s * .13f * x) * unit};
    }

    // The upper lid follows a rising iris. One vertical UV unit on the
    // globe is 54 mm. The central closure delta is about 8 mm. Lift a
    // resting lid by half a millimetre, relax it for a downward glance
    // and follow about 70 percent of the iris travel when looking up.
    // Use the actor's own margin, crease and lash roots. Converge to
    // the original blink as the rims meet.
    float lidRise() const
    {
        const float open = 1.f - weight[Blink];
        return std::clamp(.068f + 4.72f * gazeY, 0.f, .225f) * open * open;
    }

    float blinkWeight(float descent) const
    {
        const float upper = std::clamp(-descent / 12.f, 0.f, 1.f);
        return weight[Blink] - lidRise() * upper;
    }

    // The tongue moves from the lowered jaw position toward the palate.
    // Keep the root attached and leave the tongue behind the front teeth.
    float tongueOpen(float x) const
    {
        auto ease = [](float u) {
            u = std::clamp(u, 0.f, 1.f);
            return u * u * (3.f - 2.f * u);
        };
        const float tip = ease((x - .054f) / .023f);
        const float arch = (1.f - tip) * ease((x - .026f) / .022f);
        return weight[Open] - (weight[Open] + .116f) * (tongueTip * tip + tongueBack * arch);
    }

    Vertex apply(const Vertex& neutral, const Blend& shape, const Delta* eyelid = nullptr,
                 const Inflection* extra = nullptr) const
    {
        Vertex v = neutral;
        auto point = [](const int8_t* x) { return Point{float(x[0]), float(x[1]), float(x[2])}; };
        for (size_t j = 0; j < weight.size(); ++j)
        {
            auto& d = eyelid && j == Blink ? *eyelid : shape[j];
            const float w = j == Blink                             ? blinkWeight(float(d.move[2]))
                            : j == Open && v.kind == float(Tongue) ? tongueOpen(neutral.p.x)
                                                                   : weight[j];
            v.p += point(d.move) * (MotionScale * w);
            v.normal += point(d.slope) * (w / 63.f);
        }
        if (extra)
        {
            const auto alpha = muscles(neutral.p.y);
            for (unsigned i = 0; i < AccentCount; ++i)
            {
                const auto& d = (*extra)[i];
                v.p += point(d.move) * (MotionScale * alpha[i]);
                v.normal += point(d.slope) * (alpha[i] / 63.f);
            }
        }
        if (v.collar > 0)
        {
            v.p = counter(v.p, v.collar);
            v.normal = counter(v.normal, v.collar);
        }
        v.normal = v.normal.unit();
        if (v.kind == float(Eye))
        {
            const auto delta = eyeShift(v.p.y);
            v.u += delta[0];
            v.v += delta[1];
        }
        return v;
    }
};
} // namespace SeoulCast
