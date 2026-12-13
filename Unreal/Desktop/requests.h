#pragma once
#include "Sidewalk.h"
#include "Dispatch.h"

// A resident gives the player a time-limited trip, starting with their own parked car.
struct Request
{
    struct Note
    {
        const char* from;
        const char* title;
        const char* line;
        const char* reply;
    };
    static constexpr Note notes[] = {
        {"야간 인쇄공   /   정윤", "마지막 교정지", "신문에 실릴 철거 공고가 잘못됐어요. 이걸 전해주세요.",
         "인쇄를 잠깐 멈췄대요. 주소를 바로잡았어요."},
        {"동네 사진사   /   하람", "졸업식 한 시간 전", "졸업사진이 빠진 아이가 있어요. 액자를 부탁드려요.",
         "방금 아이가 사진을 들고 단상에 올랐어요."},
        {"세입자 상담사   /   수빈", "한 장의 원본", "이사 날짜가 적힌 계약서예요. 상담이 끝나기 전에요.",
         "원본 덕에 이삿날까지 시간을 벌었어요."},
        {"라디오 작가   /   재현", "첫 방송", "첫 생방송인데 오프닝 음원이 여기 있어요. 늦지 않게 부탁해요.",
         "지금 라디오 켜 봐요. 첫 곡이 나가고 있어요."},
        {"구두 수선공   /   덕수", "첫 출근", "면접 보러 가는 손님이 구두를 놓고 갔어요. 좀 부탁해요.",
         "딱 맞춰 도착했대요. 이제 좋은 소식만 기다려야죠."},
        {"공연 기획자   /   유리", "앙코르", "오늘 해체하는 밴드예요. 팬들이 쓴 편지를 전해주세요.",
         "마지막 곡 대신 편지를 읽고 있어요. 다들 울어요."},
        {"배송 로봇   /   두리 07", "수취인 불명", "빈집이라는데 매일 약을 받아요. 수령증을 전해 주세요.",
         "재심이 열렸어요. 오늘도 그 집으로 갑니다."},
        {"의수 정비사   /   연우", "내 손의 퇴근 기록", "제 의수에 찍힌 야근 기록이에요. 초기화 전에 부탁해요.",
         "열두 시간을 돌려받았어요. 동료들 기록도 찾아볼게요."}};
    static constexpr int identity(unsigned seed)
    {
        return (seed >> 1) % std::size(notes);
    }
    static constexpr int courier = 6, technician = 7;
    enum Phase
    {
        Idle,
        Offer,
        Collect,
        Running,
        Complete,
        Late
    };
    Phase phase = Idle;
    int kind = 0, site = 0, pay = 0;
    unsigned speaker = 0;
    double budget = 0, left = 0, notice = 0;
    bool clean = true;
    Directions preview;
    bool active() const
    {
        return phase == Collect || phase == Running;
    }
    const Note& note() const
    {
        return notes[kind];
    }
    bool offer(const RoadAtlas& roads, const AfterRain::Run& car, unsigned seed)
    {
        std::vector<std::pair<double, int>> destinations;
        for (int i = 0; i < SiteCount; i++)
        {
            double d = (car.car - assignment(i).guide.front()).length();
            if (d > 620.)
                destinations.emplace_back(d, i);
        }
        if (destinations.empty())
            return false;
        std::sort(destinations.begin(), destinations.end());
        site = destinations[(seed >> 9) % std::min<size_t>(3, destinations.size())].second;
        if (!preview.plan(roads, car, assignment(site).guide.front()))
            return false;
        speaker = seed;
        kind = identity(seed);
        pay = 7000 + int(preview.left / 300.) * 1000;
        budget = left = std::ceil(25. + preview.left / 14.5);
        clean = true;
        phase = Offer;
        return true;
    }
    bool advance(const RoadAtlas& roads, const AfterRain::Run& run, Dispatch& job, double dt, bool impact)
    {
        if (phase == Collect && run.driving)
            phase = Running;
        if (phase == Running)
        {
            clean &= !impact;
            left -= dt;
            if (left <= 0)
            {
                phase = Late;
                notice = 5;
                job.directions.clear();
            }
            else if (job.directions.advance(roads, run, dt, std::abs(run.velocity) < 1.2))
            {
                phase = Complete;
                notice = 6;
                if (clean)
                    pay += 5000;
                job.balance += pay;
                return true;
            }
        }
        else if (phase == Complete || phase == Late)
        {
            notice -= dt;
            if (notice <= 0)
                phase = Idle;
        }
        return false;
    }
};
