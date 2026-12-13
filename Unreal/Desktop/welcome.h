#pragma once
#include "encounters.h"

// A visit is transient. The three distances come from the existing interview,
// supper and lighting records, so even older profiles can be recognised.
struct Welcome
{
    static constexpr const char* lines[][2] = {
        {"어젯밤엔 센서가 먼저 불을 껐어요. 오늘은 제가 먼저 깼고요.",
         "옆방 형이 새 주소를 남겼어요. 놀러 갈 때 같이 갈래요?"},
        {"호출기 소리만 듣다가 사람 목소리 들으니 좋네요.", "의자에 앉던 분들이 방석을 놓고 가셨어요."},
        {"오늘은 47초를 다 기다려 줬어요. 아무도 시계를 안 봤고요.",
         "그분이 다시 왔어요. 이번엔 본인이 직접 쓰겠대요."},
        {"지난번에 만난 두 분이 오늘도 같이 왔어요.",
         "한산할 때 찍은 사진들을 이어 붙였어요. 그게 우리 단체 사진이에요."},
        {"공장 친구가 경보를 껐어요. 출근할 때만이라도 잊고 싶대요.",
         "오늘도 그 친구랑 밥 먹어요. 주식 얘기는 딱 오 분만 하기로 했죠."},
        {"빈 가방 들고 오셨네요. 길 안내가 여긴 안 가르쳐 줬을 텐데.",
         "화살표 밑에 누가 우리 집 영업시간까지 써 놨어요."},
        {"스승님 글자를 사진에서 본떠 봤어요. 나무에 다시 새길까요?",
         "가장 오래된 낙서를 찾는 아이들이 생겼어요."},
        {"동생이 엄마 웃는 사진을 한 장 더 찾았어요. 두 표정이 참 달라요.",
         "사진 속 옷을 찾았어요. 소매에 동생 이름이 적혀 있었어요."},
        {"오늘은 그 후렴부터 불러요. 그 뒤엔 제 마음대로 해 보려고요.",
         "그날 막차 놓친 분이 가사를 다 외워 오셨어요."},
        {"의수 정비 알림이 먼저 왔어요. 오늘은 일찍 문 닫고 딸 데리러 가요.",
         "수리계 첫 손님이 왔어요. 제 손보다 두 세대는 앞선 물건이던데요."},
        {"합격 전화가 왔어요. 첫 출근 인사는 원래 목소리로 할래요.",
         "제 말투를 좋아하는 면접관도 있더라고요. 오늘 두 번째 면접이에요."},
        {"그 빈 배 주인을 찾았어요. 그분도 알림 기다리느라 못 나오셨대요.",
         "옆 마을이랑 사진을 나눠 보기로 했어요. 서로 둑이 잘 보여요."},
        {"첫 수업 때 만든 주머니예요. 손 한번 넣어 보실래요?",
         "교복 명찰도 이어 붙여 달래요. 동창회에 가져간다고요."},
        {"귤 드실래요? 전지 갈아 드린 댁에서 한 상자를 보내셨어요.",
         "달력에 적어 둘게요. 다음엔 우리 둘이 같이 가요."},
        {"봉투에 개봉 날짜를 쓰고 나니 하루가 자꾸 세어져요.",
         "고모가 편지를 한 장 더 주셨어요. 이번엔 직접 읽어 주셨고요."},
        {"오늘은 버스가 저보다 먼저 퇴근 시간을 알더군요.",
         "그 기사님이 기다려 주셨어요. 오늘은 합승할 사람이 셋이에요."},
        {"방음창 닫으면 조용해요. 옆집에서 부르는 소리도 안 들리네요.",
         "소음계 대신 잠에서 깬 시간을 적어 봤어요. 골목마다 다르더군요."},
        {"야간조를 빠지니까 이렇게 해가 떠 있을 때도 보네요.",
         "반장님도 출근하셨어요. 이젠 교대할 때마다 서로 사인해요."},
        {"그 나사 드디어 왔어요. 기다리던 손님이 자전거 타고 오신대요.",
         "늦게 오는 분들 위해 가게 앞에 작은 서랍을 달았어요."},
        {"제 진짜 목소리로 인사할게요. 오늘도 와 주셔서 고마워요.",
         "엽서를 읽다가 저도 그만 방송 속 저처럼 웃었어요."},
        {"그때 같이 내려온 분들이 오늘은 제 속도에 맞춰 주시네요.",
         "산 아래서 기다리는 동안 옛 사진에 나온 길을 찾았어요."},
        {"화상 통화 배경을 가리는 법을 배웠어요. 오늘 알려 드리러 가요.",
         "그 손주가 약 봉지에 날짜를 아주 크게 써 놨더라고요."},
        {"명단에 이름 쓰기 싫은 분들께는 의자를 밖으로 내드려요.",
         "그늘에 계시던 분들이 손수 부채를 만들어 오셨어요."},
        {"안주머니에서 찾은 표예요. 이 버스 아직 다닐까요?", "옮겨 단 단추를 만지면 아버지 코트가 생각나요."},
        {"나무가 나았어요. 그늘로 돌아온 첫 손님이시네요.",
         "옆길 검사까지 끝났어요. 나무 밑에 다시 의자를 놓을 참이에요."}};
    static_assert(std::size(lines) == DistrictJournal::count);
    enum State
    {
        Idle,
        Waving,
        Coming,
        Waiting,
        Returning
    };
    State state = Idle;
    int id = -1;
    double distance = 0, age = 0, gait = 0, stride = 0, facing = 0, wait = 0;
    static Pos axis(int site)
    {
        auto& spot = Encounters::spot(site);
        auto span = spot.arrival - spot.resident;
        return span * (1. / span.length());
    }
    static bool onPath(int site, Pos player, double range)
    {
        auto offset = player - Encounters::spot(site).resident;
        auto dir = axis(site);
        return offset.length() <= range && Flow::dot(offset, dir) >= 0 &&
               std::abs(dir.x * offset.y - dir.y * offset.x) < 1.35;
    }
    Pos point(int site) const
    {
        auto p = Encounters::spot(site).resident;
        return site == id ? p + axis(site) * distance : p;
    }
    void begin(int site)
    {
        *this = {};
        id = site;
        state = Waving;
    }
    void advance(Pos player, double dt)
    {
        if (state == Idle)
            return;
        auto dir = axis(id);
        auto offset = player - point(id);
        age += dt;
        if (!onPath(id, player, 24.) || Flow::dot(offset, dir) < -.6 ||
            (state == Waiting && offset.length() > 5.))
            state = Returning;
        if (state == Waving && age >= 1.12)
            state = Coming;
        double step = 0;
        if (state == Coming)
        {
            double gap = Flow::dot(offset, dir) - 2.32;
            if (gap < .05)
                state = Waiting;
            else
                step = std::min(gap, dt * std::clamp(gap * 3., .65, 2.26));
        }
        if (state == Waiting && (wait += dt) > 18.)
            state = Returning;
        if (state == Returning)
        {
            facing = std::min(1., facing + dt * 2.35);
            if (facing >= 1.)
                step = -std::min(distance, dt * 1.84);
        }
        distance += step;
        stride += std::abs(step) * 4.35;
        double pace = std::min(1., std::abs(step) / std::max(dt * 1.75, .0001));
        gait += (pace - gait) * (1. - std::exp(-dt * 16.));
        if (state == Returning && distance < .001)
            *this = {};
    }
};
