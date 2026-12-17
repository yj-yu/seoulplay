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
const bool selecting = g.supper.preview(g.visits);
bool dining = g.supper.seated() || selecting;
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
const int firstPath = residents + int(g.crossing.size());
const int firstLocal = radio ? -3 : travelling ? -6 : local >= 0 ? -5 : -4;
const bool outdoors = !(radio || train || gallery || fitting || dining || posing || travelling || g.bonds.scene());
const int field = outdoors ? g.fieldSite() : -1;
const bool mixer = outdoors && field < DistrictStart && (s.player() - Soundings::artist).length() < 105.;
const int sourceId = mixer ? Soundings::writer : field;
const auto* source = sourceId >= DistrictStart ? &SeoulCast::FieldContact::at(sourceId) : nullptr;
const Pos sourcePoint = mixer ? Soundings::artist : source ? Testimony::point(sourceId, g.dispatch) : Pos{};
const bool atBench = g.soundings.seated();
const bool listening = mixer && g.soundings.published != Soundings::None;
const int firstSeat = firstPath + int(g.footTraffic.paths.size());
std::vector<Riverline::Passenger> passengers;
if (outdoors && (!portraitDepth || g.night.active()) && !g.room.inside() && !g.garden.inside() && models.count("Cityliner"))
    for (const auto& coach : g.vehicles())
    {
        if (portraitDepth && !g.night.isService(coach))
            continue;
        if (!coach.bus || !g.camera.visible(at(coach.p, coach.h + 1.5), 6.))
            continue;
        auto d = at(coach.p, coach.h) - g.camera.eye;
        if (d.dot(d) > 64. * 64.)
            continue;
        if (g.night.isService(coach))
        {
            NightCrew::riders(passengers, g.night, g.city.world, g.expressionTime);
            continue;
        }
        unsigned count = 4 + coach.paint % 4;
        for (unsigned i = 0; i < count; ++i)
            passengers.push_back(Riverline::board(coach, i, g.expressionTime));
    }
// The two regulars step off the N42 and share its rig and identities.
// They have their own floor contacts when walking down the clinic ramp.
const int firstClinic = firstSeat + int(passengers.size());
const bool clinicCast = outdoors && !g.night.active() && !g.garden.inside() && !g.room.inside() &&
                        !g.flying && (s.player() - Haeon::door).length() < 52.;
if (clinicCast)
    for (auto who : {HandStory::Cha, HandStory::Suan})
    {
        Riverline::Passenger p{};
        p.id = NightCrew::cleanerID;
        p.nurse = who == HandStory::Suan;
        p.worker = !p.nurse;
        p.sit = 0.;
        auto& r = p.rider;
        r.seed = p.worker ? NightCrew::cleanerSeed : Encounters::seed(NightRide::nurse);
        r.clock = g.expressionTime + (p.nurse ? 1.773 : .0);
        r.point = g.hands.point(who);
        r.h = g.city.world.elevation(r.point);
        auto f = g.hands.facing(who);
        r.yaw = std::atan2(f.x, f.y);
        r.glance = .048 * std::sin(1.42 * r.clock);
        r.gait = p.worker && g.hands.moving ? .8 : .0;
        r.stride = (g.hands.returning() ? -1. : 1.) * g.hands.distance * 4.17;
        p.hail = p.worker ? g.hands.wave() : 0.;
        passengers.push_back(p);
    }
const int firstTheatre = firstSeat + int(passengers.size());
const auto venue = HanStage::local(s.player());
if (outdoors && !g.night.active() && !g.garden.inside() && !g.room.inside() &&
    !g.theatre.taped() && !g.theatre.through() && !g.theatre.camera() &&
    std::abs(venue.x) < 102. && std::abs(venue.y) < 102.)
    TheatreCrew::gather(passengers, g.theatre, g.expressionTime, s.player());
