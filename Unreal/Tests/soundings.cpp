// Run with a fresh XDG_DATA_HOME, an offscreen GL context and baked PC data.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <sstream>

static void checkHands()
{
    // Test the same skeleton and breathing motion used for both the
    // portrait and the street. Coordinates are in the bench tangent frame.
    for (bool mother : {false, true})
    {
        double size = Encounters::scale(mother ? Soundings::listenerSeed : Encounters::walkerSeed);
        int arm = int(mother);
        auto local = [&](SeoulCast::Point p) {
            auto relative =
                SeoulCast::turn({}, 0., mother ? .082 : -.082).apply(p - SeoulCast::Point{0., 0., .946f});
            return V{(mother ? 2.012 : 1.228) - size * relative.y, -.089 - size * relative.x,
                     .56 + size * relative.z};
        };
        for (int i = 0; i < 240; ++i)
        {
            unsigned style = SeoulCast::outfitFor(mother ? Soundings::listener : SeoulCast::Player);
            auto motion = SeoulCast::Motion::sample(0., 0., 0., 2.85, size, i * .047, style, .56);
            PalmRest::reach(motion, mother, i % 2);
            const auto pose = SeoulCast::pose(motion);
            auto contact = local(pose[6 + 5 * arm].apply(SeoulCast::grasp(arm, style & 1).center));
            assert(std::abs(contact.x - (mother ? 1.707 : 1.533)) < .046);
            assert(contact.y > -.41 && contact.y < -.195 && contact.z > .727 && contact.z < .81);
            for (int leg : {0, 1})
            {
                // The front edge is at -0.335 m. Leave room for trousers.
                int k = 3 + 5 * leg;
                auto knee = local(pose[k].apply(SeoulCast::pivots[k]));
                auto ankle = local(pose[k + 1].apply(SeoulCast::pivots[k + 1]));
                assert(knee.y < -.43 && ankle.y < -.43);
            }
        }
    }
    std::cout << "Both palm rests and 480 seated poses clear the front edge\n";
}

static void checkMix()
{
    Soundings q;
    for (int i = -2; i <= 10; ++i)
    {
        q.restore(i);
        assert(q.save() == (i >= 0 && i <= 7 ? i : 0));
        assert(!q.open() && !q.headphones && !q.hidden);
    }
    constexpr int rate = 48000;
    auto record = [&](int length, int step, double distance = 0., bool mute = false) {
        TideAudio audio;
        std::vector<float> tape(2 * length);
        for (int i = 0; i < length; i += step)
            audio.render(q, distance, 0., mute, tape.data() + 2 * i, std::min(step, length - i));
        for (float v : tape)
            assert(std::isfinite(v) && std::abs(v) < .5f);
        return tape;
    };
    auto energy = [&](auto& song, double from, double to, bool difference = false, int ear = 0) {
        double sum = 0.;
        for (int i = int(rate * from); i < int(rate * to); ++i)
        {
            double v = song[i * 2 + ear] - (difference ? song[i * 2 + 1] : .0);
            sum += v * v;
        }
        return std::sqrt(sum / ((to - from) * rate));
    };
    q.restore(1);
    q.approach();
    auto out = record(rate, 2400);
    assert(energy(out, 0., 1., true) > .015);
    q.adjust(-4, 0);
    auto locked = record(rate, 503);
    assert(energy(locked, .56, .93) > .045 && energy(locked, 0., 1., true) < 1.e-6);
    assert(locked == record(rate, 2400));
    q.restore(5);
    q.approach();
    q.proceed();
    assert(q.page == Soundings::Watch);
    auto gap = record(12 * rate, 797);
    assert(energy(gap, .2, 3.) > .035);
    assert(energy(gap, 4., 11.) < .013);
    q.heard = true;
    auto ticks = record(12 * rate, 1024);
    for (int i = 4; i < 11; ++i)
        assert(energy(ticks, i + .04, i + .16) > energy(gap, i + .04, i + .16) * 2.5);
    q.headphonesKey();
    auto reply = record(12 * rate, 2400);
    assert(energy(reply, 4., 11.) > energy(gap, 4., 11.) * 2.);
    assert(std::equal(gap.begin(), gap.begin() + 4 * rate * 2, reply.begin()));
    auto quiet = record(rate, 512, 0., true);
    assert(!energy(quiet, 0., 1.));
    q.back();
    auto far = record(rate, 512, 26.);
    auto near = record(rate, 512, 2.);
    assert(!energy(far, 0., 1.) && energy(near, 0., 1.) > .01);
    q.sit();
    q.proceed();
    auto hands = record(7 * rate, 347);
    assert(energy(hands, .034, .168, false, 1) > 2. * energy(hands, .034, .168));
    assert(energy(hands, .034, .168, false, 1) > 3. * energy(hands, 1.034, 1.168, false, 1));
    q.adjust(1, 0);
    q.tap();
    auto duet = record(7 * rate, 318);
    assert(energy(duet, 1.034, 1.168) > 3. * energy(hands, 1.034, 1.168));
    assert(energy(duet, 1.034, 1.168) > 2. * energy(duet, 1.034, 1.168, false, 1));
    assert(duet == record(7 * rate, 2400));
    std::set<std::string> responses;
    for (int pattern = 0; pattern < 128; ++pattern)
    {
        q.restore(4);
        q.sit();
        q.proceed();
        assert(q.page == Soundings::Compose);
        for (int i = 0; i < 7; ++i)
        {
            if (pattern & (1 << i))
                q.tap();
            q.adjust(1, 0);
        }
        assert(!q.cursor && !q.pattern && q.draft == pattern);
        assert(!q.proceed() && q.page == Soundings::Answer && q.pattern == 128 + pattern);
        responses.insert(q.lines().second);
        q.restorePattern(q.pattern);
        assert(q.notes() == pattern && q.published == Soundings::Reconstruction);
    }
    assert(responses.size() == 4);
    for (int pattern : {-1, 0, 1, 127, 256, 257, 65535})
    {
        q.restorePattern(pattern);
        assert(!q.pattern);
    }
    q.restore(3);
    q.restorePattern(145);
    assert(!q.pattern);
    std::cout << "Aligned hydrophones, channel separation, seven beats, master gap and distance rolloff OK\n";
}

