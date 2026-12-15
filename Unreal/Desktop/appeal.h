#pragma once
#include "shelter.h"
#include "encounters.h"

// Separate from tonight's last bed. This audit concerns the previous Friday.
struct Appeal
{
    enum Page
    {
        Closed,
        File,
        Statement,
        Ledger,
        Verdict,
        Receipt
    };
    enum Stop
    {
        Sora,
        Suan,
        Gwangsu,
        Maru,
        Desk,
        Count
    };
    static constexpr int sites[] = {3, 24, 26, 3, 3};
    static constexpr int roles[] = {Shelter::Host, -1, -1, Shelter::Robot, Shelter::Book};
    static constexpr const char* names[] = {"소라", "수안", "광수", "마루 03", "수기 장부"};
    static constexpr const char* places[] = {"강남역  /  쉼터 입구", "성북구  /  야간 간호사",
                                             "구로구  /  야간 노동자", "강남역  /  광장 서쪽",
                                             "강남역  /  쉼터 안쪽"};
    static constexpr const char* tasks[] = {"의뢰 받기", "하차 시각", "임시 접수증", "선택 증언",
                                            "장부 대조"};
    static constexpr const char* question =
        "43번은 길 안내만 받았어요. 청람개발이 숙박비를 돌려준대요. 다음 금요일엔 어떻게 할까요?";
    static constexpr const char* decisions[] = {"도착 확인 AI", "익명 번호표", "야간 당번표"};
    static constexpr const char* effect[] = {"수안과 광수의 마중 거리 24 m",
                                             "수안과 광수 각각 첫 식사 때 비공개 결제 무료",
                                             "수안과 광수의 산책 초대 조건이 활동 한 가지로 줄어듭니다"};
    static constexpr const char* costs[] = {
        "접수와 승차 기록을 대조해 놓친 사람을 찾습니다. 이동 경로가 1년간 남습니다.",
        "주소 없이도 자리를 신청합니다. 표를 잃으면 밖에서 기다려도 부를 수 없습니다.",
        "마루가 부르고 두 사람이 직접 확인합니다. 둘 다 쉬는 밤을 반납합니다."};
    static constexpr const char* later[][3] = {
        {"지난 금요일 놓친 분을 찾았어요. 어제는 그분이 어디서 잤는지까지 떴고요.",
         "주소 칸을 떼어 냈어요. 아침마다 주인 잃은 표를 세는 일이 생겼어요.",
         "새벽 두 시에 두 분이 번갈아 오세요. 당번이 못 오는 날엔 저도 퇴근을 미뤄요."},
        {"버스가 늦으면 자동으로 자리를 잡아 줘요. 병동에서도 제 하차 시각을 봐요.",
         "지난밤 제 표를 다른 분께 드렸어요. 두 사람이 기다렸다는 흔적은 없네요.",
         "어제 제가 확인한 마지막 손님이 광수 씨였어요. 둘 다 눈을 못 떴죠."},
        {"제 동료가 드디어 명단에 떴어요. 반장님도 그 친구가 묵은 곳을 알더군요.",
         "번호만 들고 가면 돼요. 친구가 표를 잃어버려서 제 걸 줬어요.",
         "제가 직접 이름을 불렀어요. 공장에선 왜 졸았냐고 묻더군요."},
        {"누락 한 건을 찾았습니다. 그분이 원한 건 검색 결과에서 지워지는 거였어요.",
         "오늘은 표를 열 장 드렸어요. 열 분이 오셨는지는 모릅니다.",
         "제가 부른 이름에 응답이 없으면 당직자가 문밖으로 나갑니다. 어제는 두 번이었어요."},
        {"확인 대기 한 명. 자동 안내가 다시 시작됐다. 하차 시각이 분 단위로 적혀 있다.",
         "장부에서 주소 칸이 사라졌다. 대신 젖은 종이표 두 장이 철해져 있다.",
         "수안과 광수가 번갈아 서명했다. 다음 금요일 칸은 아직 비어 있다."}};
    Page page = Closed;
    int cursor = Sora, speaker = Sora, row = 0;
    bool started = false, checked = false, wrong = false;
    unsigned heard = 0;
    int ending = 0;
    bool open() const
    {
        return page != Closed;
    }
    bool active() const
    {
        return started && !ending;
    }
    bool ready() const
    {
        return (heard & 6) == 6;
    }
    bool knows(int stop) const
    {
        return (heard & (1u << stop)) != 0;
    }
    static bool involved(int id)
    {
        return id == sites[Suan] || id == sites[Gwangsu];
    }
    bool benefit(int id, int option) const
    {
        return ending == option && involved(id);
    }
    int next() const
    {
        if (!started || checked)
            return Sora;
        if (!knows(Suan))
            return Suan;
        return !knows(Gwangsu) ? Gwangsu : Desk;
    }
    int contact(const Shelter& shelter, const Encounters& visits) const
    {
        if (shelter.open())
        {
            for (int i = 0; i < Count; i++)
                if (roles[i] == shelter.speaker && (started || i == Sora))
                    return i;
        }
        else if (started && visits.open() && !visits.choosing() && involved(visits.speaker))
            return visits.speaker == sites[Suan] ? Suan : Gwangsu;
        return -1;
    }
    void file()
    {
        page = File;
        cursor = next();
    }
    void meet(int stop)
    {
        speaker = stop;
        wrong = false;
        row = 0;
        page = ending                                ? Statement
               : checked && stop == Sora             ? Verdict
               : stop == Desk && ready() && !checked ? Ledger
                                                     : Statement;
    }
    void record()
    {
        if (page != Statement || ending)
            return;
        if (speaker == Sora)
            started = true;
        else if (speaker != Desk)
            heard |= 1u << speaker;
        file();
    }
    // Resolve the receipt by intersection. A bus or a punched corner
    // alone gives two plausible matches. Order is stable across reloads.
    struct Entry
    {
        int ticket, minute;
        bool punched;
    };
    static constexpr Entry log[] = {{41, 12, true}, {42, 17, false}, {43, 17, true}, {44, 23, false}};
    static constexpr int rows = std::size(log);
    bool match()
    {
        if (page != Ledger || !ready() || checked || ending)
            return false;
        auto& r = log[row];
        wrong = r.minute != 17 || !r.punched;
        if (wrong)
            return false;
        checked = true;
        file();
        return true;
    }
    static constexpr int fee = 10000;
    bool decide(int choice)
    {
        if (page != Verdict || !checked || ending || choice < 1 || choice > 3 ||
            (choice == 3 && !knows(Maru)))
            return false;
        ending = choice;
        page = Receipt;
        return true;
    }
    int save() const
    {
        return int(started) | int(heard) | (int(checked) << 4) | (ending << 5);
    }
    void restore(int value, const Encounters& visits)
    {
        *this = {};
        if (value < 1 || value > 127 || !(value & 1))
            return;
        started = true;
        heard = value & 14;
        for (int i : {Suan, Gwangsu})
            if (!visits.answer(sites[i]))
                heard &= ~(1u << i);
        checked = ready() && (value & 16);
        int choice = value >> 5;
        if (checked && (choice != 3 || knows(Maru)))
            ending = choice;
    }
    Shelter::Lines lines(const Encounters& visits) const
    {
        if (ending)
            return {later[speaker][ending - 1], effect[ending - 1]};
        if (speaker == Sora)
        {
            if (!started)
                return {"지난 금요일 청람개발이 네 명 몫의 숙박비를 받았어요. 침구는 세 벌만 나갔죠.",
                        "안내 AI는 대기자가 없대요. 수안 씨와 광수 씨에게 그날 밤 얘기를 들어 볼래요?"};
            return {"수안 씨는 막차에, 광수 씨는 접수대에 있었어요. 누가 입실하지 못했는지 알아야 해요.",
                    "광장 서쪽의 마루도 만나 보세요. 접수에 쓰는 AI를 가장 잘 아는 친구예요."};
        }
        if (speaker == Suan)
            return {visits.answer(sites[Suan]) == 1
                        ? "근무표에 연결한 막차였어요. 내가 내릴 때 병동에 알림이 갔죠."
                        : "기사를 직접 불러서 기억해요. 버스에서 내린 뒤에도 한참 기다려 주셨어요.",
                    "새벽 두 시 십칠 분에 저와 한 분이 같이 내렸어요. 아침엔 그분이 정류장에서 주무셨어요."};
        if (speaker == Gwangsu)
            return {visits.answer(sites[Gwangsu]) == 1
                        ? "수면 기록으로 제 급여는 돌려받았지만 그날 제 동료는 쉴 곳이 없었어요."
                        : "같이 서명해 준 동료예요. 기숙사에서 나온 뒤로 주소가 없거든요.",
                    "주소가 없으면 표 모서리에 구멍을 내요. 그날 두 장을 뚫었어요. 동료 것도 그중 하나죠."};
        if (speaker == Maru)
            return {"제가 다음 쉼터로 가는 길을 띄우면 ‘처리 완료’예요. 정산할 땐 그걸 입실로 읽어요.",
                    "열한 분은 제 안내로 빈자리를 찾았어요. 마지막 확인만 당번이 맡아 주면 안 될까요?"};
        return checked
                   ? Shelter::
                         Lines{"43번은 길 안내를 받았지만 침구를 받지 못했다. 청람개발이 한 명분을 돌려주기로 했다.",
                               "입구의 소라에게 다음 금요일부터 쓸 방식을 전하자."}
                   : Shelter::Lines{
                         "네 명 모두 처리 완료. 빈자리 안내와 실제 입실이 같은 칸에 기록되어 있다.",
                         "성북구 수안과 구로구 광수에게 증언을 듣고 다시 오자."};
    }
};
