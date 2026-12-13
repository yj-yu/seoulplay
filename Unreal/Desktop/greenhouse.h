#pragma once
#include "encounters.h"
#include <bit>

// The street keeps its original coordinates while the player is upstairs.
// A harvest is committed once, at the packing bench.
struct Greenhouse
{
    enum Page
    {
        Outside,
        Aisle,
        Valves,
        Dispatch,
        Receipt
    };
    static constexpr double roof = 88.;
    static constexpr const char* crops[] = {"청상추", "방울토마토", "깻잎"};
    struct Letter
    {
        const char *request, *delivery, *shelf;
    };
    static constexpr Letter letters[] = {
        {"고시원에는 냉장고가 하나예요. 저녁에 먹을 만큼만 가져가고 싶어요.",
         "방마다 한 봉지씩 왔어요. 전입 신고를 못 한 옆방만 빼고요.",
         "옆방 형이 제 것도 챙겼어요. 마지막 봉지는 밤새 시들었대요."},
        {"주차 부스에서 혼자 밥 먹는 분이 여럿이에요.",
         "교대 시간마다 샐러드가 와요. 점심이 몇 분인지도 회사가 알겠죠.",
         "둘이 나눠 먹을 벤치를 놨어요. 야간조 몫은 남지 않았어요."},
        {"법원 앞에서 온종일 차례를 기다리는 분들한테도 좀 드릴까요?",
         "출석한 분은 다 받았어요. 대신 나눠 준 곳에 재판 날짜가 남았어요.",
         "가족도 같이 드셨어요. 늦게 끝난 재판에는 빈 바구니만 남았죠."},
        {"호수 청소하시는 분들이 해 뜨기 전에 도시락을 싸요.",
         "새벽 배송 덕에 도시락이 알록달록해요. 쉬는 날도 맞춰서 빠지네요.",
         "사진 모임에서 한 봉지씩 건네요. 오늘은 비가 와서 아무도 안 나왔어요."},
        {"퇴직한 동료랑 밥을 먹을 때마다 반찬이 한 가지씩 줄어요.",
         "연금이 적은 집부터 받았어요. 누가 먼저 받았는지 다들 알아요.",
         "연금 얘기는 안 했어요. 여섯 명이 한 접시를 나눴죠."},
        {"역에서 짐 옮기는 분들은 식사 시간이 다 달라요.",
         "보관함에서 각자 찾아가요. 일거리가 끊긴 날은 열리지 않아요.",
         "일 없는 분도 가져가요. 막차를 기다리는 분 몫은 모자라네요."},
        {"단청을 칠하고 씻은 뒤 마당에서 한 상 차리고 싶어요.",
         "인원에 딱 맞게 왔어요. 일 배우러 온 두 사람은 명단에 없더군요.",
         "견습생까지 같이 먹었어요. 내일 먹을 건 다시 구해야 해요."},
        {"암실 앞에 저녁을 자주 거르는 학생들이 있어요.",
         "학생증만 대면 한 팩씩 나와요. 휴학한 친구는 제 걸 나눠 먹었어요.",
         "야간반도 챙겨 갔어요. 현상액 주문하느라 뒤늦게 간 저는 못 먹었고요."},
        {"공연 뒤에 남은 사람들이랑 늦은 저녁을 먹고 싶어요.",
         "공연표 숫자만큼 왔어요. 길에서 듣고 간 사람은 세지 못해요.",
         "관객이 연주자한테 먼저 건네요. 뒷정리하고 나니 두 잎 남았더군요."},
        {"작업 장갑을 낀 채로도 쉽게 열리는 포장이면 좋겠어요.",
         "제 손에 맞는 손잡이가 달렸어요. 의수 규격을 조합도 알게 됐죠.",
         "나리가 봉투를 접어 줬어요. 혼자 남는 날엔 열기가 힘들어요."},
        {"면접 보러 다니면 점심값부터 아끼게 돼요.",
         "구직 등록을 하니 꼬박꼬박 와요. 면접 안 본 주에는 다시 신청하래요.",
         "이력서 얘기 없이 밥 먹었어요. 다음 주에도 남아 있을까요?"},
        {"물이 불면 부두 옆 가게가 제일 먼저 닫아요.",
         "물이 차기 전에 배달이 끝났어요. 배에서 사는 동생은 주소가 없대요.",
         "동생이 배에 두 상자 실었어요. 물 빠질 때까지 육지에는 못 나눠 줬죠."},
        {"야간 재단 수업 때 김밥에 넣을 채소가 필요해요.",
         "출석부에 맞춰 한 줄씩 말았어요. 결석한 아이 동생이 빈손으로 갔어요.",
         "누가 와도 한 조각씩 줘요. 한 줄이 점점 얇아져요."},
        {"제가 들르는 집 말고도 혼자 밥 드시는 분들이 많아요.",
         "돌봄 명단에 든 집에는 다 갔어요. 방문을 거절한 분 댁엔 갈 수 없었죠.",
         "이름 없이 가져가니 편하대요. 계단을 못 내려오는 분도 있어요."},
        {"도서관 지하에서 옛 신문을 정리하는 날엔 밥때를 놓쳐요.",
         "퇴실 시간에 맞춰 와요. 늦게까지 남는 날이 근무 기록에 찍혔죠.",
         "봉사자들도 나눠 먹었어요. 장서 정리가 끝나니 상추가 다 말랐네요."},
        {"병동에서 새벽에 먹을 게 있으면 좋겠어요.",
         "야간조마다 한 팩씩 받아요. 대신 식사 시간까지 근무표에 묶였죠.",
         "간병인도 챙겨 갔어요. 응급실에서 늦게 올라오니 바구니가 비었어요."},
        {"비행기 소리 때문에 잠이 깨면 이웃들과 아침을 일찍 먹어요.",
         "소음 보상 구역에 먼저 왔어요. 골목 반대쪽은 한 집 차이로 빠졌어요.",
         "골목 양쪽이 모여 먹어요. 늦잠 잔 이웃에게는 빈 접시만 남았어요."},
        {"야간 공장에서 나오면 문 연 식당이 없어요.",
         "퇴근 문 앞에 놓여 있어요. 조퇴한 날은 반납하라고 문자가 왔어요.",
         "파견 기사도 가져가요. 밤새 돌아간 냉장고 전기료를 걷고 있어요."},
        {"가게 둘이 같이 주문하면 작은 몫도 배달해 줄까요?",
         "묶음 배송으로 매일 와요. 가게 여는 시간도 나란히 맞춰야 한대요.",
         "옆 가게랑 반씩 나눠요. 오늘은 둘 다 늦어서 못 받았어요."},
        {"새벽 방송 작가들이 편의점에서 한 끼를 때워요.",
         "편성표대로 상자가 와요. 방송에서 빠진 날엔 밥도 같이 빠져요.",
         "밤샘 손님도 한 봉지씩 받아요. 생방송이 끝나니 줄이 길어졌어요."},
        {"산에서 내려온 뒤 다 같이 쌈밥을 먹고 싶어요.",
         "하산 기록에 맞춰 도착했어요. 산에 못 간 친구 몫은 없네요.",
         "산 아래 있던 친구도 같이 먹어요. 오늘은 쌈보다 밥이 더 많아요."},
        {"약 배달할 때 식사도 챙겼는지 묻기가 조심스러워요.",
         "신청한 분들께 식사도 갔어요. 약 받는 날이 배송표에 남았어요.",
         "처방전 없이도 다들 가져가요. 제가 걱정하던 분은 못 나오셨어요."},
        {"폭염 쉼터에 오면 물만 드시고 가는 분이 있어요.",
         "더운 날마다 신선하게 와요. 출입증이 없는 분은 정원에서 빠졌어요.",
         "문밖 그늘에도 나눠 드렸어요. 마지막 상자는 더위에 물러 버렸죠."},
        {"수선 맡긴 옷 찾으러 오는 길에 저녁거리도 드리고 싶어요.",
         "옷 찾는 날짜에 맞춰 와요. 단골의 방문 주기까지 넘어갔더군요.",
         "옷을 안 맡긴 분도 들르세요. 바구니 지키느라 수선이 하루 밀렸어요."},
        {"나무 돌보는 순찰조가 구마다 흩어져서 밥을 먹어요.",
         "가는 길마다 한 팩씩 기다려요. 쉬는 곳을 바꿀 때마다 사유를 적어요.",
         "근처에 있던 사람끼리 먹었어요. 멀리 간 팀은 오늘도 빵을 샀대요."}};
    static_assert(std::size(letters) == DistrictJournal::count);
    Page page = Outside;
    int id = -1, cursor = 0;
    unsigned finished = 0, distributed = 0;
    Pos feet{};
    double oldLook = 0, oldPitch = 0, age = 0;
    std::array<int, 3> water{}, goal{};
    std::vector<int> history;
    bool inside() const
    {
        return page != Outside;
    }
    static Pos entrance(int site)
    {
        auto& spot = Encounters::spot(site);
        return spot.arrival + (spot.resident - spot.arrival) * .35;
    }
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount || !(finished & DistrictJournal::bit(site)))
            return 0;
        return (distributed & DistrictJournal::bit(site)) ? 1 : 2;
    }
    bool ready() const
    {
        return water == goal;
    }
    void restore(unsigned done, unsigned ai)
    {
        *this = {};
        finished = done & DistrictJournal::mask;
        distributed = ai & finished;
    }
    void enter(int site, double yaw, double pitch)
    {
        id = site;
        feet = {0, -4.12};
        oldLook = yaw;
        oldPitch = pitch;
        age = 0;
        cursor = 0;
        page = Aisle;
        history.clear();
        // Each plot uses nine measures. Rotate the surplus around the loop
        // to reach the crop targets without creating or discarding water.
        int n = (id - DistrictStart) * 7 % DistrictJournal::count;
        // There are exactly 25 ordered triples of 1..6 that sum to nine.
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                if (a + b >= 3 && a + b <= 8 && n-- == 0)
                    goal = {a, b, 9 - a - b};
        water = {3, 3, 3};
        if (ready())
            water = {5, 2, 2};
        if (policy(id))
            water = goal;
    }
    static bool clear(Pos p)
    {
        if (std::abs(p.x) > 4.15 || std::abs(p.y) > 4.35)
            return false;
        if (std::abs(p.y - .12) < 1.12 && std::abs(p.x - std::round(p.x / 2.62) * 2.62) < .99)
            return false;
        if (std::abs(p.x) < 1.82 && p.y > 2.91)
            return false;
        if (std::abs(p.x) > 3.43 && std::abs(p.y) < 3.6)
            return false;
        return true;
    }
    void step(AfterRain::Controls input, double dt)
    {
        auto d = forward(input.view) * input.gas + right(input.view) * input.turn;
        d = d * (dt * 2.85 / std::max(1., d.length()));
        if (clear({feet.x + d.x, feet.y}))
            feet.x += d.x;
        if (clear({feet.x, feet.y + d.y}))
            feet.y += d.y;
    }
    int bed() const
    {
        if (std::abs(feet.y - .12) > 2.12)
            return -1;
        int i = std::clamp(int(std::round(feet.x / 2.62)) + 1, 0, 2);
        return std::abs(feet.x - 2.62 * (i - 1)) < 1.3 ? i : -1;
    }
    bool atDesk() const
    {
        return feet.y > 2.0 && std::abs(feet.x) < 1.73;
    }
    Pos waypoint() const
    {
        // Approach the gap from the front, then cross the full bed depth
        // before turning towards the table.
        double gap = feet.x < 0 ? -1.31 : 1.31;
        if (feet.y <= -1. && std::abs(feet.x - gap) > .22)
            return {gap, -1.35};
        if (feet.y < 1.3)
            return {gap, 1.55};
        if (feet.y >= 2.9 && std::abs(feet.x) >= 1.82)
            return {feet.x, 2.45};
        return {0, 2.51};
    }
    void inspect()
    {
        if (page != Aisle)
            return;
        if (atDesk() && ready())
            page = policy(id) ? Receipt : Dispatch;
        else if (bed() >= 0 && !ready())
        {
            cursor = bed();
            page = Valves;
        }
    }
    void transfer(bool undo)
    {
        if (page != Valves)
            return;
        if (undo)
        {
            if (history.empty())
                return;
            cursor = history.back();
            history.pop_back();
            ++water[cursor];
            --water[(cursor + 1) % 3];
        }
        else if (water[cursor] > 0)
        {
            if (history.size() >= 128)
                history.erase(history.begin());
            history.push_back(cursor);
            --water[cursor];
            ++water[(cursor + 1) % 3];
        }
        if (ready())
        {
            page = Aisle;
            age = 0;
        }
    }
    int deliver(int option)
    {
        if (page != Dispatch || !ready() || policy(id) || (option != 1 && option != 2))
            return 0;
        finished |= DistrictJournal::bit(id);
        if (option == 1)
            distributed |= DistrictJournal::bit(id);
        page = Receipt;
        return option == 1 ? 6000 : 4000;
    }
};
