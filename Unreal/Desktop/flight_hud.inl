// An elevation sight rather than a cursor in screen pixels. Its scale
// matches the optics, including narrow and ultra-wide player windows.
void theatreNearby(const Game& g)
{
    using F = FlightStory;
    const auto& q = g.theatre;
    auto interact = g.theatreUse();
    auto next = q.next(g.sim.walker);
    auto target = interact != F::None ? interact : next;
    if (target == F::None)
        return;
    auto p = F::actor(target);
    auto delta = p - g.sim.walker;
    bool ready = interact != F::None;
    double mid = width * .5;
    U light = ready ? 0x9cf4ddff : 0xffd69aff;
    if (!ready)
    {
        auto& cam = g.camera;
        V d = at(p, HanStage::level + (target >= F::Hani ? 1.993 : 1.422)) - cam.eye;
        double z = cam.front.dot(d);
        if (z > 1.)
        {
            double k = height * cam.scale * .5 / z;
            Pos marker{mid + k * cam.across.dot(d), height * .5 - k * cam.up.dot(d)};
            // Lift the signal above the backpack when the distant
            // subject is behind the third-person character silhouette.
            if (!g.atEyeLevel())
            {
                V head = at(g.sim.walker, g.sim.walkerZ + 1.91) - cam.eye;
                double ahead = cam.front.dot(head);
                if (ahead > .35 && ahead < z)
                {
                    double focal = height * cam.scale * .5 / ahead;
                    double x = mid + focal * cam.across.dot(head);
                    if (std::abs(marker.x - x) < .48 * focal + 46.)
                        marker.y = std::min(marker.y, height * .5 - focal * cam.up.dot(head) - 9.);
                }
            }
            if (marker.x >= 100 && marker.x < width - 100 && marker.y > 126 && marker.y < height - 173)
                streetTag(marker, F::name(target), light);
        }
    }
    if (ready && next != F::None && next != target)
        nearbyActivity(g, F::actor(next) - g.sim.walker, 0, F::name(next), 0xffd69aff, false);
    double x = mid - 269, y = height - 148;
    box(x, y, 538, 80, 0x071b25e4, 7);
    box(x + 13, y + 14, 3, 51, light);
    text("빈 하늘 한 칸", x + 32, y + 10, 17, light);
    text(print("관측  %d / 3    ·    대화  %d / 2", std::popcount(q.found), std::popcount(q.heard)), x + 514,
         y + 12, 16, muted, 1.);
    auto verb = target >= F::Hani ? (q.rule ? "안부 묻기" : "이야기 듣기")
                : q.rule          ? "공연 보기"
                : q.ready()       ? "조명 정하기"
                : q.seen(target)  ? "다시 관측"
                                  : "망원경 보기";
    text(ready                  ? print("%s   ·   %s", F::name(target), verb)
         : q.ready() && !q.rule ? "관측대에서 조명 정하기"
         : q.rule               ? "공연이 끝난 뒤"
                                : F::name(target),
         x + 31, y + 40, 21, white);
    if (ready)
        text("E  /  LB", x + 514, y + 41, 19, light, 1.);
    else
    {
        double a = std::atan2(delta.x, delta.y) - g.look;
        Pos dir{std::sin(a), -std::cos(a)}, side{dir.y, -dir.x}, center{x + 413, y + 54};
        for (double s : {-1., 1.})
            line(center + dir * 8., center - dir * 5. + side * (s * 8.), 3., light);
        text(print("%.1f m", delta.length()), x + 514, y + 40, 20, light, 1.);
    }
}
void theatreView(const Game& g)
{
    using F = FlightStory;
    const auto& q = g.theatre;
    if (q.hidden)
        return;
    constexpr U mint = 0x96f1d8ff, paper = 0xfff9eeff, brass = 0xffcf85ff, fog = 0xc1d0d6ff, night = 0x061622f3,
                basin = 0x10313ff2;
    double mid = width * .5;
    scrim(0, 0, 518, 167, .87, .83);
    box(41, 35, 4, 55, brass);
    shadow("한남 수변극장    /    빈 하늘 한 칸", 62, 26, 20, paper);
    auto label = q.inspecting()         ? (q.isolated ? "잔광    ·    세 번째 신호" : "잔광    ·    검광 안경")
                 : q.page == F::Talk    ? (q.who == F::Hani ? "물새 조사단" : "비단조명 협동조합")
                 : q.page == F::Gallery ? "한강 상공    ·    생중계"
                 : q.page == F::Debut   ? "첫 무대"
                 : q.choosing()         ? "빛이 비키는 자리"
                                        : q.specimen();
    shadow(label, 62, 62, 18, brass);
    scrim(width, 0, -407, 150, .88, .78);
    shadow("SPACE / Y   화면 숨기기", width - 42, 30, 16, paper, 1.);
    shadow(g.mute ? "N / RB   소리 켜기" : "N / RB   음소거", width - 42, 61, 16, fog, 1.);
    if (q.inspecting() && !q.isolated)
    {
        const auto& scan = q.scan;
        double w = std::min(934., width - 132.), x = mid - w * .5, y = height - 195.;
        dialogueShade(y - 31.);
        const char* hint =
            scan.warning > 0.
                ? (scan.rejected < 0 ? "여기선 빛이 끊기지 않았어요. 좌우로 기록을 돌려 보세요."
                                     : "고리에도 남은 신호예요. 위쪽이 비어 있는 순간을 찾아보세요.")
                : "고리 신호 없이 빛만 끊긴 순간을 표시하세요.";
        subtitle(hint, mid, y - 22, 22, scan.warning > 0. ? brass : paper, .5);
        double left = x + 125., span = w - 254.;
        box(x, y + 18, w, 94, 0x06151ee8, 7);
        double marker = left + span * (scan.cursor - CueScan::start) / (CueScan::finish - CueScan::start);
        int hit = CueScan::channel(scan.cursor);
        constexpr U cyan = 0x8dddeeff, grid = 0x426374bb;
        for (int row = 0; row < 2; ++row)
        {
            U tint = row ? cyan : brass;
            double base = y + 55 + row * 38.;
            text(row ? "검광 안경" : "여울 고리", x + 21, base - 20, 17, tint);
            line({left, base}, {left + span, base}, 1., grid);
            double previous = base;
            constexpr int points = 164;
            for (int i = 1; i <= points; ++i)
            {
                double u = double(i) / points;
                double t = CueScan::start + u * (CueScan::finish - CueScan::start);
                double flux = 0.;
                for (int bird = 0; bird < 2 + row; bird++)
                    flux = std::max(flux, CueScan::strength(bird, t));
                double crest = base - 22. * flux;
                line({left + span * (i - 1) / points, previous}, {left + span * u, crest}, 2.44, tint);
                previous = crest;
            }
        }
        box(marker - 1., y + 25, 2., 80., hit == 2 ? mint : paper);
        box(marker - 4., y + 25, 8., 4., hit == 2 ? mint : paper);
        text(scan.held ? "정지" : "재생", x + w - 22, y + 33, 15, fog, 1.);
        text(print("%.2f s", scan.cursor), x + w - 22, y + 68, 19, paper, 1.);
        box(width - 328, 95, 286, 37, 0x06151ee8, 6);
        text(q.through() ? "W / 방향키 위    안경으로" : "W / 방향키 위    도경의 시점", width - 56, 102, 17,
             mint, 1.);
        if (q.through())
        {
            // The reticle is the optical axis. Leave its centre open so
            // the bird's legs, head and identification ring remain visible.
            double high = height * .196, low = height * .556;
            U mark = hit < 0 ? paper : hit == 2 ? cyan : brass;
            for (double yEdge : {high, low})
            {
                box(mid - 2., yEdge - 6., 4., 12., mark);
                for (int step = 1; step <= 13; step++)
                {
                    double length = step % 4 == 0 ? 14. : 6.;
                    for (double side : {-1., 1.})
                    {
                        double xMark = mid + side * step * 17.;
                        box(xMark - 1.65, yEdge - length * .5 - .8, 3.3, length + 1.6, 0x02101b61);
                        box(xMark - .7, yEdge - length * .5, 1.4, length, 0xfff9eebe);
                    }
                }
            }
            auto status = hit < 0 ? "대기" : hit == 2 ? "검광" : "고리   +   검광";
            box(mid - 91., high - 62., 182., 35., 0x06131ee8, 4);
            text(status, mid, high - 56., 17, mark, .5);
        }
        subtitle(scan.held ? "좌우   미세 조정     ·     TAB / X   재생     ·     ENTER / A   표시     ·     "
                             "ESC / B   대화로"
                           : "좌우   미세 조정     ·     TAB / X   정지     ·     ENTER / A   표시     ·     "
                             "ESC / B   대화로",
                 mid, height - 54, 18, mint, .5);
        return;
    }
    if (q.page == F::Focus)
    {
        auto screenPoint = [&](Pos u) { return Pos{mid + u.x * height, height * (.5 - u.y)}; };
        auto mark = screenPoint(q.mark()), aim = screenPoint(q.aim);
        double radius = q.radius() * height;
        const bool lock = q.centered();
        U tone = lock ? mint : paper;
        // A broken amber bracket singles out the correct bird within
        // the family. Leave the wings and the signal band unobstructed.
        double edge = .053 * height;
        for (double x : {-1., 1.})
            for (double y : {-1., 1.})
            {
                Pos tip = mark + Pos{edge * x, .91 * edge * y};
                for (auto d : {Pos{-x * 11., 0}, Pos{0, -y * 9.}})
                {
                    line(tip, tip + d, 5., 0x02111bd9);
                    line(tip, tip + d, 2.5, lock ? mint : brass);
                }
            }
        if (!lock && (mark - aim).length() > radius + 78.)
        {
            Pos dir = (mark - aim) * (1. / (mark - aim).length());
            for (double d = radius + 13; d < (mark - aim).length() - 58.; d += 14.)
                line(aim + dir * d, aim + dir * (d + 6.), 2., 0xffd086bf);
        }
        for (int i = 0; i < 96; i++)
        {
            auto ring = [&](double x) {
                double a = x * 6.283185307 / 96.;
                return aim + Pos{std::sin(a), -std::cos(a)} * radius;
            };
            line(ring(i), ring(i + 1), 6., 0x071522cc);
            if (i / 96. < q.lock / q.duration())
                line(ring(i), ring(i + 1), 4., mint);
            else if (i % 24 > 4)
                line(ring(i), ring(i + 1), 1.58, tone);
        }
        for (int i = 0; i < 4; ++i)
        {
            Pos d = forward(1.570796327 * i);
            line(aim + d * (radius - 11.), aim + d * (radius + 6.), 5., 0x05151add);
            line(aim + d * (radius - 11.), aim + d * (radius + 6.), 2., tone);
        }
        shadow(print("%d%%", int(100 * q.lock / q.duration())), aim.x, aim.y + radius + 14, 18, tone, .5);
        double y = height - 127;
        box(mid - 431, y, 862, 95, night, 5);
        box(mid - 405, y + 14, 810, 3, 0x314558ff);
        box(mid - 405, y + 14, 810 * q.playhead / q.seconds(), 3, brass);
        text(lock ? "잘 맞아요. 새의 속도에 맞춰 따라가세요." : "노란 표식을 원 안에 넣고 새를 따라가세요.",
             mid, y + 24, 20, tone, .5);
        text("마우스 · WASD · 스틱     조준", mid - 405, y + 61, 16, paper);
        text(q.slower ? "TAB / X    원래 속도" : "TAB / X    느리게 보기", mid, y + 61, 16, mint, .5);
        text("ESC / B    그만두기", mid + 405, y + 61, 16, paper, 1.);
        return;
    }
    if (q.page == F::Gallery || q.page == F::Debut)
    {
        bool first = q.page == F::Debut;
        box(41, 112, first ? 359 : 225, 43, night, 5);
        text(first ? print("%s    /    조사비 +12,600원", q.method())
                   : print("%s    /    %s", q.method(),
                           q.lens == 2   ? "동행"
                           : q.lens == 1 ? "강물"
                                         : "객석"),
             58, 123, 17, mint);
        if (q.scan.proof)
        {
            box(41, 163, 327, 38, night, 5);
            text("도경의 기록    ·    고리 2    검광 3", 58, 172, 16, paper);
        }
        scrim(mid - 543, height, 1086, -143, .92, .86);
        if (first)
            subtitle(q.rule == F::Follow ? "세 마리가 지날 때만 조명이 비켜 납니다.   ·   위치 기록 30일 보관"
                                         : "매회 8초간 조명이 꺼집니다.   ·   고리 위치 삭제",
                     mid, height - 97, 21, paper, .5);
        subtitle(first ? "ENTER / A    공연 보기           ESC / B    하늬와 도경에게 돌아가기"
                       : "ENTER / A    시점 바꾸기       ·       SPACE / Y    화면 숨기기       ·       ESC / "
                         "B    거리로",
                 mid, height - 50, 17, mint, .5);
        return;
    }
    if (q.choosing())
    {
        bool ask = q.page == F::Consent;
        double x = mid - 516, y = height - 229;
        dialogueShade(y - 38);
        subtitle(ask ? "이 방식으로 다음 공연부터 진행할까요?"
                     : "공연에 쓸 방식 선택    /    한강 상공 미리 보기",
                 mid, y - 35, 21, paper, .5);
        for (int i = 0; i < 2; ++i)
        {
            double a = x + 523 * i;
            bool selected = q.offer == (i ? F::Interval : F::Follow);
            U tone = selected ? mint : fog;
            box(a, y + 6, 506, 142, selected ? basin : night, 5);
            box(a + 3, y + 6, 503, selected ? 4 : 1, tone);
            text(i ? "02    시간제 소등" : "01    여울 AI 개별 추적", a + 22, y + 22, 22, tone);
            if (selected)
                text(ask ? "확인" : "선택", a + 481, y + 27, 16, mint, 1.);
            text(i ? "고리 위치를 지우고 매회 8초간 불을 모두 끕니다."
                   : "고리 위치를 30일 보관해 새가 지나는 곳만 비웁니다.",
                 a + 22, y + 67, 17, paper);
            text(i ? "마지막 곡이 빠지고 조명팀 일당이 줄어듭니다."
                   : "앙코르와 수당을 지켜요. 새가 쉬는 곳도 기록돼요.",
                 a + 22, y + 102, 17, brass);
        }
        subtitle(ask ? "ENTER / A    확정하고 저장         ESC / B    다시 고르기"
                     : "좌우   선택       ·       TAB / X   카메라       ·       ENTER / A   검토       ·      "
                       " ESC / B   나중에",
                 mid, height - 54, 18, mint, .5);
        return;
    }
    double y = height - 192;
    dialogueShade(y);
    bool visit = q.page == F::Talk, clue = q.page == F::Snapshot;
    auto caption = visit  ? (q.who == F::Hani ? "하늬    /    조류 조사원" : "도경    /    조명 기사")
                   : clue ? "관측 기록    /    재두루미"
                          : F::name(q.who);
    subtitle(caption, mid, y + 1, 19, brass, .5);
    if (clue || visit)
    {
        auto voice = visit ? q.lines() : q.record();
        subtitle(voice.a, mid, y + 41, 22, paper, .5);
        subtitle(voice.b, mid, y + 80, 22, paper, .5);
    }
    else
    {
        subtitle("여울은 재두루미 두 마리를 셌어요. 직접 확인해 주세요.", mid, y + 41, 22, paper, .5);
        subtitle("고리 신호를 되감았습니다. 노란 표식을 원 안에 넣고 새를 따라가세요.", mid, y + 80, 22, paper,
                 .5);
    }
    if (clue)
    {
        box(41, 115, 245, 42, night, 4);
        text(print("기록 완료   /   %d 번째 관측", std::popcount(q.found)), 57, 125, 17, mint);
    }
    if (visit && q.who == F::Dokyeong && !q.inspecting())
        subtitle(q.scan.proof ? "TAB / X    잔광 다시 보기" : "TAB / X    검광 안경 보기", 48, height - 50, 17,
                 brass);
    auto action = q.isolated            ? "대화로"
                  : visit && q.rule     ? "안부 기록"
                  : visit && !q.chapter ? "계속 듣기"
                  : visit               ? "대화 마치기"
                  : !clue               ? "관측 시작"
                  : q.ready()           ? "거리로   ·   관측대에서 조명 정하기"
                  : q.found == F::all   ? "거리로   ·   남은 이야기 듣기"
                                        : "다음 관측대로";
    subtitle(print("ENTER / A     %s", action), mid, height - 50, 18, mint, .5);
    subtitle(q.isolated ? "ESC / B    대화로" : "ESC / B    닫기", width - 48, height - 50, 16, fog, 1.);
}
