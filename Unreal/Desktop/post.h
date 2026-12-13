#pragma once
#include "supper.h"

// The same neighbourhood conversations open the three independent routes.
// The address is always a resident, never a parked car or a delivery waypoint.
struct Post
{
    struct Letter
    {
        int stops[3]; // writer, witness, delegate
        const char *title, *group, *subject;
        const char *request[2], *testimony[2]; // responds to the original interviews
        const char *question, *options[3], *cost[3], *reply[3], *echo[3];
    };
    static constexpr Letter letters[] = {
        {{24, 26, 22},
         "두 시 십칠 분",
         "밤길버스 협동조합",
         "마지막 한 대를 어디로 보낼까요?",
         {"막차가 기다려 줬던 날, 공단 쪽 정류장 하나를 건너뛰었대요.",
          "택시를 같이 탔던 동료가 공단에서 온 빈 버스를 봤대요."},
         {"제 수면 기록 덕에 임금은 받았죠. 야간조 명단에선 제 이름이 빠졌어요.",
          "같이 서명한 반장님도 밤에 나와요. 우린 근무표에 없는 승객이에요."},
         "야간 돌봄을 마치면 두 시예요. 조합에서 노선 한 개만 고르래요.",
         {"근무표로 AI 배차", "세 곳을 모두 경유", "광수의 교대조 호출망"},
         {"등록자는 갈아탈 수 있어요. 명단 밖 승객은 놓칩니다.",
          "누구나 탈 수 있어요. 첫차 환승이 12분 늦어집니다.",
          "동료끼리 자리를 예약해요. 첫 출근자는 연락망에 없어요."},
         {"이젠 병동에서 제 막차를 불러 줘요. 광수 씨는 또 걸어서 갔대요.",
          "광수 씨랑 같은 버스를 탔어요. 제가 갈아탈 버스는 이미 떠났고요.",
          "광수 씨가 제 자리도 잡아 줬어요. 새로 온 간호사는 연락처부터 묻더군요."},
         {"정류장엔 세 사람이 남았고, 버스는 탑승률 100%를 기록했다.",
          "조합은 다음 달부터 놓친 환승도 운행 일지에 적기로 했다.",
          "구로의 야간조는 매주 한 사람씩 돌아가며 전화기를 맡는다."}},
        {{18, 27, 13},
         "왼손의 보증서",
         "은하부품 공제회",
         "새 손을 받으면 옛 손의 기록은 누가 가질까요?",
         {"새 모터가 오자 보험료가 올랐어요. 한 땀 뜰 때마다 일한 걸로 쳐요.",
          "수리계에서 손은 고쳤는데 다음 고장을 알리는 불이 안 들어와요."},
         {"묶음으로 보낸 나사 한 개가 늦어졌어요. 그동안 손 하나가 쉬었죠.",
          "가게에 맡긴 나사를 찾으러 밤새 사람들이 와요. 다 다른 손을 하고요."},
         "공제회 돈으로 예측 정비를 살까요, 골목에 예비 부품을 둘까요?",
         {"AI 고장 예측 계약", "공동 부품함 설치", "나리의 밤샘 수리계"},
         {"멈추기 전에 교체해요. 보험사도 사용 시간을 봅니다.",
          "기록은 각자 가집니다. 드문 규격은 주문해야 해요.",
          "맞는 부품을 직접 깎아요. 매달 하루씩 야간 당번을 서야 해요."},
         {"이번엔 고장 전에 갈았어요. 딸 구두를 지은 일요일도 근무로 찍혔죠.",
          "제 손은 바로 고쳤죠. 규격이 다른 친구한테는 왼손을 빌려줬어요.",
          "딸이 잠든 뒤에 수리계로 나가요. 내일은 나리 씨가 쉬는 날이니까요."},
         {"공제회가 처음으로 일과 취미의 경계를 묻는 회의를 열었다.",
          "부품함 첫 칸에는 호환되지 않는 손의 치수를 적은 공책이 놓였다.",
          "첫 당번표에는 수리할 손보다 돌봐야 할 아이 이름이 더 많았다."}},
        {{23, 28, 19},
         "숨을 빌려드립니다",
         "무늬 기록원",
         "소리가 남지 않은 편지를 누구 목소리로 읽을까요?",
         {"봉인한 대목은 빼고 할머니 편지를 들려드리려 해요. 눈이 많이 어두우세요.",
          "가족에게만 보여 드린 줄은 지웠어요. 할머니는 나머지도 읽기 힘들어하세요."},
         {"합성이라고 밝혀도 제 목소리를 그리워해요. 듣는 분한텐 두 개가 달라요.",
          "제 녹음에서 숨소리를 따 갔대요. 이제 한 번도 안 한 말에도 숨을 쉬어요."},
         "낭독 일자리에 지원했어요. 손녀 목소리를 빌릴 수도 있대요.",
         {"가족 동의로 AI 복원", "보라의 현장 낭독", "유경의 심야 라디오"},
         {"매일 들을 수 있어요. 목소리 원본은 기록원에 남아요.",
          "녹음 없이 읽습니다. 다음 방문까지 일주일을 기다려요.",
          "가족 이름을 지우고 생방송으로 읽어요. 사연은 온 동네가 듣습니다."},
         {"할머니가 매일 제 목소리를 틀어요. 어젠 전화해서 기계한테 하던 말을 하셨어요.",
          "보라 씨가 쉼표에서 멈추자 할머니가 다음 줄을 외워서 읽으셨어요.",
          "이름을 안 읽었는데도 고모가 알아듣고 전화하셨어요. 십 년 만이에요."},
         {"손녀의 목소리로 읽힌 마지막 문장은 ‘목소리 이용 동의’였다.",
          "낭독이 없는 수요일마다 할머니는 보라에게 보낼 답장을 쓴다.",
          "방송이 끝난 뒤 발신인 없는 편지가 열두 통 더 도착했다."}}};
    static constexpr int count = std::size(letters), pay = 12000, settled = 6;
    enum Page
    {
        Closed,
        Book,
        Scene,
        Receipt
    };
    Page page = Closed;
    // 0 request, 1 witness, 2 vote, 3..5 return to writer, 6..8 settled.
    std::array<int, count> progress{};
    int selected = 0;
    bool bag = false;
    const Letter& letter() const
    {
        return letters[selected];
    }
    int stage() const
    {
        return progress[selected];
    }
    int target() const
    {
        return letter().stops[stage() < 3 ? stage() : 0];
    }
    int choice() const
    {
        return stage() < 3 ? 0 : 1 + (stage() - 3) % 3;
    }
    int total() const
    {
        return int(std::count_if(progress.begin(), progress.end(), [](int s) { return s >= settled; }));
    }
    int routeFor(int site) const
    {
        for (int i = 0; i < count; i++)
        {
            int s = progress[i];
            if (s < settled && letters[i].stops[s < 3 ? s : 0] == site)
                return i;
        }
        return -1;
    }
    const char* followUp(int site) const
    {
        for (int i = 0; i < count; ++i)
            if (progress[i] >= settled)
                for (int person : letters[i].stops)
                    if (site == person)
                        return letters[i].echo[progress[i] - settled];
        return nullptr;
    }
    const char* task() const
    {
        static const char* instructions[] = {"편지 받기", "증언 듣기", "결정 전하기", "답장 전달", "답장 전달",
                                             "답장 전달", "배달 완료", "배달 완료",   "배달 완료"};
        return instructions[stage()];
    }
    const char* line(const Encounters& people) const
    {
        auto& l = letter();
        if (stage() == 0)
            return l.request[people.answer(target()) == 2];
        if (stage() == 1)
            return l.testimony[people.answer(target()) == 2];
        if (stage() == 2)
            return l.question;
        return l.reply[choice() - 1];
    }
    int advance(int option, const Supper& meals)
    {
        if (page != Scene || stage() >= settled)
            return 0;
        if (stage() == 2)
        {
            if (option < 1 || option > 3 || (option == 3 && !meals.shared(letter().stops[1])))
                return 0;
            progress[selected] = 2 + option;
        }
        else if (option)
            return 0;
        else if (stage() < 2)
            ++progress[selected];
        else
        {
            if (!total())
                bag = true;
            progress[selected] += 3;
            page = Receipt;
            return pay;
        }
        page = Book;
        return 0;
    }
    unsigned save() const
    {
        unsigned value = unsigned(selected) << 12 | unsigned(bag) << 14;
        for (int i = 0; i < count; i++)
            value |= unsigned(progress[i]) << (4 * i);
        return value;
    }
    void restore(unsigned value, const Encounters& people, const Supper& meals)
    {
        *this = {};
        if (value > 32767)
            return;
        selected = int(value >> 12) & 3;
        if (selected >= count)
            selected = 0;
        for (int i = 0; i < count; i++)
        {
            int s = int(value >> (4 * i)) & 15;
            if (s > 8 || ((s == 5 || s == 8) && !meals.shared(letters[i].stops[1])))
                continue;
            bool known = true;
            for (int j = 0; j < std::min(3, s); j++)
                if (!people.answer(letters[i].stops[j]))
                    known = false;
            if (known)
                progress[i] = s;
        }
        bag = total() && (value & 16384);
    }
};
