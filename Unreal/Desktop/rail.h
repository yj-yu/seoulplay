#pragma once
#include "welcome.h"
#include <bit>

// A fictional orbital service. The street is suspended during a ride.
// The exit choice belongs to the destination, not to a particular origin.
struct Rail
{
    enum Page
    {
        Outside,
        Aisle,
        Listen,
        Ballot,
        Receipt
    };
    Page page = Outside;
    int id = DistrictStart;
    unsigned done = 0, direct = 0;
    bool heard = false, first = false;
    double age = 0, speech = 0, streetLook = 0, streetPitch = 0;
    Pos feet{};
    static constexpr Pos rider{.77, .0}, terminal{0, 5.52};
    static constexpr Pos seated[] = {{-1.18, 2.44}, {1.18, -2.44}, {-1.18, -1.84}};
    static constexpr int stipend = 3000;
    struct Account
    {
        const char *request, *express, *square;
    };
    static constexpr Account accounts[] = {
        {"고시원 문 앞까지 빨리 가고 싶어요. 몇 호에 사는지도 알려 줘야 할까요?",
         "모의고사에 안 늦었어요. 이사한 방까지 알아보더군요.",
         "광장에서 같은 책을 든 사람을 만났어요. 한 정거장만큼 더 걸었죠."},
        {"교대가 끝나면 다리가 풀려요. 지난번엔 옆 부스 할머니랑 같이 왔어요.",
         "교대 부스에 바로 닿아요. 옆 부스랑 퇴근길이 갈렸어요.",
         "같이 걸었어요. 늦어서 딸한테 전화는 못 했네요."},
        {"법원 지하 통로가 빠르긴 해요. 방청하러 간 날까지 기록되더라고요.",
         "재판 시작에 맞췄죠. 방청도 출근으로 잡혔어요.", "다른 방청객과 걸었어요. 첫 증언은 놓쳤죠."},
        {"호수에서 해가 뜨는 건 잠깐이에요. 모임에 늦는 친구도 있죠.",
         "해가 걸린 순간을 찍었어요. 모임에 새 얼굴이 없었죠.",
         "처음 온 분을 만났어요. 물 위엔 벌써 대낮이더군요."},
        {"공장 셔틀이 딱 한 대예요. 우리 하청 동료는 사원증이 없어요.",
         "막차를 탔어요. 동료는 정문까지 걸었대요.", "둘이 택시를 나눠 탔어요. 야근 수당이 절반 남았죠."},
        {"짐 들고 계단은 무리예요. 가까운 문은 배송 앱을 켜야 열려요.",
         "한 번에 다 옮겼어요. 쉬는 날도 일감이 따라와요.",
         "광장에 수레가 있더군요. 빈 수레가 나올 때까지 기다렸죠."},
        {"새벽에만 기둥에 옛 글씨가 보여요. 단골만 아는 길로 가도 될까요?",
         "빛이 닿기 전에 갔어요. 이제 지도에 촬영 명소라고 떠요.",
         "광장에서 스승님을 만났죠. 글씨는 내일 보기로 했어요."},
        {"어머니가 사진관 길을 잊어요. 지름길을 매번 바꾸면 더 헷갈릴까요?",
         "마중은 빨라졌어요. 어머니는 혼자 못 오세요.",
         "분수 앞은 기억하세요. 거기서 사진관까지 한참 쉬어 가죠."},
        {"앰프 들고 공연장까지 한 번에 가고 싶어요. 기다리는 관객도 있고요.",
         "첫 곡을 제때 시작했어요. 길에서 만나던 분은 못 봤죠.",
         "관객이 앰프를 같이 들었어요. 신청곡 하나를 뺐고요."},
        {"의수 배터리가 두 칸이에요. 충전소는 가까운데 기기 번호를 물어요.",
         "충전했어요. 기기 바꿀 때가 됐다는 광고도 왔죠.",
         "수리계 친구가 손수레를 밀어 줬어요. 내일 돌려줘야 해요."},
        {"면접 시작까진 십 분이에요. 회사에 도착 예정 시각을 보내도 될까요?",
         "문 앞에서 담당자가 기다렸어요. 제가 멈춘 시간도 알더군요.",
         "회사에 직접 연락했어요. 순서가 맨 뒤로 밀렸죠."},
        {"부두 쪽 문이 제일 가까워요. 물때 따라 배를 옮기는 게 보여요.",
         "밧줄을 제때 걷었어요. 빈 부두를 빌리겠다는 전화도 와요.",
         "다른 선주랑 같이 갔어요. 장화는 다 젖었지만요."},
        {"교복 상자에 아이들 이름이 있어요. 학교로 바로 보낼까요?",
         "수업 전에 나눴어요. 배송 기록에 반까지 남더군요.",
         "광장에서 선생님이 받았어요. 첫 시간은 체육복으로 버텼죠."},
        {"집마다 약 드실 때가 달라요. 제 동선을 남기면 환자 집도 보이겠죠?",
         "약 드실 때 도착했어요. 방문한 집이 경로에 남았어요.",
         "광장에서 보호자에게 건넸어요. 약이 조금 늦었어요."},
        {"반납 시한이 오늘이에요. 어느 열람실에서 왔는지 남기긴 싫어요.",
         "연체를 피했어요. 열람실에 맞춘 책 광고도 떴죠.",
         "반납함까지 함께 걸었어요. 하루 대출은 쉬어야 해요."},
        {"퇴근할 때마다 병동에서 제 위치를 묻더라고요. 또 불려 갈까 봐요.",
         "빨리 집에 왔죠. 근처 대기 인력으로 다시 떴어요.", "간호사들하고 걸었어요. 잠잘 시간이 짧아졌네요."},
        {"비행기 뜨기 전에 창문을 닫아야 해요. 빈집인 건 알리고 싶지 않아요.",
         "창문 닫으니 바로 떴어요. 귀가 시각이 규칙적이래요.",
         "동네 분이 대신 닫아 줬어요. 열쇠를 맡겨 뒀죠."},
        {"첫차를 타려면 뛰어야 해요. 출근 경로를 넘기면 다음 차가 기다려 준대요.",
         "첫차가 기다렸죠. 늦은 날이 전부 근무표에 떴어요.",
         "다음 차를 탔어요. 밤 근무 마친 동료랑 아침을 먹었죠."},
        {"자전거를 가까운 출구에 묶었어요. 내일도 거기 있을 거라 생각하겠죠?",
         "자전거를 금방 찾았어요. 거기로 주문도 몰리더군요.",
         "한참 돌았어요. 광장에 공용 펌프가 있는 건 처음 알았죠."},
        {"생방송 오 분 전이에요. 방송국 뒷문 위치는 알리고 싶지 않아요.",
         "첫 멘트에 맞췄어요. 뒷문 앞에서 팬도 만났고요.",
         "다른 진행자가 첫 곡을 틀었어요. 제 인사는 늦었죠."},
        {"산에 가는 친구가 걸음이 느려요. 추천 길이 서로 달라요.",
         "산장 접수를 했어요. 친구는 혼자 올라왔대요.", "같이 출발했어요. 꼭대기까지 갈 시간은 모자랐죠."},
        {"약국까지 바로 가면 편하죠. 누가 매주 가는지 보이는 건 좀 그래요.",
         "문 닫기 전에 닿았어요. 약국 방문 알림도 매주 와요.",
         "사람들 틈에서 걸었어요. 야간 창구까지 돌아갔죠."},
        {"쉼터가 찼는지 미리 알려 준대요. 이름을 말하지 못하는 분도 계시거든요.",
         "빈 침대를 찾았어요. 같이 온 분은 등록부터 하래요.",
         "광장에서 다 같이 줄을 섰어요. 끝분은 다른 동네로 갔죠."},
        {"시장 안쪽 문이 빠르죠. 옛날엔 다들 광장 시계 밑에서 만났어요.",
         "첫 경매에 들어갔어요. 아버지 친구분은 엇갈렸죠.",
         "시계 밑에서 오래된 단골을 만났어요. 첫 경매는 끝났죠."},
        {"나무가 쓰러졌대요. 가까운 문으로 가면 순찰을 비운 곳도 보이겠죠?",
         "길을 빨리 치웠어요. 빈 구역에 민원이 들어왔죠.",
         "광장에서 일손을 모았어요. 버스 두 대가 돌아갔죠."}};
    static_assert(std::size(accounts) == DistrictJournal::count);
    bool inside() const
    {
        return page != Outside;
    }
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount || !(done & DistrictJournal::bit(site)))
            return 0;
        return direct & DistrictJournal::bit(site) ? 1 : 2;
    }
    const Account& story() const
    {
        return accounts[id - DistrictStart];
    }
    void restore(unsigned visited, unsigned ai)
    {
        *this = {};
        done = visited & DistrictJournal::mask;
        direct = ai & done;
    }
    void board(int destination, double yaw, double pitch)
    {
        id = destination;
        streetLook = yaw;
        streetPitch = pitch;
        feet = {0, -4.68};
        age = speech = 0;
        heard = first = false;
        page = Aisle;
    }
    static bool clear(Pos p)
    {
        // Leave clearance for the seated passengers' knees, rails and validator.
        return std::abs(p.x) < .50 && std::abs(p.y) < 5.10 && (p - rider).length() > .59;
    }
    void step(AfterRain::Controls c, double dt)
    {
        Pos d = forward(c.view) * c.gas + right(c.view) * c.turn;
        d = d * (2.12 * dt / std::max(1., d.length()));
        if (clear({feet.x + d.x, feet.y}))
            feet.x += d.x;
        if (clear({feet.x, feet.y + d.y}))
            feet.y += d.y;
    }
    bool atRider() const
    {
        return (feet - rider).length() < 1.83;
    }
    bool atPanel() const
    {
        return (feet - terminal).length() < 1.84;
    }
    void inspect()
    {
        if (page != Aisle)
            return;
        if (atRider())
        {
            page = Listen;
            speech = 0;
            heard = true;
        }
        else if (atPanel() && (heard || policy(id)))
            page = policy(id) ? Receipt : Ballot;
    }
    bool choose(int option)
    {
        if (page != Ballot || !heard || policy(id) || (option != 1 && option != 2))
            return false;
        done |= DistrictJournal::bit(id);
        if (option == 1)
            direct |= DistrictJournal::bit(id);
        first = true;
        page = Receipt;
        return true;
    }
};
