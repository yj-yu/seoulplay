// Binary art, rig and animation regression tests. No GL or Unreal installation required.
#include "CastMotion.h"
#include "CastFeatures.h"
#include "CastEmotion.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace SeoulCast;

float squared(Point v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// Orthographic visibility across the eyes or lip seam. Ignore makeup
// and fine strands that would otherwise hide an opening.
template <Material target = Eye, bool pupil = false>
static std::array<unsigned, 2> aperture(const Surface& face, const std::vector<Vertex>& skin, float turn,
                                        float pitch)
{
    constexpr bool socket = target == Eye || target == Tear;
    constexpr int width = socket ? 540 : 398, height = socket ? 125 : 259;
    constexpr float bottom = socket ? .021f : -.071f;
    struct Pixel
    {
        float depth;
        bool visible;
    };
    std::vector<Pixel> buf(width * height);
    auto project = [=](Point p) {
        p.y = 5000.f * (p.y + turn * (p.x - .09f)) + .5f * width;
        p.z = 5000.f * (p.z + pitch * (p.x - .09f) - bottom);
        return p;
    };
    for (size_t i = 0; i < face.detail.size(); i += 3)
    {
        auto ia = face.detail[i];
        auto kind = face.corners[ia].kind;
        if (kind != Skin && kind != target && kind != Mouth && !(target == Tear && kind == Eye))
            continue;
        // The lower tear film stays visible when the eye closes. Check
        // only the small medial fold housed on the other UV strip.
        if (target == Tear && kind == Tear && skin[ia].v * 4096.f >= 3000.f)
            continue;
        auto a = project(skin[ia].p);
        auto b = project(skin[face.detail[i + 1]].p);
        auto c = project(skin[face.detail[i + 2]].p);
        if (std::max({a.x, b.x, c.x}) < .053f)
            continue;
        int left = std::max(0, int(std::min({a.y, b.y, c.y})));
        int right = std::min(width - 1, int(std::max({a.y, b.y, c.y})));
        int low = std::max(0, int(std::min({a.z, b.z, c.z})));
        int high = std::min(height - 1, int(std::max({a.z, b.z, c.z})));
        auto u = b - a, v = c - a;
        float area = u.y * v.z - u.z * v.y;
        if (std::abs(area) < 1.e-8f)
            continue;
        for (int z = low; z <= high; ++z)
            for (int y = left; y <= right; ++y)
            {
                float s = y + .5f - a.y, t = z + .5f - a.z;
                float j = (s * v.z - t * v.y) / area, k = (t * u.y - s * u.z) / area;
                if (j < -.0001f || k < -.0001f || j + k > 1.0001f)
                    continue;
                float x = a.x + j * u.x + k * v.x;
                auto& hit = buf[z * width + y];
                if (x <= hit.depth)
                    continue;
                hit = {x, kind == target};
                if constexpr (pupil)
                {
                    if (kind != Eye)
                        continue;
                    // Match the rotated UV islands used by both renderers.
                    // Only count the core of the pupil in daylight.
                    const auto& s0 = skin[ia];
                    const auto& s1 = skin[face.detail[i + 1]];
                    const auto& s2 = skin[face.detail[i + 2]];
                    const bool rightEye = s0.p.y > 0.f;
                    const float u = (1.f - j - k) * s0.u + j * s1.u + k * s2.u;
                    const float v0 = (1.f - j - k) * s0.v + j * s1.v + k * s2.v;
                    const float du = (u * 4096.f - 4.f) / 760.f - (rightEye ? .295f : .704f);
                    const float dv = (v0 * 4096.f - 2788.f) / 760.f - (rightEye ? .704f : .296f);
                    const float slope = rightEye ? .13f : -.13f;
                    const float p = du - slope * dv, q = .914f * (dv + slope * du);
                    hit.visible = p * p + q * q < .032f * .032f;
                }
            }
    }
    std::array<unsigned, 2> visible{};
    for (int i = 0; i < width * height; ++i)
        visible[i % width >= width / 2] += buf[i].visible;
    return visible;
}

// Inspect real triangles at five samples per millimetre. A missing
// commissure used to expose enamel on either side of a closed mouth,
// even though the centre of the lower lip was inside the upper one.
static void lipContact(const Surface& face, const std::vector<Vertex>& skin)
{
    auto posed = skin;
    for (auto [channel, amount] :
         {std::pair{Expression::Open, 0.f}, {Expression::Open, 1.f}, {Expression::Press, 1.f},
          {Expression::Smile, .70f}, {Expression::Round, .80f}})
    {
        Expression e;
        e.weight[channel] = amount;
        for (size_t i = 0; i < skin.size(); ++i)
            posed[i] = e.apply(skin[i], face.poses[i]);
        for (float angle : {-.38f, 0.f, .38f})
        {
            auto teeth = aperture<Teeth>(face, posed, angle, .12f * angle);
            if (e.weight[Expression::Open] > 0)
                assert(teeth[0] + teeth[1] > 1000);
            else
                assert(!teeth[0] && !teeth[1]);
        }
    }
}

// Measure the floor relative to both edges of the nostril on the real
// face chart. A dark spot alone must not be sufficient to pass this test.
static void nasalProfile(const Surface& face, const Actor& actor, const std::vector<Vertex>& skin)
{
    for (const auto* level : {&face.detail, &face.street})
    {
        std::vector<bool> seen(skin.size());
        struct Sample
        {
            double weight{}, z{}, bounce{};
        };
        Sample probes[2][3]{};
        for (auto i : *level)
        {
            if (seen[i] || face.corners[i].kind != Skin)
                continue;
            seen[i] = true;
            const auto& v = skin[i];
            float down = v.u * 4096.f - 736.f * (actor.look.skin % 3);
            float cross = v.v * 4096.f - 1392.f * (actor.look.skin / 3) - 696.5f;
            if (down < 480 || down > 506 || std::abs(cross) > 28)
                continue;
            for (int j = 0; j < 3; ++j)
            {
                float x = (down - 486.f - 7.f * j) / 1.65f;
                float y = (std::abs(cross) - 16.6f) / 3.35f;
                float w = std::exp(-x * x - y * y);
                auto& probe = probes[cross > 0][j];
                probe.weight += w;
                probe.z += v.p.z * w;
                probe.bounce += v.ambient * w;
            }
        }
        for (auto& side : probes)
        {
            for (auto& probe : side)
            {
                assert(probe.weight > .1);
                probe.z /= probe.weight;
                probe.bounce /= probe.weight;
            }
            double depth = side[1].z - .5 * (side[0].z + side[2].z);
            assert(depth > .0034 && depth < .0053);
            assert(side[1].bounce < .40 && side[1].bounce < .7 * side[0].bounce);
        }
    }
}

// Evaluate the packed cast rather than a unit head. Spectacle hooks,
// scalp seams and the throat must retain their authored attachment points.
static void contours(const Surface& face, const Actor& actor, const std::vector<Vertex>& skin)
{
    const auto profile = Contours::forPerson(actor.look.id);
    size_t corners = 0, cheek = 0, locked = 0;
    for (size_t i = 0; i < skin.size(); ++i)
    {
        if (face.corners[i].kind != Skin)
            continue;
        auto p = actor.head[i].point();
        auto delta = skin[i].p - p;
        assert(squared(delta) <= .0068f * .0068f);
        if (p.x < -.006f || p.z >= .088f || p.z <= -.107f || std::abs(p.y) >= .081f)
        {
            assert(squared(delta) == 0.f);
            ++locked;
        }
        if (p.z > -.046f && p.z < -.034f && std::abs(p.y) > .021f && std::abs(p.y) < .029f && p.x > .074f)
        {
            assert(delta.z > .0005f);
            ++corners;
        }
        if (p.z > 0.f && p.z < .014f && std::abs(p.y) > .028f && std::abs(p.y) < .042f && p.x > .073f)
        {
            assert(delta.x > .0004f);
            ++cheek;
        }
        // The correction is symmetric. The original asymmetry remains
        // in the input landmarks, independent of triangle order.
        Point reflected{p.x, -p.y, p.z};
        profile.sculpt(reflected.x, reflected.y, reflected.z);
        reflected.y = -reflected.y;
        assert(squared(reflected - skin[i].p) < 1.e-14f);
    }
    assert(locked && corners && cheek);
}

static void lids(const Surface& face, const Actor& actor, const std::vector<Vertex>& skin)
{
    assert(actor.blink.size() == skin.size());
    auto half = skin, closed = skin, looking = skin;
    Expression e, glance;
    glance.focus(1.48, 0.);
    glance.attend(.04, .104);
    for (size_t i = 0; i < skin.size(); ++i)
    {
        looking[i] = glance.apply(skin[i], face.poses[i], &actor.blink[i]);
        e.weight[Expression::Blink] = .5f;
        half[i] = e.apply(skin[i], face.poses[i], &actor.blink[i]);
        e.weight[Expression::Blink] = 1.f;
        closed[i] = e.apply(skin[i], face.poses[i], &actor.blink[i]);
        const auto kind = face.corners[i].kind;
        if (kind != Skin && kind != Mouth && kind != Tear && kind != Lash)
            assert(squared(closed[i].p - skin[i].p) == 0.f);
    }
    // A listener slightly above eye level must still see both pupils
    // through the upper lids. The core is about 12 mm² before occlusion.
    auto visible = aperture<Eye, true>(face, looking, .0f, .11f);
    for (unsigned samples : visible)
        assert(samples >= 11 * 5 * 5);
    for (float turn : {-.38f, 0.f, .38f})
    {
        auto full = aperture(face, skin, turn, .12f * turn);
        auto partial = aperture(face, half, turn, .12f * turn);
        auto shut = aperture(face, closed, turn, .12f * turn);
        auto corner = aperture<Tear>(face, skin, turn, .12f * turn);
        auto folded = aperture<Tear>(face, closed, turn, .12f * turn);
        for (int side = 0; side < 2; ++side)
        {
            assert(corner[side] > 100 && corner[side] < .19f * full[side]);
            assert(folded[side] == 0);
            assert(full[side] > 1600);
            assert(partial[side] > .20f * full[side] && partial[side] < .71f * full[side]);
            assert(shut[side] == 0);
        }
    }
    // A rising iris should carry the upper lid with it. The lower tear
    // film stays at rest, and the same blink must still seal both eyes.
    Expression up;
    up.attend(.04, .17);
    up.focus(1.51, .04);
    up.weight[Expression::Blink] = .042f;
    up.weight[Expression::Brows] = .123f;
    up.weight[Expression::Smile] = .37f;
    auto level = up;
    level.gazeY = 0.f;
    assert(up.lidRise() > .19f && level.lidRise() > .05f && level.lidRise() < .07f);
    auto raised = skin, straight = skin;
    auto blink = up;
    blink.weight[Expression::Blink] = 1.f;
    assert(blink.lidRise() == 0.f);
    for (size_t i = 0; i < skin.size(); ++i)
    {
        auto& delta = actor.blink[i];
        straight[i] = level.apply(skin[i], face.poses[i], &delta);
        raised[i] = up.apply(skin[i], face.poses[i], &delta);
        if (delta.move[2] >= 0)
            assert(squared(straight[i].p - raised[i].p) == 0.f);
        assert(raised[i].p.z >= straight[i].p.z - .000001f);
        closed[i] = blink.apply(skin[i], face.poses[i], &delta);
    }
    auto low = aperture(face, straight, -.04f, -.17f);
    auto high = aperture(face, raised, -.04f, -.17f);
    auto pupils = aperture<Eye, true>(face, raised, -.04f, -.17f);
    auto shut = aperture(face, closed, -.04f, -.17f);
    for (int side = 0; side < 2; ++side)
    {
        assert(high[side] > low[side] && high[side] < low[side] * 1.36f);
        assert(pupils[side] >= 10 * 5 * 5);
        assert(!shut[side]);
    }
}

static void fringe(const Actor& actor, const std::vector<Vertex>& groom)
{
    const bool loose = actor.look.cut == 1 || actor.look.cut == 5;
    size_t lifted = 0;
    for (size_t i = 0; i < groom.size(); ++i)
    {
        const auto rest = actor.hair[i].point();
        auto delta = groom[i].p - rest;
        if (!loose || rest.x < .042f || rest.z > .142f || rest.z < .015f || std::abs(rest.y) > .073f)
            assert(squared(delta) == 0.f);
        assert(delta.z >= 0 && squared(delta) < .029f * .029f);
        if (delta.z > .005f)
            ++lifted;
    }
    assert(loose ? lifted > 50 : lifted == 0);
}

static void brows(const Surface& head, const Actor& actor, const std::vector<Vertex>& skin)
{
    // Warp towards the comb centre in both strips. Atlas coordinates are
    // unchanged at the root and independent of the adjacent style tiles.
    const auto& style = actor.look;
    constexpr float x0 = 772.f / 4096.f, y0 = 2788.f / 4096.f, w = 376.f / 4096.f;
    for (bool right : {false, true})
    {
        float u = x0 + (right ? 1.f : 0.f) * w;
        float center = y0 + (right ? .66f : .36f) * w;
        float sample = Contours::browUV(u, center, style.brow, style.skin < 3);
        assert(std::abs(sample - center) < .00001f);
        float edge = Contours::browUV(u, center + w * .05f, style.brow, style.skin < 3);
        assert(edge > center + .029f * w && edge < center + .046f * w);
    }
    unsigned affected = 0;
    for (size_t i = 0; i < skin.size(); ++i)
    {
        const auto& c = head.corners[i];
        if (c.kind != Brow)
            continue;
        float before = (c.v / 65535.f - y0) / w;
        float after = (skin[i].v - (style.brow / 2) * (384.f / 4096.f) - y0) / w;
        assert(after > 0 && after < 1 && (before < .553f) == (after < .553f));
        affected += std::abs(after - before) > .001f;
    }
    assert(affected > 4);
    // A close eyebrow adds four transverse samples per strand. Both edges
    // must keep a single pigment from root to tip through every expression.
    std::array<unsigned, 2> count{};
    std::set<unsigned> pigment;
    Expression raised;
    raised.weight[Expression::Brows] = 1.f;
    for (size_t i = 0; i < skin.size(); ++i)
    {
        if (skin[i].kind != float(Bristle))
            continue;
        const auto& root = head.corners[i];
        const auto shade = browSample(root, actor.look);
        assert(root.ao < 255 && shade >= 0 && shade < 1);
        pigment.insert(root.ao);
        const bool right = skin[i].p.y > 0;
        ++count[right];
        for (size_t edge = 0; edge < 8; ++edge)
        {
            const auto& c = head.corners.at(i + edge);
            assert(c.kind == Bristle && browSample(c, actor.look) == shade);
            auto v = raised.apply(skin[i + edge], head.poses[i + edge]);
            assert((v.p.y > 0) == right && std::abs(v.p.y) > .004f);
            assert(v.p.z > .019f && v.p.z < .084f);
        }
        i += 7;
    }
    assert(pigment.size() >= 150 && count[0] == 157 && count[1] == 157);
}

static void speechRig(const Surface& mesh, const std::vector<Vertex>& skin)
{
    Expression jaw, tip, back;
    jaw.weight[Expression::Open] = 1.f;
    Speech::Pose pose;
    pose.jaw = 1;
    pose.tongueTip = 1;
    tip.speak(pose);
    pose.tongueTip = 0;
    pose.tongueBack = 1;
    back.speak(pose);
    unsigned fixed = 0, lower = 0, front = 0, rear = 0;
    for (size_t i = 0; i < skin.size(); ++i)
    {
        const auto& neutral = skin[i];
        auto kind = mesh.corners[i].kind;
        if (kind != Teeth && kind != Tongue)
            continue;
        auto open = jaw.apply(neutral, mesh.poses[i]).p;
        auto lifted = tip.apply(neutral, mesh.poses[i]).p;
        auto raised = back.apply(neutral, mesh.poses[i]).p;
        if (kind == Teeth)
        {
            assert(squared(open - lifted) == 0 && squared(open - raised) == 0);
            auto delta = open - neutral.p;
            if (squared(delta) < 1.e-10f)
                ++fixed;
            else
            {
                assert(delta.z < -.004f && delta.x < -.001f);
                ++lower;
            }
        }
        else
        {
            if (neutral.p.x > .072f && lifted.z > open.z + .004f && lifted.z > raised.z)
                ++front;
            if (neutral.p.x < .055f && raised.z > open.z + .001f && raised.z > lifted.z)
                ++rear;
        }
    }
    assert(fixed > 3000 && lower > 3000 && front > 7 && rear > 30);
}

// The rigid head and the deforming jacket use separate transforms.
// Probe the lower lip of the neck inside the knit lining during a
// three-axis turn, and check that the jaw stays on the head.
static void neckline(const Surface& head, const std::vector<Vertex>& skin)
{
    assert(head.neck.size() == skin.size());
    for (double yaw : {-.95, .27, .84})
    {
        const double pitch = .16 * yaw, roll = -.13 * yaw;
        const auto basis = turn({}, pitch, yaw, roll);
        Expression face;
        bindCollar(face, pitch, yaw, roll);
        unsigned fixed = 0, pinned = 0, bending = 0;
        for (size_t j = 0; j < skin.size(); ++j)
        {
            const auto& v = skin[j];
            if (v.kind != float(Neck))
            {
                assert(v.collar == 0.f);
                continue;
            }
            const auto sample = face.apply(v, head.poses[j]);
            assert(v.collar >= 0 && v.collar <= 1);
            assert(std::abs(squared(sample.normal) - 1.f) < .001f);
            if (v.collar == 0)
            {
                ++fixed;
                assert(squared(sample.p - v.p) < 1e-13f);
            }
            else if (v.collar == 1)
            {
                ++pinned;
                const auto local = basis.dir(sample.p);
                assert(squared(local - v.p) < 1.e-12f);
                const float x = local.x + headPivot.x - .004f;
                assert(std::abs(local.z + headPivot.z - 1.416f) < .0001f);
                assert(x * x / (.048f * .048f) + local.y * local.y / (.059f * .059f) < 1);
            }
            else
                ++bending;
        }
        assert(fixed >= 90 && pinned >= 90 && bending >= 400);
    }
}

static void extraRig(Surface& head)
{
    std::ifstream file("Content/Seoul/Cast/Expressions.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> raw(std::istreambuf_iterator<char>(file), {});
    auto& map = head.muscles;
    assert(map.load(raw) && map.matches(head.corners));
    for (size_t end : std::array<size_t, 6>{0, 6, 20, 150, raw.size() / 2, raw.size() - 1})
        assert(!map.load(std::span(raw).first(end)));
    for (int offset : {0, 4, 8, 12, 20})
    {
        auto broken = raw;
        std::fill_n(broken.begin() + offset, 4, uint8_t(255));
        assert(!map.load(broken));
    }
    std::copy_n(raw.begin() + 20, 2, raw.begin() + 22);
    assert(!map.load(raw));
    assert(map.matches(head.corners));
    auto changed = head.corners;
    std::swap(changed[0], changed[1]);
    assert(!map.matches(changed));
    std::array<unsigned, AccentCount> count{};
    unsigned brows = 0, lashes = 0, guards = 0;
    for (size_t i = 0; i < map.poses.size(); ++i)
        for (unsigned channel = 0; channel < AccentCount; ++channel)
        {
            auto& d = map.poses[i][channel];
            if (!d.move[0] && !d.move[1] && !d.move[2])
                continue;
            auto kind = head.corners[i].kind;
            assert(kind != Eye && kind != Tongue);
            ++count[channel];
            brows += kind == Brow;
            lashes += kind == Lash;
            guards += kind == Bristle;
        }
    assert(*std::min_element(count.begin(), count.end()) > 500);
    assert(brows > 100 && lashes > 100 && guards > 100);
}

static void expressionLids(const Surface& face, const Actor& actor, const std::vector<Vertex>& skin)
{
    auto posed = skin;
    for (auto shade : {Acting::Reading::Grief, Acting::Reading::Resolve, Acting::Reading::Warmth})
    {
        Expression e;
        Speech::Pose phrase;
        phrase.duration = 2.;
        phrase.cue.carry = phrase.cue.accent = 1.;
        e.weight[Expression::Blink] = 1.f;
        Acting::ReadingPair{shade, shade}.play(e, actor.look.id, 1., phrase);
        for (size_t i = 0; i < skin.size(); ++i)
        {
            posed[i] = e.apply(skin[i], face.poses[i], &actor.blink[i], &face.muscles.poses[i]);
            assert(std::abs(squared(posed[i].normal) - 1.f) < .001f);
        }
        for (float turn : {-.38f, 0.f, .38f})
        {
            auto duct = aperture<Tear>(face, posed, turn, .12f * turn);
            assert(!duct[0] && !duct[1]);
            auto visible = aperture(face, posed, turn, .12f * turn);
            assert(!visible[0] && !visible[1]);
        }
    }
}

int main()
{
    std::ifstream file("Content/Seoul/Cast/Heads.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> raw(std::istreambuf_iterator<char>(file), {});
    Art art;
    std::ifstream styleFile("Content/Seoul/Cast/Hair.bin", std::ios::binary);
    assert(styleFile.good());
    std::vector<uint8_t> groomPack(std::istreambuf_iterator<char>(styleFile), {});
    assert(art.load(raw, groomPack));
    assert(!art.load(raw));
    const auto* previous = art.cast[Shelter].head.data();
    for (size_t n : std::array<size_t, 5>{0, 7, 19, groomPack.size() / 2, groomPack.size() - 1})
        assert(!art.load(raw, std::span(groomPack).first(n)));
    for (auto field : {0, 4, 8, 23, 24, 28})
    {
        groomPack[field] ^= 1;
        assert(!art.load(raw, groomPack));
        groomPack[field] ^= 1;
    }
    groomPack.push_back(0);
    assert(!art.load(raw, groomPack));
    groomPack.pop_back();
    assert(art.cast[Shelter].head.data() == previous);
    // Test corrupted counts, broken welds, truncation and an extra object.
    // A failed hot load must keep the previous good cast intact.
    for (size_t end : std::array<size_t, 5>{0, 7, 27, raw.size() / 2, raw.size() - 1})
        assert(!art.load(std::span(raw).first(end), groomPack));
    for (int offset : {0, 4, 12, 16, 24, 32, 34})
    {
        auto copy = raw;
        std::fill_n(copy.begin() + offset, 2, uint8_t(255));
        assert(!art.load(copy, groomPack));
    }
    // A SPH3 pack ends after the group payloads. Its shared blink
    // channel must still work when no per-character stream follows.
    auto bytes = [](const Surface& s) {
        return 5 * sizeof(uint32_t) + s.corners.size() * sizeof(Corner) + s.poses.size() * sizeof(Blend) +
               (s.detail.size() + s.street.size()) * sizeof(uint16_t);
    };
    size_t footer = 8 + bytes(art.head);
    for (const auto& a : art.cast)
        if (!a.head.empty())
            footer += sizeof(Shape) + a.head.size() * (1 + sizeof(Packed));
    assert(footer + 24 < raw.size() && raw[3] == '5');
    for (auto byte : {footer, footer + 16, footer + 20, footer + 22})
    {
        auto broken = raw;
        std::fill_n(broken.begin() + byte, 2, uint8_t(255));
        assert(!art.load(broken, groomPack));
    }
    auto duplicate = raw;
    std::copy_n(raw.begin() + footer + 20, 2, duplicate.begin() + footer + 22);
    assert(!art.load(duplicate, groomPack));
    raw.push_back(0);
    assert(!art.load(raw, groomPack));
    raw.pop_back();
    {
        // Reassemble both original layouts from the very same geometry.
        Art legacy;
        raw.erase(raw.begin() + footer, raw.begin() + footer + 16);
        raw.insert(raw.begin() + footer, groomPack.begin() + 24, groomPack.end());
        raw[3] = '4';
        assert(legacy.load(raw));
        assert(legacy.cast[Shelter].blink.size() == art.cast[Shelter].blink.size());
        assert(legacy.styles[0].detail == art.styles[0].detail);
        raw[3] = '3';
        assert(legacy.load(std::span(raw).first(footer + groomPack.size() - 24)));
        assert(legacy.cast[Shelter].blink.empty());
    }
    assert(art.head.detail.size() > art.head.street.size() * 2);
    extraRig(art.head);
    assert(art.head.poses.size() == art.head.corners.size());
    for (auto index : art.head.street)
    {
        auto kind = art.head.corners[index].kind;
        assert(kind != Tongue && kind != Lash && kind != Tear && kind != Bristle);
    }
    std::set<unsigned> styles;
    unsigned heads = 0;
    for (unsigned i = 9; i <= Last; ++i)
    {
        const auto& actor = art.cast[i];
        if (i == Robot)
        {
            assert(actor.head.empty() && actor.hair.empty());
            continue;
        }
        assert(actor.look.id == i);
        auto f = features(i);
        assert(f.scatter > 0 && f.scatter <= 1 && f.growth >= 0 && f.growth <= 1);
        assert(f.lip > 0 && f.lip <= 1 && f.radius >= 0 && f.radius < 5);
        if (f.radius > 0)
            assert(f.u >= 300 && f.u <= 650 && std::abs(f.v) <= 220);
        styles.insert(actor.look.cut);
        auto skin = art.head.vertices(actor);
        auto hair = art.styles[actor.look.cut].vertices(actor);
        assert(!hair.empty() && !skin.empty());
        contours(art.head, actor, skin);
        fringe(actor, hair);
        neckline(art.head, skin);
        nasalProfile(art.head, actor, skin);
        lids(art.head, actor, skin);
        expressionLids(art.head, actor, skin);
        brows(art.head, actor, skin);
        speechRig(art.head, skin);
        lipContact(art.head, skin);
        std::array<int, MaterialCount> material{};
        for (const auto* mesh : {&skin, &hair})
        {
            for (const auto& v : *mesh)
            {
                assert(v.kind >= 0 && v.kind < float(MaterialCount));
                assert(squared(v.p) < .36f && std::abs(squared(v.normal) - 1.f) < .001f);
                assert(v.u >= 0 && v.u <= 1 && v.v >= 0 && v.v <= 1);
                assert(v.ambient > .1 && v.ambient <= 1);
                ++material[int(v.kind)];
            }
        }
        for (int count : material)
            assert(count > 0);
        assert(*std::min_element(actor.faceAO.begin(), actor.faceAO.end()) < 174);
        for (unsigned j = 0; j < ActionCount; ++j)
        {
            Expression e;
            e.weight[j] = 1;
            unsigned moved = 0, tongue = 0;
            for (size_t p = 0; p < skin.size(); ++p)
            {
                Vertex v = e.apply(skin[p], art.head.poses[p], &actor.blink[p]);
                float d = squared(v.p - skin[p].p);
                assert(std::abs(squared(v.normal) - 1.f) < .001f && d < .001f);
                if (d > 1.e-8f)
                {
                    ++moved;
                    tongue += v.kind == float(Tongue);
                }
            }
            assert(moved > 50);
            if (j == Expression::Open)
                assert(tongue > 50);
        }
        const auto& cut = art.styles[actor.look.cut];
        auto axes = TextureAxes::gather(hair.size(), cut.detail,
                                         [&](uint16_t j) -> const Vertex& { return hair[j]; });
        auto motion = HairMotion::sample(1.42, i, .85, 1., 6.6, 2.85);
        size_t roots = 0, ribbons = 0, scalp = 0, solid = 0;
        assert(cut.detail.size() > 3 * cut.street.size());
        for (size_t j = 0; j < hair.size(); ++j)
        {
            auto v = hair[j];
            assert(std::isfinite(squared(axes[j].across)) && std::isfinite(squared(axes[j].along)));
            if (v.u * 4096.f > 2220.f && v.v * 4096.f > 940.f && v.v * 4096.f < 1026.f)
            {
                assert(v.p.z > -.032f && v.p.z < .198f);
                ++roots;
            }
            // Hair colour can taper independently of the AO obtained
            // from the combined head and groom. Each style needs a root
            // transition and a denser outer contour, even on a close crop.
            assert(std::abs(v.ambient - actor.hairAO[j] / 255.f) < 1.e-6f);
            scalp += cut.corners[j].ao < 245;
            solid += cut.corners[j].ao >= 216;
            ribbons += v.v > .963f && v.u < .52f;
            auto d = motion.apply(v.p, actor.look.cut) - v.p;
            assert(squared(d) < .036f * .036f);
            if (v.p.z >= .109f || !HairMotion::loose(actor.look.cut))
                assert(squared(d) == 0.f);
        }
        assert(actor.look.cut == 5 ? roots == 0 : roots > 1000);
        assert(scalp > 100 && solid > hair.size() / 3 && ribbons > 10000);
        ++heads;
    }
    assert(styles.size() == StyleCount && heads == Faces);
    int blinks = 0;
    float peak = 0.f;
    for (int i = 0; i < 1200; ++i)
    {
        double time = i / 120.;
        auto e = Expression::sample(time, 39, false, false, time);
        double speed = 7. * i / 1200.;
        auto sway = HairMotion::sample(time, 47, time * speed, 1., speed, 2.85);
        auto wrap = HairMotion::sample(time, 47, time * speed + 6.28318530718, 1., speed, 2.85);
        auto crown = Point{.008f, .042f, .142f};
        auto tip = Point{.004f, -.088f, -.188f};
        assert(squared(sway.apply(crown, 5) - crown) == 0.);
        assert(squared(sway.apply(tip, 5) - wrap.apply(tip, 5)) < 1.e-10f);
        assert(squared(sway.apply(tip, 5) - tip) < .036f * .036f);
        auto pose = Expression::sample(time, 39, true, true);
        assert(pose.weight[Expression::Blink] == 0 && pose.weight[Expression::Smile] > .5f);
        assert(pose.gazeX == 0 && pose.gazeY == 0);
        auto lips = Expression::sample(time, 39, false, false);
        lips.speak(Speech::sample({"목요일, 맞죠?", "그날 밤도요."}, time, 39));
        for (auto w : lips.weight)
            assert(std::isfinite(w) && w >= 0 && w <= 1);
        assert(lips.weight[Expression::Open] + lips.weight[Expression::Press] <= 1.0001f);
        auto glance = e;
        glance.attend(.18, -.11);
        assert(glance.gazeX < e.gazeX && glance.gazeY < e.gazeY);
        assert(glance.weight[Expression::Blink] >= e.weight[Expression::Blink]);
        for (float side : {-1.f, 1.f})
        {
            const auto uv = glance.eyeShift(side);
            const float u = uv[0] * 4096.f / 760.f, v = uv[1] * 4096.f / 760.f;
            assert(std::abs(u - side * .13f * v - glance.gazeX - side * .0037f) < 1.e-6f);
            assert(std::abs(v + side * .13f * u - glance.gazeY - side * .0038f) < 1.e-6f);
        }
        auto extreme = e;
        extreme.attend(-2., 1.57);
        assert(std::abs(extreme.gazeX) < .1f && std::abs(extreme.gazeY) < .05f);
        for (float w : e.weight)
            assert(w >= 0 && w <= 1);
        if (time > 3.15)
            assert(e.weight[Expression::Open] == 0 && e.weight[Expression::Round] == 0);
        peak = std::max(peak, e.weight[Expression::Open]);
        blinks += e.weight[Expression::Blink] > .82;
    }
    assert(peak > .75f && blinks > 4 && blinks < 64);
    std::cout << "Verified " << heads << " heads, " << styles.size()
              << " cuts, visibility, UVs, six speech and five acting channels, speech, three-view eyelid "
                 "closure, lip contact, blink timing, "
                 "posing and rejected "
                 "damaged packs\n";
}
