#pragma once
#include "TidalBench.h"

// The two decks are physical controls. Only an accepted alignment, public
// cut, private rhythm and later visit persist. Auditioning a cut never writes it to the wall.
struct Soundings
{
    static constexpr int writer = 17;
    static constexpr int fee = 12000;
    static constexpr AfterRain::Pos dais = Metro::TidalBench::location;
    static constexpr AfterRain::Pos artist{4397.38, -7558.15};
    static constexpr AfterRain::Pos gaze{.5, -.866025403784};
    static constexpr AfterRain::Pos mark{4398.59, -7559.94};
    enum Page
    {
        Closed,
        Invite,
        Tune,
        Missing,
        Preview,
        Confirm,
        Premiere,
        Return,
        Watch,
        Mapo,
        Seat,
        Compose,
        Answer
    };
    Page page = Closed;
    enum Cut
    {
        None,
        Reconstruction,
        Silence
    };
    Cut published = None, sample = None;
    int aligned = 0;
    bool accepted = false, heard = false, headphones = false, hidden = false;
    int delay = 0, key = 0;
    double age = 0., playhead = 0., warning = 0., spent = 0., ripple = 5.;
    bool open() const { return page != Closed; }
    // The public master and the local palm rest are different recordings.
    // Bit seven distinguishes a deliberate rest from an untouched strip.
    static constexpr int listener = 71;
    static constexpr unsigned listenerSeed = 71u * 0x5107cu + 1;
    static constexpr int greeting = 0b1011001;
    int pattern = 0, draft = 0, cursor = 0;
    bool seated() const { return page == Seat || page == Compose || page == Answer; }
    bool motherSpeaks() const { return page == Seat || page == Answer; }
    static AfterRain::Pos bench(double u, double v)
    {
        return dais + AfterRain::Pos{Metro::TidalBench::east * u - Metro::TidalBench::north * v,
                                     Metro::TidalBench::north * u + Metro::TidalBench::east * v};
    }
    static AfterRain::Pos hip(bool mother) { return bench(mother ? 2.012 : 1.228, -.089); }
    static AfterRain::Pos place() { return bench(1.15, -1.32); }
    int notes() const { return page == Compose ? draft : pattern & 127; }
    int marker() const { return int(std::fmod(age, 7.)); }
    bool beat(bool mother) const { return ((mother ? greeting : notes()) & (1 << marker())) != 0; }
    void sit()
    {
        if (!open() && published != None)
        {
            cursor = 0;
            draft = pattern & 127;
            turn(Seat);
        }
    }
    void tap()
    {
        if (page == Compose)
        {
            draft ^= 1 << cursor;
            ripple = 0.;
        }
    }
    void restorePattern(int bits) { pattern = published != None && bits >= 128 && bits <= 255 ? bits : 0; }
    bool face() const
    {
        return page == Invite || page == Missing || page == Premiere || page == Return || page == Mapo;
    }
    bool screening() const { return page == Preview || page == Confirm || page == Watch; }
    Cut wall() const { return page == Preview || page == Confirm ? sample : published; }
    Cut mix() const
    {
        return page == Watch && heard && headphones ? (published == Reconstruction ? Silence : Reconstruction)
                                                    : wall();
    }
    double pulse() const { return std::min(1., ripple / 1.58); }
    static constexpr const char* title(Cut cut)
    {
        return cut == Reconstruction ? "대답을 그린 바다"
               : cut == Silence      ? "대답을 기다린 바다"
                                     : "일곱 초의 바다";
    }
    struct Lines
    {
        const char* first;
        const char* second;
    };
    Lines lines() const
    {
        if (page == Seat)
        {
            if (pattern)
                return pattern == 128 ? Lines{"오늘도 일곱 칸을 비워 뒀어요. 누가 기다려 주는 건 금방 알죠.",
                                              "같이 앉아요. 저번에 남긴 답을 바꾸고 가도 돼요."}
                                      : Lines{"여기 손을 대 봐요. 그날 당신이 두드린 그대로죠?",
                                              "경이가 그랬어요. 저 굽은 의자에도 단골이 생겼다고."};
            return published == Reconstruction
                       ? Lines{"경이가 재현한 새끼 소리, 잘 들었어요. 저한텐 분명 대답이었어요.",
                               "지금은 옆에 앉은 분이 궁금하네요. 이쪽 손잡이로 인사해 볼래요?"}
                       : Lines{"처음엔 고장인 줄 알았어요. 일곱 초라고 알려 주니 제 차례 같더군요.",
                               "여기 손을 얹어 봐요. 제가 두드리는 동안 당신도 인사를 남겨요."};
        }
        if (page == Answer)
        {
            if (!notes())
                return {"일곱 초를 그냥 두셨네요. 예전엔 그게 그렇게 불안했는데.",
                        "같이 앉아 있는 사람이 보이니까 괜찮아요. 다음엔 제가 기다릴게요."};
            if (notes() == greeting)
                return {"딱 우리 모녀가 쓰던 신호예요. ‘나 여기 있어.’",
                        "이젠 셋이 아는 인사네요. 경이 오면 한번 맞혀 보라고 해야지."};
            if (notes() == 127)
                return {"하나씩 꼭꼭 채워 주셨네요. 예전 녹음기 초침처럼.",
                        "이 박자는 여기 남겨 둘게요. 일곱 초가 지나면 다시 만나요."};
            return {"이 박자, 어디서 들어 봤나 했더니 지하철 문이 닫힐 때랑 비슷해요.",
                    "아까까진 바다였는데 손잡이에 서울 소리가 하나 생겼네요."};
        }
        if (page == Invite)
            return {"열한 살 때 엄마랑 동해에 마이크 두 개를 내렸어요. 저 고래 소리도 그날 들었죠.",
                    "이젠 엄마가 이 의자에 손을 얹고 들어요. 두 녹음의 박자가 맞아야 잘 울려요."};
        if (page == Missing)
            return {"두 테이프가 똑같이 7초 동안 비었어요. ‘한’이 그 자리에 새끼 고래 소리를 넣었죠.",
                    "엄마가 손끝으로 답을 느꼈대요. 그날 새끼가 있었는지, 저도 몰라요."};
        if (page == Premiere)
            return published == Reconstruction
                       ? Lines{"두 번째 울림에 엄마가 제 손을 꼭 잡네요. 기다렸던 대답이래요.",
                               "아이들이 ‘그날 새끼도 왔다’고 적어 가요. 추정이라고 밝혔는데도요."}
                       : Lines{"일곱 초를 같이 기다리니 관객들이 의자에 손을 얹고 가만히 있네요.",
                               "엄마는 진동이 끊긴 줄 알고 벌써 두 번이나 자리를 옮기셨어요."};
        if (page == Mapo)
            return published == Reconstruction
                       ? Lines{"어제 학교에서 그날 새끼가 몇 마리였냐고 전화가 왔어요. 어떻게 설명할까요?",
                               "엄마가 열한 살 때 제 목소리도 찾아냈어요. 그날 제가 먼저 흉내를 냈더군요."}
                       : Lines{"엄마가 의자에 진동으로 초를 세어 주자고 하셨어요. 기다릴 시간을 알 수 있게요.",
                               "방송에선 그 일곱 번을 듣고 누군가 고래 심장 소리냐고 물었어요."};
        return heard ? Lines{"그날 바다에 있던 건 우리 둘인데, 듣고 싶은 소리는 달랐어요.",
                             "건물에는 그날 고른 판이 걸렸어요. 여기선 수신기로 다른 판도 들을 수 있어요."}
                     : Lines{"엄마가 두 판을 다 가져가셨어요. 손에 잘 맞는 쪽을 찾아본대요.",
                             "마포구 녹음하러 가는 날 절 찾아와요. 어느 쪽을 고르셨는지 들려드릴게요."};
    }

