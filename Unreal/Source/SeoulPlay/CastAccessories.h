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
    MarketBag,
    Case,
    Satchel,
    Survey,
    None
};

constexpr Prop headgear(unsigned key)
{
    switch (key)
    {
    case 52:
    case 59:
    case 71:
    case 9:
    case 30:
    case Client + 2:
    case 74:
    case 85:
    case 89:
        return Prop::Specs;
    case 54:
    case 62:
    case 13:
    case 16:
    case 32:
    case Client:
    case 79:
    case 82:
    case 88:
    case 94:
        return Prop::Round;
    case 53:
    case 64:
    case 11:
    case 23:
    case Shelter + 1:
    case 77:
    case 81:
    case 86:
        return Prop::Lens;
    case 50:
    case 57:
    case 70:
    case 19:
    case 28:
    case Client + 3:
    case Client + 5:
    case 76:
    case 92:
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
