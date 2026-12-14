// Included in actors(). The articulated pose is shared by the shadow pass and colour pass.
constexpr V wardrobe[] = {{.17, .245, .34},  {.57, .135, .055}, {.018, .024, .047}, {.91, .72, .51},
                          {.145, .355, .25}, {.042, .18, .36},  {.77, .53, .14},    {.62, .70, .75},
                          {.23, .17, .16},   {.21, .14, .32},   {.64, .17, .24},    {.058, .068, .09}};
// Permanent neighbours use the same articulated rig as the ambient crowd.
bool posing = g.posing();
bool fitting = g.workshop.open;
auto& mirror = g.mirror;
auto& look = mirror.open ? mirror.draft : mirror.worn;
int outfit = fitting && !mirror.open ? g.workshop.cursor : g.workshop.equipped;
auto pigment = [&](int field) {
    unsigned color = Mirror::pigments[Mirror::palette(field)][look[field]];
    auto linear = [&](int shift) { return std::pow(double((color >> shift) & 255) / 255., 2.2); };
    return V{linear(16), linear(8), linear(0)};
};
bool recycled = g.visits.answer(Workshop::cutter) == 2;
bool buttons = g.visits.answer(Workshop::mender) == 2;
constexpr V coat[] = {{.018, .024, .047}, {.81, .152, .041}, {.16, .492, .50}, {.95, .64, .32}};
bool radio = g.fm.inside();
bool gallery = g.show.inside();
bool train = g.rail.inside();
bool dining = g.supper.seated();
bool strolling = g.home.active() && !fitting;
auto& trip = g.friendWalk;
bool pair = trip.pair();
bool travelling = pair || trip.page == Companion::Walk;
int local = gallery   ? Studio::district
            : train   ? g.rail.id
            : fitting ? -1
            : dining  ? g.supper.guest
                      : Encounters::nearby(s.player());
