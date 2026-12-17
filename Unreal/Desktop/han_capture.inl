// Direct views through the same street, first-person and flight cameras.
void captureStage(const std::string& mode)
{
    auto& g = game;
    using HanStage::place;
    if (mode == "pierGate" || mode == "pierGateFilm" || mode == "pierStudy" || mode == "pierGlass" ||
        mode == "pierProof" || mode == "pierMark" || mode == "pierHani" || mode == "pierDo" ||
        mode == "pierRecord" || mode == "pierScope" || mode == "pierSee" || mode == "pierClue" ||
        mode == "pierChoice" || mode == "pierBlackout" || mode == "pierConfirm" || mode == "pierDebut" ||
        mode == "pierReply" || mode == "pierTag" || mode == "pierQuiet")
        return captureFlight(mode);
    if (mode == "pierMap" || mode == "pierArrival")
    {
        g.onFoot();
        key(SDLK_m);
        if (mode == "pierArrival")
            key(SDLK_3);
        return;
    }
    auto watch = [&](Pos from, Pos target, double pitch, bool third = false) {
        auto d = place(target) - place(from);
        g.city.prime(place(from));
        g.startWalk(place(from), std::atan2(d.x, d.y));
        g.view = third ? 0 : 2;
        g.pitch = pitch;
        g.hide = true;
    };
    if (mode == "pierFeather" || mode == "pierPlume" || mode == "pierFamily")
    {
        watch({1., 15.6}, {21., 210.}, -.15);
        g.flying = true;
        g.drone = place(0., 52.);
        g.altitude = 31.;
        return;
    }
    if (mode == "pierEntry")
        return watch({-21.87, 1.1}, {-12., 1.19}, -.057);
    if (mode == "pierGarden")
        return watch({-2., 2.841}, {-6.54, 6.81}, .183);
    if (mode == "pierConsole")
        return watch({1.542, 15.214}, {-.53, 18.16}, .174);
    if (mode == "pierCrest")
        return watch({.46, .018}, {-1.726, 14.5}, -.131);
    if (mode == "pierSouth")
        return watch({-326, 35.88}, {-280, 36.}, .104);
    if (mode == "pierBend")
        return watch({-180, HanStage::spine(-180.)}, {-129, HanStage::spine(-129.)}, .052);
    if (mode == "pierBridge")
        return watch({-15., 6.4}, {8., -22.}, -.19);
    if (mode == "pierDeck")
        return watch({-20., 1.12}, {0, 8.7}, .044);
    if (mode == "pierCrane")
        return watch({1.5, 19.432}, {19., 242.}, -.164);
    if (mode == "pierPond")
        return watch({.73, 19.681}, {19., 242.}, -.006);
    if (mode == "pierFirst")
        return watch({-5.23, 14.65}, {14., 225.}, -.239, true);
    if (mode == "pierWest")
        return watch({1.5, 19.432}, {63., 208.}, .017);
    if (mode == "pierWatch")
        return watch({-2.63, 18.911}, {40., 183.}, -.261, true);
    if (mode == "pierWalk")
        return watch({-29., .27}, {0., .17}, .116, true);
    if (mode == "pierReturn")
        return watch({5., 18.25}, {0., 1.5}, -.04);
    bool high = mode == "pierAir";
    auto eye = place(high ? Pos{-65., 89.} : Pos{-26., 33.12});
    auto sight = place(0., 6.5);
    watch({0., 1.1}, {0., 14.}, 0.);
    g.flying = true;
    g.drone = eye;
    g.altitude = high ? 43.8 : 9.85;
    g.look = std::atan2(sight.x - eye.x, sight.y - eye.y);
    g.pitch = std::atan2(g.altitude - 17.6, (sight - eye).length());
}

