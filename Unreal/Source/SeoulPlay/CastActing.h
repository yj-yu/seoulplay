#pragma once
#include "CastHands.h"
#include "CastCut.h"

namespace SeoulCast::Acting
{
inline double direction(unsigned person)
{
    return ((person * 67u + 3u) % 17u) < 5u ? -1. : 1.;
}

// Adjacent speakers stand on different sides of their base of support.
// Work above the hips. Stationary soles and seated poses belong to Motion.
inline void stand(Motion& walk, unsigned person, double clock, double regard)
{
    double idle = 1. - walk.move;
    if (idle <= 0)
        return;
    double phase = person * 1.674;
    double rate = .635 + .051 * ((person * 7) % 9);
    double turn = std::sin(clock * rate + phase) + .52 * std::sin(clock * .517 + phase * 1.3);
    double shift = .37 * std::sin(clock * .493 + phase) + .63 * std::sin(clock * .271 + phase * 2.71);
    double rest = std::cos(phase * 1.51);
    double weight = idle * (.46 * rest + .54 * shift);
    double attention = std::clamp(regard, 0., 1.);
    walk.twist += idle * (.163 * rest + .061 * turn) * (1. - .38 * attention);
    walk.roll += .074 * weight;
    walk.lean += idle * (.025 * rest - .031 * attention + .011 * turn);
    walk.counterRoll -= .62 * walk.roll;
    walk.headPitch += idle * (.029 * std::sin(clock * 1.679 + phase) + .015 * turn);
    for (int i = 0; i < 2; ++i)
    {
        double side = i ? 1. : -1.;
        double tense = (1. + std::cos(phase * 1.14 + side)) * .5;
        walk.armBias[i] += idle * (-.071 * tense + .053 * side * turn + .094 * side * shift);
        walk.bendBias[i] += idle * (.24 * tense + .048 * std::sin(clock * 1.47 + phase + side));
        walk.spread[i] += side * idle * (.043 + .022 * shift + .023 * tense);
        walk.inward[i] -= side * .24 * idle * tense;
    }
}

enum class Style : unsigned
{
    Recount,
    Explain,
    Appeal,
    Consider,
    Compare,
    Ask
};
inline Style manner(unsigned person, const Speech::Cue& cue)
{
    if (cue.question)
        return Style::Ask;
    if (cue.pause)
        return Style::Consider;
    const unsigned step = cue.phrase;
    if (!step)
    {
        switch (person)
        {
        case 73:
            return Style::Recount;
        case 75:
            return Style::Appeal;
        case 47:
            return Style::Explain;
        case 48:
            return Style::Consider;
        case 77:
            return Style::Compare;
        default:
            break;
        }
    }
    return Style((person * 7 + person / 3 + 3 * step) % 5);
}

// Pitch at shoulder, flexion, abduction and turn of the elbow. Wrist
// rotation, flexion and finger extension trail the forearm.
struct Stroke
{
    double raise, fold, out, cross;
    Palm hand;
};
inline constexpr Stroke strokes[] = {
    {.298, 2.042, .312, .09, {-.14, -.11, .28, .46, .83}}, {.377, 2.003, .214, .501, {1.45, -.10, .31, .16}},
    {.175, 2.405, .152, .60, {-.26, -.086, .12, .27}},     {.279, 2.263, .175, .36, {.11, .163, .08, .68, .17}},
    {.535, 1.742, .255, .65, {.11, .19, .19, .22}},        {.245, 2.009, .225, .25, {1.53, -.12, .47, .12}},
};

inline void tell(Motion& walk, Hands& hands, unsigned person, const Speech::Cue& cue, bool rain)
{
    if (cue.lift <= 0)
        return;
    auto style = manner(person, cue);
    bool swap = cue.phrase % 3 == 1 && person % 4 != 0;
    int arm = (!rain && (direction(person) > 0.) != swap) ? 1 : 0;
    const double side = arm ? 1. : -1.;
    const double rise = cue.lift, hold = cue.carry;
    const double beat = cue.accent;
    walk.twist -= side * (.161 * rise - .061 * hold + .031 * beat);
    walk.roll += side * (.028 * rise + .014 * beat);
    walk.lean += .029 * rise - .044 * hold - .018 * beat;
    walk.counterRoll -= side * .023 * rise;
    const auto& s = strokes[unsigned(style)];
    auto play = [&](int i, const Stroke& k, double power) {
        double sign = i ? 1. : -1.;
        double elbow = power * (rise * .25 + hold * .75);
        double forward = k.raise + .093 * beat - .187 * cue.release;
        walk.armBias[i] += power * rise * (forward - walk.shoulder(i));
        walk.bendBias[i] += elbow * (k.fold - .168 * beat - walk.elbow(i));
        walk.spread[i] += power * rise * (sign * (k.out + .047 * beat) - walk.spread[i]);
        walk.inward[i] += power * hold * (-sign * (k.cross + .122 * rise - .26 * beat) - walk.inward[i]);
        if (style == Style::Appeal)
        {
            // The open palm comes closest to the placket here. Ease out
            // at all three joints as the hand approaches a padded chest.
            // Clearance in metres at the inward turn, in coat order.
            constexpr float ease[Outfits / 2] = {.022f, .060f, .049f, .025f, .046f, .041f, .014f, .031f};
            const auto fit = Cut::measure(Cut::forPerson(person));
            const double room =
                std::max(.007f, ease[outfitFor(person) / 2] + .82f * fit.chest + .18f * fit.waist);
            walk.armBias[i] += rise * room;
            walk.inward[i] += sign * hold * 1.47 * room;
            walk.bendBias[i] -= elbow * hold * 2.95 * room;
        }
        Palm& hand = hands.palm[i];
        hand.twist += power * hold * sign * (k.hand.twist + .17 * beat);
        hand.pitch += power * hold * (k.hand.pitch - .11 * beat);
        hand.spread += power * hold * (k.hand.spread + .13 * beat);
        hand.curl += power * hold * (k.hand.curl - hand.curl);
        hand.lead += power * hold * k.hand.lead;
    };
    play(arm, s, 1.);
    if ((style == Style::Compare || style == Style::Ask) && !rain)
        play(1 - arm, strokes[unsigned(Style::Ask)], style == Style::Ask ? .945 : .84);
    else if (!rain)
        walk.bendBias[1 - arm] += .152 * rise;
}

// A bench fixes the hips. Leave the legs and soles where Motion put them
// and bring a hand up from the lap before extending it over the table.
inline void dine(Motion& walk, Hands& hands, unsigned person, double time, const Speech::Cue& cue)
{
    const auto style = manner(person, cue);
    const auto& target = strokes[unsigned(style)];
    const double phase = person * 2.173;
    const double side = direction(person) * (cue.phrase % 2 == 0 ? 1. : -1.);
    const double lift = cue.lift, beat = cue.accent;
    const double shift = std::sin(phase + time * .73);
    const double listen = std::sin(phase * .69 + time * .51);
    walk.twist += .058 * std::cos(phase) + .025 * shift - side * (.044 * lift + .017 * beat);
    walk.roll += .028 * listen + side * .035 * lift;
    walk.lean += .024 * shift + .016 * listen - .043 * lift + .019 * cue.release;
    walk.counterRoll -= .62 * walk.roll;
    for (int i = 0; i < 2; ++i)
    {
        const double sign = i ? 1. : -1.;
        const bool both = style == Style::Compare || style == Style::Ask;
        const double weight = sign == side ? 1. : both ? .72 : .04;
        const double raise = lift * weight, carry = cue.carry * weight;
        const double flex = raise * (2. - raise);
        const double rest = std::sin(time * 1.29 + phase + sign);
        const double out = .318 + .015 * rest;
        const double fold = 1.803 + .027 * shift + .029 * sign;
        const double elbow = 2.19 + .22 * (target.fold - 2.1) - .034 * beat;
        // Fold first. During the transition the knuckles pass behind
        // the table edge instead of intersecting its top.
        walk.armBias[i] +=
            -.268 + .016 * rest + raise * raise * (.499 + .303 * target.raise + .058 * beat) - walk.shoulder(i);
        walk.bendBias[i] += fold + flex * (elbow - fold) + .638 * raise * (1. - raise) - walk.elbow(i);
        walk.spread[i] = sign * (out + raise * (-.062 + .17 * target.out + .019 * beat));
        walk.inward[i] =
            -sign * (.178 + flex * (.063 + target.cross * .183 - .043 * beat) - .285 * raise * (1. - raise));
        auto& palm = hands.palm[i];
        palm.twist = sign * (.26 + carry * (target.hand.twist - .26 + .14 * beat));
        palm.pitch = -.041 + carry * (target.hand.pitch - .064 * beat);
        palm.spread = .11 + carry * (target.hand.spread + .12 * beat - .11);
        palm.curl = .634 + .031 * rest + carry * carry * (target.hand.curl - .634);
        palm.lead = carry * target.hand.lead;
    }
}
} // namespace SeoulCast::Acting
