// Run with a fresh profile. Go from the default arrival to the walkway,
// reach all five actors on foot and use mouse, keys and an SDL gamepad.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <iostream>

using F = FlightStory;

static void audio()
{
    constexpr int count = 48000 * 13;
    auto play = [=](int batch, F::Rule rule, bool mute = false, bool proof = false) {
        TheatreMusic stage;
        F q;
        q.rule = rule;
        q.scan.proof = proof;
        std::vector<float> y(2 * count);
        for (int k = 0; k < count; k += batch)
            stage.render(q, k / 48000., 1., -.35, .38, mute, y.data() + k * 2, std::min(batch, count - k));
        return y;
    };
    auto a = play(2400, F::Follow), b = play(511, F::Follow), c = play(4096, F::Interval);
    auto quiet = play(2000, F::Follow, true);
    double peak = 0., diff = 0., band[2]{}, signal[2]{};
    for (int i = 0; i < count * 2; ++i)
    {
        assert(quiet[i] == 0 && std::isfinite(a[i]) && std::isfinite(b[i]) && std::isfinite(c[i]));
        diff = std::max(diff, double(std::abs(a[i] - b[i])));
        peak = std::max(peak, double(std::abs(a[i])));
        double t = i / 96000.;
        if (t > 5. && t < 6.4)
        {
            band[0] += a[i] * a[i];
            band[1] += c[i] * c[i];
        }
        if (t > 6.67 && t < 7.24)
        {
            signal[0] += a[i] * a[i];
            signal[1] += c[i] * c[i];
        }
    }
    std::cout << "music peak " << peak << " difference " << diff << " energy in rest " << band[0] << "/"
              << band[1] << " call " << signal[0] << "/" << signal[1] << "\n";
    assert(peak > .085 && peak < .6 && diff < .0001 && band[0] > band[1] * 4. && signal[1] > band[1] * 2.);
    auto trace = play(2400, F::Follow, false, true), again = play(4096, F::Follow, false, true);
    auto dark = play(4096, F::Interval, false, true);
    auto muted = play(2400, F::Follow, true, true);
    double change[3][2]{};
    const auto& timing = TheatreMusic::crossings();
    for (int i = 0; i < count; i++)
        for (int ear = 0; ear < 2; ear++)
        {
            int p = 2 * i + ear;
            assert(std::isfinite(trace[p]) && muted[p] == 0.f && std::abs(trace[p] - again[p]) < .0001f);
            assert(std::abs(trace[p]) < .6f && std::abs(dark[p]) < .6f);
            if (i < timing[0])
                assert(trace[p] == a[p] && dark[p] == c[p]);
            for (int j = 0; j < 3; j++)
            {
                if (i > timing[j] && i < timing[j] + 6000)
                {
                    // Same attack at the same sample, with or without the blackout.
                    auto delta = trace[p] - a[p];
                    assert(std::abs(delta - (dark[p] - c[p])) < 1.e-5f);
                    change[j][ear] += delta * delta;
                }
            }
        }
    for (auto& pair : change)
        assert(pair[0] + pair[1] > 1.);
    assert(change[0][0] > change[0][1] * 3. && change[2][1] > change[2][0] * 3.);
    std::cout << "Three distinct optical harmonics, two policies and sample timing OK\n";
    TheatreMusic music;
    F inspect;
    inspect.begin(F::Dokyeong);
    inspect.compare();
    float samples[512]{};
    for (int i : {0, 1, 2, 1, 0})
    {
        inspect.scan.cursor = CueScan::center(i);
        music.render(inspect, .0, 1., 0., .0, false, samples, 256);
        assert(music.glass[i].age == 256);
        music.render(inspect, .0, 1., 0., .0, false, samples, 256);
        assert(music.glass[i].age == 512);
    }
    for (int j = 1; j <= 5; j++)
    {
        TheatreMusic cueMusic;
        F q;
        q.note(j);
        float y[2048]{};
        cueMusic.render(q, 0., 1., 0., 0., false, y, 1024);
        assert(*std::max_element(y, y + 2048) > .004);
    }
}
static void state()
{
    for (unsigned word = 0; word < 4096; ++word)
    {
        F q;
        q.restore(word);
        assert(!q.open());
        if (q.rule)
            assert(q.ready());
        if (q.reply)
            assert(q.rule);
        if (word > 511 || (word & 96) == 96)
            assert(q.save() == 0);
        F round;
        for (unsigned extra : {0u, 1u, 2u, 255u})
        {
            round.restore(word, extra);
            assert(round.save() == q.save() &&
                   round.scan.proof == (extra == 1 && word <= 511 && (word & 96) != 96));
        }
        round.restore(q.save());
        assert(!round.scan.proof);
        assert(q.save() == round.save());
    }
    F gate;
    for (int i = 0; i < 3; i++)
    {
        gate.scan.cursor = CueScan::center(i);
        auto sight = gate.collector().project(F::Bird(i, gate.scan.cursor).position);
        assert(std::abs(sight.x) < .00001 && sight.y > .1 && sight.y < .16);
        for (double dx : {-.125, .125})
        {
            gate.scan.cursor = CueScan::center(i) + dx;
            auto side = gate.collector().project(F::Bird(i, gate.scan.cursor).position);
            assert(side.x * dx > 0 && std::abs(side.x) < .52);
        }
    }
    for (auto id : {F::Lead, F::Partner, F::Young})
    {
        for (double step : {1. / 120., 1. / 60., 1. / 23., .125})
        {
            F q;
            q.begin(id);
            q.accept();
            for (int i = 0; i < 11. / step; i++)
            {
                auto p = q.mark();
                assert(std::abs(p.x) < .49 && std::abs(p.y) < .101);
                q.tick(step);
            }
            assert(q.page == F::Focus && !q.save());
            for (int i = 0; i < 2. / step; ++i)
            {
                auto d = q.mark() - q.aim;
                q.move(d.x, d.y);
                q.tick(step);
                if (q.seen(id))
                    break;
            }
            assert(q.seen(id) && q.page == F::Snapshot && q.save() == 1u << id);
            q.cancel();
            auto bits = q.save();
            q.begin(id);
            q.accept();
            q.tick(.05);
            q.cancel();
            assert(q.save() == bits);
        }
    }
    using namespace Metro::Passage;
    Score score;
    auto lit = [&](Blackout::Plan policy, double time) {
        score.play(time);
        Blackout(policy, time).shade(score);
        int count = 0;
        for (auto& lamp : score.lamps)
            count += lamp.r + lamp.g + lamp.b > .00001f;
        return count;
    };
    for (int i = 0; i < 2; i++)
    {
        double t = season * i;
        assert(lit(Blackout::Scheduled, 1. + t) > 5300);
        assert(lit(Blackout::Scheduled, 2.42 + t) == 0);
        assert(lit(Blackout::Scheduled, 10.39 + t) == 0);
        assert(lit(Blackout::Scheduled, 11.83 + t) > 5300);
        int baseline = lit(Blackout::Rehearsal, 6.1 + t);
        int three = lit(Blackout::Tagged, 6.1 + t);
        assert(three > 3000 && three < baseline);
    }
    std::cout << "Sight alignment at 4 tick rates, old and invalid records, light occlusion OK\n";
}
static void visit(Session& app)
{
    auto& g = app.game;
    auto& q = g.theatre;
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
    auto profile = [&]() {
        std::ifstream file(g.save);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    g.dispatch.balance = 37000;
    g.write();
    auto early = profile();
    auto reload = [&]() {
        auto word = q.save(), hand = g.hands.save(), ride = g.night.save();
        auto data = profile();
        bool proof = q.scan.proof;
        auto balance = g.dispatch.balance;
        g.read();
        assert(!q.open() && q.scan.proof == proof && word == q.save() && g.dispatch.balance == balance);
        assert(g.hands.save() == hand && g.night.save() == ride);
        g.write();
        assert(profile() == data);
    };
    q.scan.proof = true;
    g.write();
    reload();
    assert(!q.save() && q.scan.proof);
    std::ofstream(g.save) << early;
    g.read();
    assert(!q.hasRecord());
    auto mouse = [&](int x, int y) {
        SDL_Event e{};
        e.type = SDL_MOUSEMOTION;
        e.motion.xrel = x;
        e.motion.yrel = y;
        assert(SDL_PushEvent(&e) == 1);
        app.events();
    };
    auto reach = [&](F::Role who) {
        assert(g.theatreUse() == who);
        use();
        assert(g.paused && q.who == who && q.open());
    };
    auto observe = [&](F::Role index) {
        reach(index);
        if (index == F::Lead)
        {
            back();
            assert(!q.open());
            press(SDLK_e);
            press(SDLK_RETURN);
            assert(q.page == F::Focus);
            step(45);
            back();
            assert(!q.open() && !q.seen(index));
            reach(index);
        }
        confirm();
        assert(q.page == F::Focus);
        pad(SDL_CONTROLLER_BUTTON_X);
        assert(q.slower);
        pad(SDL_CONTROLLER_BUTTON_Y);
        step(5);
        assert(q.hidden && q.playhead == 0.);
        pad(SDL_CONTROLLER_BUTTON_Y);
        assert(!q.hidden);
        if (index == F::Lead)
            draw();
        for (int i = 0; i < 520 && q.page == F::Focus; ++i)
        {
            auto delta = q.mark() - q.aim;
            if (index == F::Lead)
            {
                mouse(int(delta.x / .00124), -int(delta.y / .00124));
            }
            else if (index == F::Partner)
            {
                if (std::abs(delta.x) > .025)
                    pad(delta.x < 0 ? SDL_CONTROLLER_BUTTON_DPAD_LEFT : SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                if (std::abs(delta.y) > .025)
                    pad(delta.y < 0 ? SDL_CONTROLLER_BUTTON_DPAD_DOWN : SDL_CONTROLLER_BUTTON_DPAD_UP);
            }
            else
            {
                if (std::abs(delta.x) > .025)
                    press(delta.x < 0 ? SDLK_a : SDLK_d);
                if (std::abs(delta.y) > .025)
                    press(delta.y < 0 ? SDLK_s : SDLK_w);
            }
            step();
        }
        assert(q.seen(index) && q.page == F::Snapshot);
        if (index == F::Young)
            draw();
        confirm();
        assert(!q.open() && !g.paused);
        reload();
    };
    auto xz = [](double x, double y) { return HanStage::place(x, y); };
    auto inspect = [&](bool follow) {
        assert(q.who == F::Dokyeong && !q.scan.proof && q.speaking());
        auto balance = g.dispatch.balance;
        unsigned before = q.save();
        // Leave mid-utterance. Aborting a lookup or marking an empty
        // moment must never advance the dialogue or pay the performance.
        press(SDLK_TAB);
        assert(q.inspecting() && !q.scan.held && q.clock(0.) == CueScan::start);
        step(8);
        confirm();
        assert(q.scan.held && !q.isolated && q.scan.warning > 0. && q.scan.rejected == -1);
        back();
        assert(!q.inspecting() && q.speaking() && q.save() == before && !q.scan.proof);
        pad(SDL_CONTROLLER_BUTTON_X);
        step(18);
        pad(SDL_CONTROLLER_BUTTON_X);
        double stop = q.scan.cursor;
        step(100);
        assert(q.inspecting() && q.scan.held && q.scan.cursor == stop);
        press(SDLK_RIGHT);
        assert(q.scan.cursor > stop);
        pad(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        assert(std::abs(q.scan.cursor - stop) < 1.e-6);
        press(SDLK_TAB);
        assert(!q.scan.held);
        for (int i = 0; i < 3; i++)
        {
            if (i == 1)
                draw();
            for (int j = 0; j < 64 && CueScan::channel(q.scan.cursor) != i; ++j)
            {
                if (!i)
                    step(10);
                else if (i == 1)
                    pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                else
                    press(SDLK_d);
            }
            assert(CueScan::channel(q.scan.cursor) == i);
            if (i == 1)
            {
                press(SDLK_w);
                assert(q.through());
                if (follow)
                    draw();
                pad(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                assert(!q.through());
            }
            if (i == 2)
            {
                pad(SDL_CONTROLLER_BUTTON_DPAD_UP);
                assert(q.through());
                draw();
                pad(SDL_CONTROLLER_BUTTON_Y);
                assert(q.hidden);
                confirm();
                assert(!q.isolated && !q.scan.proof);
                press(SDLK_SPACE);
            }
            if (follow)
                confirm();
            else
                press(SDLK_RETURN);
            assert(q.scan.held && q.isolated == (i == 2) && q.scan.proof == (i == 2));
            assert(q.scan.rejected == i && (q.scan.warning > 0.) == (i != 2));
            assert(q.save() == before && g.dispatch.balance == balance);
        }
        assert(q.voiceTime() == 0. && !q.through());
        double final = q.scan.cursor;
        press(SDLK_a);
        draw();
        assert(q.scan.cursor == final && q.voiceTime() > 0. && q.age > q.voiceTime());
        if (follow)
            back();
        else
            confirm();
        assert(!q.inspecting() && q.speaking() && q.save() == before && q.scan.proof);
        // Close without finishing the surrounding conversation. The new
        // observation was saved at the moment it was marked.
        back();
        reload();
        assert(q.scan.proof && q.save() == before && g.dispatch.balance == balance);
        walk(xz(2.85, 8.075));
        reach(F::Dokyeong);
    };
    for (bool follow : {true, false})
    {
        std::ofstream(g.save) << early;
        g.read();
        assert(!q.save() && !q.scan.proof);
        if (follow)
        {
            g.night.restore(NightRide::ticket(0, 2) | (unsigned(NightRide::Express) << 16) | (7u << 18));
            g.hands.restore(7);
            g.recital.restore(23);
            g.soundings.restore(7);
            g.soundings.restorePattern(179);
        }
        g.write();
        reload();
        g.travel(2);
        assert(!g.canVisitPier());
        g.onFoot();
        press(SDLK_m);
        assert(g.canVisitPier());
        if (follow)
            pad(SDL_CONTROLLER_BUTTON_Y);
        else
            press(SDLK_3);
        assert(!g.map && g.nearTheatre() && !g.sim.driving);
        assert((g.sim.walker - xz(-23.4, .318)).length() < .01);
        walk(xz(-10., .2));
        walk(xz(-2.73, 2.19));
        walk(xz(-2.73, 8.49));
        reach(F::Hani);
        confirm();
        assert(q.chapter == 1);
        if (follow)
            draw();
        confirm();
        assert(q.heard == 1);
        reload();
        walk(xz(2.74, 8.07));
        reach(F::Dokyeong);
        if (follow)
            inspect(follow);
        confirm();
        confirm();
        assert(q.heard == 3);
        walk(xz(0., 13.4));
        walk(xz(-8., 16.32));
        observe(F::Lead);
        walk(xz(.0, 16.32));
        observe(F::Partner);
        walk(xz(8., 16.32));
        observe(F::Young);
        assert(q.ready() && !q.rule && g.dispatch.balance == 37000);
        reach(F::Young);
        assert(q.page == F::Choice);
        pad(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        assert(q.offer == F::Interval);
        confirm();
        assert(q.page == F::Consent);
        back();
        assert(q.page == F::Choice && !q.rule);
        if (follow)
            press(SDLK_LEFT);
        draw();
        confirm();
        confirm();
        assert(q.page == F::Debut && q.rule == (follow ? F::Follow : F::Interval));
        assert(g.dispatch.balance == 37000 + F::fee);
        draw();
        confirm();
        assert(q.page == F::Gallery);
        confirm();
        confirm();
        assert(q.lens == 2);
        draw();
        back();
        reload();
        reach(F::Young);
        assert(q.page == F::Gallery);
        back();
        assert(g.dispatch.balance == 37000 + F::fee);
        walk(xz(.0, 14.2));
        walk(xz(2.99, 8.073));
        reach(F::Dokyeong);
        if (!follow)
            inspect(follow);
        assert(q.scan.proof);
        confirm();
        assert(q.reply == 2);
        reload();
        walk(xz(-2.88, 8.63));
        reach(F::Hani);
        confirm();
        assert(q.reply == 3 && q.next(g.sim.walker) == F::None);
        reload();
        g.travel(3);
        assert(g.sim.driving && g.dispatch.balance == 37000 + F::fee && !q.open());
        std::cout << "Theatre " << q.method()
                  << ": reached both crew, all cameras, gallery, follow-ups, one fee and drive away OK\n";
    }
    assert(SDL_JoystickDetachVirtual(id) == 0);
    app.events();
}

int main()
{
    state();
    audio();
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Hannam", 0, 0, 960, 540, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
