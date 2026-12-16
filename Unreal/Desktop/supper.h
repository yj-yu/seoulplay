#pragma once
#include "encounters.h"
#include "StationKitchen.h"

// One shared supper per resident. Only the receipt persists. A cancelled
// invitation (even one with food ready) never spends money or shares a record.
struct Supper
{
    static constexpr Pos door = Metro::KitchenDoor, seat{4427, -7560.15};
    static constexpr int price = 2000;
    enum Page
    {
        Closed,
        Guests,
        Welcome,
        Cooking,
        Plating,
        Bill,
        Memory
    };
    Page page = Closed;
    unsigned meals = 0, passes = 0;
    int guest = DistrictStart, step = 0;
    double clock = 0, missed = 0;
    // Separate clocks let the liquid settle under the noodles even
    // when two consecutive targets are hit at the earliest opportunity.
    std::array<double, 3> age{4., 4., 4.};
    int portions() const { return page == Cooking ? step : page == Welcome || page == Guests ? 0 : 3; }
    struct Story
    {
        const char* news[2];  // follows the answer given on the original street
        const char* later[2]; // follows the method of payment
    };
    static constexpr Story stories[] = {
        {{"불 꺼진 방에서 처음으로 푹 잤어요.", "옆방 형이 이사 가면서 냄비 하나를 주고 갔어요."},
         {"식권 덕에 아침도 먹어요. 관리인이 외박한 날까지 알던데요.",
          "그날 영수증은 책갈피로 써요. 이름 한 줄 없어서 좋아요."}},
        {{"호출기가 고장 나면 이제 다들 제 번호부터 찾아요.", "교대 의자에 누가 작은 방석을 두고 갔어요."},
         {"주차장 야간조도 식권을 받게 됐어요. 퇴근 시각은 찍혀요.",
          "교대 전에 잠깐 들러요. 우리 둘만의 단골집이 생겼네요."}},
        {{"그 47초를 듣고 싶다고 판사가 녹음 파일을 찾았어요.",
          "그분이 침묵을 지워 줘서 고맙대요. 저만 기억하네요."},
         {"같이 먹은 시각이 출석 증명이 됐어요. 동석자도 뜨더군요.",
          "아무도 받아 적지 않는 저녁, 참 오랜만이었어요."}},
        {{"모임 사진에 모르는 분이 자기 얼굴을 찾아냈어요.",
          "빈 호수 사진을 이어 붙였더니 꼭 하루가 통째로 보이더라고요."},
         {"저녁 모임을 추천해 줬어요. 그날 사진도 올려 달라네요.",
          "그날 국수 사진은 인화해서 딱 두 장만 남겼어요."}},
        {{"동료가 퇴직금으로 뭘 할지 같이 알아봐 달래요.", "공장 친구가 다음 주에도 같이 점심 먹재요."},
         {"퇴직자 식권이 왔어요. 아직 일하는데 벌써 은퇴자로 뜨네요.",
          "그날은 손익 계산을 안 했네요. 다음엔 제가 살게요."}},
        {{"무거운 짐 손님들이 제 가게에서 한참 쉬다 가요.", "딸이 화살표 옆에 손으로 가게 이름도 써 줬어요."},
         {"식권 지도가 우리 가게를 경유지로 넣었어요. 저녁에만요.",
          "딸에게 약도를 그려 줬어요. 우리만 아는 지름길로요."}},
        {{"스승님 글씨 사진을 도구함 안에 붙였어요.", "아이들이 낙서 옆에 작은 꽃을 그려 놨어요."},
         {"공방 식비가 나왔어요. 식당 갈 때마다 출근으로 찍히네요.",
          "종이 영수증 뒷면에 그 집 처마 색을 적어 놨어요."}},
        {{"동생이 엄마의 웃는 사진을 지갑에 넣고 다녀요.", "옷깃만 보고 이모가 사진 찍던 날을 맞혔어요."},
         {"식권이 가족 사진을 묶어 줬어요. 동생도 그날을 알게 됐죠.",
          "그날은 사진도 기록도 없죠. 국물 냄새는 아직 나요."}},
        {{"이제 첫 곡만 부르면 제가 먼저 앵콜을 외쳐요.", "가사를 적던 손님이 다음 공연에도 맨 앞에 앉았어요."},
         {"공연 뒤 먹을 식권이 생겼어요. 팬들에게 단골집도 떴대요.",
          "그날 적은 가사예요. 둘이 먹고 혼자 기억하는 저녁."}},
        {{"새 모터로 첫 구두를 지었어요. 손이 참 조용해요.", "수리계에서 제 손에 맞는 공구를 깎아 줬어요."},
         {"한 손으로도 결제가 돼요. 쉬는 시간도 회사에 뜨긴 해요.",
          "젓가락 놓는 시간은 내 손만 알죠. 그게 참 좋더군요."}},
        {{"면접 때 엄마한테 전화하듯 말해 버렸어요.", "제 목소리로 녹음한 답변을 면접관이 다시 들었대요."},
         {"면접 날 식비를 받았어요. 구직 중이라는 표시도 생겼어요.",
          "그날처럼 편하게 말했더니 면접 시간이 모자랐어요."}},
        {{"해제 알림이 오자마자 동생이 배부터 보러 갔어요.", "현장 사진 속 물자국에 날짜를 써 뒀어요."},
         {"비 오는 날 선착장까지 도시락이 와요. 야간 위치도 남네요.",
          "강이 불던 밤 얘기는 그 집에서만 해요. 다음에도 같이 가요."}},
        {{"아이들이 처음 만든 주머니에 이름을 수놓았어요.", "헌 교복 이불을 덮고 졸던 아이 사진이 왔어요."},
         {"수업 날 아이들 식권도 나왔어요. 출석부에 식당도 찍혀요.",
          "국숫집 새 앞치마 보셨어요? 우리 반 아이들이 만들었어요."}},
        {{"전지를 간 집에 갔더니 귤 한 봉지를 더 주셨어요.", "어르신이 다음 달 달력도 벌써 펴 놓으셨어요."},
         {"혼밥 경보가 멎었어요. 이제 우리가 매일 만난다고 보나 봐요.",
          "만났는데도 혼밥 경보가 울려요. 다음엔 우리 같이 받아요."}},
        {{"봉투를 열 날을 손주 생일로 정했어요.", "고모 이름으로 도서관에 책 한 권이 왔어요."},
         {"식권 명세도 기록관에 들어온대요. 그날을 뭐라고 적을까요?",
          "영수증 한 장을 편지처럼 접어 뒀어요. 날짜만 보이게요."}},
        {{"막차가 병원 앞에 서니까 퇴근을 서두를 이유가 사라졌어요.",
          "그 택시 기사님이 오늘도 병원 앞에서 손을 흔들어요."},
         {"식권 덕분에 막차가 기다려요. 수간호사도 탑승 시각을 봐요.",
          "그날 저녁만큼은 병원에서 저를 찾을 수 없었어요."}},
        {{"방음창을 닫으니 아이가 처음으로 낮잠을 잤어요.", "골목 분들이 소음 일지를 함께 써 보기로 했어요."},
         {"조용한 식당을 골라 줬어요. 우리 집 소음도 알고 있더군요.",
          "그날 젓가락 소리가 비행기보다 컸던 거 기억나요?"}},
        {{"주간조 첫날에 아이랑 같이 아침을 먹었어요.", "반장님이 면담 끝나고 제 어깨를 한번 두드렸어요."},
         {"야식 지원이 돌아왔어요. 늦게 먹으면 수면 점수가 깎여요.",
          "근무표에 없는 저녁이었어요. 오랜만에 제 시간 같았죠."}},
        {{"나사를 기다리던 분이 자전거를 끌고 직접 왔어요.",
          "가게에 맡긴 나사 옆에 감사 쪽지가 붙어 있었어요."},
         {"근처 가게 식권을 묶어 줘요. 저녁 모임 명단도 생겼어요.",
          "그날은 한 그릇씩 따로 끓여 줘서 좋았어요. 묶지 않고요."}},
        {{"청취자에게 제 목소리로 딱 한 문장 보냈어요.", "엽서의 웃음소리를 저도 몇 번이나 따라 해 봤어요."},
         {"야간 방송 식비를 받았어요. 국숫집도 협찬사로 뜨네요.",
          "방송에 안 나간 얘기를 그렇게 오래 한 건 처음이에요."}},
        {{"혼자 가겠다는 친구가 새 등산화를 같이 사러 가재요.",
          "로봇이 보여 준 옛 사진에 먼저 떠난 친구가 있었어요."},
         {"같이 걷는 사람으로 등록됐어요. 다음 산행도 알림이 갈 거예요.",
          "등산 기록 끝에 적었어요. 하산 뒤 국수 두 그릇."}},
        {{"다음 통화 땐 얼굴 뒤에 커튼을 치셨더라고요.",
          "이번엔 전화기 너머로 봉지를 뜯는 소리를 들려주셨어요."},
         {"식권이 저염식을 알아서 골라요. 누구에게 물어본 걸까요?",
          "그날은 식단을 묻지 않아 줘서 고마웠어요."}},
        {{"접이식 의자 밑에 번호만 썼어요. 이름 대신요.", "그늘에 있던 분이 제게도 자리를 내줬어요."},
         {"쉼터에 식권이 늘었어요. 주소 없는 분은 또 빠졌네요.",
          "그 집은 이름을 안 물어요. 문밖에 계시던 분도 데려갔죠."}},
        {{"아버지 버스표로 그 노선을 끝까지 타 봤어요.", "옮겨 단 단추 하나가 오늘 또 떨어졌어요."},
         {"단골 할인은 반가운데 세탁소에도 국물 얼룩 광고가 떠요.",
          "옛 버스표 옆에 국숫집 영수증도 한 장 넣었어요."}},
        {{"줄이 짧아진 정류장에 임시 그늘막이 생겼어요.", "재검사한 나무에 새잎이 났어요. 옆길에도 가 봐야죠."},
         {"나무 그늘 아래로 도시락이 와요. 쉬는 자리까지 지도에 떠요.",
          "국숫집 앞 나무에 물 주고 왔어요. 우리 둘만 아는 곳이죠."}}};
    static_assert(std::size(stories) == DistrictJournal::count);
    bool open() const
    {
        return page != Closed;
    }
    bool seated() const
    {
        return open() && page != Guests;
    }
    // Browse a familiar face without starting the visit, playing their
    // dialogue, advancing preparation or reserving a voucher.
    bool preview(const Encounters& visits) const
    {
        return page == Guests && guest >= DistrictStart && guest < SiteCount && visits.answer(guest);
    }
    bool atTable(const Encounters& visits) const { return seated() || preview(visits); }
    bool conversation() const { return page == Welcome || page == Bill || page == Memory; }
    const char* line(const Encounters& visits) const
    {
        if (!conversation() || guest < DistrictStart || guest >= SiteCount)
            return "";
        if (page == Bill)
            return "온기패스 AI가 식사 시각과 동석자를 기록해 다음 식권을 추천한대요.";
        if (page == Memory)
            return later(guest);
        const int answer = visits.answer(guest);
        return answer ? stories[guest - DistrictStart].news[answer - 1] : "";
    }
    bool shared(int id) const
    {
        return id >= DistrictStart && id < SiteCount && (meals & DistrictJournal::bit(id));
    }
    int total() const
    {
        int n = 0;
        for (auto bits = meals; bits; bits &= bits - 1)
            ++n;
        return n;
    }
    const char* later(int id) const
    {
        return stories[id - DistrictStart].later[(passes & DistrictJournal::bit(id)) ? 0 : 1];
    }
    void restore(unsigned eaten, unsigned linked, const Encounters& visits)
    {
        meals = eaten & visits.met & DistrictJournal::mask;
        passes = linked & meals;
        page = Closed;
    }
    void show(const Encounters& visits, int preferred)
    {
        page = Guests;
        guest = preferred >= DistrictStart && preferred < SiteCount ? preferred : DistrictStart;
        if (!visits.answer(guest) || shared(guest))
        {
            for (int i = DistrictStart; i < SiteCount; ++i)
                if (visits.answer(i) && !shared(i))
                {
                    guest = i;
                    return;
                }
            if (!visits.answer(guest))
                for (int i = DistrictStart; i < SiteCount; ++i)
                    if (visits.answer(i))
                    {
                        guest = i;
                        return;
                    }
        }
    }
    void invite(const Encounters& visits)
    {
        if (page != Guests || !visits.answer(guest))
            return;
        page = shared(guest) ? Memory : Welcome;
        step = 0;
        age.fill(4.);
        clock = missed = 0;
    }
    double cursor() const
    {
        double p = std::fmod(clock * (.58 + step * .085), 2.);
        return p > 1. ? 2. - p : p;
    }
    double center() const
    {
        return .24 + .065 * ((guest * 3 + step * 5) % 9);
    }
    // The last garnish lands at 0.277 s. Stay overhead until the stock
    // settles. A repeated A press from the last cooking step must not
    // accept the data-sharing voucher before its terms are visible.
    static constexpr double platingTime = .425;
    static constexpr double tolerance = .122;
    void tick(double dt)
    {
        if (!seated())
            return;
        clock += dt;
        for (auto& t : age)
            t = std::min(4., t + dt);
        missed = std::max(0., missed - dt);
        if (page == Plating && age.back() >= platingTime)
        {
            page = Bill;
            clock = 0.;
        }
    }
    void cook()
    {
        if (page == Welcome)
        {
            page = Cooking;
            clock = 0;
            return;
        }
        if (page != Cooking)
            return;
        if (std::abs(cursor() - center()) > tolerance)
        {
            missed = .65;
            return;
        }
        clock = missed = 0;
        age[step] = 0.;
        if (++step == 3)
            page = Plating;
    }
    bool pay(bool pass, int64_t& cash, bool donated = false)
    {
        if (page != Bill || shared(guest) || (!pass && !donated && cash < price))
            return false;
        meals |= DistrictJournal::bit(guest);
        if (pass)
            passes |= DistrictJournal::bit(guest);
        else if (!donated)
            cash -= price;
        clock = 0;
        page = Memory;
        return true;
    }
};
