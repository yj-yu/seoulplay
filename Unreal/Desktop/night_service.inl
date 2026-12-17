// Passenger interactions live here so keyboard, controller and captures
// take the same transitions, including the one commit point at arrival.
int nightStop() const
{
    if (!walkingFree() || map || paused || friendWalk.active() || home.active() || freq.outside() ||
        bonds.page != Bonds::Closed || welcome.state != Welcome::Idle)
        return -1;
    int id = RiverStops::closest(sim.walker, RiverStops::callRadius);
    if (id < 0)
        return -1;
    const auto& s = RiverStops::stops[id];
    if (Flow::dot(sim.walker - s.curb(), s.outward()) > 3.65)
        return -1;
    // Aim at the accessible front of the call panel. The kiosk's centre
    // lies inside the very solid that blocks pedestrian movement.
    return inReach(s.at(RiverStops::Platform::callX, 2.28), 2.88) ? id : -1;
}
const auto& vehicles() const
{
    return night.active() ? night.visible : flow.cars;
}
void placePassenger()
{
    if (!night.aboard())
        return;
    sim.walker = night.center();
    sim.walkerZ = city.world.elevation(sim.walker);
    sim.walkSpeed = 0;
}
void serviceCut()
{
    Pos before = night.center();
    night.shorten();
    if ((night.center() - before).length() > .01 && night.aboard())
    {
        city.prime(night.center());
        placePassenger();
        // Keep the signal clock. The traffic population follows the player
        // and drops cars from streamed-out blocks on the same tick.
        flow.refill = 0.;
        flow.tick(city.world, sim, 0.);
        updateStreet(0.);
    }
    night.sync(city.world, flow);
}
void exitNight(bool crossing = false)
{
    auto& q = night;
    bool arrivedHere = q.page == NightRide::Arrive;
    auto& platform = crossing ? RiverStops::stops[(q.from + 4) % 8] : q.end();
    Pos feet = crossing ? platform.at(4.42, 2.42) : arrivedHere ? platform.landing() : q.origin;
    double yaw = arrivedHere || crossing ? platform.face() : q.beforeYaw;
    bool moved = (feet - sim.walker).length() > 12.;
    q.close();
    if (moved)
        city.prime(feet);
    startWalk(feet, yaw);
    if (!arrivedHere && !crossing)
        pitch = q.beforeTilt;
    if (moved)
    {
        flow.refill = 0.;
        flow.tick(city.world, sim, 0.);
    }
    hold = 1.45;
    paused = false;
}
void nightInput(SDL_Keycode code)
{
    auto& q = night;
    using B = NightRide;
    const bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
    const bool use = code == SDLK_e;
    int step = code == SDLK_LEFT || code == SDLK_UP ? -1 : code == SDLK_RIGHT || code == SDLK_DOWN ? 1 : 0;
    if (code == SDLK_n)
    {
        mute = !mute;
        write();
    }
    else if (code == SDLK_ESCAPE)
    {
        if (q.page == B::Vote)
            q.change(B::Check);
        else if (q.page == B::Talk)
            q.talk();
        else if (q.page == B::Letter)
            q.change(B::Board);
        else if (q.page != B::Arrive || q.age >= .82)
            exitNight();
    }
    else if (step)
        q.choose(step);
    else if (code == SDLK_TAB && q.page == B::Board && q.policy && q.requestSignal && q.holdsStory())
        q.honor = !q.honor;
    else if (code == SDLK_TAB && q.page == B::Running)
        q.angle((q.camera + 1) % B::Views);
    else if ((code == SDLK_SPACE || code == SDLK_h) && q.mobile())
        q.hidden = !q.hidden;
    else if (enter || use)
    {
        switch (q.page)
        {
        case B::Board:
            if (use)
            {
                if (q.receive())
                    write();
            }
            else if (q.terminal())
                exitNight(true);
            else
            {
                q.request();
                q.sync(city.world, flow);
            }
            break;
        case B::Doors:
            q.board();
            placePassenger();
            break;
        case B::Running:
            if (use)
                q.talk();
            else
                serviceCut();
            break;
        case B::Calling:
            if (enter)
                serviceCut();
            break;
        case B::Talk:
            q.talk();
            break;
        case B::Check:
            if (use)
                q.acknowledge();
            else
                q.question();
            break;
        case B::Vote:
            if (enter)
                q.confirm();
            break;
        case B::Arrive:
            if (q.age >= .82)
                exitNight();
            break;
        case B::Letter:
            q.change(B::Board);
            break;
        default:
            break;
        }
    }
}
void tickNight(double dt)
{
    if (paused)
        return;
    auto& q = night;
    expressionTime += dt;
    bool live = !q.paused();
    q.advance(dt, flow.signals, flow.elapsed + dt);
    if (live)
    {
        time += dt;
        placePassenger();
        flow.tick(city.world, sim, dt);
        q.sync(city.world, flow);
        updateStreet(dt);
    }
    if (q.page == NightRide::Arrive && !q.committed)
    {
        dispatch.balance += q.arrive();
        const bool recorded = q.holdsStory() && q.requestSignal && q.honor && q.pickedUp && !hands.delivered;
        if (recorded)
            hands.delivered = true;
        if (q.firstTrip || q.newChoice || recorded)
            write();
    }
}
