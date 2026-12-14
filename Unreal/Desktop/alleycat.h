#pragma once
#include "welcome.h"
#include <bit>

// One cat lives on each pedestrian approach. The collar is a lasting
// decision, but a hesitant encounter can always be restarted.
struct AlleyCat
{
    enum Page
    {
        Away,
        Observe,
        Care,
        Journal
    };
    Page page = Away;
    int id = -1, progress = 0;
    unsigned friends = 0, tracked = 0;
    double distance = 15., lateral = .58, yaw = 0, gait = 0, stride = 0, age = 0, recoil = 0, purr = 0;
    struct Story
    {
        const char *name, *habit, *tag, *neighbours;
    };
    static constexpr Story stories[] = {
        {"책갈피", "고시원 창문 아래에서 새벽 불이 꺼지길 기다려요.",
         "밤마다 찾아온 기록 덕에 다친 발을 봤어요. 방 불이 꺼지는 시각도 남았죠.",
         "시험이 끝나면 다 같이 발을 봐요. 시험 전날엔 아무도 못 나왔어요."},
        {"차차", "교대하는 주차원마다 다른 이름으로 불러요.",
         "이름 셋이 한 기록으로 묶였어요. 교대가 늦은 날엔 경고도 왔죠.",
         "이름은 셋인 채예요. 서로 먹인 줄 알고 저녁을 한 번 걸렀어요."},
        {"도장", "법원 담장 옆, 가방 위에 발을 꾹 찍어요.",
         "길 잃은 날 바로 찾았어요. 기다리던 사람들 동선도 찍혔어요.",
         "방청객들이 발자국을 따라갔어요. 해 질 때 겨우 찾았대요."},
        {"잔물결", "호숫가 사진에 자꾸 꼬리만 찍혀요.",
         "산책로를 돌아오는 걸 알 수 있어요. 사진가들이 시간 맞춰 몰려와요.",
         "어디 찍혔는지 서로 사진을 돌려 봐요. 비 오는 날엔 소식이 없어요."},
        {"리벳", "옛 공장 점심 종이 울리던 자리에 앉아요.",
         "낡은 창고에 갇힌 걸 알아냈어요. 그 뒤로 창고를 아예 잠갔어요.",
         "경비 아저씨가 문을 열어 둬요. 휴일엔 다른 집을 찾아야 해요."},
        {"단추", "보관함 밑으로 사라진 동전을 굴려 줘요.",
         "보관함 사이에 끼인 날 바로 찾았어요. 이젠 근처에 밥을 못 둬요.",
         "주인들이 밥자리를 옮겨 줬어요. 낯선 날엔 한참을 헤매요."},
        {"먹점", "기둥 그림자가 길어지면 몸을 쭉 펴요.",
         "발걸음이 줄어든 날 진료를 받았어요. 쉬던 툇마루가 지도에 떴어요.",
         "서로 그림을 그려 걸음걸이를 비교해요. 한쪽 발을 늦게 알아챘죠."},
        {"은염", "사진관 불이 꺼지면 유리문 앞에 나타나요.",
         "매일 같은 시간에 약을 줘요. 사진관 문 닫는 시각도 공개됐네요.",
         "사진 뒷면에 투약 시간을 적어요. 어제 사진 한 장이 없어졌어요."},
        {"앵콜", "마지막 곡이 끝난 뒤에야 무대로 걸어와요.",
         "소음이 커지면 쉼터로 안내해요. 공연 허가 심사에도 기록이 쓰여요.",
         "연주자들이 한 곡 일찍 소리를 줄여요. 새 팀은 아직 잘 몰라요."},
        {"골무", "구두 수선집 턱에 가죽 조각을 모아 놔요.",
         "수선집에 못 온 날 돌봄팀이 찾았어요. 가게 쉬는 날까지 계산하네요.",
         "수선계가 돌아가며 살펴요. 주문이 밀리면 다들 늦어요."},
        {"모음", "면접 연습을 하면 말끝마다 한 번씩 울어요.",
         "목소리가 달라지자 검진을 받았어요. 옆에서 연습하던 목소리도 남았대요.",
         "마주친 사람이 울음소리를 흉내 내요. 설명이 사람마다 달라요."},
        {"부표", "물이 오르면 제일 먼저 계단 위로 옮겨 가요.",
         "장마 전에 피신했어요. 배를 대던 숨은 자리도 표시됐어요.",
         "뱃사람들이 번갈아 지켜요. 물이 갑자기 불면 걱정이에요."},
        {"시침", "옷감 상자를 열면 제일 작은 칸에 들어가요.",
         "배송 차가 떠나기 전에 찾았어요. 작업장 출고 시간도 드러났죠.",
         "상자마다 손으로 확인해요. 물건 싣는 시간이 꽤 늘었어요."},
        {"귤이", "돌봄 선생님 손수레 옆을 졸졸 따라가요.",
         "수레에서 떨어진 날 바로 알았어요. 선생님이 들른 집도 나와요.",
         "집집마다 종이에 체크해요. 빈집을 지나면 기록도 비어요."},
        {"여백", "도서관 반납함 뚜껑 소리를 좋아해요.",
         "새벽 반납함에 갇힌 걸 알았어요. 야간 독서 모임 장소도 떴네요.",
         "마지막 독자가 한 번 더 확인해요. 휴관일에는 문이 잠겨요."},
        {"새벽", "야간조가 나오는 문 옆에서 잠들어요.",
         "열이 오른 밤에 알림이 왔어요. 간호사 교대 시각까지 추정하네요.",
         "간호사들이 인계장 한쪽에 적어요. 병동이 바쁘면 한 줄이 비어요."},
        {"날개", "비행기 소리 사이에 짧게 대답해요.",
         "숨은 곳을 금방 찾아요. 집마다 소음이 심한 시간도 남았죠.",
         "이웃이 창문을 열고 불러요. 비행기 지나갈 때는 못 들어요."},
        {"야간", "새벽 첫차를 기다리는 사람들 발에 기대요.",
         "첫차를 놓쳐도 밥이 와요. 정류장에 남은 사람 수도 집계돼요.",
         "교대조가 사료를 건네요. 버스 시간이 바뀐 날엔 둘 다 못 왔어요."},
        {"나사", "자전거 가게 문 앞에서 바퀴 그림자를 쫓아요.",
         "멀리 따라간 날 바로 데려왔어요. 배달원의 지름길도 지도에 남았어요.",
         "자전거마다 작은 사진을 붙여요. 먼 골목까지는 소식이 느려요."},
        {"주파수", "라디오 시보에 맞춰 꼬리를 세워요.",
         "이상한 울음에 알림이 왔어요. 방송 전 리허설도 분류됐어요.",
         "청취자들이 차례로 들러요. 결방한 날은 약속이 꼬였어요."},
        {"솔방울", "등산화에 묻은 흙냄새를 맡고 있어요.",
         "산길에서 돌아오지 않자 찾으러 갔어요. 샛길을 쓰는 사람도 늘었어요.",
         "등산객들이 하산할 때 알려 줘요. 안개 낀 날에는 기다려야 해요."},
        {"약과", "약국 자동문이 열릴 때마다 귀를 세워요.",
         "걸음이 느려지자 검진을 받았어요. 손님이 많은 시간도 드러났네요.",
         "약사님이 매번 직접 봐요. 문을 닫고 난 뒤가 문제예요."},
        {"그늘", "쉼터 밖 벤치에서 가장 시원한 자리를 찾아요.",
         "더워지기 전에 급수차가 와요. 벤치의 노숙인 수도 함께 세요.",
         "사람들이 물그릇을 채워요. 한낮에 다들 실내로 들어가면 금방 말라요."},
        {"안감", "헌 코트 소매에 앞발 하나를 감춰요.",
         "한파가 오기 전에 숨은 곳을 찾았어요. 이제 구경 오는 사람도 있어요.",
         "가게들이 잠자리를 나눠 줘요. 동시 휴무인 날은 난처해요."},
        {"느티", "가로수 그림자가 옮겨 가면 따라 누워요.",
         "다친 날 순찰팀이 바로 찾았어요. 밤에 쉬는 자리도 누구나 알아요.",
         "관리사들이 순찰 때 안부를 물어요. 다른 나무로 옮기면 한참 찾아요."}};
    static_assert(std::size(stories) == DistrictJournal::count);
    bool open() const
    {
        return page != Away;
    }
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount || !(friends & DistrictJournal::bit(site)))
            return 0;
        return tracked & DistrictJournal::bit(site) ? 1 : 2;
    }
    void restore(unsigned done, unsigned ai)
    {
        *this = {};
        friends = done & DistrictJournal::mask;
        tracked = ai & friends;
    }
    const Story& story() const
    {
        return stories[id - DistrictStart];
    }
    static Pos location(int site, double metres, double side)
    {
        Pos dir = Welcome::axis(site);
        return Encounters::spot(site).arrival - dir * metres + Pos{-dir.y, dir.x} * side;
    }
    Pos point() const
    {
        return location(id, distance, lateral);
    }
    double range() const
    {
        return policy(id) == 1 ? 11. : 4.;
    }
    void settle(int site, double side)
    {
        id = site;
        lateral = side;
        distance = 15.;
        auto d = Welcome::axis(id);
        yaw = std::atan2(d.x, d.y);
        age = gait = stride = recoil = purr = 0;
    }
    void move(Pos walker, double dt)
    {
        Pos toStart = Welcome::axis(id);
        auto delta = walker - Encounters::spot(id).arrival;
        double along = -Flow::dot(delta, toStart);
        double target = 15.;
        if (policy(id) && std::abs(Flow::dot(delta, Pos{-toStart.y, toStart.x})) < 2.2 &&
            std::abs(along - distance) < range())
            target = std::clamp(along + (along < distance ? .95 : -.95), 2., 20.);
        auto step = std::clamp(target - distance, -1.95 * dt, 1.95 * dt);
        distance += step;
        double blend = 1. - std::exp(-dt * 11.);
        stride += std::abs(step) * 15.;
        gait += (std::min(1., std::abs(step) / std::max(.001, dt)) - gait) * blend;
        auto facing = std::abs(step) > .0001 ? toStart * (step < 0 ? 1. : -1.) : walker - point();
        if (facing.length() > .05)
            yaw += std::remainder(std::atan2(facing.x, facing.y) - yaw, 6.2831853) * blend;
    }
    void meet()
    {
        progress = 0;
        age = recoil = purr = 0;
        page = policy(id) ? Journal : Observe;
    }
    int signal() const
    {
        // A distinct, repeatable sequence per district, independent of frame timing.
        int pattern = 1 + ((id - DistrictStart) * 11) % DistrictJournal::count;
        return 1 + (pattern / (progress == 0 ? 1 : progress == 1 ? 3 : 9)) % 3;
    }
    void gesture(int option)
    {
        if (page != Observe || option < 1 || option > 3)
            return;
        age = 0;
        if (option != signal())
        {
            recoil = 1.1;
            purr = 0;
            progress = std::max(0, progress - 1);
            return;
        }
        recoil = 0;
        purr = .95;
        if (++progress == 3)
            page = Care;
    }
    bool choose(int option)
    {
        if (page != Care || policy(id) || (option != 1 && option != 2))
            return false;
        friends |= DistrictJournal::bit(id);
        if (option == 1)
            tracked |= DistrictJournal::bit(id);
        page = Journal;
        purr = 2.;
        return true;
    }
};
