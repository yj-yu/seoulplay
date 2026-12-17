#pragma once
#include "Haeon.h"
#include "HapticHand.h"

namespace Metro::Haeon
{
// The streamed UE tile has no fitting UI. Install the same cutaway at
// rest when baking the static solids. The desktop path binds the moving
// joints in hand_model.h instead, without casting a second hand shadow.
inline void demonstrator(Tile& tile)
{
    if (!tile.clinic)
        return;
    using namespace SeoulCast::Haptic;
    const auto hand = build();
    const auto pose = articulate(display(0.));
    auto& panel = tile.meshes[Solid];
    auto base = uint32_t(panel.vertices.size());
    constexpr uint32_t tint[] = {0xe8e2cb, 0xa8b7bc, 0x505960, 0x192529, 0x38504e,
                                 0x134543, 0x7affea, 0xc18450, 0x123e49, 0x1b2227};
    for (const auto& v : hand.vertices)
    {
        auto a = pose[int(v.joint)].apply(v.pos);
        auto p = place(spindle.x + a.x, spindle.y + a.y);
        int code = int(v.kind);
        float uv = code == Indicator ? -8.f
                                     : (code == Ceramic || code == Silicone ? float(Furniture::Enamel)
                                                                            : float(Furniture::Metal));
        panel.add({float(p.x - tile.east), float(-p.y - tile.south), level + 1.13f + a.z}, tint[code], uv + .5f,
                  .5f);
    }
    for (size_t j = 0; j < hand.indices.size(); j += 3)
        panel.tri(base + hand.indices[j], base + hand.indices[j + 2], base + hand.indices[j + 1]);
}
} // namespace Metro::Haeon
