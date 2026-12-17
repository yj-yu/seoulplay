// Haeon's enamel, warm brass and green instrument glass. Leave the
// joint being adjusted visible and print both values even without colour.
void clinicView(const Game& g)
{
    using H = HandStory;
    const auto& q = g.hands;
    if (q.hidden)
        return;
    constexpr U glass = 0x0b1e21f2, jade = 0x9aead0ff, milk = 0xfff8e9ff, brass = 0xffcd88ff, grey = 0xb5c7c5ff,
                coral = 0xff9d88ff;
    double mid = width * .5;
    scrim(0, 0, 568, 165, .86, .82);
    box(41, 39, 4, 56, jade);
    shadow("해온의원   /   손의 주인", 62, 30, 21, milk);
    auto chapter = q.page == H::Calibrate                         ? "02     동작 대조"
                   : q.page == H::Interpret || q.page == H::Reply ? "03     같은 숫자"
                   : q.page == H::Propose || q.page == H::Consent ? "04     동의"
                   : q.street()                                   ? "05     현장 시험"
                   : q.delivered                                  ? "06     같은 정류장"
                   : q.page == H::Journal || q.method             ? "N42     정차 기록"
                                                                  : "01     두 사람의 밤";
    shadow(chapter, 62, 70, 18, jade);
    scrim(width, 0, -386, 131, .83, .73);
    shadow(g.mute ? "N / RB    소리 켜기" : "N / RB    음소거", width - 41, 32, 16, milk, 1.);
    shadow("SPACE / Y    화면 숨기기", width - 41, 64, 16, grey, 1.);
    if (q.speaking())
    {
        double y = height - 193;
        dialogueShade(y);
        auto speech = q.lines(g.night.policy, g.visits.answer(NightRide::nurse));
        bool consent = q.page == H::Consent, done = q.page == H::Result;
        subtitle(q.target == H::Suan ? "수안    /    야간 병동" : "차윤    /    야간 청소", mid, y + 1, 19,
                 brass, .5);
        subtitle(speech.a, mid, y + 41, 23, milk, .5);
        subtitle(speech.b, mid, y + 80, 23, milk, .5);
        if (done)
        {
            box(41, 123, 323, 42, glass);
            text(print("%s   ·   +11,400 KRW", q.methodName()), 59, 132, 18, jade);
        }
        const char* next = consent ? "ENTER / A    함께 정류장으로        ESC / B    제안 바꾸기"
                           : done
                               ? "ENTER / A    거리로     ·     강남역에서 신논현역까지 N42를 타고 다시 만나기"
                           : q.page == H::Reply ? "ENTER / A    정차 방법 제안하기"
                           : !q.line            ? "ENTER / A    계속 듣기          ESC / B    돌아가기"
                                                : "ENTER / A    대화 마치기";
        text(next, mid, y + 140, 18, jade, .5);
        return;
    }
    if (q.page == H::Calibrate)
    {
        double x = 41., y = height * .5 - 241.;
        box(x, y, 369, 478, glass);
        box(x, y, 369, 3, jade);
        text(print("기록   %02d  /  03", q.record + 1), x + 26, y + 24, 17, jade);
        text(q.preview ? "원본 재생" : "수동 조절", x + 343, y + 24, 17, q.preview ? brass : grey, 1.);
        text(H::tasks[q.record], x + 25, y + 60, 28, milk);
        box(x + 26, y + 115, 317, 1, 0x68878e87);
        text("관절", x + 27, y + 132, 16, grey);
        text("원본", x + 166, y + 132, 16, grey, .5);
        text("내 동작", x + 288, y + 132, 16, grey, .5);
        for (int i = 0; i < 5; ++i)
        {
            double v = y + 188 + 44 * i;
            int goal = H::readings[q.record][i];
            bool fit = q.grip[i] == goal, current = q.cursor == i;
            if (current)
            {
                box(x + 17, v - 20, 335, 40, 0x23504eff);
                box(x + 17, v - 20, 3, 40, brass);
            }
            text(H::digits[i], x + 29, v - 13, 19, current ? brass : milk);
            auto joint = [&](double u, int reading, U ink) {
                box(u - 28, v - 1, 56, 2, 0x719292ff);
                for (int k = 0; k < 3; ++k)
                    disk({u + 28. * (k - 1), v}, k == reading ? 6.5 : 3., k == reading ? ink : 0x719292ff, 16);
            };
            joint(x + 166, goal, milk);
            joint(x + 288, q.grip[i], fit ? jade : brass);
            if (fit)
            {
                line({x + 80, v}, {x + 84, v + 4}, 2, jade);
                line({x + 84, v + 4}, {x + 92, v - 5}, 2, jade);
            }
        }
        box(x + 26, y + 401, 317, 1, 0x68878e87);
        text(q.warning > 0.       ? "표시한 관절을 다시 맞추세요"
             : q.corrected() == 5 ? "기록 일치   ·   확인하세요"
                                  : "펴기      반쯤      쥐기",
             x + 26, y + 426, 16, q.warning > 0. ? coral : jade);
        text(print("%d / 5", q.corrected()), x + 343, y + 424, 18, milk, 1.);
        dialogueShade(height - 120);
        text("← →    손가락       ↑ ↓    쥐기 / 펴기       마우스 / R    회전", mid, height - 101, 18, milk,
             .5);
        text(q.preview ? "TAB / X    내 동작 보기       ENTER / A    확인       ESC / B    복귀"
                       : "TAB / X    원본 보기       ENTER / A    확인       ESC / B    복귀",
             mid, height - 57, 18, jade, .5);
        return;
    }
    if (q.page == H::Propose || q.page == H::Interpret)
    {
        bool consent = q.page == H::Propose;
        double y = height - 269;
        dialogueShade(y);
        subtitle(consent ? "차윤에게 어떤 정차 방법을 제안할까요?"
                         : "밀대를 놓은 손과 버스를 부른 손의 수치가 같아요.",
                 mid, y, 25, milk, .5);
        subtitle(consent ? "동의한 뒤 함께 정류장에서 시험합니다."
                         : "한은 어제의 기록을 승차 요청으로 분류했어요.",
                 mid, y + 42, 18, grey, .5);
        for (int i = 0; i < 2; i++)
        {
            bool focus = q.option == i;
            double x = mid + (i ? 11 : -474);
            box(x, y + 90, 463, 105, focus ? 0x16413df9 : glass);
            box(x, y + 90, 463, 3, focus ? brass : 0x50827bff);
            const char* a = consent ? (i ? "손바닥 펴기   /   함께 쓰기" : "두 번 누르기   /   혼자 쓰기")
                                    : (i ? "차윤에게 뜻을 묻는다" : "한의 판독을 받아들인다");
            const char* b =
                consent ? (i ? "다른 손도 배운다. 연구회에 동작이 남는다."
                             : "익명으로 전송한다. 손목에 힘이 필요하다.")
                        : (i ? "같은 동작을 할 때마다 타고 싶었나요?" : "어제는 버스를 부른 게 맞군요.");
            text(a, x + 20, y + 109, 22, focus ? milk : grey);
            text(b, x + 21, y + 151, 17, focus ? jade : grey);
        }
        text("← →    선택         ENTER / A    말하기         ESC / B    나중에", mid, y + 218, 18, milk, .5);
        return;
    }
    if (q.page == H::StreetTest)
    {
        bool wrist = q.method == H::Local;
        bool start = wrist && q.pulseTime < 0.;
        bool ok = wrist ? start || q.second() : q.handClear();
        double clock = wrist ? q.interval() / 1.8 : std::fmod(q.age, 3.6) / 3.6;
        double a = wrist ? .35 / 1.8 : .84 / 3.6, b = wrist ? 1.52 / 1.8 : 2.59 / 3.6;
        double y = height - 194.;
        dialogueShade(y);
        subtitle(wrist ? "손목을 두 번 눌러 익명으로 호출하세요" : "차윤이 손을 든 순간에 신호를 보내세요", mid,
                 y, 23, milk, .5);
        if (start)
        {
            for (double x : {mid - 22, mid + 22})
            {
                disk({x, y + 72}, 9., jade);
                disk({x, y + 72}, 6., glass);
            }
        }
        else
        {
            box(mid - 213, y + 69, 426., 6, 0x526863ff);
            box(mid - 213 + a * 426., y + 66, (b - a) * 426., 12, jade);
            double u = mid - 213 + clock * 426.;
            disk({u, y + 72}, 11., glass, 24);
            disk({u, y + 72}, 7., brass, 24);
        }
        const char* play = start   ? "ENTER / A    한 번 누르기"
                           : !ok   ? "연두색 구간까지 기다리세요"
                           : wrist ? "ENTER / A    다시 누르기"
                                   : "ENTER / A    지금 보내기";
        text(play, mid, y + 104, 20, ok ? jade : grey, .5);
        text(q.warning > 0. ? "신호가 어긋났어요. 다시 해 보세요." : "ESC / B    잠시 중단하기", mid, y + 150,
             16, q.warning > 0. ? coral : grey, .5);
        return;
    }
    double y = height - 187;
    dialogueShade(y);
    if (q.page == H::Referral)
    {
        subtitle("기록을 열기 전에", mid, y, 24, milk, .5);
        subtitle(q.met == 0        ? "시험대 오른편의 차윤과 왼편의 수안에게 이야기를 들어 보세요."
                 : q.knows(H::Cha) ? "시험대 왼편의 수안이 기다리고 있어요."
                                   : "시험대 오른편의 차윤이 기다리고 있어요.",
                 mid, y + 55, 20, jade, .5);
    }
    else
    {
        subtitle(print("%s    /    %s", q.methodName(),
                       q.delivered  ? "승차 완료"
                       : q.verified ? "시험 완료"
                                    : "시험 대기"),
                 mid, y, 24, milk, .5);
        subtitle(q.method == H::Local ? "개인용 호출 번호를 발급했어요. 손동작은 의수에만 남아요."
                                      : "손동작을 연구회에 맡겼어요. 차윤이 사용 내역을 확인할 수 있어요.",
                 mid, y + 46, 19, jade, .5);
        subtitle(q.waiting()    ? "밖으로 나가 차윤을 따라 정류장으로 가세요."
                 : !q.delivered ? "강남역에서 신논현역까지 N42를 타고 차윤의 승차를 확인하세요."
                 : !q.replied   ? "차윤이 새 소식을 들려주고 싶어 해요."
                                : "후속 면담을 마쳤어요.",
                 mid, y + 80, 18, grey, .5);
    }
    text("ENTER / A    시험대에서 나오기", mid, height - 53, 18, milk, .5);
}
