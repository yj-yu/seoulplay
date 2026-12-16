#pragma once
#include "Wardrobe.h"

namespace SeoulCast
{
// Grade the jacket, trousers and straps in bind space. The measurements
// are increments in metres, not scales of the skeleton. Keep the same
// landmarks for contacts with a hand rail, guitar or counter.
struct Cut
{
    float chest, waist, hip;
    float shoulder, middle, seat;
    static constexpr unsigned Count = 9;

    static constexpr unsigned forPerson(unsigned person)
    {
        // In visual ID order. Work uniforms use the same grade as street
        // clothing. The five fitting-room looks share the original pattern.
        constexpr unsigned grades[] = {
            3, 5, 2, 1, 4, 8, 7, 2, 1, 4, 2, 6, 5, 2, 1, 8, 5, 4, 2, 7, 3, 8, 5, 1, 6, // 9..33
            0, 0, 0, 0, 0, 2, 3, 8, 1, 6, 2, 0, 4, 7, 5,                               // 34..48
            1, 2, 5, 4, 3, 7, 6, 1, 8, 5, 3, 2, 6, 7, 1, 8, 3, 4, 2, 3, 1, 6, 5, 8,    // 49..72
            2, 4, 5, 8, 3, 1, 7, 6, 5, 4, 1, 3, 6, 2, 7, 1, 5, 8, 4, 3, 2, 6, 7        // 73..95
        };
        static_assert(std::size(grades) == Last - 8);
        return person >= 9 && person <= Last ? grades[person - 9] : 0;
    }

    static constexpr Cut measure(unsigned grade)
    {
        // Change front depth and half-width independently at three levels.
        constexpr Cut patterns[Count] = {{},
                                         {-.018f, -.024f, -.013f, -.021f, -.018f, -.010f},
                                         {-.009f, -.017f, .004f, -.013f, -.011f, .011f},
                                         {.022f, -.012f, -.006f, .029f, -.004f, -.003f},
                                         {.035f, .021f, .011f, .036f, .019f, .012f},
                                         {.019f, .045f, .015f, .014f, .028f, .019f},
                                         {.037f, .058f, .027f, .031f, .037f, .026f},
                                         {.012f, .002f, .022f, -.007f, .006f, .023f},
                                         {.003f, -.009f, -.006f, .012f, -.012f, -.009f}};
        return patterns[grade < Count ? grade : 0];
    }

    struct Curve
    {
        float value, rate;
        // A smooth rise with its derivative, also used for the normal.
        static Curve ramp(float x, float a, float b)
        {
            float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
            return {t * t * (3.f - 2.f * t), 6.f * t * (1.f - t) / (b - a)};
        }
        Curve operator*(Curve f) const { return {value * f.value, rate * f.value + value * f.rate}; }
    };

    struct Offset
    {
        Curve front{}, side{};
    };
    Offset contour(float z, bool sleeve) const
    {
        // The inner sleeve must meet the armhole, but the cuff must not
        // migrate across the wrist. On the lower body fade into the shin.
        const auto start = sleeve ? Curve::ramp(z, .959f, 1.208f) : Curve::ramp(z, .294f, .889f);
        const auto cap = Curve::ramp(z, 1.497f, 1.339f);
        auto layer = start * cap;
        const bool high = z > 1.055f;
        auto join = high ? Curve::ramp(z, 1.055f, 1.326f) : Curve::ramp(z, .834f, 1.055f);
        auto along = [&](float h, float w, float c) {
            const float first = high ? w : h;
            const float delta = (high ? c : w) - first;
            return layer * Curve{first + delta * join.value, delta * join.rate};
        };
        return {along(hip, waist, chest), along(seat, middle, shoulder)};
    }

    void adjust(const ClothVertex& source, Point& p, Point* normal = nullptr) const
    {
        if (p.z <= .294f || p.z >= 1.497f || source.type == 2)
            return;
        const unsigned joint = source.joints[0];
        const bool sleeve = joint == 5 || joint == 6 || joint == 10 || joint == 11;
        const auto z = contour(p.z, sleeve);
        // All plackets and layers outside the chest translate together.
        // Leave the rear panel seated against the rigid pack frame.
        const auto boundary = Curve::ramp(p.x, -.105f, .133f);
        const auto lateral = Curve::ramp(std::abs(p.y), 0.f, .209f);
        const float side = p.y < 0 ? -1.f : 1.f;
        auto inside = Curve::ramp(std::abs(p.y), .272f, .127f);
        inside.rate *= side;
        const auto forward = boundary.value * inside.value;
        p.x += forward * z.front.value;
        p.y += side * lateral.value * z.side.value;
        // Shoulder ease is already built into the sleeve patterns. Don't
        // add the full chest grade again over the deltoid. Roll both
        // sides of the armhole in the same field, including uniform tabs
        // and epaulettes. Stop short of the neck and the wrist anchors.
        const auto cap = Curve::ramp(p.z, 1.003f, 1.247f) * Curve::ramp(p.z, 1.495f, 1.421f);
        const auto edge = Curve::ramp(std::abs(p.y), .137f, .351f);
        const float dart = shoulder == 0.f ? 0.f : .045f;
        p.y -= side * dart * cap.value * edge.value;
        if (normal)
        {
            // The differential is upper triangular. Solve its transpose
            // directly to avoid tipping the woven highlights on a new fold.
            const float xx = 1.f + boundary.rate * inside.value * z.front.value;
            const float xy = boundary.value * inside.rate * z.front.value;
            const float yy = 1.f + lateral.rate * z.side.value;
            const float nx = normal->x / xx;
            const float ny = (normal->y - xy * nx) / yy;
            const float upper = ny / (1.f - dart * cap.value * edge.rate);
            const float nz = normal->z - forward * z.front.rate * nx - side * lateral.value * z.side.rate * ny;
            *normal = Point{nx, upper, nz + side * dart * cap.rate * edge.value * upper}.unit();
        }
    }

    Point at(const ClothVertex& source) const
    {
        Point p = source.position();
        adjust(source, p);
        return p;
    }

    void fit(ClothVertex& source) const
    {
        Point p = source.position(), n = source.normal();
        adjust(source, p, &n);
        auto packed = [](float value) {
            return int16_t(std::clamp(std::round(value * 16000.f), -32768.f, 32767.f));
        };
        source.p[0] = packed(p.x);
        source.p[1] = packed(p.y);
        source.n[0] = int16_t(std::round(n.x * 32767.f));
        source.n[1] = int16_t(std::round(n.y * 32767.f));
        source.n[2] = int16_t(std::round(n.z * 32767.f));
    }
};
} // namespace SeoulCast
