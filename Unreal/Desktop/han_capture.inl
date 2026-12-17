// Direct views through the same street, first-person and flight cameras.
void captureStage(const std::string& mode)
{
    auto& g = game;
    using HanStage::place;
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
