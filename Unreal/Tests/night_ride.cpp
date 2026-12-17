// Native run with baked PC assets, a fresh XDG_DATA_HOME and a virtual SDL pad.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <sstream>
#include <set>

using B = NightRide;
using namespace Metro::RiverStops;

static void checkSound()
{
    auto tape = [](B::Page page, int block, double pan, bool mute = false) {
        NightAudio sound;
        B q;
        q.change(page);
        q.path.speed = page == B::Running ? 11. : 0.;
        std::vector<float> stereo(96000);
        for (int i = 0; i < 48000; i += block)
            sound.render(q, pan, true, mute, stereo.data() + 2 * i, std::min(block, 48000 - i));
        for (auto x : stereo)
            assert(std::isfinite(x) && std::abs(x) < .41);
        return stereo;
    };
    auto power = [](const auto& audio, int channel) {
        double sum = 0.;
        for (int i = channel; i < int(audio.size()); i += 2)
            sum += double(audio[i]) * audio[i];
        return std::sqrt(sum / 48000.);
    };
    for (auto page :
         {B::Board, B::Calling, B::Doors, B::Closing, B::Running, B::Check, B::Collect, B::Leaving, B::Arrive})
    {
        auto track = tape(page, 2400, .92);
        assert(power(track, 0) > .001 && power(track, 1) > .001);
        assert(track == tape(page, 823, .92));
        auto silent = tape(page, 532, .92, true);
        assert(power(silent, 0) == 0. && power(silent, 1) == 0.);
        if (page == B::Doors || page == B::Collect)
        {
            assert(power(track, 1) > power(track, 0) * 1.1);
            auto left = tape(page, 263, -.92);
            assert(power(left, 0) > power(left, 1) * 1.1);
        }
    }
    std::cout << "N42 audio, 9 pages, stereo perspective, mute and chunk continuity OK\n";
}

