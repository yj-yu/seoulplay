// Run through Tests/desktop_test.py with an empty, isolated profile.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
int main(int argc, char** argv)
{
    assert(argc == 2);
    fs::path root(argv[1]);
    SDL_SetMainReady();
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window* win = SDL_CreateWindow("QA", 0, 0, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(win);
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    assert(ctx);
    initGL();
    {
        Session app(win, 1536);
        app.sound.open();
        assert(app.sound.device);
        app.sound.mix(app.game, 0);
        auto& g = app.game;
        auto press = [&](SDL_Keycode key) {
            SDL_Event e{};
            e.type = SDL_KEYDOWN;
            e.key.keysym.sym = key;
            assert(SDL_PushEvent(&e) == 1);
            app.events();
        };
        auto snap = [&](std::string name) {
            app.display();
            assert(glGetError() == 0);
            std::vector<char> px(1280 * 720 * 3);
            glReadPixels(0, 0, 1280, 720, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            std::ofstream f(root / (name + ".ppm"), std::ios::binary);
            f << "P6\n1280 720\n255\n";
            for (int i = 719; i >= 0; --i)
                f.write(px.data() + i * 3840, 3840);
        };
        g.read();
        g.travel(3);
        assert(g.save == root / "SeoulPlay" / "SeoulPlay" / "records.txt");
        g.city.radius = 2;
        press(SDLK_g);
        snap("pit");
        press(SDLK_RIGHT);
        press(SDLK_RETURN);
        assert(g.touch.notice > 0 && g.paint == 0);
        press(SDLK_ESCAPE);
        assert(!g.paused);
        press(SDLK_t);
        press(SDLK_t);
        press(SDLK_t);
        assert(g.weather == 3);
        press(SDLK_F1);
        assert(g.race.active && g.flow.cars.empty());
        for (int f = 0; f < 3600 && g.race.active; f++)
        {
            Pos d = g.race.goal().p - g.sim.car;
            const double turn =
                std::clamp(std::remainder(std::atan2(d.x, d.y) - g.sim.yaw, 6.2831853) * 3., -1., 1.);
            g.tick({1., turn, g.look, f >= 232 && f < 344, false}, 0, 1. / 60);
            assert(g.flash == 0);
            if (f == 295)
                snap("nitro");
            if (g.race.pulse > .83 && g.race.passed == 2)
                snap("gate");
        }
        std::cout << "HAN race " << g.race.elapsed << "s, " << g.prize << " KRW, " << g.race.perfect
                  << " perfect\n";
        assert(g.race.finished && g.prize == 40000 && g.race.perfect > 0 && !g.rival.ahead(g.race, g.sim));
        snap("victory");
        press(SDLK_g);
        snap("funds");
        auto mouse = [&](Phone::Act a, int id) {
            auto& hits = g.touch.hits;
            auto b = std::find_if(hits.begin(), hits.end(),
                                  [&](auto& item) { return item.key == Phone::Button{a, id}; });
            assert(b != hits.end());
            auto at = b->area.middle() * g.touch.scale;
            SDL_Event e{};
            e.type = SDL_MOUSEBUTTONDOWN;
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = at.x;
            e.button.y = at.y;
            SDL_PushEvent(&e);
            app.events();
        };
        mouse(Phone::Act::Paint, 2);
        mouse(Phone::Act::Buy, 0);
        assert(g.paint == 2 && g.dispatch.balance == 15000 && !g.paused);
        press(SDLK_F1);
        assert(!g.ghost.previous.empty());
        press(SDLK_r);
        press(SDLK_m);
        assert(g.map);
        press(SDLK_ESCAPE);
        press(SDLK_ESCAPE);
        assert(g.paused);
        snap("keys");
        press(SDLK_ESCAPE);
        press(SDLK_k);
        assert(g.dispatch.active);
        press(SDLK_k);
        press(SDLK_v);
        assert(g.flying);
        press(SDLK_v);
        assert(!g.flying);
        press(SDLK_b);
        assert(g.board);
        snap("board");
        press(SDLK_RETURN);
        assert(g.dispatch.story && g.site == 16);
        snap("story");
        for (int i = 0; i < 2; i++)
        {
            g.sim.car = g.dispatch.marker();
            g.sim.carZ = g.sim.map.height(g.sim.car);
            g.dispatch.update(g.sim, .1);
        }
        g.sim.driving = false;
        g.sim.walker = g.dispatch.job().door;
        g.sim.walkerZ = g.sim.map.height(g.sim.walker);
        press(SDLK_f);
        assert(g.board && g.dispatch.book.done == 1);
        Game restored;
        restored.read();
        assert(restored.paint == 2 && restored.weather == 3 && restored.garage.medals == 17 &&
               restored.dispatch.balance == 40000 && restored.dispatch.book.done == 1);
        std::cout << "passed keyboard, garage, mouse, career, replay and audio\n";
    }
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
