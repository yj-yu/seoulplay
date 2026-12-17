// Run offscreen with baked PC assets, an isolated profile and a virtual SDL pad.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <sstream>

using H = HandStory;
using B = NightRide;
using namespace Metro::RiverStops;

static void sound()
{
    auto play = [](int note, int block, bool muted = false, bool pressure = false) {
        H q;
        q.method = pressure ? H::Local : H::Shared;
        q.set(note == 8 ? H::Result : H::Calibrate);
        q.press(note);
        HandAudio audio;
        std::vector<float> stereo(96000);
        for (int i = 0; i < 48000; i += block)
            audio.render(q, .3, .0, muted, stereo.data() + 2 * i, std::min(block, 48000 - i));
        return stereo;
    };
    for (int note = -1; note <= 8; ++note)
    {
        auto a = play(note, 241);
        assert(a == play(note, 2400));
        assert(play(note, 457, true) == std::vector<float>(a.size()));
        double energy[2]{};
        for (size_t i = 0; i < a.size(); ++i)
        {
            assert(std::isfinite(a[i]) && std::abs(a[i]) < .49);
            energy[i % 2] += a[i] * a[i];
        }
        assert(energy[0] > .01 && energy[1] > .01);
        if (note == 1)
            assert(energy[0] > 3. * energy[1]);
        if (note == 5)
            assert(energy[1] > 3. * energy[0]);
    }
    assert(play(8, 480) != play(8, 480, false, true));
    std::cout << "Haeon tactile stops, motor, pressure, gesture, mute, stereo and block independence OK\n";
}
static void state()
{
    for (unsigned word = 0; word < 4096; ++word)
    {
        H q;
        q.restore(word);
        assert(!q.open() && (!q.replied || q.delivered) && (!q.delivered || q.verified));
        assert(!q.service() || (q.verified && q.matched == 3 && q.met == 3 && q.opinion));
        if (q.waiting())
            assert(q.reached());
        if (word > 2047)
            assert(q.save() == 0);
        H again;
        again.restore(q.save());
        assert(again.save() == q.save());
    }
    H q;
    q.begin(H::Platform);
    assert(!q.open());
    q.begin(H::Cha);
    q.advance();
    q.tick(.94);
    assert(q.lamp() == H::Dark && q.demonstration() == 1. && q.recoil() == 1. && q.save() == 0);
    q.tick(1.46);
    assert(q.recoil() == 0. && q.wave() > .89 && q.lamp() == H::Dark);
    q.tick(4.);
    assert(q.wave() == 0. && !q.verified && q.save() == 0);
    q.close();
    assert(H::readings[1] == H::readings[2]);
    assert(H::routeLength() > 15.);
    q.method = H::Local;
    q.follow(Haeon::place(-4., 11.12), 1.);
    assert(q.distance == 0.);
    for (int i = 0; i < 1100; i++)
        q.follow(H::reader(), 1. / 60.);
    assert(q.reached());
    q.distance = .0;
    q.follow(Haeon::place(0., -55.), 1.);
    assert(q.reached());
    q.begin(H::Platform);
    assert(q.lamp() == H::Dark);
    q.advance();
    assert(q.lamp() == H::Wait);
    q.tick(.349);
    assert(!q.second() && q.lamp() == H::Wait);
    {
        auto success = q;
        success.tick(.38);
        success.advance();
        double lift = success.wave(), cuff = success.showCuff();
        for (int i = 0; i < 151; i++)
        {
            success.tick(1. / 60.);
            assert(success.lamp() == H::Received);
            assert(std::abs(success.wave() - lift) < .026 && std::abs(success.showCuff() - cuff) < .026);
            lift = success.wave();
            cuff = success.showCuff();
        }
        assert(lift == 0. && cuff == 0.);
    }
    q.tick(.002);
    assert(q.second() && q.lamp() == H::Ready);
    q.tick(1.171);
    assert(!q.second() && q.pulseTime < 0. && q.warning > 0. && q.lamp() == H::Fault);
    q.close();
    q.method = H::Shared;
    q.begin(H::Platform);
    for (int i = 0; i < 864; i++)
    {
        q.tick(1. / 120.);
        assert(q.wave() >= 0. && q.wave() <= 1.);
        assert(q.lamp() == (q.handClear() ? H::Ready : H::Wait));
        if (q.handClear())
            assert(q.wave() > .965);
    }
}
static void visit(Session& app)
{
    auto& g = app.game;
    auto& hand = g.hands;
    auto& bus = g.night;
    g.read();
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
    auto pad = [&](int button) {
        SDL_Event e{};
        e.type = SDL_CONTROLLERBUTTONDOWN;
        e.cbutton.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
        e.cbutton.button = button;
        assert(SDL_PushEvent(&e) == 1);
        app.events();
    };
    auto confirm = [&]() { pad(SDL_CONTROLLER_BUTTON_A); };
    auto use = [&]() { pad(SDL_CONTROLLER_BUTTON_LEFTSHOULDER); };
    auto back = [&]() { pad(SDL_CONTROLLER_BUTTON_B); };
    auto step = [&](int n = 1) {
        for (int i = 0; i < n; i++)
            g.tick({}, 0., 1. / 60.);
    };
    auto draw = [&]() {
        step();
        app.display();
        glFinish();
        assert(glGetError() == GL_NO_ERROR);
    };
    auto phase = [&](B::Page page) {
        for (int i = 0; i < 3500 && bus.page != page; i++)
            step();
        assert(bus.page == page);
    };
    auto go = [&]() {
        confirm();
        assert(bus.page == B::Calling);
        confirm();
        assert(bus.page == B::Doors);
        step(58);
        use();
        phase(B::Running);
        confirm();
    };
    auto foot = [&](Pos delta) {
        g.tick({1., 0., std::atan2(delta.x, delta.y)}, 0., 1. / 60.);
        assert(g.city.world.clear(g.sim.walker, .18, true));
        assert(!g.sim.driving);
    };
    auto walk = [&](Pos goal) {
        for (int i = 0; i < 1040 && (goal - g.sim.walker).length() > .091; i++)
            foot(goal - g.sim.walker);
        assert((goal - g.sim.walker).length() < .105);
    };
    auto route = [&](H::Target target) {
        for (int i = 0; i < 1300 && g.clinicUse() != target; i++)
        {
            auto d = hand.guide(g.sim.walker, target) - g.sim.walker;
            if (d.length() > .14)
                foot(d);
            else
                step();
        }
        if (g.clinicUse() != target)
        {
            auto p = Haeon::local(g.sim.walker);
            std::cerr << "Unreachable target " << int(target) << " got " << int(g.clinicUse()) << " at " << p.x
                      << ", " << p.y << " guide gap "
                      << (hand.guide(g.sim.walker, target) - g.sim.walker).length() << " escort "
                      << hand.distance << "\n";
        }
        assert(g.clinicUse() == target);
    };
    auto profile = [&]() {
        std::ifstream file(g.save);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    g.dispatch.balance = 37000;
    g.write();
    auto early = profile();
    auto reload = [&]() {
        auto bits = hand.save(), word = bus.save();
        auto funds = g.dispatch.balance;
        auto data = profile();
        g.read();
        assert(!hand.open() && hand.save() == bits && bus.save() == word);
        assert(g.dispatch.balance == funds);
        g.write();
        assert(profile() == data);
    };
    for (int branch : {H::Local, H::Shared})
    {
        bool wrist = branch == H::Local;
        std::ofstream(g.save) << early;
        g.read();
        assert(!hand.save() && !bus.save());
        if (wrist)
        {
            bus.restore(B::ticket(0, 2) | (unsigned(B::Express) << 16) | (7u << 18));
            g.recital.restore(23);
            g.soundings.restore(7);
            g.soundings.restorePattern(179);
            g.write();
        }
        reload();
        press(SDLK_4);
        auto parked = g.sim.car;
        walk(stops[0].at(5.38, 4.5));
        walk(stops[0].at(4.42, 2.42));
        press(SDLK_e);
        assert(bus.page == B::Board);
        press(SDLK_LEFT);
        assert(bus.to == 1);
        go();
        phase(B::Arrive);
        step(65);
        confirm();
        assert(g.walkingFree() && !bus.open());
        for (double t = 0.; t < H::routeLength(); t += .02)
        {
            auto p = H::walk(t);
            assert(g.city.world.clear(p, .32, true));
            assert(std::abs(g.city.world.elevation(p) - g.city.world.elevation(H::walk(t + .02))) < .018);
        }
        route(H::Bench);
        use();
        assert(hand.page == H::Referral);
        confirm();
        assert(!hand.save());
        auto baseline = profile();
        for (auto who : wrist ? std::array{H::Suan, H::Cha} : std::array{H::Cha, H::Suan})
        {
            route(who);
            use();
            assert(g.paused && hand.page == H::Conversation && hand.target == who);
            press(SDLK_e);
            back();
            assert(!hand.knows(who) && profile() == baseline && !g.paused);
            press(SDLK_e);
            step(31);
            assert(hand.speaking() && !Performance::line(g)[0].empty());
            if (wrist)
                draw();
            confirm();
            confirm();
            assert(!hand.open() && hand.knows(who));
            baseline = profile();
        }
        assert(hand.next() == H::Bench);
        reload();
        route(H::Bench);
        press(SDLK_e);
        assert(hand.page == H::Calibrate);
        confirm();
        assert(hand.warning > 0. && hand.cursor == 0);
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(hand.preview);
        back();
        assert(!hand.preview && hand.open());
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(hand.hidden);
        confirm();
        assert(!hand.hidden);
        pad(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        assert(g.mute);
        press(SDLK_n);
        assert(!g.mute);
        for (int trial = 0; trial < 3; trial++)
        {
            assert(hand.record == trial && hand.matched == trial && hand.cursor == 0);
            for (int i = 0; i < 5; i++)
            {
                int goal = H::readings[trial][i];
                for (int k = 0; k < 2 && hand.grip[i] != goal; k++)
                    pad(hand.grip[i] < goal ? SDL_CONTROLLER_BUTTON_DPAD_UP : SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                assert(hand.grip[i] == goal);
                pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            }
            step(30);
            for (int i = 0; i < 5; i++)
                assert(std::abs(hand.signal(g.time).flex[i] - .406 * H::readings[trial][i]) < .001);
            assert(hand.corrected() == 5);
            if (!trial)
                draw();
            confirm();
            if (!trial)
            {
                back();
                reload();
                use();
                assert(hand.page == H::Calibrate && hand.record == 1);
            }
        }
        assert(hand.page == H::Interpret && !hand.opinion && !hand.method);
        if (!wrist)
            press(SDLK_LEFT);
        confirm();
        assert(hand.page == H::Reply && hand.opinion == (wrist ? H::Trust : H::Ask));
        confirm();
        assert(hand.page == H::Propose);
        if (!wrist)
            press(SDLK_RIGHT);
        auto agreement = profile();
        confirm();
        assert(hand.page == H::Consent && hand.target == H::Cha && !hand.method);
        back();
        assert(hand.page == H::Propose && hand.option == int(!wrist) && profile() == agreement);
        back();
        reload();
        use();
        assert(hand.page == H::Propose);
        if (!wrist)
            pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        confirm();
        confirm();
        assert(hand.waiting() && !hand.open() && hand.method == branch && !hand.service() &&
               hand.distance == 0.);
        step(48);
        assert(hand.distance > 1. && hand.moving);
        route(H::Platform);
        assert(hand.reached() && hand.service() == 0);
        reload();
        assert(hand.reached() && g.clinicUse() == H::Platform);
        use();
        assert(hand.page == H::StreetTest);
        step(3);
        confirm();
        if (wrist)
        {
            step(5);
            assert(hand.squeeze() > .6);
            confirm();
        }
        assert(hand.warning > 0. && !hand.verified && hand.lamp() == H::Fault);
        back();
        assert(hand.reached() && !g.paused);
        use();
        if (wrist)
        {
            press(SDLK_SPACE);
            press(SDLK_RETURN);
            assert(hand.lamp() == H::Wait);
        }
        else
            pad(SDL_CONTROLLER_BUTTON_Y);
        step(wrist ? 40 : 71);
        assert(hand.hidden && hand.lamp() == H::Ready);
        assert(wrist ? hand.second() : hand.handClear());
        draw();
        confirm();
        assert(hand.page == H::Result && hand.service() == branch && hand.verified && !hand.delivered);
        assert(hand.lamp() == H::Received && !hand.hidden);
        assert(g.dispatch.balance == 37000 + H::fee);
        confirm();
        assert(hand.returning());
        step(960);
        assert(!hand.outside());
        reload();
        std::cout << "Haeon " << branch
                  << " arrived, talked, calibrated, signed, followed, retried and verified on foot\n";
        route(H::Bench);
        use();
        assert(hand.page == H::Journal);
        confirm();
        assert(g.dispatch.balance == 37000 + H::fee);
        auto through = [&]() {
            press(SDLK_4);
            walk(stops[0].at(5.38, 4.5));
            walk(stops[0].at(4.42, 2.42));
            use();
            assert(bus.page == B::Board && bus.requestSignal == branch && bus.holdsStory());
        };
        through();
        if (wrist)
        {
            assert(bus.updated() && bus.stopping());
            pad(SDL_CONTROLLER_BUTTON_X);
            assert(!bus.updated() && !bus.stopping() && !bus.pocketCall());
            go();
            phase(B::Arrive);
            assert(!bus.pickedUp && !hand.delivered && bus.policy == B::Express);
            step(65);
            confirm();
            through();
            press(SDLK_TAB);
            press(SDLK_TAB);
            assert(bus.updated());
        }
        go();
        if (!wrist)
        {
            phase(B::Check);
            assert(bus.monitor() == 17 && !bus.policy);
            draw();
            use();
            confirm();
            confirm();
            assert(bus.draft == B::Hand);
            confirm();
        }
        phase(B::Collect);
        assert(bus.monitor() == (wrist ? 18 : 12));
        auto worker = NightCrew::cleaner(bus, g.city.world, g.time);
        assert(worker.worker && bus.pocketCall() == wrist);
        assert(wrist ? worker.hail == 0. : worker.hail > .68);
        phase(B::Running);
        use();
        assert(bus.page == B::Talk && bus.passenger && bus.pickedUp && !hand.delivered && !bus.pocketCall());
        confirm();
        confirm();
        phase(B::Arrive);
        int balance = 37000 + H::fee + (wrist ? 0 : B::pay);
        assert(hand.delivered && hand.next() == H::Cha && g.dispatch.balance == balance);
        assert(bus.policy == (wrist ? B::Express : B::Hand));
        assert((g.sim.car - parked).length() < .0001);
        step(65);
        confirm();
        reload();
        through();
        press(SDLK_LEFT);
        go();
        phase(B::Arrive);
        step(65);
        confirm();
        route(H::Cha);
        use();
        assert(!hand.replied);
        confirm();
        confirm();
        assert(hand.replied && hand.next() == H::None);
        reload();
        assert(hand.replied && hand.verified && g.dispatch.balance == balance);
        g.travel(3);
        assert(g.sim.driving && hand.replied);
        std::cout << "N42 restored old vote, tested through service, got return conversation and one fee, "
                     "driving OK\n";
    }
    assert(SDL_JoystickDetachVirtual(id) == 0);
    app.events();
}

int main()
{
    sound();
    state();
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Haeon", 0, 0, 960, 540, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto context = SDL_GL_CreateContext(window);
    assert(context);
    initGL();
    {
        Session app(window, 1024);
        visit(app);
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