static void checkRoutes()
{
    int trips = 0, observed = 0;
    for (int service : {B::Hand, B::Express})
    {
        B q;
        for (const auto& s : stops)
        {
            std::set<int> possible;
            q.openAt(s.id, s.landing(), s.face(), .06);
            assert(q.page == B::Board && q.terminal() == s.terminal());
            if (s.terminal())
            {
                q.request();
                assert(q.page == B::Board);
                continue;
            }
            int count = std::abs(s.id - (s.sign() > 0 ? 3 : 4));
            int start = q.to;
            for (int i = 0; i < count; ++i)
            {
                assert((q.to - s.id) * s.sign() > 0 && q.to / 4 == s.id / 4);
                possible.insert(q.to);
                q.choose(1);
            }
            assert(int(possible.size()) == count && q.to == start);
            for (int target : possible)
            {
                q.openAt(s.id, s.landing(), s.face(), .06);
                for (int i = 0; i < count && q.to != target; ++i)
                    q.choose(-1);
                assert(q.to == target && !q.stamped(s.id, target));
                q.request();
                q.board();
                assert(q.page == B::Calling);
                bool fresh = q.investigating();
                bool inspection = false, stopped = false;
                double dt = (trips & 1) ? 1. / 23. : 1. / 91.;
                double speed = q.path.speed;
                for (int j = 0; j < 180. / dt && q.page != B::Arrive; ++j)
                {
                    q.advance(dt, {}, j * dt);
                    assert(q.door() >= 0. && q.door() <= 1. && std::abs(q.sway) < .28);
                    assert(std::abs(q.path.speed - speed) < 3.1 * dt + .091);
                    assert(!q.door() || q.path.speed == 0.);
                    speed = q.path.speed;
                    if (q.ready())
                        q.board();
                    if (q.page == B::Check)
                    {
                        inspection = true;
                        assert(fresh && q.monitor() == 8);
                        q.question();
                        assert(q.page == B::Check);
                        q.choose(1);
                        q.acknowledge();
                        q.question();
                        if (service == B::Express)
                            q.choose(1);
                        assert(q.confirm());
                        observed++;
                    }
                    if (q.page == B::Collect)
                        stopped = true;
                }
                assert(q.page == B::Arrive && q.path.t == stopLine(target) && inspection == fresh);
                assert(stopped == (q.holdsStory() && service == B::Hand));
                assert(q.arrive() == (fresh ? B::pay : 0) && q.arrive() == 0);
                assert(q.stamped(s.id, target));
                B loaded;
                loaded.restore(q.save());
                assert(loaded.save() == q.save() && !loaded.open());
                trips++;
            }
        }
        assert(std::popcount(q.trips) == 12 && q.policy == service && q.report == 2);
    }
    assert(trips == 24 && observed == 2);
    for (unsigned word : {0u, 0x8421u, 3u << 16, 0xffffffffu, 7u << 18, 1u << 21})
    {
        B load;
        load.restore(word);
        assert(!load.policy && !load.answered && !load.report && !(load.trips & 0x8421u));
    }
    std::cout << "N42 all 12 pairs in both stories, both directions, no cuts, full collection OK\n";
}
static void run(Session& app)
{
    auto& g = app.game;
    auto& q = g.night;
    g.read();
    // Never touch a pre-existing profile, even if this test was started by hand.
    if (g.save.empty() || fs::exists(g.save))
        throw std::runtime_error("An empty temporary profile is required");
    int id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                       SDL_CONTROLLER_BUTTON_MAX, 0);
    assert(id >= 0);
    app.pad.pad = SDL_GameControllerOpen(id);
    assert(app.pad.pad);
    auto press = [&](SDL_Keycode key) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = key;
        assert(SDL_PushEvent(&e) == 1);
        app.events();
    };
    auto pad = [&](int which) {
        SDL_Event e{};
        e.type = SDL_CONTROLLERBUTTONDOWN;
        e.cbutton.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
        e.cbutton.button = which;
        assert(SDL_PushEvent(&e) == 1);
        app.events();
    };
    auto walk = [&](Pos target) {
        for (int i = 0; i < 840 && (target - g.sim.walker).length() > .16; ++i)
        {
            auto d = target - g.sim.walker;
            g.tick({1., 0., std::atan2(d.x, d.y)}, 0., 1. / 60.);
            assert(g.city.world.clear(g.sim.walker, .18, true));
        }
        if ((target - g.sim.walker).length() > .18)
            std::cerr << "Stopped at " << g.sim.walker.x << " " << g.sim.walker.y << " heading for " << target.x
                      << " " << target.y << std::endl;
        assert((target - g.sim.walker).length() < .18);
    };
    auto draw = [&]() {
        g.tick({}, 0., .033);
        app.display();
        glFinish();
        assert(glGetError() == GL_NO_ERROR);
    };
    g.dispatch.balance = 37000;
    g.write();
    auto profile = [&]() {
        std::ifstream file(g.save);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    auto legacy = profile();
    auto advance = [&](double seconds) {
        for (int j = 0; j < int(std::round(seconds * 30)); ++j)
            g.tick({}, 0., 1. / 30.);
    };
    auto reach = [&](B::Page target) {
        for (int i = 0; i < 1800 && q.page != target; i++)
            g.tick({}, 0., 1. / 30.);
        if (q.page != target)
            std::cerr << "N42: expected phase " << target << " but saw " << q.page << " at " << q.path.t
                      << "\n";
        assert(q.page == target);
    };
    auto open = [&](int number) {
        auto& s = stops[number];
        assert(g.nightStop() == number);
        // No client may walk through a kiosk's interaction circle. In
        // Gangnam a technician used to give you a ticket instead of a job.
        for (const auto& client : g.street.people)
            for (int k = 0; k <= 4 * client.steps; ++k)
            {
                auto p = client.start + client.axis * (.25 * k);
                assert((p - s.kiosk()).length() >= callRadius + .8);
            }
        press(SDLK_e);
        assert(q.page == B::Board && q.origin.x == g.sim.walker.x && !g.walkingFree());
        assert(q.from == number);
        if (!s.terminal())
            assert(q.to != number);
    };
    auto go = [&]() {
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == B::Calling && q.visible.size());
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == B::Doors);
        press(SDLK_RETURN);
        assert(!q.aboard());
        advance(.9);
        assert(q.ready() && q.door() == 1.);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(q.page == B::Closing);
        reach(B::Running);
        assert(!q.door() && q.aboard());
    };
    for (int branch : {B::Hand, B::Express})
    {
        std::ofstream(g.save) << legacy;
        g.read();
        assert(!q.save() && !q.open() && g.dispatch.balance == 37000);
        g.write();
        assert(profile() == legacy);
        if (branch == B::Hand)
        {
            g.soundings.restore(7);
            g.soundings.restorePattern(179);
            g.recital.restore(23);
            g.journal.collected = DistrictJournal::bit(B::nurse);
            g.visits.restore(g.journal.collected, 0, g.journal.collected);
            g.write();
        }
        auto baseline = profile();
        press(SDLK_4);
        auto parked = g.sim.car;
        assert(g.nightStop() < 0 && !g.sim.driving);
        walk(stops[0].at(5.38, 4.5));
        walk(stops[0].at(4.42, 2.42));
        auto start = g.sim.walker;
        open(0);
        pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        assert(q.to == 3);
        press(SDLK_LEFT);
        assert(q.to == 2);
        draw();
        go();
        press(SDLK_TAB);
        assert(q.camera == B::Aisle);
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(q.camera == B::Window);
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(q.hidden);
        press(SDLK_SPACE);
        assert(!q.hidden);
        pad(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        assert(g.mute);
        press(SDLK_n);
        assert(!g.mute);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(q.page == B::Talk && q.speaking());
        double t = q.path.t, time = g.time;
        advance(2.1);
        assert(q.path.t == t && g.time == time);
        draw();
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(q.page == B::Running);
        press(SDLK_RETURN);
        reach(B::Check);
        // A direct cut or confirm cannot skip the evidence.
        press(SDLK_RETURN);
        assert(q.page == B::Check && q.seen == 0);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        press(SDLK_RETURN);
        assert(q.page == B::Vote);
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(q.page == B::Check);
        press(SDLK_RETURN);
        press(SDLK_RETURN);
        assert(q.draft == B::Hand);
        advance(.5);
        press(SDLK_ESCAPE);
        assert(!q.open() && !q.save() && profile() == baseline);
        assert((g.sim.walker - start).length() < .0001 && (g.sim.car - parked).length() < .0001);
        assert(g.dispatch.balance == 37000);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(q.page == B::Board);
        go();
        press(SDLK_RETURN);
        reach(B::Check);
        press(SDLK_e);
        press(SDLK_RIGHT);
        press(SDLK_e);
        assert(q.seen == 3 && q.workerWaiting());
        draw();
        pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        advance(1.);
        assert(q.speaking() && q.age > .95);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == B::Vote && q.seen == 7);
        if (branch == B::Express)
            pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.draft == branch && !q.save() && profile() == baseline);
        press(SDLK_RETURN);
        if (branch == B::Hand)
        {
            reach(B::Collect);
            assert(q.monitor() == 12);
            auto last = NightCrew::cleaner(q, g.city.world, g.time);
            int samples = 0;
            while (q.page == B::Collect)
            {
                g.tick({}, 0., 1. / 60.);
                auto actor = NightCrew::cleaner(q, g.city.world, g.time);
                assert(actor.worker && actor.id == last.id);
                assert((actor.rider.point - last.rider.point).length() < .045);
                assert(std::abs(actor.rider.h - last.rider.h) < .035);
                auto local = actor.rider.point - q.vehicle.p;
                double along = Flow::dot(local, forward(q.vehicle.yaw)),
                       right = Flow::dot(local, AfterRain::right(q.vehicle.yaw));
                if (std::abs(right - 1.23) < .237)
                {
                    assert(q.door() == 1.);
                    assert(along > 3.65 && along < 4.22);
                    ++samples;
                }
                last = actor;
            }
            assert(samples > 4 && last.sit == 1.);
            reach(B::Running);
            press(SDLK_e);
            assert(q.page == B::Talk && q.passenger);
            std::vector<Riverline::Passenger> riders;
            NightCrew::riders(riders, q, g.city.world, g.time);
            std::set<unsigned> ids;
            for (const auto& rider : riders)
                assert(ids.insert(rider.nurse ? unsigned(B::nurse)
                                              : SeoulCast::Commuter + rider.id % SeoulCast::CommuterCount)
                           .second);
            assert(riders.size() == 8 && riders.back().worker);
            draw();
            press(SDLK_LEFT);
            assert(!q.passenger);
            press(SDLK_RETURN);
            press(SDLK_RETURN);
        }
        else
            assert(q.page == B::Running && q.path.t > stopLine(1) && !q.pickedUp);
        reach(B::Arrive);
        assert(q.newChoice && q.policy == branch && q.stamped(0, 2) && q.report == 7);
        advance(1.);
        draw();
        assert(g.dispatch.balance == 37000 + B::pay && q.arrive() == 0);
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(!q.open() && g.walkingFree() && g.nightStop() == 2);
        assert((g.sim.walker - stops[2].landing()).length() < .0001);
        assert((g.sim.car - parked).length() < .0001);
        open(2);
        press(SDLK_e);
        assert(q.page == B::Letter && q.answered);
        auto word = q.save();
        pad(SDL_CONTROLLER_BUTTON_B);
        press(SDLK_ESCAPE);
        assert(!q.open());
        auto resolved = profile();
        g.read();
        assert(!q.open() && q.save() == word && g.dispatch.balance == 37000 + B::pay);
        if (branch == B::Hand)
            assert(g.soundings.pattern == 179 && g.recital.save() == 23 && g.visits.answer(B::nurse) == 1);
        else
            assert(!g.soundings.save() && !g.recital.save() && !g.visits.answer(B::nurse));
        g.write();
        assert(profile() == resolved);
        // Follow the entire line to the terminus and ride back from the
        // other kerb. Moving between platforms never consumes a ticket.
        open(2);
        go();
        press(SDLK_RETURN);
        reach(B::Arrive);
        advance(.9);
        press(SDLK_RETURN);
        open(3);
        assert(q.terminal());
        auto previous = q.save();
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(g.nightStop() == 7 && q.save() == previous);
        open(7);
        press(SDLK_RIGHT);
        assert(q.to == 4);
        go();
        press(SDLK_RETURN);
        reach(B::Arrive);
        advance(.91);
        press(SDLK_RETURN);
        open(4);
        assert(q.terminal());
        press(SDLK_RETURN);
        assert(g.nightStop() == 0);
        open(0);
        go();
        press(SDLK_RETURN);
        if (branch == B::Hand)
        {
            reach(B::Collect);
            reach(B::Running);
            press(SDLK_RETURN);
        }
        reach(B::Arrive);
        assert(!q.newChoice && !q.firstTrip && g.dispatch.balance == 37000 + B::pay);
        assert((g.sim.car - parked).length() < .0001);
        g.travel(3);
        assert(!q.open() && q.policy == branch && g.sim.driving);
        std::cout << "N42 ending " << branch
                  << ", cancellation, through run, crossing, repeat, car and profile OK\n";
    }
    assert(SDL_JoystickDetachVirtual(id) == 0);
    app.events();
}

int main()
{
    checkSound();
    checkRoutes();
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("N42", 0, 0, 960, 540, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto context = SDL_GL_CreateContext(window);
    assert(context);
    initGL();
    {
        Session app(window, 1024);
        run(app);
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
