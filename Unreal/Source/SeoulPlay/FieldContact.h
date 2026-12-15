#pragma once
#include "CastGeometry.h"
#include "CastLocations.h"

namespace SeoulCast
{
// Fixed names live with the script. These IDs, dyes, poses and clear
// pavement marks are shared by the two renderers, in district order.
struct FieldContact
{
    unsigned person, dye;
    double along, side;
    unsigned seed() const { return (person * 0x5107cu) | (person == Robot ? 12u : person & 1u); }
    bool alloy() const { return person == 85; }
    static const FieldContact& at(int site);
    static AfterRain::Pos mark(int site)
    {
        const auto& spot = Locations::spots[site - 9];
        auto span = spot.resident - spot.arrival;
        auto dir = span * (1. / span.length());
        return spot.arrival + dir * at(site).along + AfterRain::Pos{dir.y, -dir.x} * at(site).side;
    }
    static AfterRain::Pos facing(int site)
    {
        auto span = Locations::spots[site - 9].arrival - mark(site);
        return span * (1. / span.length());
    }
};
inline const FieldContact& FieldContact::at(int site)
{
    constexpr static FieldContact cast[] = {
        {91, 0x7b4445, 9.75, 3.25},    // 9
        {88, 0x4b384e, 13, 2.5},       // 10
        {89, 0x414850, 13, -2.5},      // 11
        {87, 0x7a604c, 9.5, 2.5},      // 12
        {73, 0x943f35, 13, -2.5},      // 13
        {75, 0x69364d, 9.75, 3.25},    // 14
        {74, 0x495d51, 13, 2.5},       // 15
        {73, 0x943f35, 9.75, 3.25},    // 16
        {76, 0x596b78, 13, 2.5},       // 17
        {85, 0x436975, 9.75, 3.25},    // 18
        {90, 0x40665c, 9.5, 2.5},      // 19
        {84, 0x423f47, 9.5, 2.5},      // 20
        {82, 0x445d73, 13, -2.5},      // 21
        {80, 0x425358, 9.75, 3.25},    // 22
        {77, 0x263449, 9.5, 2.5},      // 23
        {81, 0x593447, 9.75, 3.25},    // 24
        {95, 0x344563, 9.5, 2.5},      // 25
        {93, 0x566d4a, 13, -2.5},      // 26
        {92, 0x506a80, 9.75, 3.25},    // 27
        {94, 0x6d5148, 9.75, 3.25},    // 28
        {78, 0xb76c38, 9.75, 3.25},    // 29
        {79, 0xd3bd9a, 13, -2.5},      // 30
        {Robot, 0xdc652d, 9.75, 3.25}, // 31
        {83, 0xa47c49, 9.75, 3},       // 32
        {86, 0x989686, 9.5, 2.5},      // 33
    };
    static_assert(std::size(cast) == std::size(Locations::spots));
    return cast[site - 9];
}
} // namespace SeoulCast
