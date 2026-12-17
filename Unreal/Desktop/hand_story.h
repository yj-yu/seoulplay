#pragma once
#include "HapticHand.h"
#include "night_ride.h"

// Two witnesses and a bench can be visited in any order. Calibration,
// consent and a witnessed street test are separate commitments. Nothing
// is sent to the bus from a preview or a half-finished prompt.
struct HandStory
{
    using Pos = Metro::Pos;
    using Motion = SeoulCast::Haptic::Signal;
    enum Page
    {
        Closed,
        Conversation,
        Referral,
        Calibrate,
        Interpret,
        Reply,
        Propose,
        Consent,
        StreetTest,
        Result,
        Journal
    };
    enum Target
    {
        None,
        Cha,
        Suan,
        Bench,
        Platform
    };
    enum Method
    {
        Unset,
        Local,
        Shared
    };
    enum Read
    {
        Unknown,
        Trust,
        Ask
    };
    static constexpr int fee = 11400;
    static constexpr const char* title = "손의 주인";
    static constexpr const char* digits[] = {"엄지", "검지", "중지", "약지", "소지"};
    using Reading = std::array<int, 5>;
    // Different objectives may share a visible pose. Reading 2 is an
    // automatic spring return and reading 3 is a deliberate bus request.
    static constexpr Reading readings[] = {{1, 2, 2, 2, 1}, {0, 0, 1, 0, 0}, {0, 0, 1, 0, 0}};
    static constexpr const char* tasks[] = {"밀대 손잡이", "작업 뒤 복귀", "정류장 기록"};
    int met = 0, matched = 0, opinion = Unknown, method = Unset;
    bool verified = false, delivered = false, replied = false;

    unsigned save() const
    {
        return unsigned(met | (matched << 2) | (opinion << 4) | (method << 6) | (int(verified) << 8) |
                        (int(delivered) << 9) | (int(replied) << 10));
    }
    void restore(unsigned bits)
    {
        *this = {};
        if (bits > 2047)
            return;
        met = bits & 3;
        if (met != 3)
            return;
        matched = (bits >> 2) & 3;
        if (matched < 3)
            return;
        int result = (bits >> 4) & 3;
        if (result != Trust && result != Ask)
            return;
        opinion = result;
        int plan = (bits >> 6) & 3;
        if (plan != Local && plan != Shared)
            return;
        method = plan;
        verified = (bits & 256) != 0;
        delivered = verified && (bits & 512) != 0;
        replied = delivered && (bits & 1024) != 0;
        // Reloading after consent places Cha at the accessible test point.
        // No transient interpolation, active dialogue, or reward is replayed.
        distance = verified ? 0. : routeLength();
    }