const int residents = int(g.street.people.size());
for (int index = radio        ? -3
                 : travelling ? -6
                 : local >= 0 ? -5
                              : -4;
     index < residents + int(g.crossing.size()); ++index)
{
    if ((radio && index != -3) || (train && index >= 0) || (gallery && index >= (g.show.policy ? 0 : -4)))
        break;
    if ((gallery || train) && index == -4)
        continue;
    bool seated = dining || (train && index >= -3);
    if ((pair && index > -5) || (g.bonds.scene() && index > -6))
        break;
    bool visitor = index == -6;
    if (posing && !visitor && index < 0 && index != -4)
        continue;
    bool attendee = gallery && index >= -3;
    int district = attendee ? Exhibition::districts[index + 3] : visitor ? trip.guest : local;
    if (index == -5 && travelling && (local < 0 || local == trip.guest))
        continue;
    if (fitting && index != -4)
        break;
    bool commuter = index >= residents;
    if (commuter && g.album.page == Album::Lens)
        continue;
    bool witness = index == -5 || visitor || attendee;
    double turnTime = trip.conversation - (visitor ? 0. : 3.45);
    bool speaking = trip.page == Companion::Meet && turnTime > 0 && turnTime < 3.15;
    if (visitor && g.bonds.scene())
    {
        turnTime = g.bonds.speaking;
        speaking = turnTime < 3.15;
    }
    if (gallery && witness)
    {
        turnTime = g.show.speech;
        speaking = (attendee ? (g.show.page == Exhibition::Conversation && g.show.speaker == index + 3)
                             : (g.show.page == Exhibition::Opening || g.show.page == Exhibition::Review)) &&
                   turnTime < 3.15;
    }
    if (train && witness)
    {
        turnTime = g.rail.speech;
        speaking = g.rail.page == Rail::Listen && turnTime < 3.15;
    }
    if (witness && !visitor && (g.visits.open() || g.studioConversation()))
    {
        turnTime = g.interviewAge;
        speaking = turnTime < 3.15 && !g.gig.open() && g.post.page == Post::Closed;
    }
    bool greeted =
        !radio && !gallery && !train && witness && !seated && !strolling && g.welcome.id == district;
    bool closeUp =
        witness && (pair || g.album.page == Album::Lens || g.visits.open() || g.studioConversation());
    bool self = index == -4;
    bool guitarist = !radio && !gallery && !train && witness && !travelling && !seated && !strolling &&
                     district == Busking::club;
    int role = index + 3;
    bool hostFace = !radio && !train && !gallery && index >= -3 && index < 0 && role != Shelter::Robot;
    // Keep the conversation camera clear even when the player stands between it and the speaker.
    if (g.shelter.open() && g.shelter.speaker != Shelter::Book &&
        (self || (index >= 0 && !commuter &&
                  (g.street.people[index].point - g.shelter.point(g.shelter.speaker)).length() < 3.)))
        continue;
    Sidewalk::Resident fixed;
    if ((g.album.page == Album::Lens || g.visits.open() || g.studioConversation()) && !witness &&
        (self || (index >= 0 && !commuter && district >= DistrictStart &&
                  (g.street.people[index].point - g.welcome.point(district)).length() < 5.)))
        continue;
    if (index >= 0 && g.welcome.id >= 0 && !commuter &&
        (g.street.people[index].point - g.welcome.point(g.welcome.id)).length() < .7)
        continue;
    if (g.supper.open() && !witness)
        continue;
    if (radio)
    {
        fixed.point = Airwave::guest;
        fixed.seed = g.fm.seed;
        fixed.clock = g.fm.age;
        fixed.h = 0;
        auto d = g.fm.feet - fixed.point;
        fixed.yaw =
            3.14159265 - (g.fm.page == Airwave::Floor ? std::clamp(std::atan2(d.x, -d.y), -.93, .93) : .084);
        fixed.glance = .045 * std::sin(fixed.clock * 1.6);
    }
    else if (gallery)
    {
        fixed.point = attendee ? Exhibition::guests[role] : Exhibition::host;
        fixed.seed = Encounters::seed(district);
        fixed.clock = g.show.age + index;
        fixed.h = 0.;
        fixed.yaw = !attendee ? 3.14159265 : role == 0 ? .47 : role == 1 ? -.56 : .28;
        if (attendee && g.show.page == Exhibition::Conversation && g.show.speaker == role)
            fixed.yaw = Exhibition::facing[role];
        fixed.glance = .12 * std::sin(fixed.clock * .93);
        if (!attendee && g.show.page == Exhibition::Floor)
        {
            auto d = g.show.feet - fixed.point;
            fixed.glance = std::clamp(std::atan2(-d.x, -d.y), -.62, .62);
        }
    }
    else if (train)
    {
        fixed.point = witness ? Rail::rider : Rail::seated[role];
        fixed.seed = Encounters::seed(
            witness ? district : DistrictStart + (district + role * 5) % DistrictJournal::count);
        fixed.clock = g.expressionTime + index;
        fixed.h = seated ? .525 - .946 * Encounters::scale(fixed.seed) : 0.;
        fixed.yaw = fixed.point.x > 0 ? -1.57079633 : 1.57079633;
        if (witness)
        {
            Pos to = (g.rail.page == Rail::Listen ? Pos{-.44, -.57} : g.rail.feet) - fixed.point;
            fixed.yaw += std::clamp(std::atan2(to.y, -to.x), -.75, .75);
        }
        fixed.glance = .09 * std::sin(fixed.clock * 1.34);
    }
    else if (self)
    {
        if (s.driving || (!posing && !shadow &&
                          (g.home.open() || g.shelter.open() || g.visits.open() || g.studioConversation() ||
                           g.request.phase == Request::Offer || g.relay.modal() ||
                           (g.lens.open() || (!fitting && !g.flying && g.view == 2)))))
            continue;
        fixed.point = s.walker;
        fixed.h = s.walkerZ;
        fixed.yaw = s.heading;
        fixed.seed = 0x1050e;
        fixed.clock = g.time;
        fixed.gait = std::min(1., s.walkSpeed * .22);
        fixed.stride = s.stride;
        if (fitting)
        {
            fixed.point = {};
            fixed.h = fixed.gait = fixed.stride = 0;
            fixed.yaw = -1.57079632679 + (mirror.open ? mirror.angle : g.workshop.rotation);
            if (mirror.open)
                fixed.clock = g.expressionTime;
        }
    }
    else if (witness)
    {
        auto spot = Encounters::spot(district);
        fixed.point = g.welcome.point(district);
        fixed.h = g.city.world.elevation(fixed.point);
        auto d = spot.arrival - spot.resident;
        fixed.yaw = std::atan2(d.x, d.y);
        fixed.seed = Encounters::seed(district);
        fixed.clock = g.expressionTime + district;
        if (pair)
        {
            auto away = Welcome::axis(trip.host());
            double sign = visitor ? 1. : -1.;
            fixed.point = trip.center + Pos{away.y, -away.x} * (.48 * sign);
            fixed.h = g.city.world.elevation(fixed.point);
            fixed.yaw = std::atan2(away.x, away.y) - sign * .29;
            // Look at the other speaker, then turn back to the player for the decision.
            double attention = trip.page == Companion::Meet ? std::clamp(7. - trip.conversation, 0., 1.) : 0.;
            fixed.glance = sign * (.16 - attention * (speaking ? .32 : .46));
        }
        else if (visitor)
        {
            fixed.point = trip.point;
            fixed.h = trip.height;
            fixed.yaw = trip.yaw;
            fixed.stride = trip.stride;
            fixed.gait = trip.gait;
            if (g.bonds.scene())
            {
                auto v = s.walker - trip.point;
                fixed.yaw = v.length() > .01 ? std::atan2(v.x, v.y) : g.look + 3.14159265;
                fixed.gait = 0;
            }
        }
        if (greeted && !closeUp)
        {
            fixed.gait = g.welcome.gait;
            fixed.stride = g.welcome.stride;
            fixed.yaw += g.welcome.facing * 3.14159265 * std::min(1., g.welcome.distance / .83);
        }
        if (strolling)
        {
            fixed.point = g.home.point();
            fixed.h = g.city.world.elevation(fixed.point);
            auto axis = g.home.axis();
            fixed.yaw = std::atan2(axis.x, axis.y) + (g.home.open() ? 3.14159265 : 0.);
            fixed.stride = g.home.distance * 2.85;
            fixed.gait = g.home.open() ? 0. : g.home.gait;
        }
        if (seated)
        {
            fixed.point = Supper::seat;
            fixed.h = g.city.world.elevation(Supper::door) + .565 - .946 * Encounters::scale(fixed.seed);
            fixed.clock += g.supper.clock;
            fixed.yaw = 3.14159265;
            fixed.glance = .06 * std::sin(fixed.clock * 1.8);
        }
    }
    else if (index < 0)
    {
        fixed.point = g.shelter.point(role);
        if ((fixed.point - s.player()).length() > 105)
            continue;
        fixed.h = g.city.world.elevation(fixed.point);
        fixed.seed = Shelter::seeds[role];
        fixed.clock = g.expressionTime + role;
        fixed.yaw = role == Shelter::Robot ? 2.3 : role == Shelter::Guest ? -2.5 : 3.14;
    }
    if (posing && (self || visitor))
    {
        fixed.point = g.together.mark(s.walker, self);
        fixed.h = s.walkerZ;
        fixed.yaw = g.together.yaw;
        fixed.clock = g.together.age + (self ? 0. : 1.76);
        fixed.stride = fixed.gait = fixed.glance = 0;
    }
    const auto& r = index < 0 ? fixed : commuter ? g.crossing[index - residents] : g.street.people[index];
    if (index >= 0 && local >= DistrictStart && !train && !gallery && !radio && g.walkingFree() &&
        Hotteok::contains(local, r.point))
        continue;
    V offset = at(r.point, r.h) - g.camera.eye;
    double dist = std::sqrt(offset.dot(offset));
    if ((g.relay.modal() || g.request.phase == Request::Offer) &&
        ((g.relay.modal() && !g.relay.returning()) || index < 0 || r.seed != g.relay.giver.seed) &&
        dist < 3.1)
        continue;
    if (posing && index >= 0 && dist < 3.6)
        continue;
    if (dist > 108 || dist < .55 || (!shadow && offset.dot(g.camera.front) < -2.))
        continue;
    // A pedestrian between the follow camera and the player can fill the screen.
    if (!posing && !radio && !gallery && !train && !shadow && !self && !s.driving && !g.flying &&
        g.view != 2 && !g.paused)
    {
        auto relative = r.point - s.walker;
        if (Flow::dot(relative, forward(g.look)) < -.15 && dist < 3.45 &&
            std::abs(offset.dot(g.camera.across)) < 1.2)
            continue;
    }
    if (!posing && !radio && !gallery && !train && !self && std::abs(r.h - s.carZ) < 2.5)
    {
        auto delta = r.point - s.car;
        Pos along = forward(s.yaw);
        if (std::abs(delta.x * along.x + delta.y * along.y) < 2.6 &&
            std::abs(delta.y * along.x - delta.x * along.y) < 1.35)
            continue;
    }
    if (!shadow)
    {
        if (self)
        {
            scene.set("avatar", 1);
            scene.set("skinTint", pigment(Mirror::Skin));
            scene.set("hairTint", pigment(Mirror::Hair));
        }
        scene.set("portraitLight",
                  int((posing && (self || visitor)) || (hostFace && g.shelter.speaker == role)));
        scene.set("weave", self && outfit == Workshop::Quilt ? (recycled ? 2 : 1) : 0);
        scene.set("coatTint", self      ? (look[Mirror::Jacket] ? pigment(Mirror::Jacket) : coat[outfit])
                              : witness ? wardrobe[district % 12]
                              : train   ? wardrobe[(district + role * 4 + 1) % 12]
                              : index < 0 && !radio ? (role == Shelter::Host ? wardrobe[4] : wardrobe[1])
                                                    : wardrobe[(r.seed >> 7) % 12]);
        scene.set("trimTint", wardrobe[(r.seed >> 12) % 12]);
    }
    bool slim = (r.seed & 1), rain = !posing && !radio && !gallery && !train && g.weather == 2;
    double size = Encounters::scale(r.seed);
    bool talking =
        (radio || gallery || train) ? false
        : index < 0
            ? !self && ((witness ? (g.visits.open() || g.studioConversation()) : g.shelter.speaker == role) ||
                        ((s.walker - r.point).length() < 4 && !s.driving))
            : !commuter && g.request.phase == Request::Offer && r.seed == g.request.speaker;
    auto delta = s.walker - r.point;
    double yaw = talking && !visitor && (!strolling || (g.home.waiting() && !g.home.open())) && !seated &&
                         !closeUp && !(greeted && g.welcome.state == Welcome::Returning)
                     ? std::atan2(delta.x, delta.y)
                     : r.yaw;
    if (index >= 0 && !commuter && (g.request.phase == Request::Offer || g.relay.modal()) &&
        r.seed == g.relay.giver.seed)
    {
        yaw = std::atan2(g.camera.eye.x - r.point.x, -g.camera.eye.y - r.point.y);
    }
    auto root = Mat::model(r.point, r.h + .021 + .024 * r.gait * std::cos(r.stride * 2), yaw) *
                Mat::axes({size, 0, 0}, {0, size, 0}, {0, 0, size});
    const int identity = Request::identity(r.seed);
    bool bot = identity == Request::courier;
    bool client = (radio || (index >= 0 && !commuter)) && !bot && dist < 15.;
    bool closeClient =
        radio || (client && ((g.request.phase == Request::Offer && g.request.speaker == r.seed) ||
                             (g.relay.modal() && g.relay.returning() && g.relay.giver.seed == r.seed)));
    if (hostFace && g.shelter.speaker == role)
    {
        turnTime = g.interviewAge;
        speaking = turnTime < 3.15;
    }
    if (closeClient)
    {
        turnTime = radio ? g.fm.speech : g.relay.age;
        speaking = turnTime < 3.15 && (!radio || (g.fm.page != Airwave::Floor && g.fm.page != Airwave::Edit));
    }
    auto joint = [&](std::string part, const Mat& parent, V origin, double angle, double swivel = 0.) {
        if (bot && part.starts_with("Body"))
            part = "Body";
        if (bot && part.starts_with("Head"))
            part = "Head";
        if (bot || ((self ? look[Mirror::Arm] == 0 : identity == Request::technician) && part == "HandL"))
            part = "Bot" + part;
        auto name = "Local" + part;
        V pivot = models.at(name).pivot;
        double c = std::cos(swivel), sn = std::sin(swivel);
        Mat m = parent * Mat::axes({c, sn, 0}, {-sn, c, 0}, Up, pivot - origin) * Mat::rotate(angle);
        draw(name, m);
        return m;
    };
    V waist = models.at("LocalBody0").pivot;
    bool carrying = self && !outfit && g.post.bag;
    Mat torso =
        joint((self || (witness && strolling)) ? "Shell"
              : slim                           ? "Body1"
                                               : "Body0",
              root, {}, -.04 * r.gait + .012 * std::sin(r.clock * 2.5), .052 * r.gait * std::sin(r.stride));
    double rhythm = 6.283185307 * (g.gig.open() ? g.gig.time : g.time) / Busking::beat;
    if (guitarist)
        draw("LocalGuitar",
             torso * Mat::axes({0, -.964, .266}, {0, -.266, -.964}, {1, 0, 0}, {.214, .083, .092}));
    if (self && !outfit && !carrying)
        draw("LocalCityPack", torso);
    if (self && !outfit && !carrying && !g.relay.active())
    {
        for (int i = 0; i < 8; ++i)
        {
            if (!g.relay.known(i))
                continue;
            double y = (i % 4 - 1.5) * .044;
            draw((g.relay.paper & (1u << i)) ? "LocalPinPaper" : "LocalPinAI",
                 torso *
                     Mat::axes({1, 0, 0}, {0, 1, 0}, Up, {-.354 + 1.46 * y * y, y, .080 + .047 * (i / 4)}));
        }
    }
    if (self && g.relay.active())
    {
        constexpr double depth[] = {-.357, -.39, -.225, -.26};
        double back = carrying ? -.306 : depth[outfit];
        draw(g.relay.returning() ? "LocalRelayTicket" : "LocalRelayPouch",
             torso * Mat::axes({1, 0, 0}, {0, 1, 0}, Up, {back, 0, .202}));
    }
    if (self && look[Mirror::Charm])
    {
        // Attach the clip to each bag's outer seam. Swing laterally with the gait.
        constexpr V clips[] = {
            {-.37, .064, .198}, {-.40, .066, .28}, {-.235, .084, .188}, {-.275, .103, .202}};
        V hook = carrying ? V{-.324, .112, .146} : clips[outfit];
        double swing = .26 * r.gait * std::sin(r.stride - .46) + .024 * std::sin(r.clock * 2.6);
        double c = std::cos(swing), sway = std::sin(swing);
        Mat hinge = Mat::axes({1, 0, 0}, {0, c, sway}, {0, -sway, c}, hook);
        draw("LocalCharm" + std::to_string(look[Mirror::Charm]), torso * hinge);
    }
    if (carrying)
    {
        draw("LocalPostBag", torso);
        for (int i = 0; i < Post::count; ++i)
            if (g.post.progress[i] >= Post::settled)
                draw("LocalPin" + std::to_string(i), torso);
    }
    if (self && outfit)
    {
        draw("LocalGear" + std::to_string(outfit), torso);
        if (outfit == Workshop::Quilt && buttons)
            draw("LocalButtons", torso);
    }
    double wave = 0;
    if ((greeted || self) && g.welcome.state == Welcome::Waving && !closeUp && !fitting)
    {
        double t = g.welcome.age - (self ? 0. : .14);
        wave = std::clamp(std::min(t, .94 - t) * 4.2, 0., 1.);
    }
    bool subject = posing && (self || visitor);
    Mat head = joint(witness        ? "Face" + std::to_string(district)
                     : hostFace     ? (role == Shelter::Host ? "Shelter0" : "Shelter1")
                     : client       ? "Client" + std::to_string(identity)
                     : self         ? "Player" + std::to_string(look[Mirror::Cut])
                     : slim         ? "Head1"
                     : (r.seed & 4) ? "Head2"
                                    : "Head0",
                     torso, waist,
                     guitarist  ? -.07 + .062 * std::cos(rhythm) - .17 * wave
                     : speaking ? .046 * std::sin(turnTime * 5.)
                                : .024 * std::sin(r.clock * 3.),
                     subject ? (self ? -.128 : .128)
                     : pair  ? r.glance
                     : witness && (g.visits.open() || g.studioConversation())
                         ? (district % 2 ? -.088 : .088) + .032 * std::sin(r.clock * 1.42)
                     : (talking || closeClient) ? 0.
                                                : r.glance);
    if (client)
    {
        if (identity == 0 || identity == 2)
            draw("LocalSpecs", head);
        if (identity == 3 || identity == 5)
            draw("LocalPhones", head);
        if (identity == 4)
            draw("LocalApron", torso);
        if (identity == 2 || identity == 7)
            draw("LocalPass", torso);
        if (identity == 1)
            draw("LocalCamera", torso);
    }
    if (hostFace)
    {
        if (role == Shelter::Guest)
            draw("LocalSpecs", head);
        else
            draw("LocalPass", torso);
    }
    if (witness || self || client || hostFace)
    {
        // Eyelids close briefly, except when posing for a photograph.
        double phase = std::fmod(radio         ? g.fm.age
                                 : closeClient ? g.relay.age
                                               : r.clock,
                                 3.8 + .1 * (district % 5));
        double lid =
            (subject || g.album.page == Album::Lens) ? 1. : std::clamp(std::abs(phase - 2.4) * 12., .085, 1.);
        draw("LocalEyes", head * Mat::axes({1, 0, 0}, {0, 1, 0}, {0, 0, lid}, {0, 0, .039}));
        bool smile = subject || (radio && g.fm.page == Airwave::Encore) ||
                     (closeClient && g.relay.page == Relay::Result) || greeted || seated || visitor || pair ||
                     g.album.page == Album::Lens;
        draw(smile ? "LocalSmile1" : "LocalSmile0", head);
        if (speaking)
        {
            double beat = std::sin(turnTime * 13.6 + .7 * std::sin(turnTime * 6.3));
            double opening = .1 + .88 * beat * beat * std::min(1., (3.15 - turnTime) * 5.);
            draw("LocalSpeaking", head * Mat::axes({1, 0, 0}, {0, 1, 0}, {0, 0, opening}, {0, 0, -.031}));
        }
        if (self && look[Mirror::Accessory])
        {
            constexpr const char* gear[] = {"", "LocalRound", "LocalLens", "LocalPhones"};
            draw(gear[look[Mirror::Accessory]], head);
        }
    }
    if (witness)
    {
        if (strolling && !bot)
            draw("LocalMeter", torso);
        if (district == 9 || district == 11 || district == 13 || district == 16 || district == 23 || district == 30 || district == 32)
            draw("LocalSpecs",head);
        if (district == 28 || district == 19)
            draw("LocalPhones",head);
        if (district == 26 || district == 33)
            draw("LocalHelmet",head);
        if (district == 12 || district == 16)
            draw("LocalCamera",torso);
        if (district == 15 || district == 18 || district == 21 || district == 27 || district == 32)
            draw("LocalApron",torso);
        if (district == 10 || district == 11 || district == 14 || district == 22 || district == 23 ||
            district == 24 || district == 26 || district == 30 || district == 31)
            draw("LocalPass",torso);
        if (district == Workshop::hiker && !strolling)
            draw("LocalGear1",torso);
    }
    for (std::string side : {"L", "R"})
    {
        const double phase = r.stride + (side == "L" ? 0. : 3.14159265359);
        double step = std::sin(phase) * r.gait, bend = std::max(.0, std::cos(phase)) * r.gait;
        Mat hip = joint("Hip" + side, root, {}, seated ? 1.47 : .325 * step + .22 * bend);
        Mat knee =
            joint("Knee" + side, hip, models.at("LocalHip" + side).pivot, seated ? -1.47 : -.72 * bend - .025);
        Mat boot = joint("Boot" + side, knee, models.at("LocalKnee" + side).pivot, -.31 * step + .37 * bend);
        if (!shadow && !fitting && !radio && !gallery && !train && !seated && dist < 44.)
        {
            V axis = at(forward(yaw));
            V p{boot.v[3], boot.v[7], r.h + .025};
            double lift = std::max(0., boot.v[11] - r.h - .13);
            contacts.push_back({p + axis * .056, axis, .73 * std::exp(-lift * 10.)});
        }
        if (subject && g.together.pose != Together::Smile &&
            (side == "R") == (g.together.pose == Together::Peace ? self : visitor))
        {
            // Bend the arm in a plane through the shoulder and wrist. The
            // two inner palms share a fixed world-space height across rigs.
            bool peace = g.together.pose == Together::Peace;
            bool alloy = side == "L" && (self ? look[Mirror::Arm] == 0 : identity == Request::technician);
            std::string prefix = alloy ? "LocalAlloy" : "LocalPhoto";
            double sign = side == "R" ? 1. : -1.;
            V wrist = peace ? V{.182, sign * .18, 1.518} : V{.26, sign * .283, 1.535} * (1. / size);
            V shoulder = models.at("LocalArm" + side).pivot;
            V d = wrist - shoulder, axis = d.norm();
            double len = std::sqrt(d.dot(d)), along = (len * len + .262 * .262 - .248 * .248) / (2. * len);
            V down{0, sign * (peace ? .43 : -.79), -1};
            V elbow =
                shoulder + axis * along +
                (down - axis * axis.dot(down)).norm() * std::sqrt(std::max(0., .262 * .262 - along * along));
            auto bone = [&](const std::string& part, V a, V b) {
                auto z = (a - b).norm(), y = z.cross({1, 0, 0}).norm();
                draw(part, root * Mat::axes(y.cross(z), y, z, a));
            };
            bone("LocalArm" + side, shoulder, elbow);
            bone(prefix + "Sleeve", elbow, wrist);
            V normal = peace ? V{1, 0, 0} : V{0, sign, -.062};
            V thumb = peace ? V{0, sign, 0} : V{1, 0, 0};
            draw(prefix + (peace ? "Peace" : "Palm"),
                 root * Mat::axes(normal, thumb, peace ? Up : V{0, sign * .062, 1}, wrist));
            continue;
        }
        if (guitarist)
        {
            // Solve the elbow against the moving strum and fret positions.
            bool fret = side == "L";
            V shoulder = models.at("LocalArm" + side).pivot - waist;
            V palm = fret ? V{.252, -.365 + .047 * std::cos(rhythm * .25), .212}
                          : V{.312, .062, .094 + .061 * std::sin(rhythm)};
            V span = palm - shoulder, axis = span.norm();
            double reach = std::sqrt(span.dot(span));
            double along = (reach * reach + .262*.262 - .304*.304) / (2 * reach);
            V down = fret ? V{0, -.75, -1} : V{.7,1.9,-.18};
            V elbow = shoulder + axis * along + (down - axis * axis.dot(down)).norm() *
                       std::sqrt(std::max(0., .262*.262 - along*along));
            auto bone = [&](std::string name, V a, V b) {
                V z = (a-b).norm(), y = z.cross({1,0,0}).norm();
                draw("Local" + name + side, torso * Mat::axes(y.cross(z),y,z,a));
            };
            bone("Arm", shoulder, elbow);
            bone("Hand", elbow, palm);
            continue;
        }
        bool inside = role == Shelter::Guest && g.shelter.ending >= 2;
        bool holding = !pair && !seated && !self && !inside && !bot && rain && side == "R";
        bool leftWave = rain && witness;
        double lift = (side == "L") == leftWave ? wave : 0.;
        double swivel = (leftWave ? -1. : 1.) * lift * (.76 + .16 * std::sin(g.welcome.age * 17.));
        if (radio && !bot && side == "R" && speaking)
            lift = .46 * std::pow(std::sin(turnTime * .997), 2) * (.86 + .14 * std::cos(turnTime * 8.));
        double rest = train && seated ? .095 : seated ? .26 : holding ? .14 : -.27 * step - .11;
        Mat arm = joint("Arm" + side, torso, waist, rest + (1.28 - rest) * lift, swivel);
        Mat hand = joint("Hand" + side, arm, models.at("LocalArm" + side).pivot,
                         train && seated ? 1.09
                         : seated        ? 1.23
                         : holding       ? 1.77
                                         : .22 + .15 * r.gait + lift * 1.64);
        if (holding)
        {
            Mat grip = hand * Mat::rotate(-1.91, {.004, 0, -.312});
            draw("LocalCanopy", grip * Mat::rotate(.14));
        }
    }
    if (self && !shadow)
        scene.set("avatar", 0);
    if ((subject || hostFace) && !shadow)
        scene.set("portraitLight", 0);
}