static void run(Session& app)
{
    auto& g = app.game;
    auto& q = g.soundings;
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
    for (int version : {1, 2})
    {
        std::ofstream(g.save) << legacy;
        g.read();
        auto balance = g.dispatch.balance;
        assert(!q.save() && !g.appeal.started && !g.stall.done && balance == 37000);
        g.write();
        assert(profile() == legacy);
        press(SDLK_4);
        assert(!g.sim.driving && !g.atListeningPost());
        walk(Soundings::mark);
        assert(g.atListeningPost());
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(q.page == Soundings::Invite && g.paused);
        draw();
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(!q.open() && !g.paused && profile() == legacy);
        press(SDLK_e);
        press(SDLK_RETURN);
        assert(q.page == Soundings::Tune && q.save() == 1);
        press(SDLK_RETURN);
        assert(q.warning > 0. && !q.aligned);
        auto feet = g.sim.walker;
        g.tick({1., 0., 0.}, 0., .02);
        assert((feet - g.sim.walker).length() < 1.e-7);
        for (int i = 0; i < 4; ++i)
            pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        assert(q.matched());
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.aligned == 1 && q.save() == 2);
        draw();
        pad(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        assert(g.mute);
        press(SDLK_n);
        press(SDLK_ESCAPE);
        g.read();
        assert(!q.open() && q.save() == 2 && !g.mute);
        press(SDLK_e);
        assert(q.aligned == 1 && q.page == Soundings::Tune);
        for (int i = 0; i < 3; ++i)
            press(SDLK_d);
        press(SDLK_UP);
        assert(!q.matched());
        pad(SDL_CONTROLLER_BUTTON_DPAD_UP);
        assert(q.matched());
        press(SDLK_e);
        assert(q.page == Soundings::Missing && q.save() == 3);
        press(SDLK_e);
        assert(q.page == Soundings::Preview);
        pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        assert(q.wall() == Soundings::Silence && q.published == Soundings::None);
        press(SDLK_KP_ENTER);
        assert(q.page == Soundings::Confirm && g.dispatch.balance == balance);
        press(SDLK_ESCAPE);
        assert(q.page == Soundings::Preview);
        press(SDLK_ESCAPE);
        g.read();
        assert(q.save() == 3 && !q.open() && q.published == Soundings::None && g.dispatch.balance == balance);
        press(SDLK_e);
        press(SDLK_RETURN);
        if (version == 2)
            press(SDLK_RIGHT);
        assert(q.wall() == version);
        draw();
        pad(SDL_CONTROLLER_BUTTON_A);
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == Soundings::Premiere && q.published == version && q.save() == 3 + version);
        assert(g.dispatch.balance == balance + Soundings::fee);
        press(SDLK_RETURN);
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(q.page == Soundings::Watch && q.hidden);
        press(SDLK_TAB);
        assert(!q.headphones);
        draw();
        press(SDLK_ESCAPE);
        g.read();
        assert(!q.open() && q.wall() == version && !q.heard && !g.appeal.started);
        assert(g.dispatch.balance == balance + Soundings::fee);
        g.fastTravel(Soundings::writer);
        auto actor = SeoulCast::FieldContact::mark(Soundings::writer);
        walk(actor + SeoulCast::FieldContact::facing(Soundings::writer) * 1.55);
        assert(g.nearbySource() == Soundings::writer);
        press(SDLK_e);
        assert(g.source.open() && g.followUpAtMapo());
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == Soundings::Mapo);
        draw();
        press(SDLK_ESCAPE);
        assert(!q.heard && !g.source.open() && !g.paused);
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        press(SDLK_e);
        press(SDLK_e);
        assert(q.heard && !g.source.open() && !g.paused);
        g.read();
        assert(q.heard && q.save() == 5 + version);
        press(SDLK_4);
        walk(Soundings::mark);
        press(SDLK_e);
        assert(q.page == Soundings::Return);
        press(SDLK_e);
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(q.mix() == 3 - version && q.wall() == version && q.headphones);
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(!q.open() && !g.paused && g.dispatch.balance == balance + Soundings::fee);
        walk(Soundings::place());
        assert(g.atListeningSeat());
        auto beforeNotes = profile();
        pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(q.page == Soundings::Seat);
        draw();
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == Soundings::Compose && !q.draft);
        pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(q.draft == 64);
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(!q.age && q.draft == 64);
        press(SDLK_ESCAPE);
        assert(!q.pattern && profile() == beforeNotes);
        press(SDLK_e);
        press(SDLK_RETURN);
        assert(q.page == Soundings::Compose && !q.draft);
        int pattern = version == 1 ? Soundings::greeting : 0;
        for (int i = 0; i < 7; ++i)
        {
            if (pattern & (1 << i))
                press(SDLK_SPACE);
            pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        }
        draw();
        pad(SDL_CONTROLLER_BUTTON_A);
        assert(q.page == Soundings::Answer);
        press(SDLK_RETURN);
        assert(!q.open() && !g.paused && q.pattern == 128 + pattern);
        g.read();
        assert(q.heard && q.pattern == 128 + pattern && q.wall() == version && q.notes() == pattern);
        assert(g.dispatch.balance == balance + Soundings::fee);
        press(SDLK_1);
        assert(g.sim.driving && q.published == version);
        std::cout << "Walk, cancel, reload, premiere " << version
                  << ", Mapo, private receiver and one payment OK\n";
    }
    auto& r = g.recital;
    // Try a save with no soundings fields, then one with the full Mapo history.
    auto signedTape = profile();
    for (int edition : {1, 2})
    {
        std::ofstream(g.save) << (edition == 1 ? legacy : signedTape);
        g.read();
        assert(!r.save());
        int oldTape = q.save(), oldPattern = q.pattern;
        auto oldBalance = g.dispatch.balance;
        press(SDLK_4);
        assert(!g.atRecital() && !g.sim.driving);
        walk(Shelter::door + Pos{8.67, -4.7});
        walk(Shelter::door + Pos{8.67, 8.3});
        walk(ListeningArcade::threshold);
        assert(g.atRecital());
        const Pos car = g.sim.car, street = g.sim.walker;
        double yaw = g.look, tilt = g.pitch;
        if (edition == 1)
            press(SDLK_e);
        else
            pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(!g.paused && r.mobile() && !g.walkingFree());
        press(SDLK_m);
        press(SDLK_f);
        assert(!g.map && !g.sim.driving);
        draw();
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(!r.tactile);
        press(SDLK_TAB);
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(r.hidden);
        auto inside = [&](Pos p) {
            for (int i = 0; i < 270 && (p - r.feet).length() > .12; ++i)
            {
                auto d = p - r.feet;
                g.tick({1., 0., std::atan2(d.x, d.y)}, 0., 1. / 60.);
                assert(Resonance::clear(r.feet));
            }
            assert((p - r.feet).length() < .16);
            assert((g.sim.walker - street).length() < 1.e-8 && (g.sim.car - car).length() < 1.e-8);
        };
        auto before = profile();
        for (int i = 0; i < 3; i++)
        {
            inside(Resonance::head[i] * .7);
            assert(r.station() == i);
            pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            assert(r.page == Resonance::Audition && g.paused && r.source == i && !r.hidden);
            pad(SDL_CONTROLLER_BUTTON_B);
            assert(!r.active(i) && r.mobile() && !g.paused);
            press(SDLK_e);
            if (i == 1)
                draw();
            pad(SDL_CONTROLLER_BUTTON_A);
            assert(r.active(i) && !g.paused);
            inside({});
        }
        assert(r.mask == 7 && r.station() == Resonance::Hub);
        press(SDLK_e);
        assert(g.paused && r.page == Resonance::Master);
        pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(r.mobile() && !r.save() && profile() == before);
        press(SDLK_e);
        if (edition == 2)
            press(SDLK_LEFT);
        assert(int(r.trial) == edition);
        draw();
        pad(SDL_CONTROLLER_BUTTON_A);
        pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        assert(r.source == 2 && r.page == Resonance::Receipt);
        press(SDLK_RETURN);
        assert(!g.paused && r.mobile());
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(!g.paused && !r.inside() && g.look == yaw && g.pitch == tilt && g.atRecital());
        draw();
        g.read();
        assert(int(r.release) == edition && r.saved == 7 && !r.inside());
        assert(q.save() == oldTape && q.pattern == oldPattern && g.dispatch.balance == oldBalance);
        press(SDLK_4);
        press(SDLK_m);
        press(SDLK_j);
        assert(g.rail.inside());
        draw();
        pad(SDL_CONTROLLER_BUTTON_B);
        assert(!g.rail.inside());
        std::cout << "Recital " << edition
                  << " from Gangnam on foot, each station, audition, save, lift and train\n";
    }
    assert(SDL_JoystickDetachVirtual(id) == 0);
    app.events();
}

int main()
{
    checkHands();
    checkMix();
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Tide", 0, 0, 960, 540, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
