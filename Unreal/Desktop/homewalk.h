#pragma once
#include "supper.h"

// The two stops share the town's tested pedestrian approach. A trial is
// local to the outing. Only a completed vote and its lighting policy persist.
struct HomeWalk
{
    struct Story
    {
        const char *question, *personal, *publicLight;
    };
    static constexpr Story stories[] = {
        {"제 방 불은 꺼도 되는데, 골목 불까지 끄면 옆방 형은요?",
         "불이 먼저 마중 나와요. 관리실엔 귀가 시각이 뜨고요.",
         "고시원 입구가 밝아졌어요. 암막 커튼 공동구매도 시작했죠."},
        {"교대할 때 여기서 열쇠를 넘겨요. 둘 중 누구를 따라 켜질까요?",
         "교대자가 오면 불빛이 포개져요. 늦은 날은 바로 티가 나죠.",
         "주차권 뒷면 글씨가 보여요. 부스에서 쪽잠 자긴 글렀고요."},
        {"방금 제가 멈춘 시간도 남겠죠? 누구를 만났는지도요?",
         "조서랑 귀갓길 시간이 맞았어요. 덕분에 야근이 인정됐죠.",
         "여기선 기록을 멈춰도 돼요. 위층 창문엔 블라인드가 생겼어요."},
        {"야경 찍는 분들은 빛이 없는 구간도 좀 남겨 달래요.",
         "셔터를 누르려면 한 걸음 물러나요. 그러면 불이 저를 따라와요.",
         "커플 사진을 찍어 드려요. 밤하늘은 잘 안 나오네요."},
        {"공장 다닐 땐 이 시간에 늘 둘씩 걸었어요. 지금은 혼자예요.",
         "걸음이 느려진 날엔 불이 기다려요. 딸에게도 알림이 갔네요.",
         "옛 동료들이 이 불 아래서 장기를 둬요. 불 끌 사람은 없고요."},
        {"짐 끄는 손님들이 길을 물어요. 오늘 처음 온 사람도 보일까요?",
         "단골은 혼자 찾아와요. 여행객은 여전히 전화하죠.",
         "캐리어 바퀴가 턱에 덜 걸려요. 맞은편 여관은 방을 바꿔 줬대요."},
        {"나무에 칠한 붉은색은 등불에 따라 달라 보여요. 잠깐 볼래요?",
         "퇴근길만 비춰 주니 처마 색이 돌아왔어요. 제 출근표도 생겼죠.",
         "관광객이 밤에도 무늬를 찾아요. 새벽 작업은 힘들어졌어요."},
        {"아버진 여기서 필름을 갈았어요. 어두워야 할 때도 있었죠.",
         "빛이 지나가고 나면 잠깐 암실이 돼요. 들어온 손님 수는 남고요.",
         "사진관 간판을 늦게까지 읽을 수 있대요. 암실 문틈은 막았어요."},
        {"첫 곡 시작하면 다들 멈춰요. 가만히 있어도 불이 남아 있을까요?",
         "박자 맞추던 발이 멎자 불도 멎었어요. 다들 다시 발을 굴리더군요.",
         "악보를 볼 수 있어요. 앙코르 때 객석을 어둡게 하진 못해요."},
        {"의수 배터리를 갈 때 두 발은 안 움직여요. 그때가 제일 어두워요.",
         "제 보폭을 익혔대요. 새 구두로 바꾸니까 낯선 사람 취급을 해요.",
         "손을 갈아 끼우기 편해졌어요. 가게 마감이 늦어진 줄들 알아요."},
        {"면접을 망친 날은 여기서 오래 서요. 그건 어떻게 읽힐까요?",
         "늦게 와도 발밑은 보여요. 멈춘 자리마다 상담 광고가 떠요.",
         "가로등 밑에서 답을 연습해요. 밤에도 제 표정이 다 보이죠."},
        {"비가 오면 물자국부터 봐요. 사람이 오기 전에도 보여야 하죠.",
         "물웅덩이를 먼저 비춰 줘요. 새벽마다 배를 보러 가는 것도 알더군요.",
         "물자국을 멀리서도 봐요. 강 쪽으로 반사가 좀 심해졌어요."},
        {"수업 끝나면 아이들이 이 선에 맞춰 한 줄로 걸어요.",
         "맨 끝 아이까지 불이 따라갔어요. 학부모 앱에 줄 순서도 떴죠.",
         "늦게 온 아이도 길을 찾아요. 창가에 두꺼운 천을 달았어요."},
        {"어르신 한 분이 여기서 쉬어요. 제가 안 오는 날엔 누가 기다릴까요?",
         "멈춘 시간이 길어지면 제가 먼저 연락받아요. 안부가 일과가 됐죠.",
         "여기서 다 같이 쉬어요. 혼자 남아도 알림은 안 오죠."},
        {"발자국으로도 일기를 쓸 수 있을까요? 주인은 누굴까요?",
         "작년 이맘때 걸은 길을 다시 보여 줬어요. 지우는 칸은 없었어요.",
         "편지를 꺼내 읽을 수 있어요. 건너편 서고엔 차광막이 생겼고요."},
        {"밤 근무 마치고 여기쯤 오면 잠깐 멈춰요. 병원에선 그걸 지각으로 볼까요?",
         "불이 병원 앞까지 따라와요. 퇴근 뒤에 멈춘 시간도 근무표에 찍혔죠.",
         "환자 보호자들도 길을 찾아요. 낮에 자던 제가 밤에도 커튼을 쳐요."},
        {"비행기 지나갈 때 아이가 눈을 떠요. 저 창문이 아이 방이에요.",
         "아이가 덜 깨요. 새벽에 누가 다녀갔는지 관리소에서 먼저 물었죠.",
         "밤길이 잘 보여요. 아이 방은 안쪽으로 옮겼어요."},
        {"작업화가 무거워요. 집에 갈 때도 피로 점수를 매길까요?",
         "휘청인 날 불이 길게 남았어요. 다음 근무 전에 검사를 받았죠.",
         "야간조 신입도 길을 찾아요. 창고 주인은 눈부시다고 해요."},
        {"여기 떨어진 나사를 찾느라 한참을 기어 다닌 적이 있어요.",
         "밝을 때 재고를 옮겨요. 거래처도 제가 몇 번 오갔는지 알아요.",
         "떨어진 나사는 찾았어요. 가게 불 켜진 줄 알고 밤에도 전화가 와요."},
        {"방송 끝나도 여기서 청취자 사연을 다시 들어요. 잠깐만요.",
         "발걸음에 맞춰 불이 들어와요. 제 방송이 녹음인 날도 들켰죠.",
         "엽서 주소가 읽혀요. 뒤쪽 아파트에선 불을 줄여 달래요."},
        {"등산 로봇이 가끔 저보다 빨라요. 저 불은 누구 속도를 따라갈까요?",
         "로봇보다 저를 먼저 기다려요. 쉬는 횟수도 산악회로 가요.",
         "초행길 친구도 잘 왔어요. 이젠 별자리가 두 개밖에 안 보여요."},
        {"약 배달 로봇은 밝은 데서 잘 멈춰요. 사람하고 다르죠.",
         "왕진 갈 때 길이 열려요. 어느 집에 약을 줬는지도 남겠죠.",
         "로봇을 피하기 편해졌어요. 약국 문은 닫혔다고 따로 써 붙였죠."},
        {"주소가 없는 분도 걸으면 불이 들어올까요?", "저는 편해졌는데 등록 못 한 분은 저랑 같이 걸어야 한대요.",
         "모두 이 길을 써요. 여기서 주무시던 분은 다른 자리를 찾았죠."},
        {"밤마다 단추를 주워요. 누가 여길 급하게 지났나 봐요.",
         "제 발에 맞춰 켜져요. 단추 주운 시간이 고스란히 남았어요.",
         "검은 실도 보여요. 길 건너집 커튼 수선도 맡게 됐죠."},
        {"저 나무도 밤이 있어야 해요. 막차 내리는 사람도 길이 보여야 하고요.",
         "사람이 지나가면 나무도 자요. 조사 나온 시각은 매일 기록돼요.",
         "그늘 밑도 환해요. 잎이 늦게 져서 나무를 더 살펴보고 있어요."}};
    static_assert(std::size(stories) == DistrictJournal::count);
    enum Page
    {
        Field,
        Trial,
        Vote,
        Result
    };
    Page page = Field;
    unsigned finished = 0, adaptive = 0;
    int id = -1, preview = 0;
    double distance = 0, side = 0, gait = 0;
    static constexpr int reward = 5000;
    bool active() const
    {
        return id >= DistrictStart;
    }
    bool open() const
    {
        return page != Field;
    }
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount)
            return 0;
        auto bit = DistrictJournal::bit(site);
        return !(finished & bit) ? 0 : (adaptive & bit) ? 1 : 2;
    }
    const char* outcome(int site) const
    {
        auto& lines = stories[site - DistrictStart];
        return policy(site) == 1 ? lines.personal : lines.publicLight;
    }
    void stop()
    {
        page = Field;
        id = -1;
        preview = 0;
        distance = side = gait = 0;
    }
    void restore(unsigned complete, unsigned linked, const Supper& meals)
    {
        stop();
        finished = complete & meals.meals & DistrictJournal::mask;
        adaptive = linked & finished;
    }
    Pos origin() const
    {
        return Encounters::spot(id).arrival;
    }
    Pos span() const
    {
        return Encounters::spot(id).resident - origin();
    }
    Pos axis() const
    {
        auto d = span();
        return d * (1. / d.length());
    }
    Pos point() const
    {
        auto dir = axis();
        double offset = side * std::clamp((span().length() - distance) * .55, 0., 1.);
        return origin() + dir * distance + Pos{dir.y, -dir.x} * offset;
    }
    double stopAt() const
    {
        return span().length() * (preview ? 1. : .5);
    }
    bool waiting() const
    {
        return distance >= stopAt();
    }
    void advance(Pos player, double dt)
    {
        if (!active() || open())
            return;
        Pos delta = player - point();
        double speed = 0;
        // Wait at each listening point and for a player who leaves the lit pavement.
        if (!waiting() && delta.length() < 5.5)
        {
            double along = Flow::dot(delta, axis());
            // Brake within one more step if the player stops to look around.
            double limit = std::clamp((along + 2.65) * 3.6, 0., 3.5);
            speed = std::clamp(2.42 + .92 * (along + 1.65), 0., limit);
        }
        double before = distance;
        distance = std::min(stopAt(), distance + dt * speed);
        gait +=
            (std::min(1., (distance - before) / std::max(.0001, 2.42 * dt)) - gait) * (1 - std::exp(-dt * 13.));
    }
    int choose(int option)
    {
        if ((option != 1 && option != 2) || !active() || policy(id))
            return 0;
        if (page == Trial)
        {
            preview = option;
            page = Field;
        }
        else if (page == Vote)
        {
            finished |= DistrictJournal::bit(id);
            if (option == 1)
                adaptive |= DistrictJournal::bit(id);
            page = Result;
            return reward;
        }
        return 0;
    }
};
