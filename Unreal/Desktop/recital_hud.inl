// The illuminated teeth, the HUD notches and the haptic score use the
// same onsets as the recording. A visitor can play without hearing audio.
void recitalView(const Game& g)
{
    const auto& r = g.recital;
    if (r.hidden)
        return;
    constexpr U dye[] = {0xffab82ff, 0x9be6efff, 0xffdb91ff};
    const double mid = width * .5, x = mid - 462;
    auto band = [&](int i, double u, double v, double w, bool enabled) {
        auto color = enabled ? dye[i] : 0x97afbe85u;
        box(u, v, w, 1, 0xb9dfeb5c);
        for (int j = 0; j < 8; j++)
        {
            double from = Resonance::onset(i, j, r.quantised());
            double tick = std::exp(-Resonance::since(r.clock, from) * 6.7);
            double length = enabled ? 4. + 10. * tick : 3.;
            box(u + from * w / 8., v - length, 3, 2. * length, color);
        }
        box(u + w * std::fmod(r.clock, 8.) / 8., v - 9., 1, 18, ivory);
    };
    int k = r.source;
    const auto& witness = r.tracks[k];
    if (r.mobile())
    {
        scrim(0, 0, 399, 183, .81, .65);
        shadow("해류 청음관   /   B1", 36, 30, 16, seaGlass);
        shadow("발밑의 서울", 36, 54, 27, ivory);
        int stationId = r.station();
        for (int i = 0; i < 3; i++)
        {
            double y = 108 + i * 28.;
            bool here = stationId == i;
            disk({39., y}, 4.5, here || r.active(i) ? dye[i] : 0x96adbc92, 16);
            shadow(r.tracks[i].object, 55, y - 11, 16, here || r.active(i) ? ivory : dialogueFog);
            band(i, 190, y, 103, r.active(i));
        }
        scrim(width, 0, -390, 114, .76, .6);
        shadow("SPACE / Y   화면 숨기기      ESC / B   밖으로", width - 36, 32, 15, dialogueFog, 1.);
        shadow(r.tactile ? "TAB / X   진동 끄기" : "TAB / X   진동 켜기", width - 36, 82, 15, dialogueFog, 1.);
        shadow(g.mute ? "N / RB   소리 켜기" : "N / RB   소리 끄기", width - 36, 58, 15, dialogueFog, 1.);
        dialogueShade(height - 63.);
        if (stationId >= 0 && stationId < 3)
            subtitle(print("E / LB   %s    ·    %s", r.tracks[stationId].location, r.tracks[stationId].object), mid,
                     height - 64., 21, dye[stationId], .5);
        else if (stationId == Resonance::Hub && r.mask)
            subtitle("E / LB    바닥의 파형에 소리를 모아 듣기", mid, height - 64., 21, seaGlass, .5);
        else if (stationId == Resonance::Exit)
            subtitle("E / LB    강남역 11번 출구로", mid, height - 64., 21, dialogueGold, .5);
        else
            subtitle(r.mask ? "가운데 물결 위에서 녹음하거나 다른 소리를 더하세요"
                            : "WASD / L    세 청음기 중 한 곳에 가까이 가세요",
                     mid, height - 64., 20, ivory, .5);
        return;
    }
    double y = height - 208.;
    if (r.page == Resonance::Audition)
    {
        speaker(x, y, 924., witness.object, witness.person, witness.location);
        subtitle(witness.quote, x, y + 42., 22);
        subtitle(witness.quote2, x, y + 77., 22);
        band(k, x, y + 130., 924, true);
        text(r.active(k) ? "ENTER / A    이 소리 빼기" : "ENTER / A    이 소리 담기", x, height - 49., 18,
             dye[k]);
        text("ESC / B    그대로 두기", x + 924., height - 49., 17, dialogueFog, 1.);
        return;
    }
    bool relay = r.quantised();
    const char* title = relay ? "모두의 손목" : "쉼표가 있는 밤";
    if (r.page == Resonance::Master)
    {
        y -= 39;
        speaker(x, y, 924., "발밑의 서울", "전시 방식 선택", "좌우 / D-PAD    두 버전 비교");
        subtitle(title, x, y + 49, 29, seaGlass);
        for (int i = 0; i < 3; i++)
            band(i, x + 573, y + 51. + 23. * i, 350, r.active(i));
        subtitle(relay ? "AI 한이 간격을 고르게 다듬어 손목 진동으로 바꿔요."
                       : "녹음한 간격 그대로 이 방 바닥을 울려요.",
                 x, y + 97., 20);
        subtitle(relay ? "서울 곳곳의 사잇선에서 느낄 수 있지만, 일하다 멈춘 순간은 사라져요."
                       : "연주자가 숨을 고른 시간도 남아요. 여기까지 올 수 있는 사람만 느끼게 돼요.",
                 x, y + 132., 20);
        text("ENTER / A    이 버전 전시", x, height - 50., 18, seaGlass);
        text("다시 찾아와 바꿀 수 있어요      ESC / B    돌아가기", x + 924., height - 50., 17, dialogueFog,
             1.);
        return;
    }
    speaker(x, y, 924., "도착한 답장", witness.person, title);
    subtitle(relay ? witness.link : witness.reply, x, y + 50., 22);
    subtitle(relay ? "사잇선 열차에서 이 박자를 다시 들을 수 있어요."
                   : "이 방을 다시 찾으면 오늘의 박자가 기다리고 있어요.",
             x, y + 96., 19, seaGlass);
    if ((r.mask & (r.mask - 1)) != 0)
        text("좌우 / D-PAD    다른 답장", x, height - 48., 17, dialogueFog);
    text("ENTER / A    방으로", x + 924., height - 48., 18, ivory, 1.);
}
