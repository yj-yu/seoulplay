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
    if (hands.atDesk())
        return .775;
    if (hands.page == HandStory::StreetTest)
        return hands.method == HandStory::Local ? 1.24 : 1.694;
    return 1.119 - .064 * RiverStops::ease(hands.shot * .142) + hands.demonstration() * .123;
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
    const bool test = q.page == HandStory::StreetTest;
    const auto axis = q.facing(who);
    double base = city.world.elevation(p);
    if (test)
    {
        bool wrist = q.method == HandStory::Local;
        Pos lateral{axis.y, -axis.x};
        auto look = axis + lateral * ((wrist ? -.357 : -.153) + .026 * std::sin(.73 * q.shot));
        double height = wrist ? 1.432 : 1.369;
        V aim = at(p + axis * .137 - lateral * (wrist ? .196 : .132), base + size * height);
        V eye = at(p + look * (wrist ? 1.413 : 1.817), base + size * 1.49 + .012 * std::sin(.86 * q.shot));
        camera.view(eye, aim - eye, aspect, std::min(wrist ? 3.19 : 2.696, aspect * 1.83));
        return;
    }
    // Matched over-the-shoulder lenses. Keep the workbench between
    // the two sight lines. The quiet push-in continues across both lines.
    bool nurse = who == HandStory::Suan;
    double side = nurse ? 1. : -1.;
    double push = RiverStops::ease(q.shot * .142);
    double yaw = side * (.326 + .092 * push + .016 * std::sin(.69 * q.shot));
    double present = q.demonstration();
    double distance = 1.276 - .068 * push + present * .186;
    Pos normal = axis * std::cos(yaw) + Pos{axis.y, -axis.x} * std::sin(yaw);
    bool street = q.page == HandStory::Result;
    double horizon = street ? 1.489 : 1.54 - .064 * present;
    V aim = at(p + axis * .09, base + size * horizon);
    V eye = at(p + normal * distance, base + size * 1.621 + .008 * std::sin(.86 * q.shot));
    V sight = aim - eye;
    double zoom = std::min(street ? 2.97 : 3.71, aspect * 2.46);
    double shift = (street ? -.049 : side * .123) * std::min(1., aspect * .6);
    double track = present * std::min(1., aspect * .7);
    double presentZoom = std::min(2.995, aspect * 1.87);
    camera.view(eye, sight + Up.cross(sight).norm() * (shift + .221 * track), aspect,
                zoom + present * (presentZoom - zoom));
}
