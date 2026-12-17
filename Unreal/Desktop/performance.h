#pragma once
#include "city.h"
#include "CastEmotion.h"

namespace Performance
{
// Only material on the active page is spoken. The player's two possible
// replies, controls and archive labels all stay out of the performance.
inline SeoulCast::Speech::Text line(const Game& g)
{
    if (g.theatre.speaking())
    {
        auto speech = g.theatre.lines();
        return {speech.a, speech.b};
    }
    if (g.hands.speaking())
    {
        auto lines = g.hands.lines(g.night.policy, g.visits.answer(NightRide::nurse));
        return {lines.a, lines.b};
    }
    if (g.night.speaking())
    {
        auto lines = g.night.lines(g.visits.answer(NightRide::nurse));
        return {lines.first, lines.second};
    }
    if (g.supper.open())
        return {g.supper.line(g.visits)};
    if (g.soundings.face() || g.soundings.motherSpeaks())
    {
        auto l = g.soundings.lines();
        return {l.first, l.second};
    }
    if (g.source.open())
        return {Testimony::at(g.source.site).first, g.source.finish(g.dispatch.book)};
    if (g.request.phase == Request::Offer && !g.relay.ledger)
        return {g.request.note().line};
    if (g.relay.page == Relay::Result && g.relay.returning())
        return {g.relay.reply()};
    if (g.appeal.open())
    {
        if (g.appeal.page == Appeal::Verdict)
            return {Appeal::question};
        if (g.appeal.page == Appeal::Statement || g.appeal.page == Appeal::Receipt)
        {
            auto text = g.appeal.lines(g.visits);
            return {text.first, text.second};
        }
        return {};
    }
    if (g.shelter.open())
    {
        if (g.shelter.speaker == Shelter::Book)
            return {};
        auto text = g.shelter.lines();
        return {text.first, text.second};
    }
    if (g.visits.open() && !g.gig.open() && g.post.page == Post::Closed)
    {
        int id = g.visits.speaker;
        auto& entry = DistrictJournal::entry(id);
        auto& story = Encounters::story(id);
        if (int answer = g.visits.answer(id))
            return {story.response[answer - 1]};
        return {entry.line1, entry.line2, story.question};
    }
    return {};
}

using SeoulCast::Acting::Reading;
using SeoulCast::Acting::ReadingPair;

// Keep direction with the spoken text, indexed in district order. The
// same choice can reassure one source and frighten their neighbour.
inline ReadingPair field(int site, const Metro::Casebook& book)
{
    using enum Reading;
    struct Beat
    {
        Reading opening, continuation, published, protectedSource;
    };
    static constexpr Beat script[] = {
        {Warmth, Attend, Relief, Wry},      // 채린
        {Relief, Grief, Concern, Resolve},  // 김솔
        {Wry, Concern, Resolve, Attend},    // 경환
        {Warmth, Grief, Wry, Relief},       // 윤준
        {Resolve, Warmth, Concern, Attend}, // 미라 · 국회
        {Relief, Grief, Concern, Warmth},   // 명자
        {Attend, Doubt, Wry, Relief},       // 차운
        {Doubt, Resolve, Grief, Relief},    // 미라 · 봉투
        {Resolve, Relief, Warmth, Concern}, // 이경
        {Attend, Resolve, Concern, Wry},    // 중섭
        {Warmth, Doubt, Wry, Relief},       // 하은
        {Warmth, Concern, Wry, Attend},     // 성호
        {Attend, Resolve, Doubt, Relief},   // 혜옥
        {Relief, Grief, Resolve, Attend},   // 동철
        {Resolve, Doubt, Concern, Warmth},  // 재민
        {Attend, Doubt, Grief, Relief},     // 문선
        {Concern, Grief, Doubt, Resolve},   // 영아
        {Attend, Doubt, Resolve, Wry},      // 세진
        {Wry, Concern, Relief, Doubt},      // 강우
        {Resolve, Concern, Grief, Wry},     // 희준
        {Relief, Doubt, Concern, Resolve},  // 태경
        {Attend, Concern, Grief, Relief},   // 현지
        {Attend, Attend, Attend, Attend},   // 두리 has a display
        {Relief, Wry, Resolve, Concern},    // 비나
        {Doubt, Resolve, Relief, Warmth},   // 소진
    };
    static_assert(std::size(script) == std::size(Testimony::lines));
    auto& s = script[site - Metro::DistrictStart];
    switch (Testimony{site}.ending(book))
    {
    case Testimony::Published:
        return {s.opening, s.published};
    case Testimony::Protected:
        return {s.opening, s.protectedSource};
    default:
        return {s.opening, s.continuation};
    }
}

inline ReadingPair neighbour(int site, int answer)
{
    using enum Reading;
    // A response can turn halfway through a sentence group. The two
    // parts follow the speaker's words, never the player's menu labels.
    struct Visit
    {
        ReadingPair request, first, second;
    };
    static constexpr Visit visits[] = {
        {{Concern, Doubt}, {Relief, Concern}, {Warmth, Grief}},     // 진우
        {{Attend, Wry}, {Relief, Grief}, {Warmth, Wry}},            // 정임
        {{Resolve, Concern}, {Attend, Wry}, {Concern, Doubt}},      // 현수
        {{Warmth, Attend}, {Warmth, Wry}, {Relief, Grief}},         // 가을
        {{Concern, Resolve}, {Relief, Concern}, {Warmth, Wry}},     // 기석
        {{Warmth, Concern}, {Relief, Doubt}, {Resolve, Wry}},       // 도윤
        {{Attend, Doubt}, {Relief, Grief}, {Wry, Doubt}},           // 연화
        {{Grief, Concern}, {Warmth, Relief}, {Grief, Warmth}},      // 은채
        {{Warmth, Wry}, {Warmth, Doubt}, {Concern, Warmth}},        // 시온
        {{Resolve, Doubt}, {Relief, Concern}, {Warmth, Resolve}},   // 명호
        {{Concern, Attend}, {Relief, Wry}, {Resolve, Doubt}},       // 보라
        {{Resolve, Concern}, {Grief, Relief}, {Attend, Concern}},   // 태식
        {{Warmth, Attend}, {Warmth, Wry}, {Relief, Resolve}},       // 순영
        {{Attend, Concern}, {Doubt, Warmth}, {Warmth, Concern}},    // 미란
        {{Attend, Doubt}, {Resolve, Concern}, {Doubt, Grief}},      // 지후
        {{Attend, Concern}, {Relief, Doubt}, {Wry, Warmth}},        // 수안
        {{Concern, Resolve}, {Relief, Grief}, {Attend, Doubt}},     // 찬희
        {{Resolve, Concern}, {Relief, Grief}, {Warmth, Concern}},   // 광수
        {{Warmth, Doubt}, {Relief, Concern}, {Warmth, Wry}},        // 나리
        {{Attend, Concern}, {Concern, Attend}, {Warmth, Relief}},   // 유경
        {{Doubt, Attend}, {Relief, Concern}, {Warmth, Attend}},     // 산호
        {{Attend, Resolve}, {Resolve, Concern}, {Warmth, Concern}}, // 다정
        {{Concern, Resolve}, {Relief, Doubt}, {Attend, Grief}},     // 영식
        {{Grief, Attend}, {Relief, Warmth}, {Attend, Grief}},       // 해진
        {{Concern, Doubt}, {Relief, Concern}, {Warmth, Doubt}},     // 도하
    };
    static_assert(std::size(visits) == std::size(Encounters::stories));
    auto& visit = visits[site - Metro::DistrictStart];
    return answer == 1 ? visit.first : answer == 2 ? visit.second : visit.request;
}

// A silent look across the table still carries a trace of the last
// conversation. Fade between its two expressions without a lip-sync cue.
inline void remember(SeoulCast::Expression& face, const Game& game, unsigned person, double age)
{
    if (!game.supper.preview(game.visits))
        return;
    using namespace SeoulCast;
    const int site = game.supper.guest;
    const auto line = neighbour(site, game.visits.answer(site));
    const auto a = Acting::faceKey(line.first), b = Acting::faceKey(line.second);
    const float drift = .59f + .28f * std::sin(float(.84 * age + .413 * person));
    const float familiar = game.supper.shared(site) ? .085f : .0f;
    auto recall = [&](float from, float to) { return from + (to - from) * drift; };
    auto& smile = face.weight[Expression::Smile];
    smile = .29f * smile + .51f * recall(a.smile, b.smile) + familiar;
    face.weight[Expression::Brows] += .34f * recall(a.brow, b.brow);
    face.accents[Knit] += .31f * recall(a.knit, b.knit);
    face.accents[Worry] += .36f * recall(a.worry, b.worry);
    face.accents[Cheek] += .37f * recall(a.cheek, b.cheek);
    face.accents[Frown] += .32f * recall(a.frown, b.frown);
    face.accents[Dimple] += .46f * recall(a.dimple, b.dimple) + familiar;
    face.bias = Acting::dominantSide(person) * (.24f + .48f * recall(a.asymmetry, b.asymmetry));
}

inline ReadingPair direction(const Game& g)
{
    using enum Reading;
    if (g.theatre.speaking())
    {
        const auto& q = g.theatre;
        if (q.isolated)
            return {Doubt, Relief};
        if (q.rule == FlightStory::Interval)
            return q.who == FlightStory::Hani ? ReadingPair{Relief, Resolve} : ReadingPair{Concern, Wry};
        if (q.rule)
            return {Warmth, Concern};
        if (q.chapter)
            return q.who == FlightStory::Hani ? ReadingPair{Relief, Concern} : ReadingPair{Resolve, Wry};
        return q.who == FlightStory::Dokyeong ? ReadingPair{Warmth, Attend} : ReadingPair{Attend, Doubt};
    }
    if (g.hands.speaking())
    {
        if (g.hands.page == HandStory::Result)
            return {Relief, Doubt};
        if (g.hands.page == HandStory::Consent || g.hands.page == HandStory::Reply)
            return {Doubt, Attend};
        return g.hands.delivered ? ReadingPair{Warmth, Concern} : ReadingPair{Attend, Doubt};
    }
    if (g.night.speaking())
        return g.night.passenger ? ReadingPair{Relief, Concern} : ReadingPair{Warmth, Doubt};
    if (g.supper.conversation())
    {
        const auto& q = g.supper;
        if (q.page == Supper::Welcome)
            return neighbour(q.guest, g.visits.answer(q.guest));
        if (q.page == Supper::Bill)
            return {Attend, Concern};
        return (q.passes & DistrictJournal::bit(q.guest)) ? ReadingPair{Relief, Concern}
                                                          : ReadingPair{Attend, Warmth};
    }
    if (g.soundings.motherSpeaks())
        return {Attend, Warmth};
    if (g.soundings.face())
    {
        const auto& q = g.soundings;
        if (q.page == Soundings::Invite || q.page == Soundings::Return)
            return {Warmth, Attend};
        if (q.page == Soundings::Mapo)
            return {Concern, Warmth};
        return {Relief, Concern};
    }
    if (g.source.open())
        return field(g.source.site, g.dispatch.book);
    if (g.request.phase == Request::Offer && !g.relay.ledger)
        return {Attend, Concern};
    if (g.relay.page == Relay::Result && g.relay.returning())
    {
        static constexpr ReadingPair paper[] = {
            {Relief, Concern}, {Attend, Warmth}, {Relief, Wry},     {Concern, Wry},
            {Resolve, Relief}, {Attend, Warmth}, {Relief, Resolve}, {Attend, Relief},
        };
        static_assert(std::size(paper) == std::size(Relay::stories));
        return paper[g.relay.kind];
    }
    if (g.appeal.open())
    {
        if (g.appeal.ending)
            return {g.appeal.ending == 3 ? Resolve : Relief, Concern};
        if (g.appeal.page == Appeal::Verdict)
            return {Resolve, Doubt};
        if (g.appeal.speaker == Appeal::Suan)
            return {Attend, Grief};
        if (g.appeal.speaker == Appeal::Gwangsu)
            return {Concern, Resolve};
        return {Doubt, Resolve};
    }
    if (g.shelter.open())
    {
        if (g.shelter.speaker == Shelter::Guest)
        {
            switch (g.shelter.ending)
            {
            case 1:
                return {Grief, Concern};
            case 2:
                return {Relief, Doubt};
            case 3:
                return {Warmth, Concern};
            default:
                return {Concern, Resolve};
            }
        }
        if (g.shelter.ending)
            return {Attend, g.shelter.reported ? Warmth : Concern};
        if (!g.shelter.accepted)
            return {Concern, Attend};
        return g.shelter.ready() ? ReadingPair{Resolve, Concern} : ReadingPair{Attend, Wry};
    }
    if (g.visits.open())
        return neighbour(g.visits.speaker, g.visits.answer(g.visits.speaker));
    return {Attend, Attend};
}
} // namespace Performance
