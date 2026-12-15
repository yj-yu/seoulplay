#include "CastActing.h"
#include "CastEmotion.h"
#include <cassert>
#include <iostream>
using namespace SeoulCast::Speech;

void checkActing()
{
    using namespace SeoulCast;
    const Text line = {"한 사람이 빠진 거예요, 이름은 이미 있었어요…", "이 기록은 누가 지워 줘요?"};
    double fastest = 0.;
    unsigned styles = 0;
    for (unsigned person = 9; person <= Last; ++person)
    {
        if (person == Robot)
            continue;
        const unsigned seed = person * 19823;
        const double end = sample(line, 0., seed).duration;
        for (bool rain : {false, true})
        {
            Point previous[2];
            bool talking = false, ask = false, pause = false;
            for (int frame = 0; frame <= (end + .5) * 60; ++frame)
            {
                const double time = frame / 60.;
                auto a = sample(line, time, seed);
                auto cue = a.cue;
                assert(cue.lift == sample(line, time, seed).cue.lift);
                for (double x : {cue.lift, cue.carry, cue.accent, cue.release})
                    assert(x >= 0. && x <= 1.00001);
                if (!frame || time >= end)
                    assert(!cue.lift && !cue.carry && !cue.accent && !cue.release);
                Motion m = Motion::sample(0., 0., 0., 5.14, 1., time, outfitFor(person));
                Acting::stand(m, person, time, 1.);
                auto rest = m;
                Acting::Hands hands;
                Acting::tell(m, hands, person, cue, rain);
                if (cue.carry > .9)
                {
                    styles |= 1u << unsigned(Acting::manner(person, cue));
                    ask |= cue.question;
                    pause |= cue.pause;
                }
                if (rain)
                {
                    assert(m.shoulder(1) == rest.shoulder(1) && m.elbow(1) == rest.elbow(1));
                    assert(!hands.palm[1].pitch && !hands.palm[1].twist && !hands.palm[1].spread);
                }
                auto bones = pose(m, rain);
                auto neutral = pose(rest, rain);
                for (int k = 0; k < 2; k++)
                {
                    const unsigned sole = 4 + k * 5, arm = 6 + k * 5;
                    assert(bones[sole].offset.z == neutral[sole].offset.z);
                    if (!cue.lift)
                        assert(m.shoulder(k) == rest.shoulder(k) && m.elbow(k) == rest.elbow(k));
                    Point wristAt = bones[arm].apply({.006f, k ? .235f : -.235f, .877f});
                    auto distance = [](Point p) { return std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z); };
                    if (frame)
                        fastest = std::max(fastest, 60. * distance(wristAt - previous[k]));
                    previous[k] = wristAt;
                    if (rain && k)
                        continue;
                    talking |= wristAt.z > 1.21f;
                    assert(wristAt.z < 1.497f && distance(wristAt - bones[1].apply(headPivot)) > .184f);
                }
            }
            assert(talking && ask && pause);
        }
    }
    assert(styles == 63);
    assert(!sample({"그럼."}, .22, 73).cue.lift);
    std::cout
        << "Verified six speech gestures, umbrella hand, line release and planted stance. Peak wrist speed "
        << fastest << " m/s.\n";
    assert(fastest < 4.);
}

void checkDirection()
{
    using namespace SeoulCast;
    using namespace SeoulCast::Acting;
    using enum Reading;
    Text statement = {"나도 알아요. 나도 봤어요.", "누가 책임지죠?"};
    double boundary = sample({statement[0]}, 0., 46).duration - .18;
    assert(!sample(statement, boundary - .4, 46).turn);
    assert(sample(statement, boundary + .35, 46).turn == 1.f);
    // One display line can also contain a complete reversal.
    assert(sample({statement[0]}, boundary, 46).turn == 1.f);
    assert(!sample({"나도, 봤어요."}, 11., 46).turn);

    ReadingPair pair{Warmth, Resolve};
    float previous = 0.f;
    for (int i = 0; i < 1250; ++i)
    {
        double time = i * .01;
        auto voice = sample(statement, time, 46);
        assert(voice.turn >= previous && voice.turn - previous < .028f);
        previous = voice.turn;
        auto face = Expression::sample(time, 46, false, true);
        face.speak(voice);
        pair.play(face, 46, time, voice);
        assert(voice.jaw == face.weight[Expression::Open] && voice.press == face.weight[Expression::Press]);
        if (time == 1.)
            assert(face.accents[Dimple] > .0f && !face.accents[Frown] && !face.accents[Knit]);
        if (time > voice.duration)
            assert(face.accents[Knit] > .32f && !face.accents[Dimple] && face.accents[Frown] > .08f);
        for (auto value : face.weight)
            assert(value >= 0.f && value <= 1.f);
        for (float y : {-.05f, 0.f, .05f})
            for (auto value : face.muscles(y))
                assert(value >= 0.f && value < 1.3f);
    }
    Expression face;
    Pose cue;
    cue.duration = 2.;
    ReadingPair{Wry, Wry}.play(face, 85, 1., cue);
    auto lhs = face.muscles(-.05f), rhs = face.muscles(.05f);
    assert(std::abs(lhs[Dimple] - rhs[Dimple]) > .44f);
    face.weight[Expression::Blink] = 1.f;
    assert(!face.muscles(.05f)[Cheek]);
    idleFace(face, 85, 1., false, .3);
    auto dry = face.accents[Cheek];
    idleFace(face, 85, 1., true, .3);
    assert(face.accents[Cheek] > dry);
}