for (int index = listening ? -8 : source ? -7 : firstLocal;
     index < firstSeat + int(passengers.size()); ++index)
{
    const auto* riding = index >= firstSeat ? &passengers[index - firstSeat] : nullptr;
    const bool operating = riding && riding->operating;
    const bool nurse = riding && riding->nurse, worker = riding && riding->worker;
    const int guest = index - firstTheatre;
    const bool crewLine = g.theatre.speaking() && guest == (g.theatre.who == FlightStory::Hani ? 0 : 1);
    if (index == -4 && g.theatre.open())
        continue;
    const bool clinicMember = index >= firstClinic && index < firstTheatre;
    const bool clinicLine = clinicMember && g.hands.speaking() && (g.hands.target == HandStory::Suan ? nurse : worker);
    if (index == -4 && g.hands.open())
        continue;
    const bool nightLine = g.night.speaking() && (g.night.passenger ? worker : nurse);
    if (index == -4 && g.night.open() && (g.night.aboard() || !shadow))
        continue;
    bool mother = index == -8;
    bool informant = index == -7;
    bool sitting = mother || (index == -4 && atBench);
    if (!mother && !informant && index < firstLocal)
        continue;
    if ((radio && index != -3) || (train && index >= 0) || (gallery && index >= (g.show.policy ? 0 : -4)))
        break;
    if ((gallery || train) && index == -4)
        continue;
    bool seated = (riding && riding->sit > 0.) || sitting || dining || (train && index >= -3);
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
    if (commuter && !riding && g.album.page == Album::Lens)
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
    const bool dinnerLine = witness && !visitor && g.supper.conversation();
    if (dinnerLine)
    {
        turnTime = g.supper.clock;
        speaking = turnTime < 3.15;
    }
    bool greeted =
        !radio && !gallery && !train && witness && !seated && !strolling && g.welcome.id == district;
    bool closeUp = informant ? (g.source.open() || (mixer && g.soundings.face()))
                             : witness && (dinnerLine || selecting || pair || g.album.page == Album::Lens ||
                                           g.visits.open() || g.studioConversation());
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
    if (g.supper.open() && (!dining || !witness))
        continue;
    if (sitting)
    {
        fixed.point = Soundings::hip(mother);
        fixed.seed = mother ? Soundings::listenerSeed : Encounters::walkerSeed;
        fixed.h = g.city.world.elevation(Soundings::dais) + .56 - .946 * Encounters::scale(fixed.seed);
        fixed.yaw = 2.617993878 + (mother ? .082 : -.082);
        fixed.clock = g.expressionTime + (mother ? 1.34 : .0);
        turnTime = g.interviewAge;
        speaking = mother && g.soundings.motherSpeaks() && turnTime < 3.15;
    }
    else if (informant)
    {
        fixed.point = sourcePoint;
        if ((fixed.point - s.player()).length() > 111.)
            continue;
        fixed.h = g.city.world.elevation(fixed.point);
        fixed.seed = source->seed();
        fixed.clock = g.expressionTime + source->person;
        Pos dir = s.player() - sourcePoint;
        if (mixer)
        {
            if (closeUp || dir.length() <= .1 || dir.length() > 4.)
                dir = Soundings::gaze;
        }
        else if (dir.length() <= .1 || (!Testimony::assigned(g.dispatch) && !closeUp))
            dir = SeoulCast::FieldContact::facing(sourceId);
        fixed.yaw = std::atan2(dir.x, dir.y);
        speaking = closeUp;
        turnTime = g.interviewAge;
    }
    else if (radio)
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
        if (s.driving || (!glazing.drawing && !posing && (!shadow || portraitDepth) &&
                          (g.source.open() || g.soundings.open() || g.home.open() || g.shelter.open() || g.visits.open() ||
                           g.studioConversation() || g.request.phase == Request::Offer || g.relay.modal() ||
                           (g.lens.open() || (!fitting && !g.flying && g.atEyeLevel())))))
            continue;
        fixed.point = s.walker;
        fixed.h = s.walkerZ;
        fixed.yaw = g.view == 2 && !g.lens.open() && !g.flying && s.walkSpeed < .01 ? g.look : s.heading;
        fixed.seed = Encounters::walkerSeed;
        fixed.clock = g.time;
        fixed.gait = std::min(1., s.walkSpeed / 2.42);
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
            // expressionTime is continuous when the cooking cursor returns to zero.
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
    const auto* path = index >= firstPath && !riding ? &g.footTraffic.paths[index - firstPath] : nullptr;
    const auto& r = riding ? riding->rider : index < 0 ? fixed : path ? path->walker
                                     : commuter ? g.crossing[index - residents] : g.street.people[index];
    if (index >= 0 && listening && (r.point - Soundings::hip(true)).length() < (atBench ? 3.6 : .94))
        continue;
    if (source && !informant && !self && !mother && (r.point - sourcePoint).length() <
        (g.source.open() || g.soundings.face() ? 3.55 : .9))
        continue;
    if (!riding && index >= 0 && g.night.open())
    {
        if (!g.night.aboard() && (r.point - g.night.origin).length() < 1.5)
            continue;
        if (g.night.workerWaiting() && (r.point - NightRide::meeting()).length() < 1.16)
            continue;
    }
    if (clinicCast && !riding && index >= 0 &&
        ((r.point - g.hands.point(HandStory::Cha)).length() < (g.hands.street() ? 3.15 : 1.06) ||
         (r.point - g.hands.point(HandStory::Suan)).length() < 1.06))
        continue;
    if (commuter && !riding)
    {
        if (radio || train || gallery || (r.point - s.player()).length() < .65 ||
            (g.walkingFree() && (r.point - s.walker).length() < .76))
            continue;
        if (index < firstPath && std::any_of(g.footTraffic.paths.begin(), g.footTraffic.paths.end(),
                                            [&](const auto& p) { return (r.point - p.walker.point).length() < .86; }))
            continue;
    }
    if (index >= 0 && local >= DistrictStart && !train && !gallery && !radio && g.walkingFree() &&
        Hotteok::contains(local, r.point))
        continue;
    if (localSun && !streetSun.includes(at(r.point, r.h + 1.), 1.65))
        continue;
    if (portraitDepth && !subjectLight.includes(at(r.point, r.h + 1.)))
        continue;
    V offset = at(r.point, r.h) - g.camera.eye;
    double dist = std::sqrt(offset.dot(offset));
    if ((g.relay.modal() || g.request.phase == Request::Offer) &&
        ((g.relay.modal() && !g.relay.returning()) || index < 0 || r.seed != g.relay.giver.seed) &&
        dist < 3.1)
        continue;
    if (posing && index >= 0 && dist < 3.6)
        continue;
    if (glazing.drawing && (dist > 27. || !g.camera.visible(at(r.point, r.h + 1.), 1.63)))
        continue;
    if (dist > 108 || dist < .55 || (!shadow && offset.dot(g.camera.front) < -2.))
        continue;
    // A pedestrian between the follow camera and the player can fill the screen.
    if (!g.night.open() && !glazing.drawing && !posing && !radio && !gallery && !train && !shadow && !self && !s.driving &&
        !g.flying && !g.atEyeLevel() && !g.paused)
    {
        auto relative = r.point - s.walker;
        if (Flow::dot(relative, forward(g.look)) < -.15 && dist < 3.45 &&
            std::abs(offset.dot(g.camera.across)) < 1.2)
            continue;
    }
    if (!posing && !radio && !gallery && !train && !dining && !self && !(informant && closeUp) &&
        std::abs(r.h - s.carZ) < 2.5)
    {
        auto delta = r.point - s.car;
        Pos along = forward(s.yaw);
        if (std::abs(delta.x * along.x + delta.y * along.y) < 2.6 &&
            std::abs(delta.y * along.x - delta.x * along.y) < 1.35)
            continue;
    }
    V jacket = guest == 0 ? V{.078, .293, .294} : guest == 1 ? V{.476, .114, .066}
                : worker ? V{.705,.119,.016} : nurse ? wardrobe[NightRide::nurse % 12]
                : mother ? V{.273,.068,.051}
                : informant ? Portraits::linear(source->dye)
                : commuter ? Portraits::linear(SeoulCast::streetColor(r.seed))
                : self      ? (look[Mirror::Jacket] ? pigment(Mirror::Jacket) : coat[outfit])
                              : witness ? wardrobe[district % 12]
                              : train   ? wardrobe[(district + role * 4 + 1) % 12]
                              : index < 0 && !radio ? (role == Shelter::Host ? wardrobe[4] : wardrobe[1])
                                                    : wardrobe[(r.seed >> 7) % 12];
    int weave = self && outfit == Workshop::Quilt ? (recycled ? 2 : 1) : 0;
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
        scene.set("weave", weave);
        scene.set("coatTint", jacket);
        scene.set("trimTint", wardrobe[(r.seed >> 12) % 12]);
    }
    bool slim = (r.seed & 1), rain = !riding && !posing && !radio && !gallery && !train && !dining && g.weather == 2;
    double size = Encounters::scale(r.seed);
    bool talking = (radio || gallery || train) ? false
                   : index < 0 ? !self && ((witness ? (dinnerLine || g.visits.open() || g.studioConversation())
                                                    : g.shelter.speaker == role) ||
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
        auto away = g.relay.origin - r.point;
        if (away.length() < .01)
            away = g.relay.giver.axis;
        yaw = std::atan2(away.x, away.y);
    }
    const int identity = mother ? 0 : informant ? (source->person == SeoulCast::Robot ? Request::courier :
                                       source->alloy() ? Request::technician : 0) : Request::identity(r.seed);
    bool bot = !commuter && identity == Request::courier;
    bool attendant = bot && !train && !gallery && !radio && index == -2;
    bool scanning = bot && (informant ? closeUp : attendant ? g.shelter.speaker == Shelter::Robot
                                      : (g.request.phase == Request::Offer || (g.relay.modal() && g.relay.returning())) &&
                                            r.seed == g.relay.giver.seed);
    bool client = (radio || (index >= 0 && !commuter)) && !bot && dist < 28.;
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
    if (nightLine || clinicLine || crewLine)
    {
        turnTime = crewLine ? g.theatre.voiceTime() : clinicLine ? g.hands.age : g.night.age;
        speaking = turnTime < 4.65 && !(crewLine && g.theatre.inspecting() && !g.theatre.isolated);
    }
    if (!shadow && index >= 0 && !g.camera.visible(at(r.point, r.h + 1.), 1.63))
        continue;
    if (attendant && !shadow)
        scene.set("attendant", 1);
    bool detailed = !bot && (mother || informant || witness || self || client || hostFace || dist < 36.);
    const unsigned person = nurse ? unsigned(NightRide::nurse) : mother ? unsigned(Soundings::listener) : informant ? source->person : witness ? unsigned(district)
                        : hostFace ? SeoulCast::Shelter + (role == Shelter::Host ? 0u : 1u)
                        : self ? SeoulCast::Player + look[Mirror::Cut]
                        : riding ? SeoulCast::Commuter + riding->id % SeoulCast::CommuterCount
                        : path ? path->person
                        : commuter ? SeoulCast::Commuter + (unsigned(index - residents) * 7 + 4) % SeoulCast::CommuterCount
                        : SeoulCast::Client + identity;
    if (clinicCast && !clinicMember && commuter && person == SeoulCast::Commuter + NightCrew::cleanerID)
        continue;
    if (listening && commuter && person == Soundings::listener && dist < 35.)
        continue;
    const unsigned style = SeoulCast::outfitFor(person, self ? outfit : 0);
    const double cadence = commuter && !path ? 4.17 : index >= 0 ? 5.14 : greeted ? 4.35 : 2.85;
    const double speed = self || visitor ? s.walkSpeed : path ? 1.06 + .06 * (r.seed % 11) : 1.44;
    double cushion = riding && seated ? Riverline::bench + (1. - riding->sit) * (.946 * size - Riverline::bench) :
                      sitting ? .56 : seated ? (train ? .525 : .565) : 0.;
    auto walk = SeoulCast::Motion::sample(r.stride, r.gait, speed, cadence, size, r.clock,
                                           style, cushion);
    if (operating)
        Riverline::steer(walk, size, style & 1);
    bool bag = commuter && !riding && detailed && SeoulCast::Market::carrying(person);
    // Keep hands free for crossing pedestrians and for the market tote.
    const auto phone = path && detailed
                           ? SeoulCast::Handset::Gesture::sample(person, r.seed, r.clock, r.stride, r.gait)
                           : SeoulCast::Handset::Gesture{};
    if (index >= 0 && !riding && !bot && !closeClient)
        walk.commute(r.seed, r.clock, r.stride, bag);
    phone.pose(walk);
    if (!bot && (!riding || clinicMember || guest >= 0) && !seated && !fitting && !radio && !gallery && !train && !g.room.inside() &&
        !g.garden.inside() && !posing && dist < 24.)
        walk.plant(SeoulCast::footing(g.city.world, walk, r.point, r.h, yaw, size, dist));
    bool subject = posing && (self || visitor);
    bool interview = !bot && !pair && !subject && !strolling && (!seated || dinnerLine || selecting) &&
                     !guitarist &&
                     (dinnerLine || selecting || (informant && closeUp) ||
                      (witness && (g.visits.open() || g.studioConversation())) ||
                      (hostFace && g.shelter.open() && g.shelter.speaker == role) || (closeClient && !radio));
    if (mother)
        interview = g.soundings.motherSpeaks();
    if (nightLine || clinicLine || crewLine)
        interview = true;
    const double lineAge = crewLine ? g.theatre.voiceTime()
                           : clinicLine ? g.hands.age
                           : nightLine ? g.night.age
                           : selecting     ? r.clock
                           : dinnerLine  ? g.supper.clock
                           : closeClient ? g.relay.age
                                         : g.interviewAge;
    SeoulCast::Speech::Pose delivery;
    if (interview && !selecting)
        delivery = SeoulCast::Speech::sample(Performance::line(g), lineAge, r.seed);
    SeoulCast::Acting::Hands hands;
    hands.palm[0].phone = phone;
    for (auto& palm : hands.palm)
        palm.curl = .17 + .61 * walk.running;
    if (dining && witness && detailed)
        SeoulCast::Acting::dine(walk, hands, person, r.clock, delivery.cue);
    if (sitting)
    {
        // Match the two palm positions on the shared strip without
        // interpenetrating. The free hand folds over the outside knee.
        int finger = int(mother);
        int freeSide = 1 - finger;
        auto& song = g.soundings;
        double step = atBench ? song.age : g.time;
        double t = step - std::floor(step);
        bool hit = atBench ? song.beat(mother) : (Soundings::greeting & (1 << int(std::fmod(step,7.))));
        double tap = hit ? std::exp(-110. * (t - .135) * (t - .135)) : .0;
        PalmRest::reach(walk, mother, tap);
        // The platform rests on a sloping pavement. Plant each foot at
        // its own height while keeping the pelvis fixed to the seat.
        for (int i = 0; i < 2; ++i)
        {
            auto& l = walk.leg[i];
            auto foot = r.point + forward(yaw) * (l.reach * size) + right(yaw) * ((i ? .092 : -.092) * size);
            double pavement = g.city.world.elevation(foot) - (r.h - .56 + .946 * size);
            l.ankle = SeoulCast::Motion::sole(0., style & 1) + pavement / size;
            SeoulCast::Motion::solve(l, .56 / size);
        }
        hands.palm[finger].twist = mother ? -1.24 : 1.24;
        hands.palm[finger].pitch = -.048 - tap * .065;
        hands.palm[finger].curl = .074 + tap * .086;
        hands.palm[freeSide].curl = .16;
    }
    const bool relaxed = detailed && !bot && !self && !pair && !seated && !subject && !strolling && !radio &&
                         !guitarist && !train && !gallery && !bag;
    if (relaxed && (interview || index < 0))
    {
        SeoulCast::Acting::stand(walk, person, r.clock, interview ? 1. : std::clamp((6. - dist) / 4., 0., 1.));
        if (interview)
            SeoulCast::Acting::tell(walk, hands, person, delivery.cue, rain);
    }
    auto root = Mat::model(r.point, r.h + walk.height * size, yaw, riding ? riding->pitch : 0.) *
                Mat::axes({size, 0, 0}, {0, size, 0}, {0, 0, size});
    const bool augmented = self ? look[Mirror::Arm] == 0 : worker || (!commuter && identity == Request::technician);
    Outfits::Matrices poseMatrices{};
    int hiddenHands = augmented ? 4 : 0;
    double grip[] = {hands.palm[0].curl, hands.palm[1].curl};
    auto joint = [&](std::string part, const Mat& parent, V origin, double angle, double swivel = 0.,
                     double spread = 0.) {
        if (bot && part.starts_with("Body"))
            part = "Body";
        if (bot && part.starts_with("Head"))
            part = "Head";
        if (bot || (!detailed && augmented && part == "HandL"))
            part = "Bot" + part;
        auto name = "Local" + part;
        V pivot = models.at(name).pivot;
        if (detailed && part.starts_with("Head"))
            pivot.z = SeoulCast::headPivot.z;
        double c = std::cos(swivel), sn = std::sin(swivel);
        Mat m = parent * Mat::axes({c, sn, 0}, {-sn, c, 0}, Up, pivot - origin) * Mat::rotate(angle);
        if (spread)
        {
            double a = std::cos(spread), b = std::sin(spread);
            m = m * Mat::axes({1., 0., 0.}, {0., a, b}, {0., -b, a});
        }
        if (!detailed)
            draw(name, m);
        return m;
    };
    // Match the canopy actually carried by this character. The same
    // exclusion is used below when attaching it to the right hand.
    const bool sheltered = role == Shelter::Guest && g.shelter.ending >= 2;
    const bool canopy = !pair && !seated && !self && !sheltered && !bot && rain && !guitarist;
    const auto damp = SeoulCast::Rainwear::Rain::sample(
        rain && !sheltered && !shadow && !seated && !fitting && !g.room.inside() && !g.garden.inside() &&
            dist < 32.,
        canopy, style & 1, walk, r.seed, yaw, self ? s.walkSpeed : speed * r.gait, g.expressionTime);
    auto gearLayer = [&](const std::string& item, const Mat& transform) {
        if (damp.head.x > 0.f)
            scene.set("bagRain", V{.5 * (damp.coat.x + damp.coat.y), damp.head.y, damp.head.z});
        draw(item, transform);
        if (damp.head.x > 0.f)
            scene.set("bagRain", V{});
    };
    V waist = models.at("LocalBody0").pivot;
    bool carrying = self && !sitting && !outfit && g.post.bag;
    Mat torso =
        joint((self || (witness && strolling)) ? "Shell"
              : slim                           ? "Body1"
                                               : "Body0",
              root, {}, walk.lean, walk.twist, walk.roll);
    if (detailed)
    {
        poseMatrices[0] = root;
        poseMatrices[1] = Outfits::skinMatrix(torso, 1);
    }
    if (bot)
    {
        draw(attendant ? "LocalBotID03" : "LocalBotID07", torso);
        if (!attendant)
            draw("LocalBotCargo", torso);
    }
    double rhythm = 6.283185307 * (g.gig.open() ? g.gig.time : g.time) / Busking::beat;
    if (guitarist)
        draw("LocalGuitar",
             torso * Mat::axes({0, -.964, .266}, {0, -.266, -.964}, {1, 0, 0}, {.214, .083, .092}));
    if ((self && !sitting && !outfit && !carrying) ||
        ((commuter || informant) && !riding && detailed && SeoulCast::serviceFor(person) == SeoulCast::Kit::Pack))
        gearLayer("LocalCityPack", torso);
    if (self && !sitting && !outfit && !carrying && !g.relay.active())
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
        // Keep the attachment visible without covering both rows of route pins.
        constexpr double scale = .64;
        Mat hinge = Mat::axes({scale, 0, 0}, V{0, c, sway} * scale, V{0, -sway, c} * scale, hook);
        draw("LocalCharm" + std::to_string(look[Mirror::Charm]), torso * hinge);
    }
    if (carrying)
    {
        gearLayer("LocalPostBag", torso);
        for (int i = 0; i < Post::count; ++i)
            if (g.post.progress[i] >= Post::settled)
                draw("LocalPin" + std::to_string(i), torso);
    }
    if (self && !sitting && outfit)
    {
        gearLayer("LocalGear" + std::to_string(outfit), torso);
        if (outfit == Workshop::Quilt && buttons)
            draw("LocalButtons", torso);
    }
    double wave = worker ? riding->hail : 0.;
    if ((greeted || self) && g.welcome.state == Welcome::Waving && !closeUp && !fitting)
    {
        double t = g.welcome.age - (self ? 0. : .14);
        wave = std::clamp(std::min(t, .94 - t) * 4.2, 0., 1.);
    }
    // The head turns before the shoulders settle. Settle an inch to one
    // side of the lens and keep the eyes on the listener through the nod.
    // The reflected performance still addresses the real listener.
    V listener = glazing.drawing ? glazing.observer : g.camera.eye;
    // Break eye contact to watch the spring return. Reacquire the
    // listener when the question comes, well before the arm comes down.
    double watch = worker && clinicMember ? g.hands.demonstration() *
                       RiverStops::ease((3.41 - g.hands.age) / .923) : 0.;
    if (watch > 0.)
    {
        Pos palm = r.point + (forward(yaw) * .347 - right(yaw) * .324) * size;
        listener = listener + (at(palm, r.h + 1.461 * size) - listener) * watch;
    }
    double gazeYaw = 0, nod = 0, tilt = walk.counterRoll;
    if (interview)
    {
        double aim = std::atan2(listener.x - r.point.x, -listener.y - r.point.y);
        double toLens = std::remainder(aim - yaw, 6.28318530718);
        double beat = lineAge;
        double side = person % 2 ? -.014 : .014;
        double ease = std::exp(-beat * 2.4);
        gazeYaw = toLens * (.46 - .22 * ease) + .042 * std::sin(1.731 * r.clock) - .6 * walk.twist;
        nod = -.023 + .021 * std::sin(1.82 * r.clock) - .051 * ease +
              (delivery.duration ? delivery.nod + .012 * delivery.jaw
                                 : speaking ? .033 * std::sin(beat * 5.28) + .013 * std::sin(beat * 9.) : 0.);
        if (nightLine || clinicLine || crewLine)
            gazeYaw += std::clamp(toLens * .256, -.235, .235);
        gazeYaw -= .026 * delivery.glance;
        nod -= watch * .173;
        tilt += side * 2.7 + .018 * std::sin(r.clock * 1.037 + .33);
    }
    if (crewLine && g.theatre.inspecting())
    {
        // Look through the bridge of the visor towards the real light
        // bank. The eyes lead a small turn as the recording travels.
        const auto& q = g.theatre;
        double travel = (q.scan.cursor - 6.31) * .045;
        listener = at(r.point + HanStage::out * 19. + HanStage::along * (travel * 24.), r.h + 6.36);
        gazeYaw = travel * .38 - walk.twist + .015 * std::sin(r.clock * 1.37);
        nod = .215 + .013 * std::sin(1.61 * r.clock);
        tilt *= .55;
    }
    if (scanning)
    {
        // Reacquire the listener after reading the badge. Short holds
        // between movements make a scan distinct from a human head turn.
        double beat = (informant || attendant) ? g.interviewAge : g.relay.age;
        double ease = std::exp(-beat * 3.4);
        auto step = [](double x) { return std::clamp(4. * std::sin(x), -1., 1.); };
        double aim = std::atan2(listener.x - r.point.x, -listener.y - r.point.y);
        gazeYaw = .43 * std::remainder(aim - yaw, 6.28318530718) - walk.twist +
                  .038 * step(1.14 * beat + .95) - .26 * ease;
        nod = -.038 - .15 * ease + .018 * step(1.49 * beat + .06);
    }
    if (mother && interview)
        gazeYaw += .39 + .105 * std::sin(1.63 * r.clock);
    const double neckPitch = guest >= 2 && guest < 8 ? .251 + .052 * std::sin(.815 * r.clock)
                            : sitting && !interview ? -.17 + .065 * std::sin(1.86 * r.clock)
                            : interview || scanning ? nod
                            : guitarist  ? -.07 + .062 * std::cos(rhythm) - .17 * wave
                            : speaking   ? .046 * std::sin(turnTime * 5.)
                                         : walk.headPitch;
    const double neckYaw = sitting && !interview ? (mother ? 1. : -1.) *
                               ((atBench ? .34 : .076) + .097 * std::sin(.75 * r.clock))
                           : interview || scanning ? gazeYaw
                           : subject             ? (self ? -.128 : .128)
                           : pair                ? r.glance
                           : witness && (g.visits.open() || g.studioConversation())
                               ? (district % 2 ? -.088 : .088) + .032 * std::sin(r.clock * 1.42)
                           : (talking || closeClient) ? 0.
                                                      : phone.yaw(r.glance - .6 * walk.twist);
    Mat passLight{}, mobile{};
    if (phone.active)
    {
        // Derive the lamp from the same palm and elbow as the glass.
        // Share its camera-relative transform with the face and clothes.
        const bool narrow = (style & 1) != 0;
        const auto pivot = clothes.art.hands[narrow].pivot[0][0];
        const auto grasp = SeoulCast::compose(phone.wristPose(pivot), SeoulCast::Handset::device(narrow));
        const auto mount = SeoulCast::compose(SeoulCast::Handset::arm(walk), grasp);
        auto vec = [](SeoulCast::Point p) { return V{p.x, p.y, p.z}; };
        mobile = poseMatrices[1] *
                 Mat::axes(vec(mount.axisX), vec(mount.axisY), vec(mount.axisZ), vec(mount.offset));
        passLight = mobile;
        passLight.v[3] -= float(g.camera.eye.x);
        passLight.v[7] -= float(g.camera.eye.y);
        passLight.v[11] -= float(g.camera.eye.z);
        passLight.v[15] = float(.04 + .96 * phone.lift);
    }
    using SeoulCast::Kit;
    Kit gear = (informant || witness || hostFace || client || commuter) ? SeoulCast::serviceFor(person) : Kit::None;
    if (witness && strolling && district == Workshop::hiker)
        gear = Kit::None;
    if (self)
        gear = carrying || outfit == Workshop::Quilt ? Kit::Sling
             : outfit == Workshop::Guide ? Kit::Guide : Kit::Pack;
    if (sitting || riding)
        gear = guest == 0 ? Kit::Guide : guest == 1 || nurse ? Kit::Pass : Kit::None;
    Mat head = joint(slim ? "Head1" : (r.seed & 4) ? "Head2" : "Head0", torso, waist,
                     neckPitch, neckYaw, tilt);
    if (detailed)
    {
        bool pose = subject || g.album.page == Album::Lens;
        bool smile = pose || (radio && g.fm.page == Airwave::Encore) ||
                     (closeClient && g.relay.page == Relay::Result) || greeted || seated || visitor || pair;
        double age = radio ? g.fm.age : closeClient ? g.relay.age : r.clock;
        auto mood = SeoulCast::Expression::sample(age, r.seed, pose, smile,
                                                    speaking && !delivery.duration ? turnTime : -1.);
        mood.hair = SeoulCast::HairMotion::sample(age, r.seed, r.stride, r.gait, speed, cadence, rain,
                                                  interview ? nod : walk.headPitch, tilt);
        if (delivery.duration)
        {
            mood.speak(delivery);
            Performance::direction(g).play(mood, person, lineAge, delivery);
        }
        else if (!self && !pose && !pair)
            SeoulCast::Acting::idleFace(mood, person, age, rain, smile ? 1. : 0.);

        if (selecting)
            Performance::remember(mood, g, person, age);
        if (index >= 0 && !interview)
        {
            phone.attend(mood, r.glance, walk.headPitch, dist / size);
        }
        if (sitting)
        {
            double close = atBench ? (mother && interview ? .31 : .19) : .025;
            mood.attend((mother ? 1. : -1.) * close, atBench && interview ? .015 : -.132);
        }
        else if (interview)
        {
            auto local = [&](int col) { return V{head.v[col], head.v[col + 4], head.v[col + 8]}; };
            V toEye = listener - local(3) - local(0) * .075 - local(2) * .035;
            double depth = std::max(.06, toEye.dot(local(0)));
            double horizontal = std::atan2(toEye.dot(local(1)), depth);
            double vertical = std::atan2(toEye.dot(local(2)), depth);
            mood.attend(.57 * horizontal, vertical + .007);
            mood.focus(std::sqrt(toEye.dot(toEye)) / size, horizontal);
        }
        SeoulCast::bindCollar(mood, neckPitch, neckYaw, tilt);
        cast.draw(shader, head, person, mood,
                  (!shadow || portraitDepth) && (dist < 5.5 || closeUp || closeClient || pose || fitting),
                  shadow, self, pigment(Mirror::Skin), pigment(Mirror::Hair),
                  clothes.collar(cast.art.cast[person].look.cut, style, gear, person), Portraits::Pass::All,
                  passLight, damp);
    }
    using SeoulCast::Prop;
    if (mother || self || client || hostFace || witness || (informant && !bot) || (commuter && detailed))
    {
        constexpr Prop fittings[] = {Prop::None, Prop::Round, Prop::Lens, Prop::Phones};
        Prop accessory = self ? fittings[look[Mirror::Accessory]] : SeoulCast::headgear(person);
        if (guest == 1 && detailed)
        {
            crewFrame = head * cast.headgearFit(person, Prop::Lens);
            hasGlasses = true;
        }
        const auto mount = [&] { return head * cast.headgearFit(person, accessory); };
        switch (accessory)
        {
        case Prop::Round:
            glasses("LocalRound", mount());
            break;
        case Prop::Lens:
            glasses("LocalLens", mount());
            break;
        case Prop::Specs:
            glasses("LocalSpecs", mount());
            break;
        case Prop::Phones:
            draw("LocalPhones", mount());
            break;
        case Prop::Helmet:
            draw("LocalHelmet", head);
            break;
        case Prop::SlimHelmet:
            draw("LocalSlimHelmet", head);
            break;
        default:
            break;
        }
    }
    if (witness && strolling && !bot)
        draw("LocalMeter", torso);
    if (witness && district == Workshop::hiker && !strolling)
        gearLayer("LocalGear1", torso);
    // The player's fitted pack, route pins and postal bag are handled above.
    // Residents use the same torso sockets when wearing the matching straps.
    if (detailed && !self)
    {
        if (gear == Kit::Sling)
            gearLayer("LocalGear3", torso);
        if (gear == Kit::Guide)
            gearLayer("LocalGear2", torso);
    }
    for (std::string side : {"L", "R"})
    {
        const int limb = side == "L" ? 0 : 1;
        unsigned first = limb == 0 ? 2 : 7;
        const auto& leg = walk.leg[limb];
        Mat hip = joint("Hip" + side, root, {}, leg.hip);
        Mat knee = joint("Knee" + side, hip, models.at("LocalHip" + side).pivot, leg.knee);
        Mat boot = joint("Boot" + side, knee, models.at("LocalKnee" + side).pivot, leg.boot, 0., leg.bank);
        if (detailed)
        {
            poseMatrices[first] = Outfits::skinMatrix(hip, first);
            poseMatrices[first+1] = Outfits::skinMatrix(knee, first+1);
            poseMatrices[first+2] = Outfits::skinMatrix(boot, first+2);
        }
        if (!shadow && !glazing.drawing && !fitting && !radio && !gallery && !train && !seated && dist < 44.)
        {
            V axis = at(forward(yaw));
            V p{boot.v[3], boot.v[7], r.h + leg.ground * size};
            markContact(p - g.camera.eye, axis, std::tan(leg.grade), std::tan(leg.bank), size, dist, &leg);
            if (!limb)
            {
                const auto& other = walk.leg[1];
                double grade = .5 * (std::tan(leg.grade) + std::tan(other.grade));
                double bank = .5 * (std::tan(leg.bank) + std::tan(other.bank));
                double floor = .5 * (leg.ground + other.ground - (leg.reach + other.reach) * grade);
                markContact(at(r.point, r.h + floor * size) - g.camera.eye, axis, grade, bank, size, dist);
            }
            if (rain && !bot && !g.room.inside() && !g.garden.inside() && dist < 11.)
            {
                uint64_t kind = informant ? 9 : index < 0 ? unsigned(-index) : commuter ? 7 : 8;
                showers.puddles.step((kind << 32) | r.seed, limb, p + Up * .025, axis, r.stride, walk.move,
                                     walk.running);
            }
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
            auto bone = [&](unsigned jointId, V a, V b) {
                auto z = (a - b).norm(), y = z.cross({1, 0, 0}).norm();
                Mat m = root * Mat::axes(y.cross(z), y, z, a);
                poseMatrices[jointId] = Outfits::skinMatrix(m, jointId);
                return m;
            };
            bone(first+3, shoulder, elbow);
            bone(first+4, elbow, wrist);
            hiddenHands |= side == "L" ? 1 : 2;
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
            auto bone = [&](unsigned jointId, V a, V b) {
                V z = (a-b).norm(), y = z.cross({1,0,0}).norm();
                Mat m = torso * Mat::axes(y.cross(z), y, z, a);
                poseMatrices[jointId] = Outfits::skinMatrix(m, jointId);
                return m;
            };
            bone(first+3, shoulder, elbow);
            bone(first+4, elbow, palm);
            grip[limb] = fret ? .91 : .37;
            continue;
        }
        bool holding = canopy && side == "R";
        bool leftWave = worker || (rain && witness);
        double lift = (side == "L") == leftWave ? wave : 0.;
        double swivel = (leftWave ? -1. : 1.) * lift * (.76 + .16 * std::sin((worker ? r.clock : g.welcome.age) * 17.));
        const bool displayHand = worker && clinicMember && side == "L";
        const double pressure = displayHand ? g.hands.showCuff() : 0.;
        const double example = displayHand ? g.hands.demonstration() : 0.;
        const double present = pressure + example;
        if (present > 0.)
        {
            swivel = (-.32 + .042 * std::sin(2.2 * r.clock)) * lift;
            hands.palm[limb].twist = lift * (.842 - .214 * std::cos(1.7 * r.clock) - .715 * example);
            hands.palm[limb].pitch = -.137 * lift;
        }
        if (radio && !bot && side == "R" && speaking)
            lift = .46 * std::pow(std::sin(turnTime * .997), 2) * (.86 + .14 * std::cos(turnTime * 8.));
        bool passenger = (riding && seated && !operating) || (train && seated);
        double rest = passenger ? .16 : holding ? SeoulCast::Rainwear::Shoulder : walk.shoulder(limb);
        double raise = rest + (1.28 - rest) * lift;
        double bend = walk.elbow(limb) + lift * 1.64;
        raise += present * (.998 - .101 * example - raise);
        bend += present * (2.079 + .21 * example + .034 * std::cos(1.84 * r.clock) - bend);
        Mat arm = joint("Arm" + side, torso, waist, raise, swivel,
                        holding ? 0. : walk.spread[limb] * (1. - present));
        Mat hand = joint("Hand" + side, arm, models.at("LocalArm" + side).pivot,
                         passenger ? 1.24
                         : holding       ? SeoulCast::Rainwear::Elbow
                                         : bend,
                         passenger ? (limb ? -.336 : .336)
                         : holding       ? 0.
                                         : walk.inward[limb] * (1. - lift) + .208 * example);
        if (detailed)
        {
            poseMatrices[first+3] = Outfits::skinMatrix(arm, first+3);
            poseMatrices[first+4] = Outfits::skinMatrix(hand, first+4);
        }
        hands.palm[limb].holding = operating || holding || (bag && limb == 0);
        grip[limb] = hands.palm[limb].holding ? 1. : passenger ? .08 : grip[limb] * (1. - lift);
        if (pressure > 0.)
            grip[limb] += pressure * (.12 + .756 * g.hands.squeeze() - grip[limb]);
        if (example > 0.)
            grip[limb] += example * (.036 + .837 * g.hands.recoil() - grip[limb]);
        if (phone.active && limb == 0)
        {
            if (!shadow)
            {
                scene.set("phoneTint", Portraits::linear(SeoulCast::Handset::finish(person)));
                scene.set("transit",
                          V{phone.brightness(), phone.scroll, double(SeoulCast::Handset::route(person))});
            }
            draw("LocalHandset", mobile);
        }
        if (bag && limb == 0)
        {
            const auto mount = SeoulCast::Market::grip(style & 1);
            auto vec = [](SeoulCast::Point p) { return V{p.x, p.y, p.z}; };
            auto carry = Mat::axes(vec(mount.axisX), vec(mount.axisY), vec(mount.axisZ), vec(mount.offset));
            gearLayer(SeoulCast::Market::paper(person) ? "LocalCase" : "LocalMarketBag", hand * carry);
        }
        if (holding)
        {
            const auto mount = SeoulCast::Rainwear::grip(style & 1);
            auto vec = [](SeoulCast::Point p) { return V{p.x, p.y, p.z}; };
            Mat cover = hand * Mat::axes(vec(mount.axisX), vec(mount.axisY), vec(mount.axisZ),
                                         vec(mount.offset));
            if (!shadow)
            {
                scene.set("canopyTint", Portraits::linear(SeoulCast::Rainwear::dye(r.seed)));
                if (!glazing.drawing)
                    showers.shelter(cover, g.camera.eye);
            }
            draw("LocalCanopy", cover);
        }
    }
    if (detailed)
    {
        auto tone = self ? pigment(Mirror::Skin) : Portraits::linear(cast.art.cast[person].look.complexion);
        // -1 clinic pass, 1 work jacket, 2 Suan's alteration. The lamp
        // and pressure are separate: a closing hand isn't a bus request.
        V shiftKit{};
        if (nurse)
            shiftKit.x = -1.;
        if (worker)
        {
            shiftKit.x = g.night.policy == NightRide::Hand ? 2. : 1.;
            if (clinicMember)
            {
                shiftKit.y = g.hands.lamp();
                shiftKit.z = g.hands.squeeze() + g.hands.demonstration() * g.hands.recoil();
            }
            else if (g.night.pocketCall() && g.night.workerWaiting())
            {
                auto beat = std::fmod(r.clock, 2.4);
                auto pulse = [](double t) { return std::clamp(std::min(t * 14., (.28 - t) * 8.), 0., 1.); };
                shiftKit.z = pulse(beat) + pulse(beat - .55);
                shiftKit.y = beat < .35 ? HandStory::Wait : beat < .55 ? HandStory::Ready : HandStory::Received;
                grip[0] = .28 + .57 * shiftKit.z;
            }
        }
        clothes.draw(shader, style, poseMatrices, jacket, tone, weave, hiddenHands,
                     (!shadow || portraitDepth) && (dist < 5.5 || closeUp || closeClient || subject || fitting),
                     gear, grip[0], grip[1], person, hands, passLight, damp, shiftKit);
    }
    if (attendant && !shadow)
        scene.set("attendant", 0);
    if (self && !shadow)
        scene.set("avatar", 0);
    if ((subject || hostFace) && !shadow)
        scene.set("portraitLight", 0);
}
