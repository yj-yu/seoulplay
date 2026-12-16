#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace SeoulCast
{
// Small adjustments in millimetres, in the local frame of the eye sockets.
// The same continuous field moves rim and eyeball, closed lip seam and teeth.
// Apply before welding normals, independently of the rendered LOD and time.
struct Contours
{
    float angle, chin, arch, canthus, bridge, bow, cheek;
    static constexpr Contours forPerson(unsigned id)
    {
        // Jaw angle, chin projection, brow arch, outer eye, bridge,
        // mouth corner and zygomatic prominence. Keep the long, round,
        // tapered and square profiles legible at conversation distance.
        constexpr Contours profiles[] = {
            {1.6f, 2.6f, -.8f, .96f, 1.6f, 1.7f, 1.3f},   {-2.1f, 1.4f, .6f, .52f, .7f, 2.0f, 1.4f},
            {-3.8f, 2.1f, .3f, 1.18f, 1.8f, 1.7f, 1.7f},  {-.7f, 1.0f, -.6f, .68f, 1.4f, 1.1f, 1.2f},
            {-1.5f, 1.6f, .7f, 1.26f, 1.1f, 1.9f, .8f},   {2.4f, 2.7f, -.3f, .28f, 1.8f, 1.3f, .8f},
            {-5.3f, 2.3f, .1f, .72f, 2.3f, 2.0f, 1.6f},   {.5f, .7f, -.2f, .31f, .9f, 2.2f, 1.0f},
            {-2.3f, 2.4f, 1.1f, 1.43f, 1.6f, 1.3f, 1.2f},
        };
        constexpr unsigned char choice[] = {
            0, 1, 3, 4, 7, 5, 4, 8, 2, 6, 4, 5, 1, 8, 0, 4, 2, 3, 8, 4, 7, 8, 3, 2, 0, // 9..33
            0, 4, 8, 2, 5, 7, 4, 8, 0, 3, 2, 0, 4, 8, 5,                               // 34..48
            8, 2, 1, 5, 0, 1, 0, 4, 8, 2, 3, 4, 7, 2, 8, 6, 4, 5, 2, 3, 5, 8, 1, 4,    // 49..72
            2, 0, 1, 4, 5, 0, 8, 3, 4, 2, 4, 3, 0, 8, 7, 1, 3, 4, 8, 7, 3, 5, 1        // 73..95
        };
        static_assert(sizeof(choice) == 87);
        return id >= 9 && id < 9 + sizeof(choice) ? profiles[choice[id - 9]] : Contours{};
    }

    // Match the four arcs in Tools/cast/strands.py. Broaden the
    // undercoat perpendicular to the comb without moving a single
    // projecting hair, or letting the two atlas strips bleed together.
    static float browUV(float u, float v, unsigned style, bool fine)
    {
        struct Guide
        {
            float arch, drop, peak, width;
        };
        constexpr Guide shapes[] = {{.038f, .046f, .62f, .69f},
                                    {.027f, .046f, .51f, .85f},
                                    {.020f, .026f, .48f, .65f},
                                    {.052f, .046f, .66f, .79f}};
        const auto& guide = shapes[style % 4];
        const float s = (u * 4096.f - 772.f) / 376.f;
        const float t = (v * 4096.f - 2788.f) / 376.f;
        const bool left = t < .553f;
        float along = std::clamp(((left ? s : 1.f - s) - .061f) / .88f, 0.f, 1.085f);
        float a = std::min(1.f, along / guide.peak);
        float b = std::max(0.f, (along - guide.peak) / (1.f - guide.peak));
        float rise = guide.arch * (1.f - std::pow(1.f - a, 1.45f)) -
                     (guide.drop + .30f * guide.arch) * std::pow(b, 1.56f);
        float center = left ? .36f - rise : .66f - .88f * rise;
        const float width = guide.width + (fine ? .018f : -.034f) + .103f * along;
        return v + (center - t) * (1.f - width) * (376.f / 4096.f);
    }

    static float ramp(float x, float a, float b)
    {
        float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    }

    // Left and right banks of a part have different lengths and fall.
    // Keep the original fine flyaways and vary the contour behind them.
    // The opaque base and transparent locks share the field at both LODs.
    static void fringe(float& forward, float& side, float& height, unsigned id, unsigned cut)
    {
        if ((cut != 1 && cut != 5) || height <= .015f || height >= .142f || forward <= .042f ||
            std::abs(side) >= .073f)
            return;
        struct Comb
        {
            unsigned owner;
            float part, lift, turn;
        };
        constexpr Comb combs[] = {{11, 9, 15, -5},   {18, -21, 11, 8}, {27, 16, 17, -6}, {31, -8, 10, 4},
                                  {42, 23, 15, -10}, {46, -12, 19, 6}, {51, 1, 12, -1},  {62, 16, 10, -5},
                                  {66, -18, 16, 8},  {80, -9, 14, 5},  {87, 11, 16, -6}, {91, -3, 9, 3},
                                  {16, -14, 11, 6},  {21, 11, 7, -4},  {28, -3, 14, 1},  {35, 7, 9, -4},
                                  {47, -4, 12, 5},   {56, 16, 11, -6}, {63, -16, 11, 6}, {72, 2, 9, -2},
                                  {75, -9, 6, 5},    {86, 14, 11, -4}};
        for (auto comb : combs)
        {
            if (comb.owner != id)
                continue;
            const float x = 1000 * forward, y = 1000 * side, z = 1000 * height;
            const float tips = ramp(z, 15, 49) * ramp(z, 142, 68);
            const float plane = ramp(x + .005f * y * y, 59, 90) * ramp(std::abs(y), 73, 43);
            const float blend = tips * plane;
            const float offset = y - comb.part + comb.turn * .009f * (z - 54.f);
            const float part = 1.f / (1.f + offset * offset / 315.f);
            const float wave = std::sin(offset * .128f + id * 1.06f);
            const float sweep = comb.turn - .12f * y + 1.5f * wave;
            const float fan = 1.24f * part * offset;
            const float drift = blend * (fan + sweep);
            const float arc = 2.1f + comb.lift * part + 1.76f * wave;
            height += .001f * blend * arc;
            side += .001f * drift;
            forward += .001f * (blend * (2.5f + 2.3f * part) - .007f * y * drift);
            return;
        }
    }

    void sculpt(float& forward, float& side, float& height) const
    {
        if (forward <= -.006f || height < -.107f || height > .088f)
            return;
        const float x = 1000 * forward, y = 1000 * std::abs(side), z = 1000 * height;
        const float face = ramp(x, 40, 85) * ramp(y, 67, 48);
        const float ridge = ramp(x, 76, 99) * ramp(y, 16, 4) * ramp(z, -26, 2) * ramp(z, 42, 14);
        const float malar = face * ramp(y, 12, 31) * ramp(z, -25, 6) * ramp(z, 27, 13);
        const float lip = face * ramp(z, -15, -32) * ramp(z, -69, -50) * ramp(y, 45, 27);
        const float tip = ramp(x, 30, 74) * ramp(y, 52, 18) * ramp(z, -51, -80) * ramp(z, -107, -91);
        forward += .001f * (bridge * ridge + cheek * malar + chin * tip + .74f * lip);

        // Gently sweep the temporal corner and taper the arch, leaving
        // the nose pads, temples and hairline at their original anchors.
        const float eye =
            ramp(x, 46, 75) * ramp(y, 13, 46) * ramp(y, 66, 49) * ramp(z, 8, 26) * ramp(z, 64, 47);
        const float brow =
            ramp(x, 45, 74) * ramp(y, 10, 36) * ramp(y, 58, 40) * ramp(z, 44, 54) * ramp(z, 88, 62);
        const float edge = ramp(y, 6, 27);
        height += .001f * (arch * brow + canthus * eye + bow * edge * lip + .72f * malar + 1.25f * tip);

        const float jaw =
            ramp(x, -6, 35) * ramp(y, 24, 52) * ramp(y, 81, 62) * ramp(z, 0, -41) * ramp(z, -99, -67);
        const float wing =
            ramp(x, 71, 96) * ramp(y, 1, 15) * ramp(y, 30, 16) * ramp(z, 20, -1) * ramp(z, -33, -17);
        const float taper = tip * ramp(y, 6, 23);
        side += std::copysign(.001f, side) *
                (angle * jaw - .80f * bridge * wing - 1.24f * taper + .46f * edge * lip);
    }
};
} // namespace SeoulCast