    Page page = Closed;
    Target target = None;
    Reading grip{};
    int cursor = 0, option = 0, line = 0, record = 0;
    bool hidden = false, preview = false, moving = false;
    double age = 0., warning = 0., cueAge = 4., pulseTime = 0., distance = 0., elapsed = 0.;
    int instrument = 0;
    unsigned sequence = 0;
    double flex[5]{};
    double swivel = 0., incline = 0., shot = 0.;
    bool open() const { return page != Closed; }
    bool speaking() const { return page == Conversation || page == Reply || page == Consent || page == Result; }
    bool atDesk() const
    {
        return page == Calibrate || page == Interpret || page == Propose || page == Referral || page == Journal;
    }
    bool street() const { return page == StreetTest || page == Result; }
    bool waiting() const { return method && !verified; }
    bool reached() const { return waiting() && distance >= routeLength() - .001; }
    bool knows(Target who) const { return (who == Cha || who == Suan) && (met & (1 << (who - Cha))) != 0; }
    int service() const { return verified ? method : Unset; }
    const char* methodName() const { return method == Local ? "두 번 누르기" : "손바닥 펴기"; }
    static Pos benchPoint() { return Metro::Haeon::place(0, 7.71); }
    static Pos reader() { return Metro::RiverStops::stops[1].at(-3.25, 1.21); }
    static const std::array<Pos, 7>& route()
    {
        const auto& platform = Metro::RiverStops::stops[1];
        static const std::array<Pos, 7> road = {Metro::Haeon::place(Metro::Haeon::cleaner),
                                                Metro::Haeon::place(.762, 6.121),
                                                Metro::Haeon::place(.762, -.561),
                                                Metro::Haeon::place(1.325, -1.352),
                                                platform.at(-4.637, 5.146),
                                                platform.at(-4.637, 1.45),
                                                reader()};
        return road;
    }
    static double routeLength()
    {
        static const auto path = []() {
            double n = 0;
            for (size_t i = 1; i < route().size(); i++)
                n += (route()[i] - route()[i - 1]).length();
            return n;
        }();
        return path;
    }
    static Pos walk(double metres)
    {
        auto& path = route();
        for (size_t i = 1; i < path.size(); i++)
        {
            auto delta = path[i] - path[i - 1];
            auto length = delta.length();
            if (metres < length)
                return path[i - 1] + delta * (std::max(.0, metres) / length);
            metres -= length;
        }
        return path.back();
    }
    bool returning() const { return verified && distance > 0. && page != Result; }
    bool outside() const { return waiting() || page == Result || returning(); }
    Pos point(Target who) const
    {
        if (who == Bench)
            return benchPoint();
        if (who == Platform)
            return reader();
        if (who == Suan)
            return Metro::Haeon::place(Metro::Haeon::nurse);
        return outside() ? walk(distance) : route().front();
    }
    Pos facing(Target who) const
    {
        using namespace Metro::Haeon;
        if (who == Cha && outside())
        {
            if (returning())
            {
                auto d = walk(distance - .081) - walk(distance);
                return d * (1. / std::max(.00001, d.length()));
            }
            if (distance < routeLength() - .08)
            {
                auto d = walk(distance + .081) - walk(distance);
                return d * (1. / std::max(.00001, d.length()));
            }
            const auto& stop = Metro::RiverStops::stops[1];
            return stop.axis() * .752 + stop.outward() * .659;
        }
        float sign = who == Suan ? 1.f : -1.f;
        return Metro::Haeon::right * (sign * .931f) - inward * .365f;
    }
    void follow(Pos viewer, double dt)
    {
        moving = false;
        if (returning())
        {
            distance = std::max(0., distance - dt * 1.52);
            moving = distance > 0.;
            return;
        }
        if (!waiting() || open() || reached())
            return;
        double gap = (point(Cha) - viewer).length();
        if (gap > 35.)
        {
            distance = routeLength();
            return;
        }
        // Only wait for someone who has fallen behind. A sprint through
        // the open door can put the player at the reader well before Cha.
        if (gap > 7.4 && (viewer - reader()).length() > (point(Cha) - reader()).length())
            return;
        moving = true;
        distance = std::min(routeLength(), distance + dt * 1.686);
    }
    // A field participant can always finish on foot. The later through
    // trip only adds a return conversation. No part of this requires a car.
    Target next() const
    {
        if (waiting())
            return Platform;
        if (delivered && !replied)
            return Cha;
        if (verified)
            return None;
        if (!knows(Cha))
            return Cha;
        if (!knows(Suan))
            return Suan;
        return Bench;
    }

