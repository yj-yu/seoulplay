#pragma once
#include "Metro.h"
#include "Passage.h"

// The consoles replay the same family at three different focal lengths.
// No menu decision can substitute for keeping the sight on the correct
// bird. Store completed sightings, not the cursor or a partial lock.
struct FlightStory
{
    using Pos = Metro::Pos;
    using Vec = Metro::Passage::Vec;
    using Bird = Metro::Passage::Bird;
    enum Page
    {
        Closed,
        Talk,
        Invitation,
        Focus,
        Snapshot,
        Choice,
        Consent,
        Debut,
        Gallery
    };
    enum Role
    {
        Lead,
        Partner,
        Young,
        Hani,
        Dokyeong,
        None
    };
    enum Rule
    {
        Unset,
        Follow,
        Interval
    };
    static constexpr int fee = 12600;
    static constexpr unsigned all = 7;
    Page page = Closed;
    Role who = None;
    Rule rule = Unset, offer = Follow;
    unsigned found = 0, heard = 0, reply = 0;
    double age = 0., playhead = 0., lock = 0., frameTime = 0., offset = 0.;
    Pos aim{};
    int lens = 0, sequence = 0, cue = 0, chapter = 0;
    bool hidden = false, slower = false;
    bool open() const { return page != Closed; }
    bool staff() const { return who == Hani || who == Dokyeong; }
    bool speaking() const { return page == Talk; }
    bool taped() const { return page == Focus || page == Snapshot; }
    bool choosing() const { return page == Choice || page == Consent; }
    bool show() const { return page == Debut || page == Gallery; }
    bool camera() const { return show() || choosing(); }
    bool ready() const { return found == all && heard == 3; }
    bool seen(Role target) const { return target < 3 && (found & (1u << target)); }
    static unsigned bit(Role member) { return member == Hani ? 1 : member == Dokyeong ? 2 : 0; }
    unsigned save() const { return found | (heard << 3) | (unsigned(rule) << 5) | (reply << 7); }
    void restore(unsigned word)
    {
        *this = {};
        if (word > 511 || (word & 96) == 96)
            return;
        found = word & 7;
        heard = (word >> 3) & 3;
        if (ready())
            rule = Rule((word >> 5) & 3);
        if (rule)
            reply = word >> 7;
    }
    static constexpr Pos point(Role id)
    {
        return id == Hani       ? Pos{-4.19, 8.57}
               : id == Dokyeong ? Pos{4.19, 8.24}
                                : Pos{(int(id) - 1) * 8., 17.62};
    }
    static Pos actor(Role id) { return Metro::HanStage::place(point(id)); }
    static unsigned seed(Role id) { return id == Hani ? 13513u : 24638u; }
    static Pos facing(Role id)
    {
        return Metro::HanStage::along * (id == Hani ? .847 : -.847) + Metro::HanStage::out * .532;
    }
    static const char* name(Role id)
    {
        switch (id)
        {
        case Lead:
            return "첫째 관측대";
        case Partner:
            return "둘째 관측대";
        case Young:
            return "셋째 관측대";
        case Hani:
            return "하늬";
        case Dokyeong:
            return "도경";
        default:
            return "한남 수변극장";
        }
    }
    const char* specimen() const
    {
        return who == Lead      ? "01    앞장선 어미"
               : who == Partner ? "02    되돌아온 짝"
                                : "03    뒤처진 어린 새";
    }
    const char* method() const { return rule == Follow ? "개별 추적" : "소등 시간"; }
    Role next(Pos here) const
    {
        Role result = None;
        double closest = 1.e9;
        auto choose = [&](Role id) {
            double d = (actor(id) - here).length();
            if (d < closest)
            {
                result = id;
                closest = d;
            }
        };
        if (rule)
        {
            if (!(reply & 1))
                choose(Hani);
            if (!(reply & 2))
                choose(Dokyeong);
            return result;
        }
        if (!heard)
            choose(Hani);
        if (!heard)
            choose(Dokyeong);
        if (result == None)
            for (auto id : {Lead, Partner, Young})
                if (!seen(id))
                    choose(id);
        if (result == None && !(heard & 1))
            choose(Hani);
        if (result == None && !(heard & 2))
            choose(Dokyeong);
        if (ready())
            for (auto id : {Lead, Partner, Young})
                choose(id);
        return result;
    }
    void note(int id)
    {
        cue = id;
        ++sequence;
    }
    void turn(Page where)
    {
        page = where;
        age = 0.;
        hidden = false;
    }
    void close()
    {
        turn(Closed);
        who = None;
        lock = 0.;
    }
    void begin(Role id)
    {
        if (id == None || open())
            return;
        who = id;
        offer = Follow;
        chapter = 0;
        lens = 0;
        if (staff())
            turn(Talk);
        else if (rule)
            turn(Gallery);
        else if (ready())
            turn(Choice);
        else
            turn(Invitation);
    }
    void accept()
    {
        if (hidden)
            return;
        switch (page)
        {
        case Closed:
        case Focus:
            break;
        case Talk:
            if (rule)
            {
                reply |= bit(who);
                close();
            }
            else if (chapter == 0)
            {
                chapter = 1;
                age = 0.;
            }
            else
            {
                heard |= bit(who);
                close();
            }
            break;
        case Invitation:
            playhead = lock = 0.;
            slower = false;
            aim = {-.182, .175};
            turn(Focus);
            note(1);
            break;
        case Snapshot:
            close();
            break;
        case Choice:
            turn(Consent);
            note(2);
            break;
        case Consent:
            if (ready() && !rule)
            {
                rule = offer;
                turn(Debut);
                note(5);
            }
            break;
        case Debut:
            turn(Gallery);
            break;
        case Gallery:
            lens = (lens + 1) % 3;
            break;
        }
    }
    void cancel()
    {
        if (page == Consent)
        {
            turn(Choice);
            return;
        }
        close();
    }
    void compare()
    {
        if (hidden)
            return;
        if (page == Focus)
            slower = !slower;
        if (camera() && page != Consent)
            lens = (lens + 1) % 3;
    }
    void move(double x, double y)
    {
        if (hidden)
            return;
        if (page == Focus)
        {
            aim.x = std::clamp(aim.x + x, -.614, .614);
            aim.y = std::clamp(aim.y + y, -.328, .328);
        }
        else if (page == Choice && x != 0.)
        {
            Rule want = x > 0. ? Interval : Follow;
            if (want != offer)
            {
                offer = want;
                note(3);
            }
        }
    }
    struct Optics
    {
        Vec eye, front, right, up;
        double lens;
        Pos project(Vec p) const
        {
            using Metro::Passage::product;
            Vec d = p - eye;
            double k = .5 * lens / std::max(.05, product(front, d));
            return {k * product(right, d), k * product(up, d)};
        }
    };
    static double crossing(int id) { return id == 0 ? 5. : id == 1 ? 5.74 : 7.04; }
    static double extent(int id) { return id == 0 ? .655 : id == 1 ? .774 : .64; }
    static Optics scope(int id)
    {
        using namespace Metro::Passage;
        Pos p = point(Role(id));
        Vec eye = {p.x, p.y, Metro::HanStage::level + 1.482};
        auto a = path(id, crossing(id) - extent(id)), b = path(id, crossing(id) + extent(id));
        Vec front = unit(unit(a - eye) + unit(b - eye));
        Vec right = unit({front.y, -front.x, 0.});
        Optics scope{eye, front, right, cross(right, front), 1.};
        scope.lens = .466 / std::abs(scope.project(a).x);
        return scope;
    }
    double timeAt(double t) const { return crossing(who) + extent(who) * (2. * t - 1.); }
    double seconds() const { return who == Lead ? 10. : who == Partner ? 8.5 : 7.9; }
    double radius() const { return who == Lead ? .081 : who == Partner ? .067 : .063; }
    double duration() const { return who == Lead ? 1.21 : who == Partner ? 1.37 : 1.52; }
    double recordTime() const { return page == Snapshot ? frameTime : timeAt(playhead / seconds()); }
    Pos targetAt(double t) const
    {
        static const auto cameras = std::array{scope(Lead), scope(Partner), scope(Young)};
        return taped() ? cameras[who].project(Bird(who, t).position) : Pos{};
    }
    Pos mark() const { return taped() ? targetAt(recordTime()) : Pos{}; }
    double error() const { return (mark() - aim).length(); }
    bool centered() const { return page == Focus && error() <= radius(); }
    double clock(double outside) const
    {
        if (taped())
            return recordTime();
        if (choosing())
            return 3.23 + std::fmod(age, 7.);
        if (page == Debut)
            return 2.64 + age;
        return outside + offset;
    }
    Rule applied() const { return choosing() ? offer : rule; }
    void tick(double dt)
    {
        age += dt;
        if (page != Focus || hidden)
            return;
        // Substep at the recording rate so a long frame cannot jump a
        // crossing or give credit for time spent outside the sight.
        while (dt > 0. && page == Focus)
        {
            double slice = std::min(dt, 1. / 120.);
            dt -= slice;
            playhead += slice * (slower ? .442 : 1.);
            if (playhead > seconds())
            {
                playhead = 0.;
                lock = 0.;
            }
            lock = std::clamp(lock + slice * (centered() ? 1. : -1.43), 0., duration());
            if (lock >= duration())
            {
                frameTime = recordTime();
                found |= 1u << who;
                turn(Snapshot);
                note(4);
            }
        }
    }
    struct Speech
    {
        const char* a;
        const char* b;
    };
    Speech lines() const
    {
        if (rule == Follow)
        {
            if (who == Hani)
                return {"셋이 같이 건넜어요. 올해 처음이에요.",
                        "그런데 오늘 밤 어디서 잤는지도 여울은 알겠죠."};
            return {"앙코르까지 다 했어요. 막내도 이번 달은 야간 수당 나와요.",
                    "그 대신 고리 번호를 지우는 날, 제가 꼭 옆에 있을게요."};
        }
        if (rule == Interval)
        {
            if (who == Hani)
                return {"고리 번호를 지웠어요. 새들이 머문 섬은 이제 우리만 알아요.",
                        "내일은 제가 망원경 들고 먼저 나와야죠. 일찍 올 수도 있으니까."};
            return {"앙코르는 빠졌어요. 내일 조명팀 둘은 쉬래요.",
                    "아까 불이 꺼졌을 때, 강 건너에서 새가 우는 소리 들었어요?"};
        }
        if (who == Hani)
        {
            if (!chapter)
                return {"방금 저 큰 새 아래로 작은 그림자 셋이 지나갔어요.",
                        "여울은 둘만 셌대요. 고리 신호가 겹치면 가끔 그래요."};
            return {"여울이 불을 비켜 준 뒤로 유리벽에 부딪히는 새가 줄었죠.",
                    "대신 돌아와 쉬는 자리까지 한 달 동안 남아요. 밀렵꾼도 노리는 곳인데."};
        }
        if (!chapter)
            return {"비단조명 도경이에요. 저 날개 끝이 제 첫 작품이에요.",
                    "날갯짓은 어때요? 진짜 새들이 지나갈 때만 잠깐 불을 빼요."};
        return {"시간을 정해 통째로 끌 수도 있어요. 그러면 위치 기록은 안 써요.",
                "대관 시간이 짧아서 마지막 곡을 빼면, 그만큼 일당도 빠져요."};
    }
    Speech record() const
    {
        if (who == Lead)
            return {"어미의 고리에 불이 들어온 순간, 조명이 먼저 비켜 났다.",
                    "여울은 지난봄 이 가족이 지나간 길을 기억했다."};
        if (who == Partner)
            return {"짝이 고도를 높이며 뒤를 살폈다.",
                    "관측대에 두 고리의 신호만 찍힌 채, 아래로 그림자 하나가 더 지나갔다."};
        return {"나란히 잡힌 두 신호 아래로 어린 새가 뒤늦게 나타났다.",
                "새끼가 합류한 모래톱의 좌표도 고리 기록에 남았다."};
    }
};
