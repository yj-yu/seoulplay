// Run with a fresh XDG_DATA_HOME, an offscreen GL context and baked PC data.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <sstream>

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
    auto energy = [&](auto& song, double from, double to, bool difference = false) {
        double sum = 0.;
        for (int i = int(rate * from); i < int(rate * to); ++i)
        {
            double v = song[i * 2] - (difference ? song[i * 2 + 1] : .0);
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
        press(SDLK_1);
        assert(g.sim.driving && q.published == version);
        std::cout << "Walk, cancel, reload, premiere " << version
                  << ", Mapo, private receiver and one payment OK\n";
    }
    assert(SDL_JoystickDetachVirtual(id) == 0);
    app.events();
}

int main()
{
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