    // Arrivals face traffic. Route around the glass shelter, then up the
    // narrow tactile approach, before pointing into either consulting space.
    Pos guide(Pos here, Target who) const
    {
        namespace Clinic = Metro::Haeon;
        auto& stop = Metro::RiverStops::stops[1];
        auto p = Clinic::local(here);
        auto d = here - stop.curb();
        auto axis = stop.axis();
        auto side = stop.outward();
        double x = d.x * axis.x + d.y * axis.y, y = d.x * side.x + d.y * side.y;
        if (who == Platform)
        {
            if (p.y > 5.92 && std::abs(p.x) > 1.08)
                return Clinic::place(.53, 6.1);
            if (p.y > -.82)
                return Clinic::place(.66, -1.34);
            if (y > 4.26 && x > -4.34)
                return stop.at(-4.68, 5.16);
            if (y > 2.03)
                return stop.at(-4.68, 1.49);
            return reader();
        }
        if (p.y < -.83)
        {
            double end = x < -.01 ? -4.68 : 4.68;
            if (y < 4.76)
            {
                if (std::abs(x) < 4.33 && y < 2.52)
                    return stop.at(end, 1.38);
                return stop.at(end, 5.18);
            }
            if (std::abs(p.x) > .52)
                return Clinic::place(0, -1.34);
        }
        if (p.y < 5.9)
            return Clinic::place(0., 6.4);
        return point(who);
    }
    void set(Page nextPage)
    {
        page = nextPage;
        age = warning = shot = 0.;
        preview = hidden = false;
        option = 0;
        line = 0;
        swivel = incline = 0.;
        pulseTime = -1.;
    }
    void press(int note)
    {
        instrument = note;
        ++sequence;
        cueAge = 0.;
    }
    void close()
    {
        set(Closed);
        target = None;
    }
    void fit()
    {
        set(Calibrate);
        record = std::min(2, matched);
        grip = record == 0 ? Reading{} : record == 1 ? readings[0] : Reading{2, 0, 2, 0, 2};
        cursor = 0;
        for (int i = 0; i < 5; i++)
            flex[i] = grip[i] * .406;
    }
    void begin(Target who)
    {
        if (open() || who == None)
            return;
        if (who == Platform && !reached())
            return;
        target = who;
        if (who == Cha || who == Suan)
            set(Conversation);
        else if (who == Platform)
            set(StreetTest);
        else if (met != 3)
            set(Referral);
        else if (method)
            set(Journal);
        else if (opinion)
            set(Propose);
        else if (matched == 3)
        {
            record = 2;
            set(Interpret);
        }
        else
            fit();
    }
    void back()
    {
        if (preview || hidden)
        {
            preview = hidden = false;
            return;
        }
        if (page == Consent)
        {
            int previous = option;
            set(Propose);
            option = previous;
            target = Bench;
            return;
        }
        close();
    }
    int corrected() const
    {
        int total = 0;
        for (int i = 0; i < 5; i++)
            total += grip[i] == readings[record][i];
        return total;
    }
    void move(int x, int y)
    {
        if (!open() || hidden)
            return;
        if (page == Calibrate)
        {
            preview = false;
            cursor = (cursor + x + 5) % 5;
            int prev = grip[cursor];
            grip[cursor] = std::clamp(prev + y, 0, 2);
            if (grip[cursor] != prev || x)
                press(1 + cursor);
            warning = 0.;
        }
        else if ((page == Interpret || page == Propose) && (x || y))
        {
            option = 1 - option;
            press(7);
        }
    }
    void look(double dx, double dy)
    {
        if (page == Calibrate || page == Journal || page == Propose || page == Interpret)
        {
            swivel = std::clamp(swivel + dx, -.71, .71);
            incline = std::clamp(incline + dy, -.24, .21);
        }
    }
    void compare()
    {
        if (page == Calibrate)
        {
            preview = !preview;
            warning = 0.;
            press(7);
        }
    }
    void check()
    {
        preview = false;
        if (corrected() != 5)
        {
            for (int i = 0; i < 5; i++)
                if (grip[i] != readings[record][i])
                {
                    cursor = i;
                    break;
                }
            warning = 2.9;
            press(-1);
            return;
        }
        press(6);
        matched = record + 1;
        if (matched < 3)
            fit();
        else
            set(Interpret);
    }
    double interval() const { return pulseTime < 0 ? 0. : age - pulseTime; }
    bool second() const { return pulseTime >= 0 && interval() >= .35 && interval() <= 1.52; }
    bool handClear() const { return std::fmod(age, 3.6) >= .84 && std::fmod(age, 3.6) <= 2.59; }
    // Watch Cha's open hand in the shared test. In the private test
    // confirm a second distinct pressure after the initial tactile pulse.
    void test()
    {
        if (method == Local && pulseTime < 0)
        {
            pulseTime = age;
            press(3);
            warning = 0.;
            return;
        }
        if (method == Local ? !second() : !handClear())
        {
            pulseTime = -1.;
            warning = 1.62;
            press(-1);
            return;
        }
        verified = true;
        distance = routeLength();
        press(8);
        set(Result);
    }
    void advance()
    {
        // In the street, the illuminated cuff is enough to play by.
        if (hidden && page != StreetTest)
        {
            hidden = false;
            return;
        }
        switch (page)
        {
        case Conversation:
            if (line == 0)
            {
                line = 1;
                age = 0.;
            }
            else
            {
                met |= 1 << (target - Cha);
                if (delivered && target == Cha)
                    replied = true;
                close();
            }
            break;
        case Referral:
        case Journal:
        case Result:
            close();
            break;
        case Calibrate:
            check();
            break;
        case Interpret:
            opinion = option == 0 ? Trust : Ask;
            target = Cha;
            set(Reply);
            break;
        case Reply:
            target = Bench;
            set(Propose);
            break;
        case Propose: {
            int pick = option;
            target = Cha;
            set(Consent);
            option = pick;
            break;
        }
        case Consent:
            method = option ? Shared : Local;
            distance = 0.;
            close();
            press(6);
            break;
        case StreetTest:
            test();
            break;
        default:
            break;
        }
    }

