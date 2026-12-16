#pragma once
#include "Sidewalk.h"
#include "StationShelter.h"

// The four interactions are permanent world locations, independent of streamed crowd IDs.
struct Shelter
{
    enum
    {
        Host,
        Robot,
        Guest,
        Book,
        Count
    };
    static constexpr unsigned seeds[] = {0x32583, 0x2170c, 0x11904};
    static constexpr Pos door = Metro::ShelterDoor;
    static constexpr Pos spawn{4412, -7570};
    static constexpr const char* names[] = {"소라", "마루 03", "재호", "수기 장부"};
    static constexpr const char* roles[] = {"야간 쉼터 담당자", "배정 안내 로봇", "야간 청소 노동자",
                                            "야간 쉼터 당직 규정"};
    static constexpr const char* results[] = {"", "예약 유지", "현장 배정", "야간 당직"};
    int clues = 0, ending = 0, speaker = -1;
    bool accepted = false, reported = false;
    bool open() const
    {
        return speaker >= 0;
    }
    bool heard(int id) const
    {
        return (clues & (1 << id)) != 0;
    }
    bool ready() const
    {
        return accepted && heard(Robot) && heard(Guest);
    }
    bool choice() const
    {
        return speaker == Host && ready() && !ending;
    }
    bool extra() const
    {
        return heard(Book);
    }
    int follow() const
    {
        return ending == 1 ? Robot : Guest;
    }
    Pos point(int id) const
    {
        if (id == Host)
            return door + Pos{-.7, -4.2};
        if (id == Robot)
            return door + Pos{-23, 11};
        if (id == Book)
            return door + Pos{0, 4.55};
        if (ending == 2)
            return door + Pos{2.6, 2.4};
        if (ending == 3)
            return door + Pos{-2.6, 2.4};
        return door + Pos{13, 12};
    }
    bool marked(int id) const
    {
        if (ending)
            return !reported && id == follow();
        if (id == Host)
            return !accepted || ready();
        return accepted && !heard(id);
    }
    const char* goal() const
    {
        if (reported)
            return "기록 완료";
        if (ending)
            return ending == 1 ? "마루 03에게 결과 확인" : "쉼터 안에서 재호 만나기";
        if (!accepted)
            return "소라에게 말 걸기";
        if (ready())
            return "소라에게 돌아가 결정하기";
        if (!heard(Robot) && !heard(Guest))
            return "재호와 마루 03 만나기";
        return heard(Guest) ? "마루 03의 기록 확인" : "재호의 사정 듣기";
    }
    struct Lines
    {
        const char* first;
        const char* second;
    };
    Lines lines() const
    {
        if (speaker == Book)
            return {"당직자 한 명이 실명으로 서명하면 대기실도 밤새 열 수 있다.",
                    "서명한 사람과 입실자의 위치는 청람개발 서버에 일 년간 남는다."};
        if (speaker == Robot)
        {
            if (ending == 1)
                return {"예약자가 도착했어요. 심야 버스가 늦어서 못 올 뻔했대요.",
                        "재호 님은 역으로 돌아가셨어요. 대기 명단에는 여전히 0명이에요."};
            if (ending == 2)
                return {"버스에서 내린 예약자를 다음 쉼터로 안내했어요.",
                        "도보로 43분입니다. 도착 확인은 아직 들어오지 않았어요."};
            if (ending == 3)
                return {"두 분 모두 입실했어요. 당직자의 위치 공유도 시작했어요.",
                        "기록 삭제 신청은 내년 오늘부터 가능합니다."};
            return {"마지막 침대는 막차에 탄 분 거예요. 어제도 이 예약으로 한 분이 살았어요.",
                    "주소가 없는 분은 대기 명단에 넣을 수 없어요. 저는 빈칸을 못 만들거든요."};
        }
        if (speaker == Guest)
        {
            if (ending == 1)
                return {"역에서 첫차까지 기다리려고요. 그분도 오실 데가 없었을 테니까.",
                        "내일은 번호표라도 받을 수 있을까요?"};
            if (ending == 2)
                return {"덕분에 오늘은 누워서 잘 수 있겠네요. 이제 좀 살 것 같아요.",
                        "저쪽 버스 정류장에서 누가 한참을 서 있던데, 혹시 그분인가요?"};
            if (ending == 3)
                return {"침대는 아니어도 시원하네요. 여기서 같이 밤을 새워 줘서 고마워요.",
                        "내가 여기 있다는 걸 회사도 알겠죠. 내일은 둘러댈 말을 찾아야겠어요."};
            return {"저 빌딩을 매일 닦아요. 근데 기숙사에서 나온 뒤로 주소가 없어요.",
                    "밤새 서 있었는데 화면엔 대기자가 없대요. 내 이름 좀 적어 줄래요?"};
        }
        if (ending)
            return {"저녁마다 같은 일을 해도 누구한텐 처음 겪는 밤이겠죠.",
                    reported ? "다음 교대 때 당신 이야기도 남겨 둘게요." : "결과를 직접 확인해 주시겠어요?"};
        if (!accepted)
            return {"밤새 더울 거래요. 침대는 하나 남았는데 기다리는 사람이 둘이에요.",
                    "광장의 재호 씨와 안내 로봇에게 상황을 듣고 와 줄래요?"};
        if (!ready())
            return {"재호 씨는 동쪽, 마루는 서쪽에 있어요. 둘 다 광장 안이에요.",
                    "예전엔 안쪽 장부에 손으로 적었죠. 지금도 거기 있을 거예요."};
        return {"예약을 지키면 재호 씨가, 지금 침대를 내주면 막차 손님이 갈 곳이 없어요.",
                extra() ? "대기실을 열려면 당신과 재호 씨의 위치가 일 년간 기록돼요."
                        : "아직 결정하기 어렵다면 안쪽의 수기 장부도 살펴보세요."};
    }
    // Call after an explicit response. Leaving a conversation never changes the quest.
    int respond(int option)
    {
        if (!open())
            return 0;
        int reward = 0;
        if (choice())
        {
            if (option < 1 || option > (extra() ? 3 : 2))
                return 0;
            ending = option;
        }
        else
        {
            if (option != 1)
                return 0;
            if (speaker == Host)
                accepted = true;
            else
                clues |= 1 << speaker;
            if (ending && !reported && speaker == follow())
            {
                reported = true;
                reward = 12000;
            }
        }
        speaker = -1;
        return reward;
    }
    int save() const
    {
        return int(accepted) | clues | (ending << 4) | (int(reported) << 6);
    }
    void restore(int data)
    {
        *this = {};
        if (data < 0 || data > 127)
            return;
        accepted = data & 1;
        clues = data & 14;
        ending = ready() ? ((data >> 4) & 3) : 0;
        if (ending == 3 && !extra())
            ending = 0;
        reported = ending && (data & 64);
    }
};
