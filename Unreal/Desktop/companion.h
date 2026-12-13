#pragma once
#include "encounters.h"
#include <bit>
#include <deque>

// Each resident is both a guest and a host. Follow the introductions to walk a
// single circuit of Seoul. Keep the order of the guests stable for save files.
struct Companion
{
    struct Link
    {
        int host;
        const char *title, *request, *reply, *scheduled, *direct;
    };
    static constexpr Link links[] = {
        {31, "밤샘 자리", "고시원 열기가 안 빠져요. 쉼터에 책 펴도 되나요?",
         "빈자리는 있어요. 다만 자정마다 예약 명단을 다시 받아요.",
         "빈자리가 날 때마다 진우가 와요. 졸면 자리를 반납한 걸로 쳐요.",
         "영식이 문 앞에 책상을 놨어요. 그 자리까지는 냉기가 안 닿아요."},
        {12, "사진 한 장", "주차장 모퉁이에서 자꾸 아이들이 사라져 보여요.",
         "아이 눈높이에서 찍어 볼게요. 매일 같은 시간에 찍어야 비교가 돼요.",
         "사각지대가 지도에 떴어요. 아이들이 모이는 시각도 같이요.",
         "아이들 얼굴은 안 찍었어요. 키 작은 아이가 안 보이는 곳이 하나 더 있었대요."},
        {9, "기록의 무게", "재판 속기 연습을 같이 해 줄 분이 필요해요.",
         "공부도 되고 좋죠. 다만 제 방은 벽이 너무 얇아요.",
         "법원 연습실을 배정받았어요. 진우의 말더듬도 시험 기록에 남았고요.",
         "둘이 옥상에서 작은 소리로 읽어요. 비가 오면 그날은 쉬어요."},
        {16, "물에 비친 얼굴", "호수에 비친 가족을 찍었는데 한 사람만 흐려요.",
         "다른 날 같은 자리에서 찍은 사진이 있으면 얼굴을 맞출 수 있어요.",
         "앨범이 완성됐어요. 떠난 뒤에 태어난 손주와 할아버지가 한날 웃어요.",
         "흐린 자리는 남겼어요. 아이가 물결 위에 할아버지 안경을 그렸어요."},
        {26, "공장 문턱", "퇴직한 동료들이 공장에 한 번만 더 들어가고 싶대요.",
         "기계 다 끄는 정비일에 오세요. 다만 출입 이력이 있어야 해요.",
         "정비일에 견학했어요. 하청으로 일한 두 사람만 명단에 없었어요.",
         "광수가 문밖으로 작업대를 가져왔어요. 손에 밴 기름 냄새는 그대로였죠."},
        {10, "세 칸의 짐", "짐 맡기러 오는 택배 기사들이 잠깐 설 데가 없어요.",
         "주차 세 칸이 자주 비어요. 도착 시간이 제각각이라 그렇죠.",
         "짐은 빨리 내려요. 늦는 기사는 다음 배정에서도 밀리기 시작했어요.",
         "정임이 분필로 순번을 써요. 비 오는 날엔 도윤이 우산을 들고 서요."},
        {32, "남은 쪽빛", "단청을 닦은 천에 물든 쪽빛을 버리기 아까워요.",
         "빛바랜 소매에 대면 좋겠어요. 비슷한 색을 언제 또 얻을까요?",
         "색이 맞는 옷마다 연락이 와요. 연화는 매번 같은 빛을 내야 해요.",
         "해진이 한 벌씩 색을 골라요. 기다리는 동안 천은 또 바래요."},
        {23, "봉투 안의 얼굴", "주인 없는 증명사진 뒤에 연필 자국이 남았어요.",
         "편지 필체와 대조할 수 있어요. 사진 주인이 원할지는 모르죠.",
         "사진 쉰 장이 집을 찾았어요. 한 집에서는 봉투를 그대로 돌려보냈어요.",
         "찾으러 온 사람만 열어 봐요. 은채가 빈 서랍을 하나 더 샀어요."},
        {19, "숨 쉴 곳", "면접 앞둔 분들한테 노래로 호흡을 가르쳐 보고 싶어요.",
         "서로 목소리를 들어 봐요. 점수까지 나오는 수업은 조금 무서워요.",
         "면접 직전 빈 시간이 꽉 찼어요. 떨림이 심한 사람끼리만 묶였어요.",
         "보라가 먼저 틀리게 불렀어요. 웃다가 한 시간 수업이 다 갔어요."},
        {27, "손에 맞는 나사", "의수 한 손에만 맞는 작은 나사를 깎을 수 있을까요?",
         "도면을 한꺼번에 받으면 낱개도 공장에 넣을 수 있어요.",
         "하루 만에 나사가 왔어요. 명호의 손 치수가 발주 목록에 남았죠.",
         "나리가 본을 떴어요. 사흘 동안 명호는 왼손으로만 구두를 지었어요."},
        {11, "탈락 사유", "면접 녹취에 제가 대답할 틈이 없었던 것도 남길 수 있나요?",
         "질문 끝과 다음 질문 사이를 재 볼게요. 다른 사람 기록도 있어야겠어요.",
         "다섯 명이 다시 면접을 봐요. 누구와 함께 이의 신청을 했는지도 떴어요.",
         "현수가 한 줄씩 옮겼어요. 보라의 접수 기한만 간신히 맞췄어요."},
        {25, "새벽 물결", "새벽에 배가 흔들려요. 그 시간에 비행기가 지나가나요?",
         "창틀이 떨린 시각을 적어 놨어요. 배 움직인 때와 맞춰 보죠.",
         "수문 여는 시각이 원인이었어요. 찬희가 집을 비운 날도 드러났어요.",
         "둘이 새벽을 같이 보냈어요. 그날따라 강물은 잠잠했어요."},
        {13, "다시 입는 작업복", "재단 수업에 쓸 작업복이 필요해요. 이름표는 떼 드릴게요.",
         "동료들한테 물을게요. 오히려 이름표를 남기고 싶은 사람도 있어요.",
         "치수별로 반이 꾸려졌어요. 이름표는 전부 규격 밖이라 잘려 나갔죠.",
         "기석이 이름표마다 사연을 달았어요. 첫 수업은 옷 한 벌로 끝났어요."},
        {20, "강 건너 안부", "돌봄 받는 분이 예전에 타던 배를 다시 보고 싶대요.",
         "물이 잔잔할 때 모실게요. 그날 아침에야 출항을 정해요.",
         "차와 배가 딱 맞춰 왔어요. 몸 상태를 입력하지 않은 한 분은 못 탔어요.",
         "태식이 배를 집 앞 선착장까지 끌고 왔어요. 손님은 그날 하루 쉬었죠."},
        {15, "두 글자의 주인", "편지 끝 도장이 기둥에 새긴 글자와 닮았어요.",
         "같은 손인지 확인해 봐요. 우리 스승님은 이름을 잘 안 남기셨어요.",
         "같은 글씨라는 판정이 나왔어요. 전시 설명에서 물음표가 사라졌어요.",
         "종이를 나란히 붙여 뒀어요. 날마다 다른 사람이 다른 이름을 읽어요."},
        {30, "막차 뒤 약국", "야간조 끝나고 문 연 약국을 찾는 분이 많아요.",
         "하루 한 시간 더 열 순 있어요. 매일 퇴근 시간이 다르다면서요?",
         "마지막 간호사까지 약을 받았어요. 다정도 퇴근 시간을 병원에 맡겼어요.",
         "수안이 교대 때마다 전화해요. 통화 중이던 날은 문이 먼저 닫혔죠."},
        {28, "소음의 이름", "방송에서 밤마다 들리는 비행기 소리를 좀 들려주세요.",
         "마이크를 켜 둘게요. 우리 집 소리랑 구별은 어떻게 하죠?",
         "가장 시끄러운 열 번이 방송됐어요. 한 번은 찬희네 청소기였어요.",
         "유경이 직접 밤을 새웠어요. 가장 큰 비행기는 광고 시간에 지나갔죠."},
        {24, "교대의 빈칸", "공장 야간조가 졸지 않게 쉬는 법을 배우고 싶어요.",
         "병동도 짝을 지어 쉬어요. 대신 한 사람은 늘 깨어 있어야 해요.",
         "휴식이 고르게 돌아왔어요. 둘이 같이 커피 마실 시간은 없어졌고요.",
         "교대표에 연필 한 자루를 매달았어요. 막내는 아직 한 번도 못 고쳤어요."},
        {14, "부품 한 상자", "막차 전에 못 찾은 부품을 역에 맡겨도 될까요?",
         "빈 보관함을 같이 써요. 가끔 여행 가방이 가득 차요.",
         "부품이 주인을 먼저 찾아가요. 나리가 단골을 만날 일이 줄었어요.",
         "도윤이 손님마다 봉투를 건네요. 짐 많은 날은 나리가 다시 들고 가요."},
        {17, "방송 끝의 한 곡", "방송 끝에 아직 발표하지 않은 곡을 들려주실래요?",
         "좋아요. 제가 매번 같은 속도로 끝내지는 못하는데요.",
         "생방송에 매일 자리가 났어요. 마지막 기타 소리는 늘 정시에 끊겨요.",
         "유경이 끝날 때까지 기다려요. 한 번은 다음 뉴스가 늦게 시작했어요."},
        {18, "산길의 손잡이", "동행 로봇 손잡이가 젖으면 자꾸 미끄러져요.",
         "구두 밑창을 감아 볼게요. 손에 힘을 얼마나 주시는지 궁금해요.",
         "비 오는 날도 산에 가요. 힘이 빠진 날은 로봇이 출발을 거절해요.",
         "명호가 가죽끈을 달았어요. 젖은 끈이 마를 때까지 하루를 쉬어요."},
        {22, "약보다 먼저", "약이 쌓인 집을 찾아가 주실 수 있어요?",
         "약을 안 드신 건지 입원하신 건지 문을 두드려 봐야죠.",
         "서로 헛걸음이 줄었어요. 이제 미란의 방문표에도 약 이름이 떠요.",
         "약 이름은 묻지 않아요. 한 집에는 하루에 두 사람이 다녀갔어요."},
        {33, "그늘 한 칸", "쉼터 줄 서는 쪽으로 가지를 조금 남겨 주실래요?",
         "사람이 가장 많이 기다리는 자리에 새 나무를 심을 수 있어요.",
         "큰 줄에는 그늘이 생겼어요. 혼자 벽에 기대던 분은 여전히 햇볕 아래예요.",
         "의자를 옮겨가며 그늘을 찾았어요. 내년 나무 신청은 마감됐어요."},
        {21, "잘린 소매", "저한테 남는 소매가 누군가한테는 딱 맞을 것 같아요.",
         "수업 끝나고 천을 나눠요. 색이랑 길이를 다 적을 수는 없지만요.",
         "버리는 천이 줄었어요. 작은 손바느질 자국은 흠으로 분류됐어요.",
         "해진이 직접 만져 보고 골라요. 한 상자는 아직 뚜껑도 못 열었어요."},
        {29, "숲의 첫 손님", "등산길에서 잎이 말린 나무를 보면 알려 주실래요?",
         "매일 다른 길로 올라가요. 걷는 곳이 그대로 남아도 괜찮을까요?",
         "병든 나무를 일찍 찾았어요. 산호의 혼자 걷는 길이 추천 코스가 됐어요.",
         "산호가 잎을 그려 왔어요. 도하가 같은 나무를 찾는 데 사흘 걸렸죠."}};
    static_assert(std::size(links) == DistrictJournal::count);
    enum Page
    {
        Off,
        Invite,
        Walk,
        Meet,
        Report
    };
    Page page = Off;
    unsigned done = 0, automatic = 0;
    int guest = -1;
    Pos point{}, center{};
    double yaw = 0, height = 0, gait = 0, stride = 0, conversation = 0;
    std::deque<Pos> trail;
    bool active() const
    {
        return page != Off;
    }
    bool pair() const
    {
        return page == Meet || page == Report;
    }
    const Link& link() const
    {
        return links[guest - DistrictStart];
    }
    int host() const
    {
        return link().host;
    }
    int policy(int id) const
    {
        if (id < DistrictStart || id >= SiteCount || !(done & DistrictJournal::bit(id)))
            return 0;
        return automatic & DistrictJournal::bit(id) ? 1 : 2;
    }
    void stop()
    {
        page = Off;
        guest = -1;
        trail.clear();
    }
    void restore(unsigned finished, unsigned ai, const Encounters& people)
    {
        stop();
        done = finished & people.met & DistrictJournal::mask;
        automatic = ai & done;
    }
    int decide(int option)
    {
        if (page != Meet || policy(guest) || (option != 1 && option != 2))
            return 0;
        done |= DistrictJournal::bit(guest);
        if (option == 1)
            automatic |= DistrictJournal::bit(guest);
        page = Report;
        return option == 1 ? 4000 : 6000;
    }
    void begin(Pos position, double z, double heading)
    {
        point = position;
        height = z;
        yaw = heading;
        gait = stride = 0;
        trail.clear();
        page = Walk;
    }
    // Stay on the player's right in open space. If a corner, water, a car
    // or a narrow passage cuts off that shoulder, retrace the player's steps.
    void follow(const AfterRain::Run& player, double dt)
    {
        if (page != Walk || dt <= 0)
            return;
        auto feet = player.walker;
        if (trail.empty() || (feet - trail.back()).length() > .18)
            trail.push_back(feet);
        if (trail.size() > 160)
            trail.pop_front();
        auto& map = player.map;
        auto clear = [&](Pos p, double z) {
            auto d = p - player.car;
            return (std::abs(player.carZ - z) > 2 || d.length() > 3. ||
                    std::abs(Flow::dot(d, forward(player.yaw))) > 2.62 ||
                    std::abs(Flow::dot(d, right(player.yaw))) > 1.28) &&
                   map.freeAt(p, .24, z);
        };
        auto visible = [&](Pos target) {
            auto d = target - point;
            if (d.length() > 5.)
                return false;
            int n = std::max(1, int(std::ceil(d.length() / .125)));
            double z = height;
            for (int i = 1; i <= n; ++i)
            {
                auto p = point + d * (double(i) / n);
                if (!clear(p, z))
                    return false;
                z = map.height(p, z);
            }
            return std::abs(z - player.walkerZ) < 1.;
        };
        double gap = (feet - point).length();
        auto target = feet + right(player.heading) * 1.08 + forward(player.heading) * .38;
        bool shoulder = visible(target) && (!map.surface || !map.surface->offRoadAt(feet, player.walkerZ) ||
                                            map.surface->offRoadAt(target, height));
        if (shoulder)
        {
            trail.clear();
            trail.push_back(feet);
        }
        else
        {
            // Do not discard corners just because a distant sample looks clear.
            // The companion must actually reach the bend before turning.
            while (trail.size() > 1 && (trail.front() - point).length() < .072)
                trail.pop_front();
            target = trail.front();
            if (gap < .84 && trail.size() < 7)
                target = point;
        }
        auto d = target - point;
        double distance = d.length();
        double speed = std::clamp(player.walkSpeed + 3.4 * (distance - .3), 0., 9.);
        if (!shoulder && trail.size() > 1)
            speed = std::max(speed, std::min(9., player.walkSpeed + 1.));
        double length = std::min(distance, dt * speed);
        auto next = point + d * (length / std::max(.0001, distance));
        if (length > .0001 && clear(next, height))
        {
            point = next;
            height = map.height(point, height);
            stride += length * 2.85;
        }
        else
            length = 0;
        auto facing = length > .001 ? d : feet - point;
        if (facing.length() > .01)
            yaw +=
                std::remainder(std::atan2(facing.x, facing.y) - yaw, 6.2831853) * (1. - std::exp(-dt * 10));
        gait += (std::min(1., length / (dt * 2.42)) - gait) * (1. - std::exp(-dt * 14));
    }
};
