// Included by Game. Keep physical reach, controller input, prompts and the
// talking camera on the same seats through every stage of the clinic visit.
bool inClinicQuarter() const
{
    return std::abs(sim.walker.x - Haeon::door.x) < 41. && std::abs(sim.walker.y - Haeon::door.y) < 41. &&
           walkingFree() && !map && !friendWalk.active() && !home.active() && !freq.outside() &&
           bonds.page == Bonds::Closed;
}
HandStory::Target clinicUse() const
{
    using H = HandStory;
    if (!inClinicQuarter() || paused || welcome.state != Welcome::Idle)
        return H::None;
    if (hands.reached() && inReach(H::reader(), 2.49))
        return H::Platform;
    auto local = Haeon::local(sim.walker);
    if (!Haeon::room(local) || local.y < 4.42)
        return H::None;
    double nearest = 2.113;
    auto target = H::None;
    for (auto id : {H::Cha, H::Suan, H::Bench})
    {
        if (id == H::Cha && hands.outside())
            continue;
        auto p = hands.point(id);
        double size = id == H::Bench ? 1.824 : 2.113;
        double d = (p - sim.walker).length();
        if (d < nearest && inReach(p, size))
        {
            target = id;
            nearest = d;
        }
    }
    return target;
}
void clinicInput(SDL_Keycode code)
{
    auto& q = hands;
    bool verified = q.verified;
    unsigned before = q.save();
    if (code == SDLK_ESCAPE)
        q.back();
    else if (code == SDLK_n)
    {
        mute = !mute;
        write();
    }
    else if (code == SDLK_h || code == SDLK_SPACE)
        q.hidden = !q.hidden;
    else if (code == SDLK_TAB && !q.hidden)
        q.compare();
    else if (code == SDLK_RIGHT || code == SDLK_d)
        q.move(1, 0);
    else if (code == SDLK_LEFT || code == SDLK_a)
        q.move(-1, 0);
    else if (code == SDLK_UP || code == SDLK_w)
        q.move(0, 1);
    else if (code == SDLK_DOWN || code == SDLK_s)
        q.move(0, -1);
    else if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e)
        q.advance();
    if (!verified && q.verified)
        dispatch.balance += HandStory::fee;
    if (before != q.save())
        write();
    paused = q.open();
    if (!paused)
        hold = 1.;
}
double clinicFocus() const
{
    return hands.atDesk() ? .775 : hands.page == HandStory::StreetTest ? 2.091 : hands.street() ? 1.165 : 1.18;
}
void clinicCamera(double aspect)
{
    const auto& q = hands;
    if (q.atDesk())
    {
        // Museum macro lens. Work in camera-relative coordinates so the
        // entire hand stays legible as the player inspects either edge.
        double tilt = q.incline - .063;
        double sweep = q.swivel + .235 + .014 * std::sin(.52 * q.age);
        Pos reach = Haeon::inward * std::cos(sweep) + Haeon::right * std::sin(sweep);
        V dir = at(reach * std::cos(tilt), std::sin(tilt));
        V subject = at(Haeon::place(Haeon::spindle), Haeon::level + 1.373);
        double lens = std::min(2.23, aspect * 1.63);
        V bias = Up.cross(dir).norm() * ((q.page == HandStory::Calibrate && !q.hidden) ? -.086 : 0.);
        V eye = subject - dir * .824;
        camera.view(eye, subject - eye + bias, aspect, lens);
        return;
    }
    auto who = q.target == HandStory::Suan ? HandStory::Suan : HandStory::Cha;
    Pos p = q.point(who);
    double size =
        Encounters::scale(who == HandStory::Suan ? Encounters::seed(NightRide::nurse) : NightCrew::cleanerSeed);
    bool test = q.page == HandStory::StreetTest;
    auto axis = q.facing(who);
    double shoulder = who == HandStory::Suan ? .174 : -.157;
    auto normal = axis + Pos{axis.y, -axis.x} * (shoulder + .037 * std::sin(.73 * q.age));
    auto eyePos = p + normal * (test ? 2.12 : 1.308);
    double base = city.world.elevation(p);
    V aim = at(p + axis * .081, base + size * (test ? 1.214 : 1.456));
    V eye = at(eyePos, base + size * (test ? 1.39 : 1.596) + .012 * std::sin(.86 * q.age));
    double zoom = test ? std::min(2.26, aspect * 1.735) : std::min(3.04, aspect * 2.318);
    camera.view(eye, aim - eye, aspect, zoom);
}