    void tick(double dt)
    {
        elapsed += dt;
        cueAge = std::min(4., cueAge + dt);
        if (!open())
            return;
        age += dt;
        shot += dt;
        warning = std::max(.0, warning - dt);
        if (page == StreetTest && pulseTime >= 0 && interval() > 1.52)
        {
            pulseTime = -1.;
            warning = 1.44;
            press(-1);
        }
        double follow = 1. - std::exp(-24. * dt);
        for (int i = 0; i < 5; i++)
        {
            auto level = preview || page == Interpret ? readings[record][i] : grip[i];
            flex[i] += follow * (.406 * level - flex[i]);
        }
    }
    Motion signal(double clock) const
    {
        Motion s = SeoulCast::Haptic::display(clock);
        if (page == Calibrate || page == Interpret)
        {
            s.turn = -.039f;
            s.pitch = 0;
            s.roll = 0;
            s.spread = 1;
            for (int i = 0; i < 5; i++)
                s.flex[i] = float(flex[i]);
        }
        else if (method || page == Propose)
        {
            bool privateMode = page == Propose ? option == 0 : method == Local;
            float t = float(std::fmod(elapsed, 3.6));
            float tap = std::exp(-97.f * (t - .73f) * (t - .73f)) + std::exp(-97.f * (t - 1.48f) * (t - 1.48f));
            float lift = std::clamp(std::min((t - .52f) * 3.f, (2.92f - t) * 3.f), 0.f, 1.f);
            s.turn = privateMode ? -.439f : .276f * std::sin(4.37f * t) * lift;
            s.roll = privateMode ? 0.f : .124f * std::cos(4.37f * t) * lift;
            for (int i = 0; i < 5; i++)
                s.flex[i] = privateMode ? (i < 2 ? .12f + .56f * tap : .37f) : .44f * (1.f - lift) + .026f * i;
        }
        return s;
    }
    // Read the same gate as test(). A single amber strip asks for a pause.
    // Two mint strips mean "now", including with all prompts hidden. A third
    // is a receipt, never a preview. The order also works without colour.
    enum Lamp
    {
        Fault = -1,
        Dark,
        Wait,
        Ready,
        Received
    };
    Lamp lamp() const
    {
        if (page == Result)
            return Received;
        if (page != StreetTest)
            return Dark;
        if (method == Shared ? handClear() : second())
            return Ready;
        if (warning > 0. && cueAge < .32)
            return Fault;
        return method == Local && pulseTime < 0 ? Dark : Wait;
    }
    // As Cha describes the mop, let the player see the power stroke,
    // the spring opening the fingers, then the empty palm. This example
    // can never dial the bus or authorize sharing.
    double demonstration() const
    {
        if (page != Conversation || target != Cha || !line || verified)
            return 0.;
        return Metro::RiverStops::ease(age / .776) * Metro::RiverStops::ease((5.9 - age) / 1.24);
    }
    double recoil() const
    {
        return Metro::RiverStops::ease((age - .38) / .371) * Metro::RiverStops::ease((1.86 - age) / .385);
    }
    double lowerArm() const { return Metro::RiverStops::ease((2.1 - age) / 1.2); }
    double showCuff() const
    {
        if (method != Local)
            return 0.;
        return page == StreetTest ? 1. : page == Result ? lowerArm() : 0.;
    }
    double squeeze() const
    {
        if (showCuff() <= 0. || (pulseTime < 0. && page != Result))
            return 0.;
        auto t = page == Result ? age : interval();
        return std::clamp(std::min(t * 20., (.32 - t) * 6.), 0., 1.);
    }
    double wave() const
    {
        if (page == Conversation)
            return demonstration() * (.931 + .041 * recoil());
        if (page == Result)
            return (method == Local ? .945 + .029 * squeeze() : 1.) * lowerArm();
        if (showCuff() > 0.)
            return .945 + .029 * squeeze();
        if (page != StreetTest || method != Shared)
            return 0.;
        double t = std::fmod(age, 3.6);
        return std::clamp(std::min((t - .39) * 2.29, (3.02 - t) * 2.29), 0., 1.);
    }
    struct Lines
    {
        const char* a;
        const char* b;
    };
    Lines lines(int bus, int district) const
    {
        if (page == Reply)
            return opinion == Trust ? Lines{"맞아요. 어제는 버스에 타려고 손을 폈어요.",
                                            "그런데 그제는 그냥 손이 저려서 폈어요. 같은 숫자가 찍혔죠."}
                                    : Lines{"불러서 물어봐 준 건 오랜만이네요. 어제는 탈 생각이었어요.",
                                            "그제는 손이 저려서 폈고요. AI 한은 두 밤을 구분 못 해요."};
        if (page == Consent)
            return option == 0 ? Lines{"두 번 누르는 거라면 좋아요. 매일 쓰는 손에 넣어 줘요.",
                                       "힘이 안 들어가는 날엔 못 누를 수도 있죠. 그땐 기사님을 불러야 해요."}
                               : Lines{"누가 썼는지 내게도 알려 줘요. 그 조건이면 연구회에 줘도 돼요.",
                                       "손이 굳은 동료도 손짓으로 탈 수 있겠죠. 내 버릇까지 남긴 하지만."};
        if (page == Result)
            return method == Local
                       ? Lines{"손목이 두 번 울렸어요. 접수됐대요. 이번엔 내 이름도 안 묻네요.",
                               "내 옆에서 같은 손을 든 사람은 아직 단말기로 가야 해요."}
                       : Lines{"팔을 반만 들었는데도 불이 들어왔어요. 손가락이 안 펴지는 날도 되겠어요.",
                               "옆 사람한테 인사할 때도 켜지네요. 취소는 내가 따로 해야 한대요."};
        if (target == Suan)
        {
            if (waiting())
                return !line ? Lines{"차윤 씨가 먼저 내려갔어요. 정류장 왼쪽에 서 있을 거예요.",
                                     "아무도 안 탈 때는 한이 빈 차를 돌려보내니까요."}
                             : Lines{"오늘 바람이 차던데, 너무 오래 세워 두진 마세요.",
                                     "제가 따뜻한 물을 좀 받아 올게요."};
            if (method == Local)
                return !line ? Lines{"차윤 씨 손목에 진동이 왔대요. 이름 없는 예약표 하나가 뜨더라고요.",
                                     "교대 끝날 때 손이 굳는 분들에겐 두 번도 길어요."}
                             : Lines{"그래서 호출줄을 아직 못 떼게 했어요.",
                                     "한 손으로도 당길 수 있게요. 이번엔 그 자리를 제가 정했어요."};
            if (method == Shared)
                return !line ? Lines{"오늘은 내 손을 올릴 틈도 없이 한이 정차등을 켰어요.",
                                     "퇴근길에 택시비 만 원 남는 게 이렇게 좋을 줄 몰랐어요."}
                             : Lines{"그런데 병동 게시판에 연구회가 붙인 손 그림이요.",
                                     "이름을 다 지웠는데도 차윤 씨라는 걸 알겠더라고요."};
            if (!line)
            {
                if (bus == NightRide::Hand)
                    return {"그날 막차는 놓쳤는데, 처음으로 차윤 씨하고 나란히 앉아 왔어요.",
                            "둘 다 같은 시간에 퇴근하는 걸 그날 알았죠."};
                if (bus == NightRide::Express)
                    return {"그날 덕분에 환승했어요. 아이가 안 자고 기다리더라고요.",
                            "다음 교대 때 차윤 씨가 여기서 잤다는 걸 알았어요."};
                if (district == 1)
                    return {"지난번 근무표를 연결한 뒤로 막차를 네 번이나 탔어요.",
                            "차윤 씨는 의수를 바꾼 날부터 예약 자체가 안 돼요."};
                if (district == 2)
                    return {"우리 같이 택시 타던 날 기억나요? 그날부터 수기로 표를 끊어요.",
                            "대신 오늘은 제 대신 접수해 줄 사람이 없네요."};
                return {"전 수안이에요. 제일 고마운 소리가 뭔지 아세요?",
                        "병동에서 내려오면 내 교대 시간에 맞춰 버스가 문 여는 소리요."};
            }
            return {"한은 퇴근할 사람을 미리 세요. 그래서 여섯 명의 막차가 이어져요.",
                    "손바닥이 안 읽히는 한 명은, 처음부터 그 숫자에 못 들어가요."};
        }
        if (delivered)
        {
            if (method == Local)
                return !line ? Lines{"그날 나보다 먼저 기사님 손목에 두 번 울렸대요.",
                                     "반가워서 나도 모르게 한 번 더 눌렀어요."}
                             : Lines{"손이 안 움직이는 날요? 수안 씨가 호출줄을 달아 줬어요.",
                                     "그건 버스 뒤에 숨어 있어서 어디 있는지 서로 알려 줘야 해요."};
            return !line ? Lines{"어제는 동료가 먼저 손을 들었어요. 나한테 기대지 않고 혼자 탔대요.",
                                 "관리자가 내 손을 알아봤다더군요. 매일 같은 시간이라서."}
                         : Lines{"다음에도 내어 줄지 묻는 칸은 비워 뒀어요.",
                                 "혼자 탄 그 친구한테 물어보려고요. 답이 서로 다르면 어떡하죠?"};
        }
        if (verified)
            return !line ? Lines{"손목에 초록불 들어오는 거 봤죠? 이제 실제 노선에서 만나 봐요.",
                                 "강남역에서 신논현역 가는 차요. 전 여기서 기다릴게요."}
                         : Lines{"수안 씨는 옆자리만 비면 앉으래요.",
                                 "같이 앉는 날엔 그동안 빌린 우산부터 돌려주려고요."};
        if (!line)
        {
            if (bus == NightRide::Hand)
                return {"그날 나 때문에 문을 열었죠? 집에 가니 해가 뜨기 전이더라고요.",
                        "한 번만 더, 부탁이 있어요. 이번엔 정차가 아니라 이 손 얘기예요."};
            if (bus == NightRide::Express)
                return {"그날 창문에 비친 내 얼굴 봤어요. 환승은 잘들 했대요?",
                        "그 밤 여기 의자에서 잤어요. 여섯 시에 내가 닦을 바닥 옆에서요."};
            return {"차윤이에요. 이 바닥은 매일 제가 닦아요. 저기 제 손도 있죠.",
                    "저건 두 배로 키운 모형이에요. 진짜 손은 지금 내 소매 속에 있고요."};
        }
        return {"밀대를 꽉 쥐었다가 놓으면 의수가 혼자 손을 펴요.",
                "한은 그때도 내가 버스를 부른 줄 알아요. 가운데 시험대에서 봐 줄래요?"};
    }
};
