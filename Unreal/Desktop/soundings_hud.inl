// Part of HUD. Draw both hydrophones in the same scale so the puzzle can be
// completed with the mixer muted. No score depends on audio or reaction time.
void listeningView(const Game& g)
{
    const auto& q = g.soundings;
    const double mid = width * .5;
    if (q.hidden)
        return;
    if (q.motherSpeaks())
    {
        double x = mid - 457., y = height - 186.;
        auto l = q.lines();
        speaker(x, y, 914., "선영", "이경의 어머니", "손끝의 답장    /    강남역");
        subtitle(l.first, x, y + 44., 22);
        subtitle(l.second, x, y + 79., 22);
        text(q.page == Soundings::Seat ? "ENTER / A    일곱 박자에 답하기" : "ENTER / A    자리에서 일어나기",
             x, height - 50., 18, seaGlass);
        text("ESC / B    거리로", x + 914, height - 50., 17, dialogueFog, 1.);
        return;
    }
    if (q.page == Soundings::Compose)
    {
        double x = mid - 448., y = height - 195.;
        dialogueShade(y);
        subtitle("손끝의 답장", x, y, 23, dialogueGold);
        subtitle("남기고 싶은 박자만 골라요. 일곱 칸 모두 쉬어도 좋아요.", x + 896., y + 4., 18, ivory, 1.);
        for (int row = 0; row < 2; ++row)
        {
            double t = y + 53. + 37. * row;
            U tone = row ? seaGlass : dialogueGold;
            text(row ? "내 답장" : "선영", x, t, 17, tone);
            for (int i = 0; i < 7; ++i)
            {
                bool mark = (row ? q.draft : Soundings::greeting) & (1 << i);
                bool here = q.marker() == i;
                double a = x + 129. + i * 111.;
                box(a, t, 98., 23., here ? 0xa6e9ff45 : 0x5e7c9145);
                if (here)
                    box(a, t, 98. * std::fmod(q.age, 1.), 23., 0xb8ecff36);
                if (mark)
                {
                    for (int j = -2; j <= 2; ++j)
                    {
                        double h = 9. - 3. * std::abs(j);
                        box(a + 47. + j * 7., t + 11. - h, 4., h * 2., tone);
                    }
                }
                else
                    box(a + 42., t + 10., 14., 2., dialogueFog);
                if (row && i == q.cursor)
                {
                    box(a, t + 26., 98., 3., tone);
                    box(a, t - 6., 98., 3., tone);
                }
            }
        }
        text("좌우 / D-PAD   이동      SPACE / Y   박자 넣기·빼기      TAB / X   처음부터", x, height - 51., 16,
             ivory);
        text("ENTER / A   답장", x + 766., height - 51., 17, seaGlass, 1.);
        text("ESC / B   취소", x + 896., height - 51., 16, dialogueFog, 1.);
        return;
    }
    if (q.face())
    {
        double x = mid - 477., y = height - 191.;
        auto l = q.lines();
        auto& voice = Testimony::at(Soundings::writer);
        speaker(x, y, 954, voice.name, voice.role,
                q.page == Soundings::Mapo ? "일곱 초의 바다    /    마포구" : "일곱 초의 바다    /    강남역");
        subtitle(l.first, x, y + 44, 22);
        subtitle(l.second, x, y + 79, 22);
        text(q.page == Soundings::Invite     ? "ENTER / A    수중 마이크 조율하기"
             : q.page == Soundings::Missing  ? "ENTER / A    두 편집본 비교"
             : q.page == Soundings::Mapo     ? "ENTER / A    강남역 수신기에 두 편집본 보관"
             : q.page == Soundings::Premiere ? "ENTER / A    첫 상영 보기     +12,000원"
                                             : "ENTER / A    함께 보기",
             x, height - 51, 18, seaGlass);
        text("ESC / B    거리로", x + 954, height - 51, 17, dialogueFog, 1);
        return;
    }
    constexpr U aqua = 0x82edddff, warm = 0xffcb82ff, pearl = 0xe3edf5ff;
    bool tune = q.page == Soundings::Tune, watch = q.page == Soundings::Watch;
    const double x = mid - 478., span = 956., y = height - (tune ? 230. : watch ? 122. : 185.);
    dialogueShade(y);
    // A small hydrophone logo, seven unequal beats in a circle.
    disk({x + 13., y + 13.}, 13., aqua);
    for (int i = -3; i <= 3; ++i)
    {
        double h = 2. + 5. * std::abs(std::cos(i * 1.68 + q.spent * 1.7));
        box(x + 12.2 + i * 2.7, y + 13. - h, 1.6, h * 2., 0x0d2031ff);
    }
    text(tune ? "일곱 초의 바다    /    수중 마이크" : Soundings::title(q.wall()), x + 39., y, 23, pearl);
    text(g.mute ? "N / RB    소리 켜기" : "N / RB    소리 끄기", x + span, y + 5., 16, dialogueFog, 1.);
    if (tune)
    {
        bool locked = q.matched();
        text(q.aligned ? "02    /    02      음높이와 시간차" : "01    /    02      시간차", mid + 8., y + 4.,
             17, aqua, .5);
        const double base = y + 91., edge = x + 7., length = 705.;
        for (int i = 0; i <= 24; ++i)
            box(edge + length * i / 24., base - 46., 1., 92., i % 4 ? 0xc8ebfc1d : 0xc8ebfc42);
        box(edge, base, length, 1., 0xc8ebfc65);
        auto trace = [&](bool moving, double thick, U ink) {
            Pos prev{};
            for (int i = 0; i <= 512; ++i)
            {
                double t = i / 512.;
                Pos p{edge + t * length, base - 46. * q.trace(moving ? q.offset(t) : t)};
                if (i)
                    line(prev, p, thick, ink);
                prev = p;
            }
        };
        trace(false, 5., 0x74d4c760);
        trace(false, 2.6, aqua);
        trace(true, 2.35, locked ? white : warm);
        auto cursor = edge + length * std::fmod(q.age / q.tape, 1.);
        box(cursor, base - 48., 1.5, 96., 0xe1fafbcc);
        disk({cursor, base}, 3.3, white);
        text("좌우    시간차", x + 743., y + 49., 17, pearl);
        text(print("%+d ms", int(std::round(1000. * q.tape * q.step * q.delay))), x + span, y + 49., 17, warm,
             1);
        text("상하    음높이", x + 743., y + 79., 17, q.aligned ? pearl : muted);
        text(q.aligned ? print("%+d 반음", q.key) : "고정", x + span, y + 79., 17, q.aligned ? warm : muted, 1);
        text(locked           ? "두 신호 일치"
             : q.warning > 0. ? "파형의 폭과 위치를 확인"
                              : "방향키 / D-PAD",
             x + 743., y + 114., 17,
             locked           ? aqua
             : q.warning > 0. ? warm
                              : pearl);
        disk({x + 5., y + 157.}, 4., aqua);
        text("기준", x + 17., y + 147., 16, aqua);
        disk({x + 81., y + 157.}, 4., warm);
        text("녹음", x + 93., y + 147., 16, warm);
        text(q.warning > 0. && q.keyError() ? "위아래로 폭을 먼저 맞춰 보세요."
             : q.warning > 0. && q.delayError()
                 ? (q.delayError() > 0 ? "왼쪽으로 조금 더 옮겨 보세요." : "오른쪽으로 조금 더 옮겨 보세요.")
             : locked ? "두 녹음이 같은 순간에 울려요."
                      : "노란 파형을 민트색 파형에 포개세요.",
             x + 168., y + 146., 17, pearl);
        text(locked ? "ENTER / A    녹음 확정" : "ENTER / A    일치 확인", x, height - 48., 18,
             locked ? aqua : pearl);
        text("ESC / B    나중에 계속", x + span, height - 48., 17, dialogueFog, 1.);
        return;
    }
    const bool edit = q.mix() == Soundings::Reconstruction;
    const bool confirm = q.page == Soundings::Confirm;
    const double strip = y + 48.;
    for (int i = 0; i < 12; ++i)
    {
        bool gap = i >= 4 && i < 11;
        U paint = gap ? (edit ? warm : 0xb3bfcdff) : aqua;
        box(x + i * span / 12., strip, span / 12. - 3., 4., alpha(paint, .28));
        box(x + i * span / 12., strip, (span / 12. - 3.) * std::clamp(q.playhead - i, 0., 1.), 4., paint);
    }
    disk({x + q.playhead * span / 12., strip + 2.}, 4.5, pearl);
    text(q.headphones ? (edit ? "개인 수신기    /    AI 추정" : "개인 수신기    /    원음")
         : edit       ? "AI 추정    /    새끼의 대답"
                      : "원음    /    7초 공백",
         mid + 15., y + 4., 18, edit ? warm : aqua, .5);
    if (watch)
    {
        text("SPACE / Y    화면만 보기", x, height - 48., 17, pearl);
        text(q.heard      ? "TAB / X    수신기 전환"
             : !q.pattern ? "진동 의자에서 선영과 함께 들어 보세요."
                          : "마포구에서 이경과 다시 이야기하세요.",
             mid, height - 48., 17, aqua, .5);
        text("ESC / B    거리로", x + span, height - 48., 17, dialogueFog, 1.);
        return;
    }
    if (confirm)
    {
        text("이 편집본을 광장에 계속 상영할까요? 공개한 뒤에는 바꿀 수 없어요.", x, y + 80., 21, pearl);
        text("ENTER / A    공개하고 12,000원 받기", x, height - 48., 18, warm);
        text("ESC / B    비교로", x + span, height - 48., 17, dialogueFog, 1.);
    }
    else
    {
        text(edit ? "진동 의자에도 대답이 전해져요. 그날 바다에 새끼가 있었는지는 몰라요."
                  : "녹음에 남은 소리만 들려줘요. 의자에선 멈춘 건지 기다려야 하는지 알 수 없어요.",
             x, y + 80., 21, pearl);
        text("좌우 / D-PAD    편집본 변경", x, height - 48., 18, aqua);
        text("ENTER / A    공개 전 확인", mid, height - 48., 18, warm, .5);
        text("ESC / B    나중에 계속", x + span, height - 48., 17, dialogueFog, 1.);
    }
}