// Travel beside the bird using the free camera and the actual flock clock.
void followCranes(const std::string& mode)
{
    using namespace Metro::Passage;
    bool wide = mode == "pierFamily", rear = mode == "pierPlume";
    int id = wide ? 1 : rear ? 2 : 0;
    auto& g = game;
    auto bird = Bird(id, g.expressionTime);
    double sweep = .78 * std::sin(g.expressionTime * .91);
    auto eye = bird.frame(wide   ? Vec{.96, -25., 1.2}
                          : rear ? Vec{-1.922, -1.53 + sweep * .41, 1.081}
                                 : Vec{1.12 + sweep * .63, -3.097, -.29});
    auto p = bird.position;
    auto aim = HanStage::place(p.x, p.y);
    g.drone = HanStage::place(eye.x, eye.y);
    g.altitude = eye.z;
    auto d = aim - g.drone;
    g.look = std::atan2(d.x, d.y);
    g.pitch = std::atan2(eye.z - p.z, d.length());
}
// Fixed-step checkpoints. Both previews run through the optical controls,
// save bits and prompts used by a player. No capture touches a profile.
void captureFlight(const std::string& mode)
{
    using F = FlightStory;
    auto& g = game;
    auto& q = g.theatre;
    q = {};
    g.onFoot();
    key(SDLK_m);
    key(SDLK_3);
    auto visit = [&](F::Role who) {
        auto p = F::point(who);
        auto at =
            HanStage::place(who >= F::Hani ? p + Pos{who == F::Hani ? 1.41 : -1.41, .49} : p - Pos{0., 1.54});
        auto d = F::actor(who) - at;
        g.startWalk(at, std::atan2(d.x, d.y));
        if (g.theatreUse() != who)
            throw std::runtime_error("Unreachable at theatre");
        key(SDLK_e);
        if (!q.open() || q.who != who)
            throw std::runtime_error("Missing observer");
    };
    auto next = [&]() { key(SDLK_RETURN); };
    auto sightings = [&](F::Role who, bool record) {
        visit(who);
        next();
        if (q.page != F::Focus)
            throw std::runtime_error("Missing camera feed");
        if (record)
        {
            for (int i = 0; i < 390 && q.page == F::Focus; ++i)
            {
                auto delta = q.mark() - q.aim;
                if (i > 151)
                    q.move(std::clamp(delta.x, -.009, .009), std::clamp(delta.y, -.009, .009));
                g.tick({}, 0., 1. / 60.);
            }
            if (q.page != F::Snapshot)
                throw std::runtime_error("Unfinished observation");
        }
    };
    if (mode == "pierGate" || mode == "pierGateFilm" || mode == "pierStudy" || mode == "pierGlass" ||
        mode == "pierProof" || mode == "pierMark")
    {
        visit(F::Dokyeong);
        key(SDLK_TAB);
        if (!q.inspecting())
            throw std::runtime_error("Missing cue review");
        if (mode == "pierMark" || mode == "pierProof")
        {
            for (int i = 0; i < 540 && CueScan::channel(q.scan.cursor) != 2; ++i)
                g.tick({}, 0., 1. / 60.);
            key(SDLK_TAB);
            if (mode == "pierProof")
                next();
        }
        if (mode == "pierGate" || mode == "pierGateFilm")
            key(SDLK_UP);
        if (mode == "pierGlass" || mode == "pierGateFilm")
            key(SDLK_SPACE);
        return;
    }
    if (mode == "pierHani" || mode == "pierDo")
    {
        visit(mode == "pierHani" ? F::Hani : F::Dokyeong);
        return;
    }
    if (mode == "pierSee" || mode == "pierRecord" || mode == "pierScope" || mode == "pierClue")
    {
        if (mode == "pierSee")
            visit(F::Lead);
        else
            sightings(mode == "pierClue" ? F::Young : F::Lead, mode != "pierScope");
        return;
    }
    for (auto member : {F::Hani, F::Dokyeong})
    {
        visit(member);
        next();
        next();
    }
    for (auto id : {F::Lead, F::Partner, F::Young})
    {
        sightings(id, true);
        next();
    }
    visit(F::Partner);
    if (q.page != F::Choice)
        throw std::runtime_error("Missing rule choice");
    if (mode == "pierBlackout" || mode == "pierQuiet" || mode == "pierReply")
        key(SDLK_RIGHT);
    if (mode == "pierChoice" || mode == "pierBlackout")
        return;
    next();
    if (mode == "pierConfirm")
        return;
    next();
    if (mode == "pierReply")
    {
        key(SDLK_ESCAPE);
        visit(F::Dokyeong);
    }
    if (mode == "pierTag" || mode == "pierQuiet")
        key(SDLK_SPACE);
}

// Travelling architecture cameras. Eye and target are both in local
// metres and use the same free camera, LOD and exposure as the city.
void travelStage(const std::string& mode, double t)
{
    auto& g = game;
    double u = std::clamp(t / 7., .0, 1.);
    Pos eye, aim;
    double z, height;
    if (mode == "pierRise")
    {
        eye = {-57. + 53. * u, 79. - 34. * u};
        aim = {-7. + 16. * u, 2.16 - 22. * u};
        z = 6.78 + 30. * u;
        height = 16.37 + 6. * u;
    }
    else if (mode == "pierSail")
    {
        eye = {-18.28 + 34. * u, 36.71 + 2. * u};
        aim = {-4.61 + 8. * u, 4.81};
        z = 12.88 + 6.92 * u;
        height = 18.653;
    }
    else
    {
        eye = {-31. + 29. * u, 1.22 + 1.13 * u};
        aim = {-7.96 + 9.4 * u, 3.191 + 29. * u * u * u};
        z = 15.324 + u * .574;
        height = 19.23 + 7.72 * u * u;
    }
    g.drone = HanStage::place(eye);
    auto d = HanStage::place(aim) - g.drone;
    g.altitude = z;
    g.look = std::atan2(d.x, d.y);
    g.pitch = std::atan2(z - height, d.length());
}
