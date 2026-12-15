#pragma once
#include "CastGeometry.h"

namespace SeoulCast
{
// Linear reference for each of the six source face islands. Measured on
// both cheeks, away from hair and lips. Recolour relative to the source
// pigment so a change in age does not also change the intended skin tone.
constexpr Point neutralSkin(unsigned index)
{
    constexpr Point reference[] = {{.78f, .46f, .30f}, {.75f, .44f, .29f}, {.69f, .32f, .18f},
                                   {.64f, .36f, .25f}, {.69f, .37f, .23f}, {.57f, .19f, .09f}};
    return reference[index < std::size(reference) ? index : 0];
}

// Marks live in pixels on the neutral hm08 face island, with the second
// coordinate measured across the centre seam. They follow the eyelids and
// mouth through the pose and survive a change of hair colour or coat.
struct Features
{
    float scatter, growth, lip;
    float u{}, v{}, radius{};
};

constexpr Features features(unsigned id)
{
    constexpr Features faces[] = {
        {.04f, .09f, .19f}, // Jinwoo
        {.28f, .00f, .46f, 476, -95, 2.3f},
        {.12f, .38f, .16f},
        {.66f, .00f, .44f, 450, 67, 1.75f}, // Gaeul
        {.22f, .62f, .18f},
        {.10f, .31f, .12f, 527, -63, 1.8f},
        {.18f, .00f, .60f},
        {.01f, .00f, .81f, 433, -81, 1.6f},
        {.20f, .00f, .52f},
        {.06f, .78f, .02f, 478, 46, 1.4f},
        {.03f, .00f, .82f},
        {.22f, .16f, .29f},
        {.31f, .00f, .23f, 507, 71, 2.7f},
        {.06f, .00f, .34f},
        {.34f, .44f, .06f},
        {.08f, .00f, .75f, 535, 45, 1.45f},
        {.57f, .00f, .28f},
        {.02f, .85f, .08f}, // Gwangsu
        {.12f, .00f, .49f, 470, -48, 1.6f},
        {.22f, .00f, .72f},
        {.47f, .53f, .07f},
        {.02f, .00f, .42f, 412, 103, 1.3f},
        {.21f, .78f, .16f, 549, -75, 2.2f},
        {.05f, .00f, .67f},
        {.08f, .23f, .12f},
        {.06f, .17f, .14f}, // Player cuts
        {.15f, .00f, .64f},
        {.06f, .00f, .42f},
        {.05f, .00f, .67f},
        {.16f, .54f, .15f},
        {.17f, .49f, .25f}, // Clients
        {.38f, .00f, .46f, 453, -82, 1.7f},
        {.02f, .00f, .59f},
        {.21f, .21f, .16f},
        {.41f, .68f, .19f},
        {.08f, .00f, .91f},
        {}, // Duri
        {.18f, .00f, .35f, 520, 61, 1.6f},
        {.13f, .00f, .58f, 438, -85, 1.8f}, // Sora
        {.14f, .91f, .17f, 511, 103, 2.2f},
        {.08f, .51f, .16f, 541, -82, 1.74f}, // Commuters
        {.24f, .00f, .52f},
        {.31f, .00f, .39f, 465, 62, 2.02f},
        {.39f, .62f, .09f},
        {.14f, .08f, .29f},
        {.74f, .00f, .52f},
        {.12f, .87f, .11f, 438, -60, 2.42f},
        {.29f, .00f, .78f},
        {.07f, .48f, .14f},
        {.17f, .00f, .43f, 480, -74, 2.66f},
        {.26f, .69f, .13f},
        {.52f, .00f, .62f, 435, 108, 1.88f},
        {.12f, .02f, .11f},
        {.07f, .00f, .23f},
        {.33f, .00f, .46f, 480, -91, 2.65f},
        {.03f, .66f, .13f},
        {.12f, .00f, .27f},
        {.03f, .46f, .16f, 484, 81, 1.63f},
        {.14f, .00f, .36f},
        {.21f, .05f, .23f},
        {.56f, .95f, .13f},
        {.35f, .00f, .69f, 556, -60, 2.07f},
        {.18f, .00f, .46f},
        {.10f, .00f, .49f},
        // Field interviews.
        {.31f, .00f, .71f, 486, -80, 2.13f},
        {.24f, .73f, .12f},
        {.49f, .00f, .26f, 451, 74, 2.81f},
        {.16f, .00f, .58f, 433, 89, 1.73f},
        {.09f, .53f, .17f},
        {.06f, .17f, .24f, 500, 85, 1.85f},
        {.36f, .00f, .38f, 560, -60, 1.65f},
        {.35f, .88f, .07f},
        {.14f, .00f, .77f, 458, -128, 2.09f},
        {.57f, .00f, .48f},
        {.13f, .00f, .34f, 480, 111, 2.62f},
        {.31f, .97f, .10f},
        {.24f, .74f, .16f, 411, -95, 2.21f},
        {.09f, .00f, .68f},
        {.08f, .22f, .16f},
        {.19f, .00f, .59f, 468, 95, 2.93f},
        {.19f, .61f, .17f},
        {.11f, .00f, .31f},
        {.41f, .00f, .41f, 495, -96, 1.79f},
        {.14f, .70f, .11f},
        {.19f, .00f, .28f, 499, 87, 2.24f},
        {.13f, .67f, .15f},
        {.32f, .00f, .63f, 433, 82, 1.74f},
    };
    static_assert(std::size(faces) == Last - 8);
    return id > 8 && id <= Last ? faces[id - 9] : Features{};
}
} // namespace SeoulCast
