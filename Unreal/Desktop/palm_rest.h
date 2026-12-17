#pragma once
#include "CastMotion.h"

// Angles fitted to the actual hand and elbow pivots in Wardrobe.h. The
// wrists land on separate halves of the arm rest. Keep the other hand
// folded on the knee, clear of both the pads and the outer speaker.
namespace PalmRest
{
inline void reach(SeoulCast::Motion& walk, bool mother, double tap)
{
    const int finger = int(mother), other = 1 - finger;
    double side = mother ? 1. : -1.;
    walk.armBias[other] = .292;
    walk.bendBias[other] = 1.025;
    walk.inward[other] = side * .343;
    walk.armBias[finger] = .124 + (mother ? -.532 + .020 * tap : -.473 + .015 * tap);
    walk.bendBias[finger] = -.215 + (mother ? 2.108 - .065 * tap : 2.075 - .064 * tap);
    walk.spread[finger] = side * (mother ? .36 - .085 * tap : .342 - .075 * tap);
    walk.inward[finger] = side * (mother ? .156 + .003 * tap : .107 + .006 * tap);
}
} // namespace PalmRest
