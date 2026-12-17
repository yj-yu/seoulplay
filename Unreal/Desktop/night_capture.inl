// Use a real kiosk, including the controller-equivalent confirmation for
// each ticket and the mandatory witness stop on the outbound run.
void captureNight(const std::string& mode)
{
    using B = NightRide;
    auto& g = game;
    auto& q = g.night;
    auto& s = RiverStops::stops[mode == "n42South" ? 7 : 0];
    g.city.prime(s.curb());
    g.startWalk(s.at(4.42, 2.42), s.face());
    auto press = [&](SDL_Keycode k = SDLK_RETURN) { key(k); };
    auto advance = [&](int frames) {
        for (int i = 0; i < frames; ++i)
            g.tick({}, 0., 1. / 60.);
    };
    auto awaitPage = [&](B::Page target) {
        for (int i = 0; i < 5400 && q.page != target; i++)
            advance(1);
        if (q.page != target)
            throw std::runtime_error("N42 unexpected ride phase " + std::to_string(int(q.page)));
    };
    press(SDLK_e);
    if (q.page != B::Board)
        throw std::runtime_error("N42 stop inaccessible");
    if (mode == "n42Map")
        return;
    press();
    if (mode == "n42Call")
        return;
    press();
    if (mode == "n42Doors")
        return;
    advance(54);
    press();
    if (mode == "n42Board")
        return;
    awaitPage(B::Running);
    if (mode == "n42Talk")
    {
        press(SDLK_e);
        return;
    }
    if (mode == "n42Drive" || mode == "n42South")
        return;
    if (mode == "n42Aisle" || mode == "n42Glass" || mode == "n42Street")
    {
        int views = mode == "n42Street" ? 3 : mode == "n42Glass" ? 2 : 1;
        while (views--)
            press(SDLK_TAB);
        press(SDLK_SPACE);
        return;
    }
    press();
    awaitPage(B::Check);
    if (mode == "n42Screen")
        return;
    press(SDLK_e);
    press(SDLK_RIGHT);
    if (mode == "n42Scan")
        return;
    press(SDLK_e);
    press(SDLK_RIGHT);
    if (mode == "n42Suan")
        return;
    press(SDLK_e);
    press();
    if (mode == "n42Vote")
        return;
    bool express = mode == "n42Transfer" || mode == "n42FastLetter" || mode == "n42Pass";
    if (express)
        press(SDLK_RIGHT);
    press();
    if (mode == "n42Pass")
        return;
    if (!express)
    {
        awaitPage(B::Collect);
        if (mode == "n42Hand")
            return;
        awaitPage(B::Leaving);
        if (mode == "n42Leave")
            return;
        awaitPage(B::Running);
        if (mode == "n42Worker")
        {
            press(SDLK_e);
            return;
        }
    }
    press();
    awaitPage(B::Arrive);
    if (mode == "n42Letter" || mode == "n42FastLetter")
    {
        advance(57);
        press();
        g.startWalk(q.end().at(4.42, 2.42), q.end().face());
        press(SDLK_e);
        press(SDLK_e);
        if (q.page != B::Letter)
            throw std::runtime_error("N42 follow-up unavailable");
    }
}