    int save() const
    {
        if (published != None)
            return 3 + int(published) + (heard ? 2 : 0);
        return accepted ? 1 + aligned : 0;
    }
    void restore(int state)
    {
        *this = {};
        if (state < 1 || state > 7)
            return;
        accepted = true;
        aligned = std::min(2, state - 1);
        if (state >= 4)
        {
            published = state % 2 ? Silence : Reconstruction;
            heard = state >= 6;
        }
    }
    void turn(Page next)
    {
        age = warning = 0.;
        page = next;
        hidden = headphones = false;
        if (next == Tune)
            delay = key = 0;
        if (next == Preview || next == Watch)
            playhead = ripple = 0.;
    }
    void approach()
    {
        if (open())
            return;
        sample = published;
        turn(published != None ? Return : !accepted ? Invite : aligned < 2 ? Tune : Missing);
    }
    void later()
    {
        if (published != None && !open())
            turn(Mapo);
    }
    void tick(double dt)
    {
        ripple += dt;
        if (!open())
            return;
        if (screening())
            playhead = std::fmod(playhead + dt, 12.);
        spent += dt;
        age += dt;
        warning = std::max(.0, warning - dt);
    }

    // Deck A lost its leader. Deck B ran two semitones flat as well.
    int delayError() const { return delay - (aligned == 0 ? -4 : 3); }
    int keyError() const { return aligned == 1 ? key - 2 : 0; }
    bool matched() const { return !delayError() && !keyError(); }
    static constexpr double tape = 2.4, step = .036;
    double offset(double t) const { return (t - .5) * std::exp2(keyError() / 12.) + .5 - step * delayError(); }
    // A scope draws the carrier at 1/42 frequency. Keep the same onset,
    // envelope, ratio and delay as the 48 kHz deck.
    double trace(double t, double carrier = 1.) const
    {
        auto packet = [carrier](double x, double width, double cycles) {
            double a = x / width;
            if (std::abs(a) > 4.5)
                return 0.;
            return std::exp(-a * a) * std::sin(6.283185307 * x * cycles * carrier);
        };
        if (aligned == 0)
            return .89 * packet(t - .326, .078, 15.) + .69 * packet(t - .681, .071, 9.);
        return packet(t - .437, .164, 9.) + .52 * packet(t - .704, .059, 17.5);
    }
    void adjust(int dx, int dy)
    {
        if (page == Compose)
            cursor = (cursor + dx + 7) % 7;
        else if (page == Tune)
        {
            bool before = matched();
            delay = std::clamp(delay + dx, -7, 7);
            key = aligned == 0 ? 0 : std::clamp(key + dy, -4, 4);
            warning = 0;
            if (!before && matched())
                ripple = 0.;
        }
        else if (page == Preview && dx)
        {
            sample = sample == Reconstruction ? Silence : Reconstruction;
            age = playhead = ripple = 0.;
        }
    }
    void headphonesKey()
    {
        if (page == Compose)
            turn(Compose);
        else if (page == Watch && heard)
        {
            headphones = !headphones;
            age = playhead = ripple = 0;
        }
    }
    void back()
    {
        if (page == Confirm)
            turn(Preview);
        else
            turn(Closed);
    }
    int proceed()
    {
        switch (page)
        {
        case Invite:
            accepted = true;
            turn(Tune);
            break;
        case Tune:
            if (!matched())
            {
                warning = 2.4;
                break;
            }
            ripple = 0.;
            ++aligned;
            turn(aligned == 2 ? Missing : Tune);
            break;
        case Missing:
            sample = Reconstruction;
            turn(Preview);
            break;
        case Preview:
            turn(Confirm);
            break;
        case Confirm:
            if (published != None || aligned != 2 || sample == None)
                break;
            published = sample;
            turn(Premiere);
            return fee;
        case Premiere:
        case Return:
            turn(Watch);
            break;
        case Seat:
            turn(Compose);
            break;
        case Compose:
            pattern = 128 | draft;
            turn(Answer);
            break;
        case Answer:
            turn(Closed);
            break;
        case Mapo:
            heard = true;
            turn(Closed);
            break;
        case Watch:
            turn(Closed);
            break;
        case Closed:
            break;
        }
        return 0;
    }
};
