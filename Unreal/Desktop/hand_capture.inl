// Walk up to each subject, operate the fingers and test a call with
// the real bindings. These are reproducible camera / action checkpoints,
// without writing to the player's save directory in capture mode.
void captureHands(const std::string& mode)
{
    using H = HandStory;
    auto& g = game;
    auto& q = g.hands;
    g.city.prime(Haeon::door);
    auto meet = [&](H::Target who, Pos at) {
        auto d = q.point(who) - at;
        g.startWalk(at, std::atan2(d.x, d.y));
        if (g.clinicUse() != who)
            throw std::runtime_error("Haeon unreachable point " + std::to_string(int(who)));
        key(SDLK_e);
        if (!q.open() || q.target != who)
            throw std::runtime_error("Haeon interaction lost");
    };
    auto confirm = [&]() { key(SDLK_RETURN); };
    auto desk = Haeon::place(0., 6.85);
    if (mode == "handEntry" || mode == "handTour")
    {
        auto at = Haeon::place(.12, mode == "handEntry" ? -1.71 : 4.94);
        g.startWalk(at, std::atan2(Haeon::inward.x, Haeon::inward.y));
        g.view = 2;
        g.pitch = -.016;
        return;
    }
    if (mode == "handBefore")
    {
        meet(H::Bench, desk);
        return;
    }
    auto cha = Haeon::place(1.92, 6.1);
    meet(H::Cha, cha);
    if (mode == "handAltered")
        g.night.policy = NightRide::Hand;
    if (mode == "handPortrait" || mode == "handPortrait2" || mode == "handAltered")
    {
        if (mode == "handPortrait2" || mode == "handAltered")
            confirm();
        key(SDLK_SPACE);
        return;
    }
    if (mode == "handCha")
        return;
    confirm();
    confirm();
    meet(H::Suan, Haeon::place(-1.94, 6.18));
    if (mode == "handNurse" || mode == "handNurse2")
    {
        if (mode == "handNurse2")
            confirm();
        key(SDLK_SPACE);
        return;
    }
    if (mode == "handSuan")
        return;
    confirm();
    confirm();
    meet(H::Bench, desk);
    for (int trial = 0; trial < 3; ++trial)
    {
        for (int i = 0; i < 5; i++)
        {
            if (trial == 0 && i == 2 && (mode == "handTune" || mode == "handModel"))
            {
                key(SDLK_UP);
                if (mode == "handModel")
                    key(SDLK_SPACE);
                return;
            }
            int goal = H::readings[trial][i];
            for (int change = 0; change < 2 && q.grip[i] != goal; ++change)
                key(q.grip[i] < goal ? SDLK_UP : SDLK_DOWN);
            if (q.grip[i] != goal)
                throw std::runtime_error("Haeon finger control unavailable");
            key(SDLK_RIGHT);
        }
        confirm();
    }
    key(SDLK_RIGHT);
    if (mode == "handRead")
        return;
    confirm();
    if (mode == "handReply")
        return;
    confirm();
    bool cuff = mode == "handCuff" || mode == "handPulse" || mode == "handBlink";
    bool wrist = mode == "handWrist" || mode == "handNumber" || cuff;
    if (!wrist)
        key(SDLK_RIGHT);
    if (mode == "handChoice")
        return;
    confirm();
    if (mode == "handConsent")
        return;
    confirm();
    if (mode == "handFollow")
    {
        auto d = Haeon::place(.75, 2.4) - desk;
        g.startWalk(desk, std::atan2(d.x, d.y));
        g.pitch = .27;
        g.view = 2;
        return;
    }
    for (int i = 0; i < 2000 && !q.reached(); ++i)
        q.follow(q.point(H::Cha), 1. / 60.);
    meet(H::Platform, H::reader() + q.facing(H::Cha) * 1.1);
    if (wrist && mode != "handCuff")
        confirm();
    if (cuff || mode == "handReach")
    {
        key(SDLK_SPACE);
        if (mode == "handBlink")
        {
            q.tick(.56);
            confirm();
            key(SDLK_SPACE);
        }
        return;
    }
    if (mode == "handTrial" || mode == "handWrist")
        return;
    q.tick(wrist ? .89 : 1.37);
    confirm();
    if (mode == "handFinish")
        return;
    confirm();
    if (mode == "handNumber" || mode == "handNotice")
    {
        // Inspect the onboard record with a completed, player-approved request.
        captureNight("n42Screen");
        return;
    }
    if (mode == "handReturn")
    {
        auto from = Haeon::place(-.626, 4.952);
        auto d = Haeon::place(.85, -.045) - from;
        g.startWalk(from, std::atan2(d.x, d.y));
        g.pitch = .32;
        g.view = 2;
        return;
    }
    meet(H::Bench, desk);
}