int main()
{
    checkActing();
    checkDirection();
    // A seek at the same time across three shadow/colour draws must not
    // consume the same line multiple times.
    const Text full = {"지난 금요일 침구는 세 벌만 나갔죠.", "수안 씨와 광수 씨를 만나 볼래요?"};
    for (unsigned seed : {7u, 42u, 1199u, 0xf1fe6212u})
    {
        double end = sample(full, 0., seed).duration;
        assert(end > 4 && end < 10);
        float contact = 0.f, open = 0.f, later = 0.f, blink = 0.f, brow = 0.f;
        for (int i = 0; i < (end + .4) * 240; ++i)
        {
            double age = i / 240.;
            auto a = sample(full, age, seed);
            auto b = sample(full, age, seed);
            assert(a.duration == end && a.jaw == b.jaw && a.press == b.press);
            assert(a.tongueTip == b.tongueTip && a.tongueBack == b.tongueBack);
            for (float k : {a.jaw, a.spread, a.press, a.round, a.brow, a.blink, a.tongueTip, a.tongueBack})
                assert(0.f <= k && k <= 1.f);
            assert(a.jaw + a.press <= 1.00001f && a.round + a.press <= 1.00001f);
            assert(std::abs(a.nod) < .10f && std::abs(a.glance) <= 1.001f);
            contact = std::max(contact, a.press);
            open = std::max(open, a.jaw);
            blink = std::max(blink, a.blink);
            brow = std::max(brow, a.brow);
            if (age > 3.15)
                later = std::max(later, a.jaw);
            if (age > end)
                assert(!a.jaw && !a.round && !a.press && !a.spread && !a.nod && !a.glance && !a.tongueTip &&
                       !a.tongueBack);
        }
        assert(contact == 1.f && open > .5f && later > .4f && blink > .8f && brow > .39f);
    }
    auto a = sample({"아"}, .18, 0);
    auto o = sample({"오"}, .18, 0);
    auto i = sample({"이"}, .18, 0);
    assert(a.jaw > o.jaw && o.jaw > i.jaw && o.round > .76f && i.spread > .72f);
    for (auto token : {"마", "바", "빠", "파"})
    {
        auto onset = sample({token}, .10, 0);
        assert(onset.press == 1.f && !onset.jaw);
        auto released = sample({token}, .21, 0);
        assert(released.jaw > .65f && !released.press);
    }
    for (auto token : {"나", "다", "따", "라", "타"})
    {
        auto onset = sample({token}, .108, 0);
        assert(onset.tongueTip > .99f && onset.tongueBack == 0.f);
    }
    for (auto token : {"가", "까", "카"})
    {
        auto onset = sample({token}, .108, 0);
        assert(onset.tongueTip == 0.f && onset.tongueBack > .99f);
    }
    assert(sample({"안"}, .248, 0).tongueTip > .93f);
    assert(sample({"악"}, .248, 0).tongueBack > .93f);
    assert(!sample({"바"}, .1, 0).tongueTip && !sample({"바"}, .1, 0).tongueBack);
    assert(sample({"라"}, .16, 0).tongueTip < sample({"나"}, .16, 0).tongueTip);
    assert(sample({"밥"}, .263, 0).press > .85);
    assert(sample({"아아"}, .12, 0).duration < sample({"아, 아"}, .12, 0).duration);
    assert(!sample({"", "", ""}, 0., 0).duration);
    assert(!sample({"\xc0\x80\xe1\xaa"}, 0., 0).duration);
    std::string_view utf = "서울 2035";
    assert(next(utf) == 0xc11c && next(utf) == 0xc6b8 && utf == " 2035");
    std::cout << "Korean speech posing, lip closures, stops, seek and release passed.\n";
}
