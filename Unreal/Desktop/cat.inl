// Shared by the contact shadow pass and the street camera.
const auto& cat = g.cat;
if (cat.open() || (!g.paused && !g.map && g.onCatPath()))
{
    auto p = cat.point();
    if ((p - s.walker).length() < 45.)
    {
        auto d = Welcome::axis(cat.id);
        int policy = cat.policy(cat.id);
        int cue = cat.page == AlleyCat::Observe ? cat.signal() : 0;
        double t = cat.open() ? cat.age : g.time;
        double facing =
            cat.open() ? std::atan2(d.x, d.y) + std::atan2(cat.lateral * .53, 1.10) - .27 : cat.yaw;
        double gait = cat.open() ? 0 : cat.gait;
        double blink = std::fmod(t + cat.id * .43, 4.7);
        double eyes = std::clamp(std::abs(blink - 2.) * 15., .075, 1.);
        double pulse = .5 - .5 * std::cos(4.5 * t);
        if (cue == 1)
            eyes = 1. - .95 * pulse;
        if (cat.purr > 0 && cue == 0)
            eyes = .15 + .18 * pulse;
        double tense = cue == 3 ? .78 + .2 * pulse : std::min(1., cat.recoil);
        double lean = cue == 2 ? .054 * pulse : 0.;
        double z = g.city.world.elevation(p) + .007 + .008 * gait * std::cos(2 * cat.stride);
        Mat root = Mat::model(p, z, facing);
        if (!shadow)
            scene.set("catType", (cat.id - DistrictStart) % 5);
        draw("LocalCatBody", root);
        if (policy)
            draw(policy == 1 ? "LocalCatCollar0" : "LocalCatCollar1", root);

        // Diagonal steps and a lifting paw on the return stroke.
        for (int front : {-1, 1})
            for (int side : {-1, 1})
            {
                double phase = cat.stride + (front == side ? 0. : 3.14159265);
                double step = gait * .43 * std::sin(phase);
                double lift = gait * std::max(0., std::cos(phase));
                Mat limb = root * Mat::rotate(step, {.153 * front, .054 * side, .226});
                draw("LocalCatLeg", limb);
                Mat paw = limb * Mat::rotate(-.74 * lift, {0, 0, -.10});
                draw("LocalCatPaw", paw);
            }
        // Chain successive rotations to keep the tail sections connected.
        Mat tail = root * Mat::rotate(.84, {-.225, 0, .252});
        for (int segment = 0; segment < 9; ++segment)
        {
            double sway = .063 * std::sin(2.2 * t - segment * .4) + .026;
            double c = std::cos(sway), ss = std::sin(sway);
            tail = tail * Mat::axes({1, 0, 0}, {0, c, ss}, {0, -ss, c}, {0, 0, segment ? .048 : 0.}) *
                   Mat::rotate(-.154 + tense * .07);
            draw(segment == 8 ? "LocalCatTail2" : segment % 3 == 1 ? "LocalCatTail1" : "LocalCatTail0", tail);
        }
        double nod = .025 * std::sin(t * 3.7) + lean - .18 * tense + (cat.purr > 0 ? .062 * pulse : 0.);
        double glance = cat.open() ? .18 + .045 * std::sin(t * 2.) : .16 * std::sin(1.7 * t);
        double c = std::cos(glance), ss = std::sin(glance);
        Mat head =
            root *
            Mat::axes({c, ss, 0}, {-ss, c, 0}, Up, {.185 + lean - .054 * tense, 0, .366 - .052 * tense}) *
            Mat::rotate(nod);
        draw("LocalCatHead", head);
        if (eyes < .34)
            draw("LocalCatClosedEyes", head);
        else
            draw("LocalCatEyes", head * Mat::axes({1, 0, 0}, {0, 1, 0}, {0, 0, eyes}, {0, 0, .015}));
        for (int side : {-1, 1})
        {
            double twitch = .09 * std::pow(std::max(0., std::sin(4 * t + side)), 12.);
            double a = side * (.82 * tense + twitch);
            double cs = std::cos(a), sn = std::sin(a);
            auto ear = head * Mat::axes({1, 0, 0}, {0, cs, sn}, {0, -sn, cs}, {-.022, 0, .052}) *
                       Mat::rotate(.63 * tense);
            draw(side < 0 ? "LocalCatEarL" : "LocalCatEarR", ear);
        }
    }
}
