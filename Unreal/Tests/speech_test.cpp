#include "KoreanSpeech.h"
#include <cassert>
#include <iostream>
using namespace SeoulCast::Speech;

int main()
{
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
