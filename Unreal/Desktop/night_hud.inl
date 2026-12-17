// Riverline's printed blue square, amber request lamp and pale enamel
// rules follow the actual platform plates. Leave the subject clear of type.
void nightView(const Game& g)
{
    using B = NightRide;
    const auto& q = g.night;
    if (q.hidden)
        return;
    const double mid = width * .5;
    constexpr U ice = 0x9adff7ff, milk = 0xf1f4f2ff, amberLamp = 0xffcb76ff;
    constexpr U approach = 0x9de8c9ff, blue = 0x1566beff, base = 0x091829ee;
    bool kiosk = q.page == B::Board;
    auto tag = [&](double x, double y) {
        box(x, y, 69, 35, blue);
        text("N42", x + 34.5, y + 3, 23, milk, .5);
    };
    auto button = [&](std::string_view s) {
        box(mid - 188, height - 90, 376, 48, base);
        box(mid - 188, height - 90, 4, 48, approach);
        text(s, mid, height - 79, 20, milk, .5);
    };
    if (kiosk)
    {
        double x = 42, y = height * .5 - 247;
        box(x, y, 418, 494, base);
        box(x, y, 418, 3, ice);
        tag(x + 27, y + 28);
        text("강남 심야지선", x + 111, y + 31, 22, milk);
        text("무료", x + 388, y + 34, 18, approach, 1.);
        text(q.terminal()  ? "내리는 곳"
             : q.dir() > 0 ? "논현역 방면"
                           : "강남역 방면",
             x + 28, y + 85, 30, milk);
        text(print("승차권   %02d / 12", std::popcount(q.trips)), x + 388, y + 96, 16, ice, 1.);
        box(x + 28, y + 143, 362, 1, 0x99c8ef57);
        double dot = x + 48, top = y + 178;
        line({dot, top}, {dot, top + 141}, 4, 0x557388ff);
        for (int k = 0; k < 4; ++k)
        {
            int id = q.dir() > 0 ? k : 7 - k;
            double v = top + 47 * k;
            bool current = id == q.from, picked = !q.terminal() && id == q.to;
            bool legal = (id - q.from) * q.dir() > 0;
            U tone = picked ? milk : current ? ice : legal ? dialogueFog : 0x7994a8ff;
            if (picked)
                box(x + 62, v - 19, 329, 39, 0x16569af3);
            disk({dot, v}, picked ? 9 : 6, picked ? amberLamp : tone);
            disk({dot, v}, picked ? 4 : 3, base);
            text(B::names[id % 4], x + 77, v - 14, 21, tone);
            if (q.stamped(q.from, id))
                text("방문", x + 198, v - 11, 16, approach);
            if (current)
                text("현재", x + 378, v - 11, 16, ice, 1.);
            else if (legal)
            {
                double metres = std::abs(RiverStops::stopLine(id) - RiverStops::stopLine(q.from));
                text(print("%.0f m", metres), x + 377, v - 11, 17, picked ? amberLamp : tone, 1.);
            }
        }
        box(x + 28, y + 356, 362, 1, 0x99c8ef53);
        auto hint = q.terminal()                     ? "건너편 정류장에서 돌아갈 수 있어요."
                    : q.to % 4 == 1                  ? "해온의원    /    도보 이야기   ·   손의 주인"
                    : q.updated()                    ? (q.requestSignal == HandStory::Local ?
                                                          "두 번 누르기 적용    ·    TAB / X   원래 규칙" :
                                                          "손바닥 펴기 적용    ·    TAB / X   원래 규칙")
                    : q.holdsStory() && q.requestSignal && q.policy ? (q.stopping() ?
                                                          "손짓 정차    ·    TAB / X   새 신호 적용" :
                                                          "막차 우선    ·    TAB / X   새 신호 적용")
                    : q.holdsStory() && q.requestSignal ? "도착 전 확인    /    차윤의 정차 요청"
                    : q.holdsStory() && !q.policy    ? "동행 사건    /    접수 0명    ·    수안"
                    : q.holdsStory() && q.stopping() ? "해온의원 손짓 정차를 적용합니다."
                    : q.holdsStory()                 ? "막차 환승을 먼저 보장합니다."
                                                     : "요청한 정류장까지 운행합니다.";
        text(hint, x + 28, y + 373, 17, amberLamp);
        text(q.terminal()                                   ? "ENTER / A    건너편으로"
             : std::abs((q.dir() > 0 ? 3 : 4) - q.from) > 1 ? "← →    목적지       ENTER / A    호출"
                                                            : "ENTER / A    버스 호출",
             x + 28, y + 410, 19, milk);
        if (q.policy)
            text(q.answered ? "E / LB    답장 다시 읽기" : "E / LB    새 답장", x + 28, y + 454, 16, approach);
        text("ESC / B    닫기", x + 388, y + 454, 16, dialogueFog, 1.);
        return;
    }
    if (q.page == B::Letter)
    {
        const bool hand = q.policy == B::Hand;
        double x = mid - 398, y = height * .5 - 201;
        box(x, y, 796, 402, 0x0a1929f7);
        box(x, y, 796, 4, approach);
        tag(x + 35, y + 32);
        text("강물교통    /    운행 기록에 달린 답장", x + 123, y + 39, 18, ice);
        text(hand ? "문이 열리고 나서" : "불이 꺼지고 나서", x + 35, y + 97, 32, milk);
        text(hand ? "차윤   ·   해온의원 야간 청소" : "수안   ·   해온의원 병동", x + 36, y + 156, 18,
             amberLamp);
        text(hand ? "오늘부터 야간조끼 소매에 반사띠를 달았어요. 손만 들어도 보여요."
                  : "딱 한 정거장 덕분에 아이랑 저녁을 먹었어요. 아침이라고 해야 하나.",
             x + 35, y + 195, 20, milk);
        text(hand ? "환승 놓친 수안 씨가 달아 줬어요. 다음엔 그분부터 태워 줘요."
                  : "차윤 씨가 집에 닿았다는 문자는 그릇을 다 씻고도 한참 뒤에 왔어요.",
             x + 35, y + 228, 20, milk);
        box(x + 35, y + 284, 726, 1, 0x99c8ef61);
        text(q.requestSignal ? "첫 운행의 답장입니다. 단말기에서 이번 운행에 적용할 신호를 고르세요." :
             hand ? "이후에도 강남역에서 북쪽으로 갈 때 차윤과 함께 탑니다."
                  : "강남역에서 북쪽으로 갈 때 다음 차와의 환승을 지킵니다.",
             x + 35, y + 305, 17, approach);
        text(print("내가 확인한 단서   %d / 3", std::popcount(unsigned(q.report))), x + 35, y + 353, 16,
             dialogueFog);
        text("ENTER / A    정류장으로", x + 760, y + 349, 19, milk, 1.);
        return;
    }
    if (q.page == B::Talk || q.page == B::Check)
    {
        bool check = q.page == B::Check;
        double y = height - 187;
        dialogueShade(y);
        auto lines = q.lines(g.visits.answer(B::nurse));
        if (check)
        {
            scrim(0, 0, 541, 175, .88, .73);
            shadow(q.requestSignal ? "접수 1명   /   해온의원" : "접수 0명   /   해온의원", 42, 31, 24, milk);
            const char* names[] = {"한의 기록", "정류장", "수안"};
            for (int i = 0; i < 3; i++)
            {
                double a = 43 + 118 * i;
                if (q.focus == i)
                    box(a, 109, 98, 3, amberLamp);
                disk({a + 5, 88}, 4.6, q.seen & (1 << i) ? approach : 0x7692a2ff);
                shadow(names[i], a + 18, 75, 18, i == q.focus ? milk : dialogueFog);
            }
            if (q.focus == 0)
                lines = {"해온의원 승차 신청 0명. 신논현역에서 여섯 명이 막차로 갈아탑니다.",
                         "정차하면 환승 여유가 7초 부족합니다. 권고대로 지나갈까요?"};
            if (q.focus == 1)
                lines = {"주황색 소매가 올라간다. 손바닥 판독기에는 불이 들어오지 않는다.",
                         "누군가 정류장 끝까지 나와 운전석 쪽으로 손을 흔든다."};
            if (q.requestSignal && q.focus == 0)
                lines = {"해온의원에서 한 분이 호출했어요. 여섯 분은 신논현역 막차를 기다립니다.",
                         "정차하면 환승 시간이 7초 모자랍니다. 어느 쪽을 먼저 보시겠어요?"};
            if (q.requestSignal && q.focus == 1)
                lines = q.requestSignal == HandStory::Local ?
                        B::Line{"주황색 소매가 잠깐 들썩인다. 손목이 두 번 울린다.",
                                "운전석에 이름이 없는 호출 번호가 하나 뜬다."} :
                        B::Line{"주황색 소매가 반쯤 올라간다. 정차등이 켜진다.",
                                "손짓 연구회 표식 아래에 동작을 저장했다는 글이 뜬다."};
            if (q.readTime > 0.)
                shadow("기록함", width - 41, 39, 18, approach, 1.);
        }
        const char* who = check && !q.focus       ? "한   /   배차 AI"
                          : check && q.focus == 1 ? "앞 유리 너머   /   30 m"
                          : q.passenger           ? "차윤   /   야간 청소"
                                                  : "수안   /   병동 근무";
        subtitle(who, mid, y + 2, 19, amberLamp, .5);
        subtitle(lines.first, mid, y + 39, 23, milk, .5);
        subtitle(lines.second, mid, y + 76, 23, milk, .5);
        if (check)
        {
            text("← →    살피기", mid - 395, y + 139, 17, ice);
            text(q.seen & (1 << q.focus) ? "기록 완료" : "E / LB    단서 기록", mid - 179, y + 139, 17,
                 approach);
            text(q.seen ? "ENTER / A    정차 결정" : "하나 이상 기록하세요", mid + 78, y + 139, 17,
                 q.seen ? milk : dialogueFog);
            text("ESC / B    복귀", mid + 395, y + 139, 17, dialogueFog, 1.);
        }
        else
        {
            if (q.pickedUp)
                text("← →    옆자리", mid - 328, y + 140, 17, ice);
            text("ENTER / A    대화 마치기", mid, y + 139, 18, approach, .5);
        }
        return;
    }
    if (q.page == B::Vote)
    {
        double y = height - 245;
        dialogueShade(y);
        subtitle("차를 세울까요?", mid, y, 28, milk, .5);
        for (int i = 1; i <= 2; i++)
        {
            bool pick = q.stage == i;
            double u = mid + (i == 1 ? -445 : 12);
            box(u, y + 62, 433, 98, pick ? 0x164d80f7 : 0x0e1e2ddb);
            box(u, y + 62, 433, 3, pick ? amberLamp : 0x456376ff);
            text(i == 1 ? (q.requestSignal ? "요청을 받아 정차한다" : "손짓을 보고 정차한다") :
                           "한의 환승 계획을 따른다", u + 21, y + 81, 23,
                 pick ? milk : dialogueFog);
            text(i == 1 ? "차윤이 타고 여섯 명은 막차를 놓친다." : "여섯 명이 갈아타고 차윤은 남는다.", u + 21,
                 y + 123, 17, pick ? amberLamp : dialogueFog);
        }
        text("← →    선택        ENTER / A    결정        ESC / B    다시 살피기", mid, height - 52, 18, milk,
             .5);
        return;
    }
    if (q.page == B::Arrive)
    {
        double y = height - 182;
        dialogueShade(y);
        auto platform = B::subtitle[q.to % 4];
        subtitle(print("%s    /    도착", platform), mid, y, 28, milk, .5);
        const char* result = q.holdsStory()
                                 ? q.stopping() ? "차윤이 탔습니다. 수안과 다섯 명은 막차를 놓쳤습니다."
                                                : "여섯 명이 막차로 갈아탔습니다. 차윤은 해온의원에 남았습니다."
                             : q.firstTrip ? "새 구간을 승차권에 기록했습니다."
                                           : "이곳에서 걸어서 이동할 수 있습니다.";
        subtitle(result, mid, y + 52, 20, milk, .5);
        if (q.newChoice)
            subtitle("승객 검토 수당   +8,700 KRW     ·     다음 정류장 단말기에 답장이 왔습니다", mid, y + 88,
                     17, amberLamp, .5);
        else if (q.to == 1)
            subtitle("손의 주인   ·   오른쪽 통로를 돌아 정류장 뒤 해온의원으로 걸어가세요", mid, y + 88, 17, amberLamp, .5);
        else if (g.hands.delivered && !g.hands.replied)
            subtitle("손의 주인   ·   해온의원으로 돌아가 차윤과 이야기하세요", mid, y + 88, 17, amberLamp, .5);
        text(q.age < .82 ? "문이 열립니다" : "ENTER / A    내리기", mid, height - 50, 20, approach, .5);
        return;
    }
    // Moving pages. Preserve the centre of the frame and the near-side
    // door during the curb stop. Hide all overlays with one button.
    bool boarding = q.page == B::Calling || q.page == B::Doors;
    scrim(0., 0., 452., 173., .92, .64);
    tag(33, 30);
    int next = boarding ? q.from : q.displayStop();
    shadow(B::names[next % 4], 117, 31, 24, milk);
    double start = RiverStops::stopLine(q.from), end = RiverStops::stopLine(q.to);
    double progress = std::clamp((q.path.t - start) / (end - start), 0., 1.);
    double fraction = boarding ? 1. : progress;
    box(36, 88, 234, 2, 0xc7ddfe76);
    box(36, 88, 234 * fraction, 2, approach);
    disk({36 + 234 * fraction, 89}, 4.6, approach, 20);
    if (boarding)
    {
        bool arrived = q.page == B::Doors;
        shadow(arrived ? q.ready() ? "승차 가능" : "문이 열립니다" : "차도에서 한 발 뒤로", 35, 104, 16,
               amberLamp);
        if (arrived && q.ready())
            button(print("ENTER / A    %s까지 타기", B::names[q.to % 4]));
        if (!arrived)
            button("ENTER / A    대기 건너뛰기");
    }
    else
    {
        const char* views[] = {"앞 유리", "중앙 통로", "오른쪽 창", "거리"};
        if (q.page == B::Running)
        {
            double remain = std::abs(RiverStops::stopLine(next) - q.path.t);
            shadow(print("%.0f m    /    %s", remain, q.path.waiting ? "신호 대기" : views[q.camera]), 35, 104,
                   16, ice);
            if (q.announcement > 0.)
            {
                const char* line = q.holdsStory() && (q.draft || q.policy)
                                       ? q.pickedUp     ? "차윤이 탔습니다. 옆자리에서 이야기해 보세요."
                                         : q.stopping() && q.requestSignal && q.honor ? "정차 요청 접수    /    해온의원"
                                         : q.stopping() ? "손짓 정차    /    해온의원"
                                                        : "급행    /    막차 환승 우선"
                                       : "다음 정차지를 확인하세요.";
                subtitle(line, mid, height - 111, 19, amberLamp, .5);
            }
            box(mid - 361, height - 74, 722, 43, 0x061727dc);
            text("E / LB    대화        TAB / X    시점        ENTER / A    구간 건너뛰기        SPACE / Y    "
                 "숨기기",
                 mid, height - 63, 16, milk, .5);
        }
        else
            shadow(q.page == B::Collect ? "해온의원    /    차윤 승차 중" : "문이 닫힙니다", 35, 105, 16,
                   amberLamp);
    }
    scrim(width, 0, -335, 95, .8, .64);
    shadow("ESC / B    출발지로 돌아가기", width - 36, 36, 16, dialogueFog, 1.);
}
