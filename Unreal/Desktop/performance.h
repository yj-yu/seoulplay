#pragma once
#include "city.h"
#include "KoreanSpeech.h"

namespace Performance
{
// Only material on the active page is spoken. The player's two possible
// replies, controls and archive labels all stay out of the performance.
inline SeoulCast::Speech::Text line(const Game& g)
{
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
} // namespace Performance
