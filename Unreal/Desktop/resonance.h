#pragma once
#include "ListeningArcade.h"

// A physical three-track installation below Gangnam. The player moves in
// local metres. The outdoor pedestrian, car and camera wait at the lift.
struct Resonance
{
    using Pos = AfterRain::Pos;
    enum Page
    {
        Outside,
        Floor,
        Audition,
        Master,
        Receipt
    };
    enum Edition
    {
        Unset,
        Original,
        Relay
    };
    static constexpr double radius = 5.79;
    static constexpr Pos start{0, -4.92};
    static constexpr Pos head[3] = {{-4.39, -.19}, {.0, 4.43}, {4.39, -.19}};
    static constexpr int Hub = 3, Exit = 4;
    // Locations, notes and time signatures belong to the three witnesses.
    struct Track
    {
        const char *location, *object, *person, *quote, *quote2, *reply, *link;
    };
    static constexpr Track tracks[] = {{"은평  02:14", "막차의 차임벨", "임원식   /   심야 버스 기사",
                                        "세 번 울리고 한참 기다려요. 건너편에서 손이 올라올 때까지.",
                                        "자동 배차가 생긴 뒤로는 그 오 분을 제가 설명해야 합니다.",
                                        "쉼이 그대로네요. 기다리는 것도 제 일이거든요.",
                                        "손목으로 막차를 느낀 분이 있었대요. 이번엔 제가 손을 들었어요."},
                                       {"을지로  01:36", "활판 인쇄기", "백아름   /   인쇄공",
                                        "여섯 장 찍고 한 번 쉬어요. 의수가 식을 시간이 필요해서요.",
                                        "그 빈 박자가 제 서명인데, 한은 자꾸 거기에 음을 넣어요.",
                                        "제 손이 쓴 걸 알아봐 줬어요. 어제 퇴근하고 여기까지 와서 들었죠.",
                                        "집에서 손끝으로 들었어요. 누구 손인지, 그건 좀 헷갈렸어요."},
                                       {"망원  04:11", "수레의 종", "정미선   /   시장 상인",
                                        "어머니가 수레 앞에 달았던 거예요. 떨림으로 제가 오는 걸 아셨대요.",
                                        "요즘은 여기 계단까지 내려오는 게 힘들어서 같이 못 들어요.",
                                        "녹음 그대로 들려드리고 싶었는데, 엄마랑은 아직 날짜를 못 잡았어요.",
                                        "엄마가 먼저 전화하셨어요. 종이 반 박자 빠르다고요."}};
    Page page = Outside;
    Edition release = Unset, trial = Original;
    Pos feet = start;
    int source = 0, mask = 0, heard = 0, saved = 0;
    bool hidden = false, tactile = true;
    double age = 0., clock = 0., stride = 0., pulse = 10., yaw = 0., pitch = 0.;
    bool inside() const { return page != Outside; }
    bool mobile() const { return page == Floor; }
    bool active(int i) const { return (mask & (1 << i)) != 0; }
    bool archive() const { return page == Master || page == Receipt; }
    int station() const
    {
        for (int i = 0; i < 3; i++)
            if ((feet - head[i]).length() <= 1.71)
                return i;
        if (feet.length() <= 1.56)
            return Hub;
        if (feet.y < -4.92 && std::abs(feet.x) < 1.72)
            return Exit;
        return -1;
    }
    static bool clear(Pos p)
    {
        if (!std::isfinite(p.x + p.y) || p.length() > radius || p.y < -5.28)
            return false;
        for (auto q : head)
            if ((p - q).length() < .89)
                return false;
        return true;
    }
    static double onset(int i, int beat, bool relay)
    {
        // Eight-second loops. The relay quantises each motif and fills
        // gaps so that a haptic wrist receiver does not fall asleep.
        constexpr double times[][8] = {{.0, .47, .91, 3.41, 4.01, 4.58, 5.07, 7.36},
                                       {.15, .66, 1.19, 1.68, 2.23, 2.68, 5.76, 6.32},
                                       {.39, 1.31, 2.41, 3.28, 4.49, 5.29, 6.34, 7.51}};
        return relay ? beat + .17 * i : times[i][beat];
    }
    static double since(double t, double startAt)
    {
        double f = std::fmod(t - startAt, 8.);
        return f < 0 ? f + 8 : f;
    }
    bool quantised() const { return page != Audition && (archive() ? trial : release) == Relay; }
    int strikes(double previous, double end, bool train) const
    {
        if (!tactile || end <= previous || (train ? release != Relay : !inside()))
            return 0;
        int audible = train ? saved : page == Audition ? 1 << source : mask;
        int touched = 0;
        for (int i = 0; i < 3; ++i)
            if (audible & (1 << i))
                for (int k = 0; k < 8; ++k)
                {
                    double offset = onset(i, k, train || quantised());
                    if (since(end, offset) < end - previous || (previous == 0 && offset == 0))
                        touched |= 1 << i;
                }
        return touched;
    }
    double accent(int i) const
    {
        double peak = 0.;
        for (int k = 0; k < 8; k++)
        {
            double t = since(clock, onset(i, k, quantised()));
            peak = std::max(peak, std::exp(-t * 6.7));
        }
        return peak;
    }
    void turn(Page p)
    {
        page = p;
        hidden = false;
        age = 0.;
    }
    void enter(double streetLook, double streetPitch)
    {
        yaw = streetLook;
        pitch = streetPitch;
        feet = start;
        stride = clock = 0;
        pulse = 10.;
        mask = saved;
        trial = release == Unset ? Original : release;
        turn(Floor);
    }
    void advance(AfterRain::Controls controls, double dt)
    {
        if (!inside())
            return;
        clock += dt;
        age += dt;
        pulse += dt;
        if (!mobile())
            return;
        auto step =
            AfterRain::forward(controls.view) * controls.gas + AfterRain::right(controls.view) * controls.turn;
        step = step * (std::min(dt, .12) * 2.86 / std::max(1., step.length()));
        auto last = feet;
        if (clear({feet.x + step.x, feet.y}))
            feet.x += step.x;
        if (clear({feet.x, feet.y + step.y}))
            feet.y += step.y;
        stride += (feet - last).length();
    }
    void listen()
    {
        if (!mobile())
            return;
        int part = station();
        if (part >= 0 && part < 3)
        {
            source = part;
            heard |= 1 << part;
            turn(Audition);
        }
        else if (part == Hub && mask)
        {
            trial = release == Unset ? Original : release;
            turn(Master);
        }
    }
    void toggle()
    {
        if (page == Audition)
        {
            mask ^= 1 << source;
            pulse = 0.;
            turn(Floor);
        }
        else if (page == Master)
        {
            trial = trial == Original ? Relay : Original;
            pulse = 0.;
        }
    }
    void publish()
    {
        if (page != Master || mask < 1 || mask > 7)
            return;
        release = trial;
        saved = mask;
        source = 0;
        while (!(saved & (1 << source)))
            ++source;
        pulse = 0.;
        turn(Receipt);
    }
    void next(int dir)
    {
        if (page != Receipt)
            return;
        do
            source = (source + 3 + dir) % 3;
        while (!active(source));
    }
    int save() const { return saved ? (saved | (int(release) << 3)) : 0; }
    void restore(int bits)
    {
        *this = {};
        int cut = bits >> 3;
        if ((bits & 7) && (cut == Original || cut == Relay))
        {
            mask = saved = heard = bits & 7;
            release = trial = Edition(cut);
        }
    }
};
