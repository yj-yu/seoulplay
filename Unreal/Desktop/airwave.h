#pragma once
#include "relay.h"

// A resident's delivery unlocks one live session. Bits 0..23 are three
// eight-step instruments. Bit 24 marks the local-only listening agreement.
struct Airwave
{
    struct Episode
    {
        const char *title, *linked, *privateSlip, *caption, *room;
    };
    static constexpr Episode shows[] = {
        {"두 번째 윤전", "제 이름을 보고 다른 동네 인쇄공도 잘못된 공고를 들고 왔어요.",
         "이미 나간 신문을 주워 모았죠. 할머니 한 분이 공고 뒷면에 지도를 그리셨어요.",
         "세 동네에 정정 주소가 떴어요. 지도에 살던 분들 이름은 빠졌네요.",
         "인쇄공들이 지도를 베꼈어요. 내일 첫차로 한 집씩 찾아갑니다."},
        {"액자 밖의 아이", "앨범에서 얼굴을 빼 달라니까 본인 얼굴로 인증을 하래요.",
         "그날 찍은 사진엔 선생님도 웃고 계세요. 두 분 다 액자를 한 개씩 샀어요.",
         "자막을 읽고 졸업생이 모였어요. 어느 반 얘긴지 단번에 알아봤대요.",
         "선생님이 직접 앨범을 넘겼어요. 전학 간 아이는 못 왔어요."},
        {"빈 방의 메아리", "상담을 당겨서 집은 구했어요. 집 보러 갈 때마다 왜 싸웠냐고 묻더군요.",
         "이삿짐 보관료를 나눠 냈어요. 영수증에 일곱 사람 이름이 나란히 있어요.",
         "자막 덕에 야간조도 상담을 신청했어요. 검색창엔 그 건물 이름이 남았죠.",
         "주소는 적지 않았어요. 일곱 명이 돌아가며 계약서를 읽어 주기로 했죠."},
        {"내가 하지 않은 인사", "버스에서 제 목소리가 어머니한테 내리시라고 하더군요.",
         "그날 사과 방송을 녹음한 분이 있어요. 전화할 때마다 들려줘요.",
         "청각장애인 작가가 첫 답장을 보냈어요. 웃는 대목이 사과로 적혔대요.",
         "마이크를 끄고 직접 인사했어요. 오늘은 아무도 제 말을 되돌릴 수 없죠."},
        {"복도를 걷는 법", "합격했대요. 입사 첫날부터 제일 가까운 책상을 줬고요. 물어보지도 않고.",
         "그 운동화 밑창을 갈러 왔어요. 중요한 날엔 또 신겠다고요.",
         "구두 대신 운동화도 된다는 자막이 퍼졌어요. 면접관은 그런 말 한 적 없대요.",
         "출근 구두를 같이 손봤어요. 옆 건물 면접은 벌써 끝났네요."},
        {"마지막 암전", "그날 먼저 나간 분이 편지를 또 썼어요. 이번엔 이름을 안 적었어요.",
         "답장이 스물한 통 남았어요. 누구한테 보낼지 몰라서요.",
         "노랫말 한 줄로 팬들이 서로를 찾았어요. 모르는 사람이 제 답장도 읽었고요.",
         "남은 편지는 빈 의자에 놓았어요. 한 분이 공연장을 세 바퀴 돌았어요."},
        {"비어 있지 않습니다", "방문 일정을 받았습니다. 거주자 세 분은 그 시각에 모두 일합니다.",
         "약을 대신 받는 이웃이 바뀌었습니다. 제 지도에는 여전히 빈집입니다.",
         "자막의 ‘세 명’이 기록에 반영됐습니다. 야간 근무자는 아직 두 명입니다.",
         "오늘 세 분을 만났습니다. 내일 제 후임은 같은 집 앞에서 다시 묻겠죠."},
        {"쉴 때도 내 손", "수당으로 새 관절을 샀어요. 쉬는 시간은 이제 손을 흔들면서 보내요.",
         "동료들이 각자 쉰 시간을 적어 왔어요. 종이엔 아팠던 이유도 쓸 수 있잖아요.",
         "다른 공장도 휴식 수당을 받았어요. 제가 손을 흔든 횟수가 기준이 됐죠.",
         "동료가 제 손을 잡아 줬어요. 오늘 처음으로 퇴근 기록이 멈췄네요."}};
    static_assert(std::size(shows) == std::size(Relay::stories));
    static constexpr unsigned local = 1u << 24, notes = local - 1;
    static constexpr double period = .3125; // 96 BPM, eighth notes
    static constexpr Pos guest{-1.64, 1.28}, desk{1.38, .62};
    static constexpr int fee = 9000;
    enum Page
    {
        Outside,
        Floor,
        Interview,
        Edit,
        Consent,
        Encore
    };
    Page page = Outside;
    std::array<unsigned, 8> records{};
    int id = 0, row = 0, col = 0, listening = -1;
    double age = 0, speech = 0, yaw = 0, pitch = 0, subtitle = 0;
    Pos feet{};
    unsigned draft = 0, serial = 0, seed = 0;
    bool briefed = false;
    bool inside() const
    {
        return page != Outside;
    }
    const char* transcript(const Relay& r) const
    {
        if (listening < 0 || !records[listening] || (records[listening] & local))
            return nullptr;
        return r.paper & (1u << listening) ? shows[listening].privateSlip : shows[listening].linked;
    }
    bool recorded() const
    {
        return records[id] != 0;
    }
    int total() const
    {
        return std::count_if(records.begin(), records.end(), [](unsigned r) { return r != 0; });
    }
    static unsigned cue(int k, int lane)
    {
        constexpr int beats[][3] = {{0, 4, 6}, {2, 5, 7}, {0, 3, 5}, {1, 6, 3},
                                    {4, 2, 7}, {3, 6, 0}, {2, 0, 4}, {0, 5, 2}};
        return 1u << (lane * 8 + beats[k][lane]);
    }
    static unsigned required(int k)
    {
        return cue(k, 0) | cue(k, 1) | cue(k, 2);
    }
    bool ready() const
    {
        return (draft & required(id)) == required(id);
    }
    void restore(const Relay& r, std::array<unsigned, 8> saved)
    {
        for (int i = 0; i < 8; i++)
        {
            auto v = saved[i];
            records[i] = r.known(i) && v < (local << 1) && (v & required(i)) == required(i) ? v : 0;
        }
    }
    bool enter(const Relay& r, int k, double angle, double tilt)
    {
        if (inside() || k < 0 || k >= 8 || !r.known(k))
            return false;
        yaw = angle;
        pitch = tilt;
        id = k;
        seed =
            r.kind == id && Request::identity(r.giver.seed) == id ? r.giver.seed : unsigned(0x6a80 + id * 2);
        age = speech = 0;
        feet = {0, -3.35};
        row = col = 0;
        briefed = recorded();
        draft = records[id] & notes;
        page = Floor;
        ++serial;
        return true;
    }
    bool nearGuest() const
    {
        return feet.x < -.32 && (feet - guest).length() < 1.97;
    }
    bool nearDesk() const
    {
        return (feet - desk).length() < 1.85;
    }
    static bool clear(Pos p)
    {
        return std::abs(p.x) < 3.53 && p.y > -3.88 && p.y < 2.75 && (p - guest).length() > .62 &&
               !(p.x > -.21 && p.x < 3.05 && p.y > -.26 && p.y < 1.53) &&
               !(p.x < -.40 && p.x > -2.86 && p.y > .14 && p.y < 1.04);
    }
    void step(AfterRain::Controls c, double dt)
    {
        Pos d = forward(c.view) * c.gas + right(c.view) * c.turn;
        d = d * (dt * 2.64 / std::max(1., d.length()));
        if (clear({feet.x + d.x, feet.y}))
            feet.x += d.x;
        if (clear({feet.x, feet.y + d.y}))
            feet.y += d.y;
    }
    void interact()
    {
        if (page != Floor)
            return;
        speech = 0;
        if (nearGuest())
            page = recorded() ? Encore : Interview;
        else if (briefed && nearDesk())
            page = recorded() ? Encore : Edit;
    }
    bool publish(bool privateRoom)
    {
        if (page != Consent || !ready() || recorded())
            return false;
        records[id] = draft | (privateRoom ? local : 0);
        page = Encore;
        speech = 0;
        return true;
    }
};
