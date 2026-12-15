#pragma once
#include "CastGeometry.h"

// Equipment.bin record order. The appearance keys are shared across the two
// renderers and never used to index a profile or change a resident's story.
namespace SeoulCast
{
enum class Prop : unsigned
{
    Specs,
    Round,
    Lens,
    Phones,
    Helmet,
    SlimHelmet,
    Backpack,
    HikingPack,
    BotHead,
    BotBody,
    BotID03,
    BotID07,
    BotCargo,
    BotHipL,
    BotKneeL,
    BotBootL,
    BotArmL,
    BotHandL,
    BotHipR,
    BotKneeR,
    BotBootR,
    BotArmR,
    BotHandR,
    Canopy,
    None
};

constexpr Prop headgear(unsigned key)
{
    switch (key)
    {
    case 9:
    case 30:
    case Client + 2:
        return Prop::Specs;
    case 13:
    case 16:
    case 32:
    case Client:
        return Prop::Round;
    case 11:
    case 23:
    case Shelter + 1:
        return Prop::Lens;
    case 19:
    case 28:
    case Client + 3:
    case Client + 5:
        return Prop::Phones;
    case 26:
        return Prop::Helmet;
    case 33:
        return Prop::SlimHelmet;
    default:
        return Prop::None;
    }
}
} // namespace SeoulCast
