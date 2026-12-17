// Included in Game. Street interaction and the actual optical axes of
// the recorders live here. Pausing the rest of the city does not stop
// a live performance or the close-up gestures of the crew.
bool nearTheatre() const
{
    if (std::abs(sim.walker.x - HanStage::origin.x) > 47. ||
        std::abs(sim.walker.y - HanStage::origin.y) > 47. || std::abs(sim.walkerZ - HanStage::level) > .15 ||
        !walkingFree() || map || friendWalk.active() || home.active() || freq.outside() ||
        bonds.page != Bonds::Closed)
        return false;
    double floor;
    return HanStage::support(sim.walker, floor);
}
FlightStory::Role theatreUse() const
{
    using F = FlightStory;
    if (!nearTheatre() || paused || welcome.state != Welcome::Idle)
        return F::None;
    double nearest = 2.41;
    auto target = F::None;
    for (auto id : {F::Lead, F::Partner, F::Young, F::Hani, F::Dokyeong})
    {
        auto p = F::actor(id);
        double range = (sim.walker - p).length();
        if (range >= nearest)
            continue;
        // The last half metre is the solid brass pedestal itself. All
        // three stand in the unobstructed strip just inside the rail.
        if (id >= F::Hani && !inReach(p, 2.41))
            continue;
        target = id;
        nearest = range;
    }
    return target;
}
void theatreInput(SDL_Keycode code)
{
    auto& q = theatre;
    auto old = q.save();
    bool prior = q.scan.proof;
    auto paid = q.rule;
    if (code == SDLK_ESCAPE)
        q.cancel();
    else if (code == SDLK_n)
    {
        mute = !mute;
        write();
    }
    else if (code == SDLK_h || code == SDLK_SPACE)
        q.hidden = !q.hidden;
    else if (code == SDLK_TAB)
        q.compare();
    else if (code == SDLK_RIGHT || code == SDLK_d)
        q.move(.046, 0.);
    else if (code == SDLK_LEFT || code == SDLK_a)
        q.move(-.046, 0.);
    else if (q.inspecting() && (code == SDLK_w || code == SDLK_UP || code == SDLK_s || code == SDLK_DOWN))
    {
        if (!q.isolated && !q.hidden)
            q.eyepiece = !q.eyepiece;
    }
    else if (code == SDLK_UP || code == SDLK_w)
        q.move(0., .046);
    else if (code == SDLK_DOWN || code == SDLK_s)
        q.move(0., -.046);
    else if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e)
        q.accept();
    if (!paid && q.rule)
    {
        dispatch.balance += FlightStory::fee;
        q.offset = 2.64 - expressionTime;
    }
    if (old != q.save() || prior != q.scan.proof)
        write();
    paused = q.open();
    if (!paused)
        hold = 1.;
}
void theatreCamera(double aspect)
{
    using F = FlightStory;
    const auto& q = theatre;
    auto pos = [](F::Vec p) { return at(HanStage::place(p.x, p.y), p.z); };
    auto axis = [](F::Vec d) { return at(HanStage::along * d.x + HanStage::out * d.y, d.z); };
    if (q.through())
    {
        auto view = q.collector();
        camera.view(pos(view.eye), axis(view.front), aspect, view.lens);
        return;
    }
    if (q.speaking())
    {
        bool left = q.who == F::Hani;
        auto center = F::actor(q.who);
        auto f = F::facing(q.who);
        double age = q.age + q.chapter * 3.22;
        double turn = (left ? .32 : -.31) + .065 * std::sin(.743 * age);
        Pos normal = f * std::cos(turn) + Pos{f.y, -f.x} * std::sin(turn);
        double size = Encounters::scale(F::seed(q.who));
        double base = HanStage::level;
        if (q.inspecting())
        {
            const auto direction = HanStage::out, side = HanStage::along;
            const double agePull = q.study();
            const double arc = .381 - .33 * agePull + .162 * std::cos(q.age * .65);
            Pos move = direction * std::cos(arc) + side * std::sin(arc);
            V eye = at(center + move * q.eyeDistance(), base + size * (1.628 - .058 * agePull));
            V target = at(center + direction * .104 + side * (.012 * std::cos(q.age * .72)),
                          base + size * (1.568 + .053 * agePull));
            camera.view(eye, target - eye, aspect, std::min(3.84 + 1.54 * agePull, aspect * 3.47));
            return;
        }
        double push = 1.42 - .128 * HanStage::ease(age / 6.);
        V eye = at(center + normal * push, base + 1.616 * size + .016 * std::cos(.819 * age));
        V d = at(center + f * .093, base + 1.551 * size) - eye;
        camera.view(eye, d + Up.cross(d).norm() * (left ? .177 : -.177), aspect, std::min(3.59, aspect * 2.38));
        return;
    }
    if (q.page == F::Focus)
    {
        auto o = q.scope(q.who);
        camera.view(pos(o.eye), axis(o.front), aspect, o.lens);
        return;
    }
    if (q.page == F::Snapshot || q.lens == 2)
    {
        double t = q.clock(expressionTime);
        F::Bird subject(int(q.who), t);
        double sign = q.who == F::Partner ? -1. : 1.;
        double swing = .174 * std::sin(q.age * .73);
        V eye = pos(subject.frame({1.23 + swing, -sign * 2.95, .62 + swing}));
        V d = pos(subject.position) - eye;
        camera.view(eye, d - Up * .278, aspect, std::min(2.25, aspect * 1.38));
        return;
    }
    auto p = F::point(q.who);
    double drift = .87 * std::sin(.215 * q.age);
    V eye = at(HanStage::place(p.x + drift, p.y + .247), HanStage::level + 1.64);
    V centre = at(HanStage::place(13., 241.), q.lens ? 48. : q.choosing() ? 62. : 72.);
    camera.view(eye, centre - eye, aspect, std::min(q.lens ? 1.69 : 1.916, aspect * 1.166));
}
