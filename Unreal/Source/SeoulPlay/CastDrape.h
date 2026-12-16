#pragma once
#include "CastCut.h"

// A collar is fixed to the upper body. Sample actual shoulders, lapels,
// hoods and straps in a set of parallel sagittal slices. The upper hull of
// each slice is a fan of contact planes from back through top to front.
namespace SeoulCast
{
struct Drape
{
    static constexpr unsigned Lanes = 13;
    static constexpr float Step = .016f;
    static constexpr Point Axis[] = {
        {-1, 0, 0}, {-.92387953f, 0, .38268343f}, {-.70710678f, 0, .70710678f}, {-.38268343f, 0, .92387953f},
        {0, 0, 1},  {.38268343f, 0, .92387953f},  {.70710678f, 0, .70710678f},  {.92387953f, 0, .38268343f},
        {1, 0, 0}};
    static constexpr unsigned Rays = std::size(Axis);
    std::array<float, Lanes * Rays> planes{};

    static constexpr bool needed(unsigned cut) { return cut == 4 || cut == 5 || cut == 7; }
    static float height(Point v, Point n) { return v.x * n.x + v.z * n.z; }

    void fit(const Wardrobe& wardrobe, unsigned outfit, Kit kit, unsigned grade = 0)
    {
        planes.fill(-1.f);
        auto add = [&](Point a, Point b) {
            if (a.y > b.y)
                std::swap(a, b);
            int first = std::max(-int(Lanes) + 1, int(std::ceil(a.y / Step)));
            int last = std::min(int(Lanes) - 1, int(std::floor(b.y / Step)));
            for (int i = first; i <= last; ++i)
            {
                float t = (i * Step - a.y) / std::max(b.y - a.y, 1.e-8f);
                Point p = a + (b - a) * std::clamp(t, 0.f, 1.f) - headPivot;
                if (p.z < -.354f)
                    continue;
                for (unsigned k = 0; k < Rays; ++k)
                {
                    auto& h = planes[std::abs(i) * Rays + k];
                    h = std::max(h, height(p, Axis[k]));
                }
            }
        };
        const auto pattern = Cut::measure(grade);
        auto sectionHull = [&](unsigned part) {
            const auto& mesh = wardrobe.sets[part];
            std::vector<Point> fitted;
            fitted.reserve(mesh.vertices.size());
            for (const auto& v : mesh.vertices)
                fitted.push_back(grade ? pattern.at(v) : v.position());
            for (size_t i = 0; i < mesh.detail.size(); i += 3)
            {
                const auto* ids = mesh.detail.data() + i;
                auto a = fitted[ids[0]];
                auto b = fitted[ids[1]];
                auto c = fitted[ids[2]];
                if (std::max({a.z, b.z, c.z}) < headPivot.z - .354f)
                    continue;
                add(a, b);
                add(b, c);
                add(c, a);
            }
        };
        sectionHull(outfit);
        if (kit != Kit::None)
            sectionHull(section(outfit, kit));
        // Keep a lock wide enough to bridge the lip of a raised seam
        // even when the next cross-section has dropped to shoulder level.
        auto measured = planes;
        for (unsigned i = 0; i < planes.size(); ++i)
        {
            if (i >= Rays)
                planes[i] = std::max(planes[i], measured[i - Rays] - .004f);
            if (i + Rays < planes.size())
                planes[i] = std::max(planes[i], measured[i + Rays] - .004f);
        }
    }

    // The lower lengths lean with the coat. Carry the same change of
    // frame into the shading axes so highlights do not swivel with the chin.
    static float anchor(float z)
    {
        float t = std::clamp((-z - .016f) / .146f, 0.f, 1.f);
        return .91f * t * t * (3.f - 2.f * t);
    }

    // Keep this transform paired with Desktop/shaders/drape.glsl. Sweep
    // toward the nearest open side without a binary front/back switch as
    // the head turns. The tips inherit less rotation than the roots.
    Point slide(const Expression& face, Point rest, Point moved) const
    {
        if (rest.z >= -.016f)
            return moved;
        auto ease = [](float t) {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3.f - 2.f * t);
        };
        auto& c = face.collar;
        auto p = c[0] * moved.x + c[1] * moved.y + c[2] * moved.z;
        p += (rest + (moved - rest) * .65f - p) * anchor(rest.z);
        // The free lengths below shoulder level fall inside the
        // arc swept by the upper arms, especially while running.
        float tuck = ease((-p.z - .103f) / .102f);
        p.y -= tuck * .82f * std::copysign(std::max(0.f, std::abs(p.y) - .099f), p.y);
        float lane = std::min(float(Lanes - 1), std::abs(p.y) / Step);
        auto i = std::min(unsigned(lane), Lanes - 2);
        float f = lane - i;
        // Direct the lengths behind a raised hood before testing contact.
        // Lifting every section vertically can leave an arch above the cloth.
        float raised = ease((planes[0] - .178f) / .023f);
        float back = ease((-rest.x + .023f) / .117f) * ease((-rest.z - .016f) / 0.114f);
        float rear = .092f + 0.096f * ease((.025f - p.z) / 0.137f);
        p.x -= 0.340f * raised * back * std::max(0.f, rear + p.x);
        Point path = Point{1.290f * (p.x + 0.014f), 0, std::max(.016f, p.z + 0.388f)}.unit();
        float high = planes[i * Rays + 3] + f * (planes[(i + 1) * Rays + 3] - planes[i * Rays + 3]);
        float hood = ease((high + 0.046f) / 0.025f);
        float depth = ease((-p.x + .051f) / .100f) * ease((-rest.z - .016f) / .044f);
        float margin = 0.011f + hood * depth * 0.029f;
        margin += raised * (0.013f + hood * depth * 0.020f - margin);
        float distance = .5f;
        for (unsigned k = 0; k < Rays; ++k)
        {
            float a = planes[i * Rays + k], b = planes[(i + 1) * Rays + k];
            auto n = Axis[k];
            float s = a + f * (b - a) + margin + .009f * n.z * n.z - height(p, n);
            distance = std::min(distance, s / std::max(.045f, height(path, n)));
        }
        float q = std::max(0.f, .024f - std::abs(distance));
        float push = 1.064f * std::max(0.f, distance) + q * q / .096f;
        p += path * push;
        return face.counter(p, 1.f);
    }
};
} // namespace SeoulCast
