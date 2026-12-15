#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

// A small, seekable facial performance for silent, subtitled dialogue.
// The same time and text produce the same sample in all shadow/colour
// passes. There is no audio dependency, playback cursor or save state.
namespace SeoulCast::Speech
{
using Text = std::array<std::string_view, 3>;
// Seekable cues from the same phrase boundaries as the lip poses.
// The shoulder leads the wrist. A stroke lands on an actual syllable
// and a second, smaller one can follow before the hand settles.
struct Cue
{
    double lift{}, carry{}, accent{}, release{};
    unsigned phrase{};
    bool question{}, pause{};
};
struct Pose
{
    Cue cue;
    float jaw{}, round{}, spread{}, press{};
    float brow{}, nod{}, glance{}, blink{};
    float tongueTip{}, tongueBack{};
    double duration{};
    float turn{}; // Transition to a reply or to the next displayed line.
};

inline double pulse(double distance, double radius)
{
    const double x = std::max(0., 1. - std::abs(distance) / radius);
    return x * x * (3. - 2. * x);
}

struct Phrasing
{
    unsigned number{}, count{};
    double start{}, first{}, second{};
    void syllable(double at)
    {
        if (!count)
            start = at;
        if (count <= 4)
            first = at;
        if (count <= 8)
            second = at;
        ++count;
    }
    Cue close(double age, double end, uint32_t punctuation, unsigned seed)
    {
        if (!count)
            return {};
        unsigned i = number++;
        const auto spoken = count;
        count = 0;
        if (spoken < 4)
            return {};
        double offset = .025 * ((seed + i * 5) % 6);
        double onset = start - .075 + offset;
        double finish = std::min(end + .123, onset + 2.49 + .076 * ((seed + i) % 5));
        if (age <= onset || age >= finish)
            return {};
        auto ease = [](double x) {
            x = std::clamp(x, .0, 1.);
            return x * x * (3. - 2. * x);
        };
        const double t = age - onset, remaining = finish - age;
        const double lift = ease(t / .71) * ease(remaining / .91);
        const double carry = ease((t - .047) / .83) * ease(remaining / .76);
        const double accent =
            pulse(age - first - .055, .327) + (spoken >= 9 ? .68 * pulse(age - second - .044, .27) : 0.);
        return {lift,
                carry,
                accent * carry,
                ease(t / .9) * ease(1. - remaining / .83) * lift,
                i,
                punctuation == '?',
                punctuation == 0x2026};
    }
};

// Valid UTF-8 Korean lines consist mostly of precomposed Hangul syllables.
// Always advance on malformed or unsupported input. Skip unmatched symbols.
inline uint32_t next(std::string_view& text)
{
    if (text.empty())
        return 0;
    auto lead = uint8_t(text.front());
    text.remove_prefix(1);
    if (lead < 128)
        return lead;
    if (lead < 0xc2 || lead > 0xf4)
        return 0xfffdu;
    unsigned tail = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
    uint32_t code = lead & (63u >> tail);
    for (unsigned j = 0; j < tail; ++j)
    {
        if (text.empty() || (text.front() & 0xc0) != 0x80)
            return 0xfffdu;
        code = (code << 6) | (text.front() & 63);
        text.remove_prefix(1);
    }
    if ((tail == 2 && code < 0x800) || (tail == 3 && code < 0x10000) || (code >= 0xd800 && code <= 0xdfff) ||
        code > 0x10ffff)
        return 0xfffdu;
    return code;
}

struct Vowel
{
    float jaw, round, spread;
};

// ㅏ through ㅣ in Unicode Jungseong order. Medials starting with a
// rounded glide briefly purse the lips before the principal vowel.
inline constexpr Vowel vowels[] = {
    {.78f, .02f, .12f}, {.52f, .01f, .52f}, {.68f, .01f, .23f}, {.48f, .03f, .46f}, {.59f, .18f, .06f},
    {.41f, .04f, .53f}, {.57f, .13f, .14f}, {.38f, .06f, .51f}, {.44f, .82f, .00f}, {.69f, .18f, .12f},
    {.51f, .22f, .31f}, {.37f, .36f, .34f}, {.41f, .80f, .00f}, {.25f, .88f, .00f}, {.55f, .26f, .02f},
    {.40f, .24f, .36f}, {.24f, .40f, .38f}, {.28f, .81f, .00f}, {.24f, .03f, .31f}, {.22f, .07f, .54f},
    {.20f, .02f, .78f}};

inline Pose sample(const Text& lines, double age, unsigned seed)
{
    Pose pose;
    Phrasing script;
    if (age < 0 || !std::isfinite(age))
        return pose;
    double time = .090;
    auto endPhrase = [&](uint32_t code) {
        auto cue = script.close(age, time, code, seed);
        if (cue.lift > 0)
            pose.cue = cue;
    };
    const double beat = .157 + .0025 * ((seed >> 4) % 14);
    const float direction = seed & 1 ? 1.f : -1.f;
    unsigned syllable = 0;
    bool phrase = true;
    bool spaced = false;
    double mass = 0., opening = 0., puckered = 0., wide = 0.;
    const bool multi = !lines[1].empty() || !lines[2].empty();
    bool sentence = false, nextLine = false, turned = false;
    for (auto text : lines)
    {
        if (text.empty())
            continue;
        while (!text.empty())
        {
            const auto code = next(text);
            if (code == ' ' || code == '\n')
            {
                if (!phrase && !spaced)
                    time += .023;
                spaced = true;
                continue;
            }
            if (code == '.' || code == ',' || code == '!' || code == '?' || code == 0x2026)
            {
                const bool question = code == '?';
                const double rest = code == ',' ? .134 : code == 0x2026 ? .54 : .296;
                if (!phrase)
                {
                    endPhrase(code);
                    const float accent = float(pulse(age - time + .06, .355));
                    pose.brow += accent * (question ? .47f : .043f);
                    pose.nod += accent * (question ? .029f : -.032f);
                    if (code != ',' && !question)
                    {
                        pose.blink += float(pulse(age - time - .08, .103)) * .91f;
                        pose.glance += direction * float(pulse(age - time - .073, .284));
                    }
                    if (code != ',')
                        sentence = true;
                    time += rest;
                }
                phrase = true;
                continue;
            }
            const bool hangul = code >= 0xac00 && code <= 0xd7a3;
            if (!hangul && !(code >= '0' && code <= '9') && !(code >= 'A' && code <= 'Z') &&
                !(code >= 'a' && code <= 'z'))
                continue;
            if (!turned && (multi ? nextLine : sentence))
            {
                // The brows anticipate the next word during the pause.
                const double x = std::clamp((age - time + .33) / .57, 0., 1.);
                pose.turn = float(x * x * (3. - 2. * x));
                turned = true;
            }
            const unsigned unit = hangul ? code - 0xac00 : 0;
            const unsigned initial = unit / 588, medial = unit / 28 % 21, final = unit % 28;
            const bool closed = hangul && (initial == 6 || initial == 7 || initial == 8 || initial == 17);
            const bool endClosed = final == 10 || final == 11 || final == 14 || final == 16 || final == 17 ||
                                   final == 18 || final == 26;
            const bool glide = (medial >= 9 && medial <= 11) || (medial >= 14 && medial <= 16);
            const double variation = double((seed * 37u + syllable * 53u) % 11) * .011;
            const double span = beat * (.88 + variation + (final ? .13 : 0.) + (phrase ? .10 : 0.));
            const double dt = age - time;
            if (dt > -.48 && dt < .58)
            {
                const auto vowel = hangul ? vowels[medial] : Vowel{.43f, .16f, .24f};
                const double center = span * (closed ? .65 : .52);
                const double weight = pulse(dt - center, span * (closed ? .79 : .97));
                const double glideWeight = glide ? .73 * pulse(dt - .028, .078) : 0.;
                const double stress = phrase ? 1.02 : .81 + variation;
                mass += weight;
                opening += weight * vowel.jaw * stress;
                puckered += weight * vowel.round + glideWeight;
                wide += weight * vowel.spread;
                if (hangul)
                {
                    // Brief contact near the upper incisors for ㄴ, ㄷ, ㄸ,
                    // ㄹ and ㅌ. Use a narrower pulse for the tap in ㄹ.
                    // ㄱ, ㄲ and ㅋ close farther back along the palate.
                    const double start = dt - .018;
                    const double end = dt - span + .014;
                    if ((initial >= 2 && initial <= 5) || initial == 16)
                        pose.tongueTip += float(pulse(start, initial == 5 ? .069 : .115));
                    if (initial == 9 || initial == 10 || (initial >= 12 && initial <= 14))
                        pose.tongueTip += .54f * float(pulse(start, .108));
                    if (initial <= 1 || initial == 15)
                        pose.tongueBack += float(pulse(start, .119));
                    if ((final >= 4 && final <= 8) || (final >= 11 && final <= 13) ||
                        final == 15 || final == 19 || final == 20 || final == 22 || final == 23 || final == 25)
                        pose.tongueTip += float(pulse(end, .096));
                    if ((final >= 1 && final <= 3) || final == 9 || final == 21 || final == 24)
                        pose.tongueBack += float(pulse(end, .108));
                }
                // Onsets ㅁ, ㅂ, ㅃ, ㅍ and bilabial finals interrupt
                // coarticulation. Hold contact briefly before the release.
                if (closed)
                    pose.press += float(pulse(dt - .009, .085)) * 1.19f;
                if (endClosed)
                    pose.press += float(pulse(dt - span + .012, .082)) * 1.19f;
                if (phrase || syllable % 7 == 2)
                {
                    pose.brow += float(pulse(dt - .068, .29)) * (phrase ? .17f : .084f);
                    pose.nod -= float(pulse(dt - .14, .25)) * (phrase ? .024f : .013f);
                }
            }
            script.syllable(time);
            ++syllable;
            time += span;
            phrase = false;
            spaced = false;
        }
        if (!phrase)
        {
            endPhrase(0);
            time += .17;
        }
        if (syllable)
            nextLine = true;
        phrase = true;
    }
    if (!syllable)
        return {};
    pose.duration = time + .18;
    pose.press = std::min(1.f, pose.press);
    const double free = (1. - pose.press) / std::max(1., mass);
    pose.jaw = float(opening * free);
    pose.round = float(std::min(.94, puckered * free));
    pose.spread = float(wide * free);
    pose.tongueTip = std::min(1.f, pose.tongueTip) * (1.f - pose.press);
    pose.tongueBack = std::min(1.f, pose.tongueBack) * (1.f - pose.press);
    pose.brow = std::min(.65f, pose.brow);
    pose.blink = std::min(1.f, pose.blink);
    return pose;
}
} // namespace SeoulCast::Speech
