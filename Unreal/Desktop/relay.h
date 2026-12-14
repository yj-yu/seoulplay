#pragma once
#include "requests.h"

// The eight pavement jobs share the existing clients, but neither the
// walking route nor its settlement depends on a road route or a parked car.
struct Relay
{
    struct Story
    {
        const char *parcel, *question, *automatic, *paper;
    };
    static constexpr Story stories[] = {
        {"정정 교정지", "새벽판을 멈춰야 해요. 원고를 고친 사람 이름도 인쇄소에 보낼까요?",
         "윤전기가 멈췄어요. 주소가 고쳐졌고 정윤은 제보자로 등록됐어요.",
         "이름을 가리고 접수했어요. 첫 묶음엔 철거 공고가 그대로 나갔어요."},
        {"졸업사진", "아이 이름으로 찾게 할까요? 학급 명단과 얼굴을 대조한대요.",
         "아이 손에 액자가 갔어요. 내년 졸업 앨범에도 얼굴이 추천됐어요.",
         "담임이 종이표를 들고 왔어요. 단상은 비었고 둘이 기념사진을 찍었대요."},
        {"임대차 계약서", "상담 순서를 당길 수 있대요. 대신 이사 이력이 집주인에게도 보여요.",
         "상담은 오늘 끝났어요. 새 집을 보러 가니 벌써 분쟁 사유를 묻더군요.",
         "계약서는 상담사만 봤어요. 그사이 이삿짐 보관료가 하루 더 붙었어요."},
        {"첫 방송 음원", "바로 송출하면 목소리가 방송국의 합성 음성 견본으로 남아요.",
         "오프닝이 제시간에 나갔어요. 다음 날 같은 목소리로 교통 안내가 나왔어요.",
         "첫 곡은 놓쳤어요. 작가가 직접 읽은 사과 방송이 가장 많이 신청됐대요."},
        {"수선한 구두", "발 치수로 주인을 찾을 수 있어요. 걸음걸이도 채용 앱에 넘어가요.",
         "면접 전에 구두를 신었어요. 복도에서 절뚝인 이유를 면접관이 물었대요.",
         "치수는 지웠어요. 운동화로 면접을 본 손님이 구두를 신고 퇴근했어요."},
        {"마지막 팬레터", "보낸 이의 계정으로 묶으면 무대에 띄울 수 있어요. 익명 편지도요.",
         "관객이 자기 이름을 보며 노래했어요. 한 분은 불이 켜지기 전에 나갔어요.",
         "이름을 떼고 건넸어요. 앙코르가 끝난 뒤 밴드가 한 통씩 답장을 썼대요."},
        {"약 봉투 수령증", "빈집 판정을 바로 풀려면 거주 기록을 시청과 공유해야 해요.",
         "내일 약이 배정됐어요. 대신 한집에 몇 명이 사는지 확인하러 온대요.",
         "이웃이 증인이 됐어요. 재심이 끝날 때까지 그 집 약도 대신 받기로 했대요."},
        {"의수 근무 기록", "야근 수당을 바로 정산할까요? 손이 멈춘 시간까지 회사가 봐요.",
         "열두 시간치가 입금됐어요. 손을 쉬게 한 시간은 다음 배치표에서 빠졌어요.",
         "노무사가 종이표를 접수했어요. 수당은 늦어지지만 동료들도 같이 신청했어요."}};
    static_assert(std::size(stories) == std::size(Request::notes));
    enum Page
    {
        Idle,
        Outbound,
        Decide,
        Returning,
        Result
    };
    Page page = Idle;
    bool ledger = false;
    unsigned done = 0, paper = 0;
    int kind = 0;
    Sidewalk::Resident giver{};
    Pos origin{}, axis{};
    double length = 0, age = 0;
    bool active() const
    {
        return page != Idle;
    }
    bool modal() const
    {
        return page == Decide || page == Result;
    }
    bool returning() const
    {
        return page == Returning || (page == Result && (paper & (1u << kind)));
    }
    bool known(int id) const
    {
        return (done & (1u << id)) != 0;
    }
    static int fee(bool manual)
    {
        return manual ? 7500 : 5000;
    }
    const Story& story() const
    {
        return stories[kind];
    }
    const char* reply(int id) const
    {
        return paper & (1u << id) ? stories[id].paper : stories[id].automatic;
    }
    const char* reply() const
    {
        return reply(kind);
    }
    void restore(unsigned completed, unsigned signedByHand)
    {
        done = completed & 255u;
        paper = done & signedByHand;
    }
    void stop()
    {
        ledger = false;
        page = Idle;
        length = age = 0;
    }
    Pos robot() const
    {
        return origin + axis * length;
    }
    Pos goal() const
    {
        return returning() ? giver.point : robot();
    }
    Pos travelAxis() const
    {
        return returning() ? axis * (-1.) : axis;
    }
    bool start()
    {
        if (active() || !length || known(kind))
            return false;
        page = Outbound;
        age = 0;
        return true;
    }
    int settle()
    {
        if ((page != Decide && page != Returning) || known(kind))
            return 0;
        bool manual = page == Returning;
        done |= 1u << kind;
        if (manual)
            paper |= 1u << kind;
        page = Result;
        age = 0;
        return fee(manual);
    }

    // Probe in both directions along the kerb first, then fan out across
    // plazas. Each segment is reversible, including the approach to the
    // sender. Use actual foot collision and the current elevation layer.
    void plan(const Surface& map, const AfterRain::Run& sim, const Sidewalk::Resident& person)
    {
        stop();
        giver = person;
        origin = sim.walker;
        kind = Request::identity(giver.seed);
        if (known(kind))
            return;
        double angle = std::atan2(person.axis.x, person.axis.y);
        double desired = 26. + (person.seed % 11);
        for (int i = 0; i < 32 && length < desired; i++)
        {
            double yaw =
                angle + (i % 2) * 3.14159265359 + ((i + 2) / 4) * (i % 4 < 2 ? 1. : -1.) * .19634954085;
            Pos direction = forward(yaw);
            double level = sim.walkerZ;
            bool pavement = false;
            for (double d = .4; d <= desired + .2; d += .4)
            {
                Pos q = origin + direction * d;
                auto f = map.floorAt(q, level);
                if (f.water || (f.road && (pavement || d > 2.4)) || std::abs(f.h - level) > .28 ||
                    !map.freeAt(q, .48, level))
                    break;
                if (std::abs(sim.carZ - f.h) < 2. && (q - sim.car).length() < 3.1)
                    break;
                pavement |= !f.road;
                level = f.h;
                if (d < 5.5 || d < length + .1 || !pavement || (q - person.point).length() < 5.)
                    continue;
                if (!map.freeAt(q, .69, level))
                    continue;
                axis = direction;
                length = d;
            }
        }
    }
};
