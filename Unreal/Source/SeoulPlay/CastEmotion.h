#pragma once
#include "CastGeometry.h"

namespace SeoulCast::Acting
{
// Pose targets in muscle space. Cross-fade before the next thought,
// independently of the mouth shapes needed to articulate the words.
enum class Reading : unsigned
{
    Attend,
    Doubt,
    Concern,
    Resolve,
    Warmth,
    Relief,
    Grief,
    Wry
};
struct Color
{
    float knit, worry, cheek, frown, dimple, smile, brow, asymmetry;
};
inline Color faceKey(Reading shade)
{
    switch (shade)
    {
    case Reading::Doubt:
        return {.53f, .24f, .38f, .14f, .04f, .06f, .26f, .84f};
    case Reading::Concern:
        return {.24f, .82f, .11f, .37f, 0.f, 0.f, .055f, .23f};
    case Reading::Resolve:
        return {.83f, .06f, .43f, .24f, 0.f, 0.f, .0f, .19f};
    case Reading::Warmth:
        return {0.f, .08f, .57f, 0.f, .57f, .53f, .13f, .18f};
    case Reading::Relief:
        return {.04f, .31f, .49f, 0.f, .43f, .41f, .18f, .45f};
    case Reading::Grief:
        return {.34f, .92f, .26f, .66f, 0.f, 0.f, 0.f, .13f};
    case Reading::Wry:
        return {.2f, .29f, .42f, 0.f, .61f, .08f, .32f, .94f};
    default:
        return {.095f, .056f, .08f, .033f, .03f, .08f, .08f, .24f};
    }
}
inline float dominantSide(unsigned person)
{
    return (person * 29u + 3u) % 13u < 6u ? -1.f : 1.f;
}
struct ReadingPair
{
    Reading first, second;
    void play(Expression& face, unsigned person, double age, const Speech::Pose& speech) const
    {
        if (speech.duration <= 0.)
            return;
        const auto from = faceKey(first), to = faceKey(second);
        const auto& cue = speech.cue;
        // Leave a trace when the speaker waits for a reply. Accented
        // syllables tighten the upper face without pumping the lips.
        const float phrase = float(cue.carry), stress = float(cue.accent);
        const float ask = cue.question ? phrase : 0.f;
        const float join = speech.turn;
        auto mix = [&](float a, float b) { return a + (b - a) * join; };
        const float breath = std::sin(float(age * 1.512 + person * .328));
        const float start = 1.f - float(Speech::pulse(age, .32));
        const float settle = age > speech.duration ? float(Speech::pulse(age - speech.duration, 1.22)) : 1.f;
        const float amount = start * (.61f + .39f * settle);
        const float energy = (.81f + .125f * phrase + .08f * stress + .072f * breath) * amount;
        const float tension = energy * (1.f - .23f * ask);
        const float corners =
            (1.f - .61f * speech.round) * (1.f - .74f * speech.press) * (1.f - .36f * speech.jaw);
        auto& w = face.weight;
        w[Expression::Smile] *= 1.f - amount;
        w[Expression::Smile] += amount * (mix(from.smile, to.smile) * corners + .31f * speech.spread);
        w[Expression::Brows] *= 1.f - .65f * amount;
        w[Expression::Brows] += (1.f - w[Expression::Blink]) * amount *
                                (mix(from.brow, to.brow) + .19f * ask + .49f * speech.brow + .044f * stress);
        face.accents = {
            mix(from.knit, to.knit) * tension,
            mix(from.worry, to.worry) * energy,
            mix(from.cheek, to.cheek) * energy + .042f * stress,
            mix(from.frown, to.frown) * corners * energy,
            mix(from.dimple, to.dimple) * corners * energy,
        };
        w[Expression::Brows] = std::min(1.f, w[Expression::Brows]);
        const float sign = dominantSide(person);
        face.bias = sign * mix(from.asymmetry, to.asymmetry) * (.89f + .1f * breath);
    }
};

// Idle faces keep the same dominant side when they begin to speak.
// Weather, individual resting tension and a glance have separate timing.
inline void idleFace(Expression& face, unsigned person, double age, bool rain, double regard)
{
    const float t = float(age * .74 + person * 1.247);
    const float passing = float(Speech::pulse(std::remainder(t, 6.283185), 1.08));
    const float rest = .55f + .45f * std::sin(t * .647f + person);
    const float meet = float(std::clamp(regard, 0., 1.));
    const float wait = 1.f - meet;
    const float pensive = (.18f + .16f * rest) * wait;
    face.bias = dominantSide(person) * .45f * (.57f + .4f * passing);
    face.accents[Knit] = pensive * (person % 3 == 1 ? .34f : 1.f) + .1f * passing;
    face.accents[Worry] = pensive * (person % 3 == 1 ? .91f : .3f);
    face.accents[Cheek] = .045f + .135f * passing + .22f * meet + (rain ? .187f : .016f);
    face.accents[Frown] = person % 3 == 0 ? pensive * .52f : 0.f;
    face.accents[Dimple] = .18f * meet + (person % 3 == 2 ? .128f * rest : 0.f);
}
} // namespace SeoulCast::Acting
