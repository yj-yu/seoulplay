#include "renderer.h"
#include "hud.h"
#include "audio.h"
#include "pad.h"
#include <cstdlib>

struct Session
{
    SDL_Window* window;
    Renderer renderer;
    HUD hud;
    Game game;
    Audio sound;
    Pad pad;
    int width = 1440, height = 810;
    bool running = true, capturing = false;
    double qualityNotice = 0;
    bool qualitySaved = false;
    Session(SDL_Window* win, int resolution) : window(win), renderer(resolution) {}
    // Graphics are local to this PC. Keep captures, replays and the character save independent.
    void loadGraphics()
    {
        renderer.highQuality = true;
        if (capturing || game.save.empty())
            return;
        std::ifstream input(game.save.parent_path() / "graphics.txt", std::ios::binary);
        char data[8]{};
        input.read(data, sizeof data);
        if (!input.bad() && std::string_view(data, input.gcount()) == "fxaa\n")
            renderer.highQuality = false;
    }
    bool saveGraphics() const
    {
        if (capturing || game.save.empty())
            return false;
        const auto target = game.save.parent_path() / "graphics.txt";
        auto temp = target;
        temp += ".tmp";
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out)
            return false;
        out << (renderer.highQuality ? "ssaa4\n" : "fxaa\n");
        out.close();
        std::error_code ec;
        if (out)
        {
            fs::rename(temp, target, ec);
            if (!ec)
                return true;
        }
        fs::remove(temp, ec);
        return false;
    }
    void display()
    {
        SDL_GL_GetDrawableSize(window, &width, &height);
        if (width <= 0 || height <= 0)
            return;
        hud.screen(width, height);
        if (game.workshop.open)
        {
            BindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, width, height);
            glDisable(GL_DEPTH_TEST);
            hud.fitting(game);
            renderer.preview(game, width, height);
            return;
        }
        auto& a = game.album;
        renderer.uploadAlbum(a);
        if (a.page != Album::Closed && a.page != Album::Lens)
        {
            BindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, width, height);
            glDisable(GL_DEPTH_TEST);
            hud.book(game);
            return;
        }
        auto& pair = game.together.photos;
        if (game.together.open())
        {
            if (game.posing())
            {
                if (pair.exposing)
                {
                    renderer.takePair(game);
                    if (pair.page == Album::Review)
                        sound.shutter = 0;
                }
                if (game.posing())
                    renderer.render(game, width, height);
            }
            if (pair.page == Album::Lens)
                hud.pairLens(game, Album::crop(width, height) * hud.width / width);
            else
            {
                BindFramebuffer(GL_FRAMEBUFFER, 0);
                glViewport(0, 0, width, height);
                glDisable(GL_DEPTH_TEST);
                renderer.bindTogether(pair);
                hud.pairPrint(game);
                bind(11, renderer.portraits);
            }
            return;
        }
        renderer.render(game, width, height);
        auto& lens = game.lens;
        if (lens.open())
        {
            if (lens.pending)
            {
                lens.pending = false;
                lens.failed = !capturing && !StreetLens::store(game.save, width, height);
                lens.notice = 2.8;
                Pos uv;
                double z;
                if (!lens.failed && !lens.obstructed && game.framed(uv, z))
                {
                    lens.page = StreetLens::Credit;
                    cursor();
                }
            }
            hud.streetLens(game, renderer.supersampled, renderer.supportsHigh(width, height));
            return;
        }
        if (a.page == Album::Lens)
        {
            if (a.exposing)
                renderer.expose(a, width, height);
            if (a.page == Album::Review)
                hud.book(game);
            else
                hud.lens(game, Album::crop(width, height) * hud.width / width);
            return;
        }
        if (game.touch.page == Phone::Page::Garage)
            hud.garage(game, width, height);
        else
            hud.draw(game);
        if (qualityNotice > 0 && !game.hide)
        {
            hud.box(hud.width * .5 - 154, 38, 308, 44, HUD::dark);
            hud.text(!qualitySaved           ? "설정 저장 실패 · 이번 실행만 적용"
                     : !renderer.highQuality ? "F7    /    FXAA"
                     : renderer.supersampled ? "F7    /    4x SSAA"
                                             : "F7    /    고화질 · 원본 해상도",
                     hud.width * .5, 49, 18, HUD::white, .5);
            hud.flush();
        }
    }
    void cursor()
    {
        bool menu = (game.paused && !game.theatre.open() && !game.hands.open() && game.lens.page != StreetLens::Finder) || game.map;
        SDL_SetRelativeMouseMode(menu ? SDL_FALSE : SDL_TRUE);
        SDL_ShowCursor(menu ? SDL_ENABLE : SDL_DISABLE);
    }
    void race(int id)
    {
        game.travel(course(id).site, id);
        if (id == Neon::id)
            game.weather = 3;
        cursor();
    }
    void playPulse()
    {
        const auto& q = game.soundings;
        if (pad.pad && q.seated() && (q.beat(true) || q.beat(false)))
            SDL_GameControllerRumble(pad.pad, q.beat(false) ? 16800 : 0, q.beat(true) ? 13900 : 0, 98);
    }
    void soundingsKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& q = g.soundings;
        bool mapo = q.page == Soundings::Mapo;
        int record = q.save(), previous = q.pattern;
        auto page = q.page;
        if (code == SDLK_ESCAPE)
            q.back();
        else if (code == SDLK_n)
            g.mute = !g.mute;
        else if (code == SDLK_LEFT || code == SDLK_a)
            q.adjust(-1, 0);
        else if (code == SDLK_RIGHT || code == SDLK_d)
            q.adjust(1, 0);
        else if (code == SDLK_UP || code == SDLK_w)
            q.adjust(0, 1);
        else if (code == SDLK_DOWN || code == SDLK_s)
            q.adjust(0, -1);
        else if (code == SDLK_TAB)
            q.headphonesKey();
        else if (q.page == Soundings::Compose && code == SDLK_SPACE)
            q.tap();
        else if (q.page == Soundings::Watch && (code == SDLK_SPACE || code == SDLK_h))
            q.hidden = !q.hidden;
        else if (code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER)
            g.dispatch.balance += q.proceed();
        if (record != q.save() || previous != q.pattern || code == SDLK_n)
            g.write();
        if (q.seated() && (page != q.page || code == SDLK_TAB))
            playPulse();
        if (mapo && !q.open())
            g.source = {};
        g.interviewAge = q.age;
        g.paused = q.open();
        cursor();
    }
    void stallKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& s = g.stall;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e || code == SDLK_SPACE;
        if (code == SDLK_n)
            g.mute = !g.mute;
        if (code == SDLK_ESCAPE)
        {
            if (s.page == Hotteok::Grill)
                s.page = Hotteok::Break;
            else if (s.page == Hotteok::Break)
                s.page = Hotteok::Grill;
            else
                s.page = Hotteok::Closed;
        }
        else if (s.page == Hotteok::Break)
        {
            if (enter)
                s.page = Hotteok::Grill;
            if (code == SDLK_BACKSPACE)
                s.page = Hotteok::Closed;
        }
        else if (s.page == Hotteok::Offer || s.page == Hotteok::Grill)
        {
            if (code == SDLK_TAB)
                s.slow = !s.slow;
            if (s.page == Hotteok::Offer)
            {
                if (enter)
                    s.start();
            }
            else if (code == SDLK_LEFT || code == SDLK_RIGHT)
                s.slot = (s.slot + (code == SDLK_LEFT ? 2 : 1)) % 3;
            else if (enter)
                s.turn(s.slot);
            else if (code >= SDLK_1 && code <= SDLK_3)
                s.turn(code - SDLK_1);
        }
        else if (s.page == Hotteok::Share)
        {
            int choice = s.policy(s.id);
            if (!choice)
                choice = code == SDLK_1 ? 1 : code == SDLK_2 ? 2 : 0;
            else if (!enter)
                choice = 0;
            if (s.settle(choice))
            {
                g.dispatch.balance += s.earned;
                g.write();
            }
        }
        else if (s.page == Hotteok::Receipt && enter)
            s.page = Hotteok::Closed;
        g.paused = s.open();
        cursor();
    }
    void studioVisit(int id)
    {
        auto& g = game;
        if (!g.fm.enter(g.relay, id, g.look, g.pitch))
            return;
        g.relay.stop();
        g.request = {};
        g.paused = false;
        g.look = 0;
        g.pitch = .10;
        cursor();
    }
    void studioKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& a = g.fm;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e;
        if (code == SDLK_n)
            g.mute = !g.mute;
        else if (code == SDLK_ESCAPE)
        {
            if (a.page == Airwave::Floor)
            {
                a.page = Airwave::Outside;
                g.look = a.yaw;
                g.pitch = a.pitch;
                g.hold = 1.45;
                ++a.serial;
            }
            else
                a.page = a.page == Airwave::Consent ? Airwave::Edit : Airwave::Floor;
        }
        else if (a.page == Airwave::Floor && enter)
            a.interact();
        else if (a.page == Airwave::Interview && enter)
        {
            a.briefed = true;
            a.page = Airwave::Floor;
            g.look = 0;
            g.pitch = .13;
        }
        else if (a.page == Airwave::Edit)
        {
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
                a.col = (a.col + (code == SDLK_LEFT ? 7 : 1)) % 8;
            if (code == SDLK_UP || code == SDLK_DOWN)
                a.row = (a.row + (code == SDLK_UP ? 2 : 1)) % 3;
            if (code == SDLK_SPACE)
                a.draft ^= 1u << (a.row * 8 + a.col);
            if (enter && a.ready())
            {
                a.page = Airwave::Consent;
                a.speech = 0;
            }
        }
        else if (a.page == Airwave::Consent && (code == SDLK_1 || code == SDLK_2))
        {
            if (a.publish(code == SDLK_2))
            {
                g.dispatch.balance += Airwave::fee;
                g.write();
            }
        }
        else if (a.page == Airwave::Encore && enter)
            a.page = Airwave::Floor;
        g.paused = a.inside() && a.page != Airwave::Floor;
        cursor();
    }
    void relayKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& r = g.relay;
        bool enter = code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (r.page == Relay::Result)
        {
            if (code == SDLK_SPACE)
                return studioVisit(r.kind);
            if (enter || code == SDLK_ESCAPE)
            {
                r.stop();
                g.paused = false;
            }
        }
        else if (r.page == Relay::Decide)
        {
            if (code == SDLK_1)
                g.finishRelay();
            if (code == SDLK_2 || code == SDLK_ESCAPE)
            {
                r.page = code == SDLK_2 ? Relay::Returning : Relay::Outbound;
                g.paused = false;
                g.faceRelay();
            }
        }
        else if (code == SDLK_BACKSPACE)
        {
            r.stop();
            g.paused = false;
        }
        else if (code == SDLK_ESCAPE)
            g.paused = !g.paused;
        else if (!g.paused && enter && g.atRelay())
        {
            if (r.page == Relay::Returning)
                g.finishRelay();
            else
            {
                r.page = Relay::Decide;
                r.age = 0;
                g.paused = true;
            }
        }
        cursor();
    }
    void galleryKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& s = g.show;
        bool enter = code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER;
        bool changed = false;
        if (code == SDLK_ESCAPE)
        {
            if (s.page == Exhibition::Floor)
            {
                g.look = s.look;
                g.pitch = s.pitch;
                g.hold = 1.45;
                s.page = Exhibition::Outside;
            }
            else
                s.cancel();
        }
        else if (code == SDLK_n)
            g.mute = !g.mute;
        else if (s.page == Exhibition::Floor && enter)
            s.inspect();
        else if (s.page == Exhibition::Pick)
        {
            if (enter)
                changed = s.hang();
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
                s.select(code == SDLK_LEFT ? -1 : 1);
            if (code == SDLK_DOWN || code == SDLK_UP)
                s.select(code == SDLK_DOWN ? 5 : -5);
        }
        else if (s.page == Exhibition::Opening && (code == SDLK_1 || code == SDLK_2))
        {
            if (s.openShow(code == SDLK_1 ? 1 : 2))
            {
                g.dispatch.balance += Exhibition::fee;
                changed = true;
            }
        }
        else if (enter)
            s.cancel();
        if (changed && !capturing)
            g.write();
        g.paused = s.inside() && s.page != Exhibition::Floor;
        cursor();
    }
    void streetKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& l = g.lens;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (l.page == StreetLens::Finder && g.panorama.active())
        {
            if (l.pending)
                return;
            if (code == SDLK_ESCAPE || code == SDLK_v || code == SDLK_F6 || code == SDLK_g)
            {
                g.localCamera();
                if (code == SDLK_ESCAPE || code == SDLK_v)
                    return;
            }
            else if (code == SDLK_q || code == SDLK_e)
            {
                g.previewStop(code == SDLK_q ? -1 : 1);
                return;
            }
            else if (code == SDLK_r)
            {
                g.panorama.still = !g.panorama.still;
                return;
            }
        }
        else if (code == SDLK_v)
        {
            g.previewStop(0);
            return;
        }
        if (code == SDLK_ESCAPE || code == SDLK_F6 || (l.page == StreetLens::Receipt && enter))
        {
            if (l.page == StreetLens::Finder)
            {
                l.page = StreetLens::Closed;
                l.pending = false;
                g.paused = false;
            }
            else
            {
                l.page = StreetLens::Finder;
                l.notice = 0;
            }
            cursor();
            return;
        }
        if (l.page == StreetLens::Credit)
        {
            if (l.decide(code == SDLK_1 ? 1 : code == SDLK_2 ? 2 : 0))
            {
                g.dispatch.balance += StreetLens::fee;
                if (!capturing)
                    g.write();
            }
            return;
        }
        if (l.page != StreetLens::Finder || l.pending)
            return;
        if (code == SDLK_g)
        {
            g.show.enter(g.save, g.look, g.pitch);
            l.page = StreetLens::Closed;
            g.paused = false;
            g.look = 0;
            g.pitch = .047;
            cursor();
            return;
        }
        if (enter)
            l.pending = true;
        if (code == SDLK_SPACE)
            l.guides = !l.guides;
        if (code == SDLK_t)
            l.film = g.show.nextFilm(l.film, l);
        if (code == SDLK_f)
            l.focus = (l.focus + 1) % int(std::size(StreetLens::planes));
        if (code == SDLK_UP || code == SDLK_DOWN)
            l.zoom =
                std::clamp(l.zoom + (code == SDLK_UP ? 1 : -1), 0, int(std::size(StreetLens::focal)) - 1);
        if (code == SDLK_LEFT || code == SDLK_RIGHT)
            l.ev = std::clamp(l.ev + (code == SDLK_RIGHT ? 1 : -1), -4, 4);
    }
    void togetherKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& t = g.together;
        auto& a = t.photos;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        bool back = code == SDLK_ESCAPE || code == SDLK_l;
        if (a.page == Album::Review)
        {
            if (back)
            {
                a.page = Album::Lens;
                a.error = false;
            }
            else if (enter)
                a.keep(g.save, capturing);
        }
        else if (back || (enter && a.page == Album::Book))
        {
            a.page = Album::Closed;
            a.exposing = false;
            g.paused = g.bonds.page == Bonds::Book;
            cursor();
        }
        else if (a.page == Album::Lens && !a.exposing)
        {
            if (enter)
                a.exposing = true;
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
                t.pose = (t.pose + (code == SDLK_LEFT ? -1 : 1) + Together::Count) % Together::Count;
            if (code == SDLK_UP || code == SDLK_DOWN)
                a.zoom = std::clamp(a.zoom + (code == SDLK_UP ? 1 : -1), 0, 4);
            if (code == SDLK_t)
                a.film = (a.film + 1) % 4;
            if (code == SDLK_a || code == SDLK_d)
            {
                t.yaw += (code == SDLK_a ? -1. : 1.) * .261799388;
                t.blocked = false;
            }
        }
    }
    void albumKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& a = g.album;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (code == SDLK_ESCAPE || code == SDLK_l)
        {
            if (a.page == Album::Book)
            {
                a.page = Album::Closed;
                g.paused = false;
            }
            else
                a.page = a.page == Album::Review ? Album::Lens : Album::Book;
            a.exposing = a.error = false;
        }
        else if (a.page == Album::Lens)
        {
            if (enter)
                a.exposing = true;
            else if (code == SDLK_t)
                a.film = (a.film + 1) % 3;
            else if (code == SDLK_LEFT || code == SDLK_RIGHT)
                a.pan = std::clamp(a.pan + (code == SDLK_LEFT ? -1 : 1), -3, 3);
            else if (code == SDLK_UP || code == SDLK_DOWN)
                a.zoom = std::clamp(a.zoom + (code == SDLK_UP ? 1 : -1), 0, 4);
        }
        else if (a.page == Album::Review)
        {
            if (enter && a.keep(g.save, capturing))
            {
                g.dispatch.balance += a.award;
                g.write();
            }
        }
        else if (a.page == Album::Exhibit)
        {
            if (code == SDLK_1 || code == SDLK_2 || (code == SDLK_BACKSPACE && a.featured == a.selected))
            {
                a.featured = code == SDLK_BACKSPACE ? -1 : a.selected;
                a.automatic = code == SDLK_1;
                a.page = Album::Book;
                g.write();
            }
        }
        else
        {
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
                a.select(code == SDLK_LEFT ? -1 : 1);
            if (code == SDLK_UP || code == SDLK_DOWN)
                a.select(code == SDLK_UP ? -5 : 5);
            if (enter && g.canPose())
                a.pose();
            if (code == SDLK_SPACE && !a.shots[a.selected].empty())
            {
                a.page = Album::Exhibit;
                a.award = 0;
            }
            if (code == SDLK_m || (code == SDLK_g && a.featured >= 0))
            {
                g.hover = code == SDLK_g ? Studio::district : a.district();
                a.page = Album::Closed;
                g.paused = false;
                gridSelected = true;
                g.openMap();
            }
        }
        cursor();
    }
    void postKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& p = g.post;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (code == SDLK_ESCAPE || code == SDLK_u)
        {
            // Leave the ordinary conversation open when putting a letter away.
            p.page = Post::Closed;
            g.paused = g.visits.open();
        }
        else if (p.page == Post::Book)
        {
            if (code == SDLK_UP || code == SDLK_DOWN || code == SDLK_LEFT || code == SDLK_RIGHT)
            {
                int delta = code == SDLK_UP || code == SDLK_LEFT ? -1 : 1;
                p.selected = (p.selected + Post::count + delta) % Post::count;
            }
            else if (code == SDLK_SPACE && p.total())
            {
                p.bag = !p.bag;
                if (!capturing)
                    g.write();
            }
            else if (enter)
            {
                int id = p.target();
                p.page = Post::Closed;
                g.paused = false;
                if (g.nearbyResident() == id && g.canSpeak(id))
                {
                    g.talk();
                    if (g.visits.speaker == id && g.visits.answer(id) && p.stage() < Post::settled)
                        p.page = Post::Scene;
                }
                else
                    g.fastTravel(id);
            }
        }
        else if (p.page == Post::Receipt)
        {
            if (enter)
            {
                g.visits.speaker = -1;
                p.page = Post::Book;
            }
        }
        else if (g.visits.speaker == p.target() && !g.visits.choosing())
        {
            bool vote = p.stage() == 2;
            if (vote ? (code >= SDLK_1 && code <= SDLK_3) : enter)
            {
                g.dispatch.balance += p.advance(vote ? code - SDLK_1 + 1 : 0, g.supper);
                if (p.page == Post::Book)
                    g.visits.speaker = -1;
                if (!capturing)
                    g.write();
            }
        }
        cursor();
    }
    void supperKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& meal = g.supper;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (code == SDLK_TAB && meal.page == Supper::Memory)
            g.beginHome(meal.guest);
        else if (code == SDLK_ESCAPE || (meal.page == Supper::Memory && enter))
        {
            if (meal.page == Supper::Guests)
            {
                meal.page = Supper::Closed;
                g.paused = false;
            }
            else
                meal.page = Supper::Guests;
        }
        else if (meal.page == Supper::Guests)
        {
            int step = code == SDLK_LEFT ? -1 : code == SDLK_RIGHT ? 1 : code == SDLK_UP ? -5 :
                       code == SDLK_DOWN ? 5 : 0;
            meal.guest = DistrictStart + (meal.guest - DistrictStart + step + 25) % 25;
            if (enter)
                meal.invite(g.visits);
        }
        else if (meal.page == Supper::Bill && (code == SDLK_1 || code == SDLK_2))
        {
            if (meal.pay(code == SDLK_1, g.dispatch.balance,
                         g.garden.policy(meal.guest) == 2 || g.appeal.benefit(meal.guest, 2)) &&
                !capturing)
                g.write();
        }
        else if (enter)
            meal.cook();
        if (code == SDLK_m && (meal.page == Supper::Guests || meal.page == Supper::Memory))
        {
            meal.page = Supper::Closed;
            g.paused = false;
            g.hover = meal.guest;
            gridSelected = true;
            g.openMap();
        }
        cursor();
    }
    void bondKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& b = g.bonds;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e;
        bool back = code == SDLK_ESCAPE;
        if (b.page == Bonds::Book)
        {
            int step = code == SDLK_LEFT    ? -1
                       : code == SDLK_RIGHT ? 1
                       : code == SDLK_UP    ? -5
                       : code == SDLK_DOWN  ? 5
                                            : 0;
            if (step)
                b.id = DistrictStart +
                       (b.id - DistrictStart + step + DistrictJournal::count) % DistrictJournal::count;
            else if (back || code == SDLK_k || code == SDLK_m)
            {
                b.close();
                g.paused = false;
                g.hover = b.id;
                gridSelected = true;
                g.openMap();
            }
            else if (code == SDLK_SPACE)
                g.fastTravel(b.id);
            else if (enter || (code == SDLK_y && b.policy(b.id)))
                g.appointment(code == SDLK_y);
        }
        else if (b.page == Bonds::Walk)
        {
            if (code == SDLK_BACKSPACE)
            {
                b.close();
                g.friendWalk.stop();
                g.paused = false;
            }
            else if (back)
                g.paused = !g.paused;
            else if (!g.paused && enter && b.walked >= Bonds::stretch && g.sideBySide())
            {
                b.page = !b.leg ? Bonds::Question : Bonds::Choice;
                b.speaking = 0;
                g.paused = true;
            }
        }
        else if (b.page == Bonds::Reply && (enter || back))
        {
            b.close();
            g.friendWalk.stop();
            g.paused = false;
        }
        else if (back || (b.page == Bonds::Question && enter))
        {
            if (!back)
            {
                ++b.leg;
                b.walked = 0;
            }
            b.page = Bonds::Walk;
            g.paused = false;
        }
        else if (b.page == Bonds::Choice && b.policy(b.id))
        {
            if (enter)
            {
                b.page = Bonds::Reply;
                b.speaking = 0;
            }
        }
        else if (b.page == Bonds::Choice && (code == SDLK_1 || code == SDLK_2))
        {
            if (b.commit(code == SDLK_1 ? 1 : 2) && !capturing)
                g.write();
        }
        cursor();
    }
    void railKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& ride = g.rail;
        if (code == SDLK_TAB && g.recital.release == Resonance::Relay)
        {
            g.recital.tactile = !g.recital.tactile;
            return;
        }
        bool accept = code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (code == SDLK_n)
        {
            g.mute = !g.mute;
            if (!capturing)
                g.write();
            return;
        }
        if (ride.page == Rail::Receipt)
        {
            if (accept || code == SDLK_ESCAPE)
                g.leaveRail(true);
        }
        else if (code == SDLK_ESCAPE)
        {
            if (ride.page == Rail::Aisle)
                g.leaveRail(false);
            else
                ride.page = Rail::Aisle;
        }
        else if (ride.page == Rail::Ballot)
        {
            if (ride.choose(code == SDLK_1 ? 1 : code == SDLK_2 ? 2 : 0))
            {
                g.dispatch.balance += Rail::stipend;
                if (!capturing)
                    g.write();
            }
        }
        else if (accept)
        {
            if (ride.page == Rail::Listen)
                ride.page = Rail::Aisle;
            else
                ride.inspect();
        }
        g.paused = ride.inside() && ride.page != Rail::Aisle;
        cursor();
    }
    void catKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& c = g.cat;
        if (code == SDLK_ESCAPE)
        {
            c.page = AlleyCat::Away;
            c.purr = 0;
            g.paused = false;
        }
        else if (c.page == AlleyCat::Journal)
        {
            if (code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER)
                c.purr = 2.;
        }
        else if (code >= SDLK_1 && code <= SDLK_3)
        {
            int option = code - SDLK_1 + 1;
            if (c.page == AlleyCat::Observe)
                c.gesture(option);
            else if (c.choose(option) && !capturing)
                g.write();
        }
        cursor();
    }
    void mirrorKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& m = g.mirror;
        if (code == SDLK_ESCAPE || code == SDLK_TAB || code == SDLK_i)
            m.open = false;
        else if (code == SDLK_UP || code == SDLK_DOWN)
            m.select(m.field + (code == SDLK_UP ? -1 : 1));
        else if (code == SDLK_LEFT || code == SDLK_RIGHT)
            m.step(code == SDLK_LEFT ? -1 : 1);
        else if (code == SDLK_q || code == SDLK_e)
            m.angle += (code == SDLK_q ? -1 : 1) * .39269908;
        else if (code == SDLK_SPACE)
            m.zoom();
        else if ((code == SDLK_RETURN || code == SDLK_KP_ENTER) && g.ownsCharm(m.draft[Mirror::Charm]))
        {
            m.worn = m.draft;
            m.open = false;
            if (!capturing)
                g.write();
        }
        cursor();
    }
    void greenhouseKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& plot = g.garden;
        bool enter = code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER;
        if (code == SDLK_ESCAPE)
        {
            if (plot.page == Greenhouse::Aisle)
            {
                plot.page = Greenhouse::Outside;
                g.look = plot.oldLook;
                g.pitch = plot.oldPitch;
            }
            else
                plot.page = Greenhouse::Aisle;
        }
        else if (plot.page == Greenhouse::Aisle && enter)
            plot.inspect();
        else if (plot.page == Greenhouse::Valves)
        {
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
                plot.cursor = (plot.cursor + (code == SDLK_LEFT ? 2 : 1)) % 3;
            if (enter || code == SDLK_SPACE)
                plot.transfer(code == SDLK_SPACE);
        }
        else if (plot.page == Greenhouse::Dispatch && (code == SDLK_1 || code == SDLK_2))
        {
            g.dispatch.balance += plot.deliver(code == SDLK_1 ? 1 : 2);
            if (!capturing)
                g.write();
        }
        else if (plot.page == Greenhouse::Receipt && enter)
            plot.page = Greenhouse::Aisle;
        g.paused = plot.inside() && plot.page != Greenhouse::Aisle;
        cursor();
    }
    void roomKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& r = g.room;
        if (code == SDLK_ESCAPE)
        {
            if (r.page == Room::Floor)
            {
                r.page = Room::Outside;
                g.look = r.streetLook;
                g.pitch = r.streetPitch;
                g.hold = 1.45;
            }
            else
                r.page = Room::Floor;
        }
        else if (code == SDLK_SPACE && r.page == Room::Desk && r.cursor == 2 && Room::variant(g.post, 2) >= 0)
            r.playing = !r.playing;
        else if (r.page == Room::Floor)
        {
            if (code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER)
                r.inspect(g.weather, g.album, g.post);
        }
        else if (code == SDLK_LEFT || code == SDLK_UP || code == SDLK_RIGHT || code == SDLK_DOWN)
            r.select(code == SDLK_LEFT || code == SDLK_UP ? -1 : 1, g.album);
        else if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e)
        {
            if (r.page == Room::Bed)
                g.weather = r.cursor;
            if (r.page == Room::Frame)
                r.photo = r.cursor - 1;
            if (!capturing && r.page != Room::Desk)
                g.write();
            r.page = Room::Floor;
        }
        g.paused = r.inside() && r.page != Room::Floor;
        cursor();
    }
    void companionKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& f = g.friendWalk;
        bool back = code == SDLK_ESCAPE,
             enter = code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e;
        if (g.map)
        {
            if (back || code == SDLK_m)
                g.map = false;
            else if (code == SDLK_SPACE)
                g.fastTravel(g.hover);
            else if (code == SDLK_LEFT || code == SDLK_RIGHT || code == SDLK_UP || code == SDLK_DOWN)
            {
                int step = code == SDLK_LEFT || code == SDLK_UP ? -1 : 1;
                gridSelected = true;
                g.selectDistrict(DistrictStart + (g.hover - DistrictStart + step + DistrictJournal::count) %
                                                     DistrictJournal::count);
            }
        }
        else if (f.page == Companion::Off)
        {
            f.guest = g.portraitSite();
            f.page = Companion::Invite;
        }
        else if (f.page == Companion::Invite)
        {
            if (back)
                f.stop();
            else if (enter)
                g.startTogether();
        }
        else if (f.page == Companion::Walk)
        {
            if (back)
                g.paused = !g.paused;
            else if (code == SDLK_BACKSPACE)
            {
                f.stop();
                g.paused = false;
            }
            else if (!g.paused && code == SDLK_m)
            {
                if (!f.policy(f.guest))
                    g.hover = f.host();
                gridSelected = true;
                g.openMap();
            }
            else if (!g.paused && enter)
                g.introduce();
        }
        else if (f.page == Companion::Meet)
        {
            if (back)
            {
                f.page = Companion::Walk;
                g.paused = false;
            }
            else if (code == SDLK_1 || code == SDLK_2)
            {
                g.dispatch.balance += f.decide(code == SDLK_1 ? 1 : 2);
                if (!capturing)
                    g.write();
            }
        }
        else if (back || enter)
        {
            f.stop();
            g.paused = false;
            if (enter)
                g.talk();
        }
        cursor();
    }
    void surveyKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& f = g.freq;
        bool back = code == SDLK_ESCAPE;
        bool accept = code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e;
        switch (f.page)
        {
        case Frequency::Closed:
            f.site = g.portraitSite();
            f.page = f.policy(f.site) ? Frequency::Memory : Frequency::Brief;
            break;
        case Frequency::Brief:
            if (back)
                f.page = Frequency::Closed;
            else if (accept)
                g.startSurvey();
            break;
        case Frequency::Field:
            if (back)
                g.paused = !g.paused;
            else if (code == SDLK_BACKSPACE)
            {
                f.page = Frequency::Closed;
                g.paused = false;
            }
            else if (!g.paused && accept && g.atRobot())
            {
                f.page = Frequency::Choice;
                g.paused = true;
            }
            break;
        case Frequency::Choice:
            if (back)
            {
                f.page = Frequency::Field;
                g.paused = false;
            }
            else if (code == SDLK_1 || code == SDLK_2)
            {
                g.dispatch.balance += f.decide(code == SDLK_1 ? 1 : 2);
                if (!capturing)
                    g.write();
            }
            break;
        case Frequency::Memory:
        case Frequency::Result:
            if (back || accept)
            {
                g.paused = f.page == Frequency::Memory;
                f.page = Frequency::Closed;
            }
            break;
        }
        cursor();
    }
    void appealKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& a = g.appeal;
        bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        int step = code == SDLK_UP || code == SDLK_LEFT      ? -1
                   : code == SDLK_DOWN || code == SDLK_RIGHT ? 1
                                                             : 0;
        if (code == SDLK_ESCAPE || (a.page == Appeal::Statement && a.ending && enter))
            a.page = Appeal::Closed;
        else if (a.page == Appeal::File)
        {
            a.cursor = (a.cursor + step + Appeal::Count) % Appeal::Count;
            if (enter && (a.started || a.cursor == Appeal::Sora))
            {
                g.paused = false;
                if (Appeal::roles[a.cursor] < 0)
                    g.fastTravel(Appeal::sites[a.cursor]);
                else
                {
                    g.onFoot();
                    if (a.cursor == Appeal::Maru)
                        g.startWalk(Shelter::door + Pos{-8, -4}, std::atan2(-15., 15.));
                }
            }
        }
        else if (a.page == Appeal::Receipt)
        {
            if (enter)
            {
                g.shelter.speaker = -1;
                a.page = Appeal::Closed;
            }
        }
        else
        {
            int previous = a.save();
            if (a.page == Appeal::Statement && enter)
                a.record();
            else if (a.page == Appeal::Ledger)
            {
                a.row = (a.row + step + Appeal::rows) % Appeal::rows;
                if (enter)
                    a.match();
            }
            else if (a.page == Appeal::Verdict && code >= SDLK_1 && code <= SDLK_3 &&
                     a.decide(code - SDLK_1 + 1))
            {
                g.dispatch.balance += Appeal::fee;
                g.interviewAge = 0;
            }
            if (a.page == Appeal::File)
                g.shelter.speaker = g.visits.speaker = -1;
            if (a.save() != previous && !capturing)
                g.write();
        }
        if (!a.open())
            g.interviewAge = 0;
        g.paused = a.open() || g.shelter.open() || g.visits.open();
        cursor();
    }
    void recitalKey(SDL_Keycode code)
    {
        auto& g = game;
        auto& r = g.recital;
        const bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
        int step = code == SDLK_LEFT ? -1 : code == SDLK_RIGHT ? 1 : 0;
        if (code == SDLK_n)
        {
            g.mute = !g.mute;
            if (!capturing)
                g.write();
        }
        else if (code == SDLK_TAB)
            r.tactile = !r.tactile;
        else if (code == SDLK_h || code == SDLK_SPACE)
            r.hidden = !r.hidden;
        else if (code == SDLK_ESCAPE || (r.mobile() && r.station() == Resonance::Exit &&
                                         (code == SDLK_e || enter)))
        {
            if (r.mobile())
            {
                g.look = r.yaw;
                g.pitch = r.pitch;
                g.hold = 1.45;
                r.turn(Resonance::Outside);
            }
            else
                r.turn(Resonance::Floor);
        }
        else if (r.page == Resonance::Master)
        {
            if (step)
                r.toggle();
            else if (enter)
            {
                r.publish();
                if (!capturing)
                    g.write();
            }
        }
        else if (r.page == Resonance::Receipt)
        {
            if (step)
                r.next(step);
            else if (code == SDLK_e || enter)
                r.turn(Resonance::Floor);
        }
        else if (code == SDLK_e || enter)
        {
            if (r.mobile())
                r.listen();
            else if (r.page == Resonance::Audition)
                r.toggle();
        }
        g.paused = r.inside() && !r.mobile();
        cursor();
    }
    void key(SDL_Keycode code)
    {
        auto& g = game;
        if (code == SDLK_F11)
        {
            bool fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
            SDL_SetWindowFullscreen(window, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            return;
        }
        if (code == SDLK_F7 && !g.lens.pending)
        {
            renderer.highQuality = !renderer.highQuality;
            qualitySaved = saveGraphics();
            qualityNotice = capturing ? 0 : 1.8;
            return;
        }
        if (g.theatre.open())
        {
            g.theatreInput(code);
            cursor();
            return;
        }
        if (g.hands.open())
        {
            auto previous = g.hands.sequence;
            g.clinicInput(code);
            if (pad.pad && g.hands.sequence != previous)
            {
                int note = g.hands.instrument;
                SDL_GameControllerRumble(pad.pad, note < 0 ? 11900 : note >= 6 ? 8700 : 2900, 2500,
                                         note < 0 ? 149 : note >= 6 ? 98 : 46);
            }
            cursor();
            return;
        }
        if (g.night.open())
            return g.nightInput(code);
        if (g.recital.inside())
            return recitalKey(code);
        if (g.soundings.open())
            return soundingsKey(code);
        if (g.source.open())
        {
            if (g.followUpAtMapo() && (code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER))
            {
                g.soundings.later();
                g.interviewAge = 0;
                return;
            }
            const bool record = code == SDLK_f && Testimony::assigned(g.dispatch) && g.dispatch.ready(g.sim);
            if (record || code == SDLK_ESCAPE || code == SDLK_e || code == SDLK_RETURN || code == SDLK_KP_ENTER)
            {
                g.source = {};
                g.paused = false;
                if (record)
                    g.interact();
                cursor();
            }
            return;
        }
        if (g.appeal.open())
            return appealKey(code);
        if (g.together.open())
            return togetherKey(code);
        if (code == SDLK_l && g.canPoseTogether())
        {
            g.together.begin(g.friendWalk.guest, g.look);
            g.paused = true;
            cursor();
            return;
        }
        if (code == SDLK_l && g.bonds.page == Bonds::Book && g.together.has(g.bonds.id))
        {
            g.together.photos.show(g.bonds.id);
            return;
        }
        if (g.stall.open())
            return stallKey(code);
        if (g.fm.inside())
            return studioKey(code);
        if (g.relay.active() && (g.relay.modal() || g.paused ||
                                 (code != SDLK_c && code != SDLK_n && code != SDLK_t && code != SDLK_h)))
            return relayKey(code);
        if (g.show.inside())
            return galleryKey(code);
        if (g.lens.open())
            return streetKey(code);
        if (code == SDLK_F6 && g.canPhotograph())
        {
            g.lens.begin(g.nearbyResident(), g.look);
            g.paused = true;
            cursor();
            return;
        }
        if (g.rail.inside())
            return railKey(code);
        if (code == SDLK_j && g.notebookAvailable())
        {
            g.boardRail();
            cursor();
            return;
        }
        if (g.cat.open())
            return catKey(code);
        if (g.mirror.open)
            return mirrorKey(code);
        if (g.bonds.page != Bonds::Closed)
            return bondKey(code);
        if (code == SDLK_k && g.notebookAvailable())
        {
            g.bonds.page = Bonds::Book;
            g.bonds.id = g.hover;
            g.paused = true;
            g.map = false;
            cursor();
            return;
        }
        if (g.garden.inside())
            return greenhouseKey(code);
        if (g.room.inside())
            return roomKey(code);
        if (g.friendWalk.active())
        {
            bool setting = code == SDLK_t || code == SDLK_h || code == SDLK_c || code == SDLK_n;
            if (g.friendWalk.page != Companion::Walk || g.map || !(g.paused ? code == SDLK_x : setting))
                return companionKey(code);
        }
        if (g.freq.page == Frequency::Field)
        {
            if (code != SDLK_n && code != SDLK_c && code != SDLK_h && !(g.paused && code == SDLK_x))
                return surveyKey(code);
        }
        else if (g.freq.page != Frequency::Closed || (code == SDLK_o && g.canSurvey()))
            return surveyKey(code);
        if (code == SDLK_y && g.canSurvey())
            return companionKey(code);
        if (code == SDLK_g && g.post.page == Post::Book)
        {
            g.post.page = Post::Closed;
            g.appeal.file();
            return;
        }
        if (g.post.page != Post::Closed)
            return postKey(code);
        if (code == SDLK_u && g.walkingFree() && !g.map && !g.home.active() && !g.gig.open())
        {
            if (g.visits.open() && !g.visits.choosing())
            {
                int route = g.post.routeFor(g.visits.speaker);
                if (route >= 0)
                {
                    g.post.selected = route;
                    g.post.page = Post::Scene;
                }
            }
            else if (!g.paused)
            {
                g.paused = true;
                g.post.page = Post::Book;
            }
            cursor();
            return;
        }
        if (g.home.open())
        {
            if (code == SDLK_ESCAPE || (g.home.page == HomeWalk::Result &&
                                        (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e)))
                g.homeChoice(0);
            else if (g.home.page != HomeWalk::Result && (code == SDLK_1 || code == SDLK_2))
            {
                if (g.homeChoice(code == SDLK_1 ? 1 : 2) && !capturing)
                    g.write();
            }
            cursor();
            return;
        }
        if (g.supper.open())
            return supperKey(code);
        if (code == SDLK_TAB && !g.gig.open() &&
            ((g.visits.open() && !g.visits.choosing()) || g.studioConversation()))
        {
            g.beginHome(g.portraitSite());
            cursor();
            return;
        }
        if (g.home.active() && !g.map && !g.paused && code == SDLK_BACKSPACE)
        {
            g.home.stop();
            return;
        }
        if (g.album.page != Album::Closed)
            return albumKey(code);
        if (code == SDLK_l && g.walkingFree() && !g.gig.open())
        {
            bool interview = g.visits.open() && !g.visits.choosing();
            if (!g.paused || interview || g.studioConversation())
            {
                int id = g.nearbyResident();
                bool shortcut = interview || g.studioConversation();
                if (interview)
                    g.respondToResident(0);
                if (g.studioConversation())
                    g.studioReply(0);
                g.album.show(g.map || id < 0 ? g.hover : id);
                if (shortcut && g.canPose())
                    g.album.pose();
                g.map = false;
                g.paused = true;
                cursor();
                return;
            }
        }
        auto& outfit = g.workshop;
        if (outfit.open)
        {
            if (code == SDLK_TAB && !outfit.confirm)
            {
                g.mirror.show();
                return;
            }
            if (code == SDLK_ESCAPE && outfit.confirm)
                outfit.confirm = false;
            else if (code == SDLK_ESCAPE || code == SDLK_i)
                g.paused = outfit.open = false;
            else if (code == SDLK_UP || code == SDLK_DOWN)
                outfit.select(code == SDLK_UP ? -1 : 1);
            else if (code == SDLK_LEFT || code == SDLK_RIGHT)
                outfit.rotation += code == SDLK_LEFT ? -.52359878 : .52359878;
            else if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
            {
                if (outfit.apply(g.visits, g.dispatch.balance))
                    g.write();
            }
            else if (code == SDLK_m && outfit.nextContact(g.visits) >= 0)
            {
                g.hover = outfit.nextContact(g.visits);
                g.paused = outfit.open = false;
                gridSelected = true;
                g.openMap();
            }
            cursor();
            return;
        }
        if (code == SDLK_i && !g.paused && !g.map && g.walkingFree())
        {
            outfit.show();
            g.paused = true;
            cursor();
            return;
        }
        if (g.studio.open())
        {
            bool confirm = code == SDLK_RETURN || code == SDLK_KP_ENTER;
            if (code == SDLK_ESCAPE || (g.studio.done() && (confirm || code == SDLK_e)))
                g.studioReply(0);
            else if (g.studio.page == Studio::Align)
            {
                if (confirm)
                    g.studioReply(1);
                else if (code == SDLK_LEFT || code == SDLK_RIGHT)
                    g.studio.adjust(code == SDLK_LEFT ? -1 : 1, 0);
                else if (code == SDLK_UP || code == SDLK_DOWN)
                    g.studio.adjust(0, code == SDLK_UP ? -1 : 1);
            }
            else if (code == SDLK_1 || code == SDLK_2)
                g.studioReply(code - SDLK_1 + 1);
            cursor();
            return;
        }
        if (g.gig.open())
        {
            auto& gig = g.gig;
            bool enter = code == SDLK_RETURN || code == SDLK_KP_ENTER;
            if (code == SDLK_ESCAPE)
            {
                if (gig.page == Busking::Live)
                    gig.page = Busking::Break;
                else
                {
                    gig.page = Busking::Closed;
                    g.respondToResident(0);
                }
            }
            else if (gig.page == Busking::Live && (code == SDLK_LEFT || code == SDLK_RIGHT))
                gig.tap(g.song(), code == SDLK_RIGHT);
            else if (gig.page == Busking::Break && enter)
                gig.page = Busking::Live;
            else if ((gig.page == Busking::Ready || gig.page == Busking::Retry) && enter)
                gig.start();
            else if (gig.page == Busking::Offer && (code == SDLK_1 || code == SDLK_2))
                g.sign(code == SDLK_1 ? 1 : 2);
            else if (gig.page == Busking::Result && code == SDLK_SPACE)
                gig.start();
            else if (gig.page == Busking::Result && (enter || code == SDLK_m))
            {
                gig.page = Busking::Closed;
                g.respondToResident(0);
                if (code == SDLK_m)
                {
                    g.hover = Busking::radio;
                    gridSelected = true;
                    g.openMap();
                }
            }
            cursor();
            return;
        }
        if (code == SDLK_g && g.appealContact() >= 0)
        {
            g.appeal.meet(g.appealContact());
            g.interviewAge = 0;
            return;
        }
        if (g.visits.open())
        {
            if (code == SDLK_SPACE && g.visits.speaker == Busking::club && g.song())
            {
                g.gig.begin();
                return;
            }
            if (code == SDLK_ESCAPE ||
                (!g.visits.choosing() && (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e)))
                g.respondToResident(0);
            else if (code == SDLK_1 || code == SDLK_2)
                g.respondToResident(code - SDLK_1 + 1);
            cursor();
            return;
        }
        if (g.shelter.open())
        {
            if (code == SDLK_ESCAPE)
                g.reply(0);
            else if (!g.shelter.choice() && (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_e))
                g.reply(1);
            else if (g.shelter.choice() && code >= SDLK_1 && code <= SDLK_3)
                g.reply(code - SDLK_1 + 1);
            cursor();
            return;
        }
        if (g.touch.page == Phone::Page::Garage)
        {
            if (code == SDLK_LEFT || code == SDLK_RIGHT)
            {
                g.touch.paint = (g.touch.paint + (code == SDLK_LEFT ? 5 : 1)) % 6;
                g.touch.notice = 0;
            }
            if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
            {
                if (!g.garage.equip(g.touch.paint, g.dispatch))
                {
                    g.touch.flash(2);
                    return;
                }
                g.paint = g.garage.selected;
                g.write();
            }
            else if (code != SDLK_ESCAPE && code != SDLK_g)
                return;
            g.touch.open(Phone::Page::Road);
            g.paused = false;
            cursor();
            return;
        }
        if (g.request.phase == Request::Offer)
        {
            if (code == SDLK_TAB)
            {
                g.relay.ledger = !g.relay.ledger;
                g.fm.id = g.relay.kind;
            }
            else if (g.relay.ledger)
            {
                auto& a = g.fm;
                if (code == SDLK_UP || code == SDLK_DOWN)
                    a.id = (a.id + (code == SDLK_UP ? 7 : 1)) % 8;
                if (code == SDLK_SPACE)
                    return studioVisit(a.id);
                if (code == SDLK_r && a.recorded())
                {
                    a.listening = a.listening == a.id ? -1 : a.id;
                    a.subtitle = a.listening < 0 ? 0 : 9.;
                    ++a.serial;
                }
                if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_ESCAPE)
                    g.relay.ledger = false;
            }
            else if (code == SDLK_SPACE)
                g.beginRelay();
            else if ((code == SDLK_RETURN || code == SDLK_KP_ENTER) && g.request.preview.live())
                g.answer(true);
            else if (code == SDLK_ESCAPE || code == SDLK_e)
                g.answer(false);
            cursor();
            return;
        }
        if (g.board)
        {
            auto& job = g.dispatch;
            if (code == SDLK_TAB || (g.echo.open && code == SDLK_ESCAPE))
            {
                g.echo.open = !g.echo.open;
                g.echo.notice = 0;
            }
            else if (g.echo.open && code != SDLK_b)
            {
                if ((code == SDLK_1 || code == SDLK_2) && g.echo.choose(code == SDLK_1 ? 1 : 2))
                    g.write();
            }
            else if (code == SDLK_ESCAPE || code == SDLK_b)
                g.board = g.paused = false;
            else if (job.book.decide())
            {
                if (code == SDLK_1 || code == SDLK_2)
                {
                    job.book.choose(code == SDLK_1);
                    g.openBoard();
                    g.write();
                }
            }
            else if (code == SDLK_SPACE && !job.book.ended() && (!(job.active && job.story) || job.inbound()))
                g.courier(true);
            else if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
            {
                if (job.book.ended() || (job.story && job.active))
                    g.board = g.paused = false;
                else
                    g.investigate();
            }
            cursor();
            return;
        }
        if (code == SDLK_b && !g.map)
        {
            g.openBoard();
            cursor();
            return;
        }
        if (code == SDLK_g && !g.map)
        {
            g.touch.open(Phone::Page::Garage);
            g.touch.paint = g.paint;
            g.touch.notice = 0;
            g.paused = true;
            cursor();
            return;
        }
        if (code == SDLK_ESCAPE)
        {
            if (g.map)
                g.map = false;
            else
                g.paused = !g.paused;
            cursor();
            return;
        }
        if (code >= SDLK_F1 && code <= SDLK_F5)
        {
            race(code - SDLK_F1);
            return;
        }
        if (g.paused)
        {
            if (code == SDLK_x)
                running = false;
            return;
        }
        if (code == SDLK_m)
        {
            if (tileOf(g.sim.car) == Neon::key)
                return;
            if (g.map)
                g.map = false;
            else
                g.openMap();
            gridSelected = false;
            cursor();
            return;
        }
        if (g.map)
        {
            if (code == SDLK_3 && g.canVisitPier())
            {
                g.visitPier();
                cursor();
                return;
            }
            if (code == SDLK_h)
            {
                g.enterRoom();
                cursor();
                return;
            }
            if (code == SDLK_d && g.walkingFree())
            {
                g.visitDiner();
                cursor();
                return;
            }
            if (code == SDLK_TAB && g.workshop.guide() && g.walkingFree())
            {
                gridSelected = true;
                g.nextResident();
            }
            if (code == SDLK_BACKSPACE)
                g.clearRoute();
            if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
                g.visit();
            if (code == SDLK_SPACE)
                g.fastTravel(g.hover);
            if (code == SDLK_LEFT || code == SDLK_UP || code == SDLK_RIGHT || code == SDLK_DOWN)
            {
                int step = code == SDLK_LEFT || code == SDLK_UP ? -1 : 1;
                gridSelected = true;
                g.selectDistrict(DistrictStart + (g.hover - DistrictStart + step + DistrictJournal::count) %
                                                     DistrictJournal::count);
            }
            cursor();
            return;
        }
        if (code >= SDLK_1 && code <= SDLK_9)
        {
            if (code == SDLK_4)
                g.onFoot();
            else
                g.travel(code - SDLK_1);
            return;
        }
        switch (code)
        {
        case SDLK_q:
            g.wave();
            break;
        case SDLK_z:
            g.replay.press(g.race);
            break;
        case SDLK_j:
            race((g.race.id + (g.race.finished ? 1 : 0)) % TotalEvents);
            break;
        case SDLK_f:
            g.interact();
            cursor();
            break;
        case SDLK_e:
            g.talk();
            playPulse();
            cursor();
            break;
        case SDLK_k:
            g.courier();
            break;
        case SDLK_t:
            g.weather = (g.weather + 1) % 4;
            g.write();
            break;
        case SDLK_p:
            do
            {
                g.paint = (g.paint + 1) % 6;
            } while (!g.garage.has(g.paint));
            g.garage.selected = g.paint;
            g.write();
            break;
        case SDLK_r:
            g.travel(g.site);
            break;
        case SDLK_v:
            g.switchFlight();
            break;
        case SDLK_c:
            g.view = (g.view + 1) % 3;
            break;
        case SDLK_n:
            g.mute = !g.mute;
            g.write();
            break;
        case SDLK_h:
            g.hide = !g.hide;
            break;
        }
    }
    bool gridSelected = false;
    void pointer(int x, int y)
    {
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        if (w <= 0 || h <= 0)
            return;
        hud.screen(w, h);
        double mx = x / double(w), my = y / double(h);
        if (!gridSelected && hud.onMap(mx, my))
        {
            int id = hud.nearest(mx, my);
            if ((hud.mapPoint(mx, my) - DistrictJournal::stop(id)).length() * hud.mapSize() / 40000. <= 16)
                game.selectDistrict(id);
        }
    }
    void events()
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            switch (e.type)
            {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_CONTROLLERDEVICEADDED:
            case SDL_CONTROLLERDEVICEREMOVED:
                pad.connect();
                break;
            case SDL_CONTROLLERAXISMOTION:
                if (pad.railPressed(e.caxis))
                {
                    if (game.panorama.active())
                        key(SDLK_e);
                    else if (game.notebookAvailable())
                        key(SDLK_j);
                    else if (game.canPhotograph())
                        key(SDLK_F6);
                }
                if (pad.wavePressed(e.caxis))
                {
                    if (game.panorama.active())
                        key(SDLK_q);
                    else if (game.notebookAvailable())
                        key(SDLK_k);
                    else
                        game.wave();
                }
                break;
            case SDL_CONTROLLERBUTTONDOWN: {
                auto code = pad.key(e.cbutton, game);
                if (game.map && pad.pad)
                {
                    if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.pad)) != e.cbutton.which)
                        break;
                    switch (e.cbutton.button)
                    {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        key(SDLK_LEFT);
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        key(SDLK_RIGHT);
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                        key(SDLK_RETURN);
                        break;
                    case SDL_CONTROLLER_BUTTON_A:
                        key(SDLK_SPACE);
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        key(SDLK_TAB);
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        key(game.canVisitPier() ? SDLK_3 : SDLK_BACKSPACE);
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        key(SDLK_ESCAPE);
                        break;
                    default:
                        key(code);
                        break;
                    }
                }
                else
                    key(code);
                break;
            }
            case SDL_KEYDOWN:
                if (!e.key.repeat)
                    key(e.key.keysym.sym);
                break;
            case SDL_WINDOWEVENT:
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED &&
                    (game.night.open() || game.recital.mobile() || game.fm.page == Airwave::Floor ||
                     game.show.page == Exhibition::Floor ||
                     game.room.page == Room::Floor || game.garden.page == Greenhouse::Aisle ||
                     game.rail.page == Rail::Aisle))
                {
                    game.paused = false;
                    cursor();
                }
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && !game.map)
                {
                    if (game.stall.page == Hotteok::Grill)
                        game.stall.page = Hotteok::Break;
                    if (game.gig.page == Busking::Live)
                        game.gig.page = Busking::Break;
                    game.paused = true;
                    cursor();
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (game.lens.page == StreetLens::Finder && e.button.button == SDL_BUTTON_LEFT)
                {
                    key(SDLK_RETURN);
                    break;
                }
                if (game.touch.page == Phone::Page::Garage && e.button.button == SDL_BUTTON_LEFT)
                {
                    int w, h;
                    SDL_GetWindowSize(window, &w, &h);
                    auto& t = game.touch;
                    auto action = t.hit({t.w * e.button.x / std::max(1, w), t.h * e.button.y / std::max(1, h)});
                    if (action.action == Phone::Act::Paint)
                    {
                        t.paint = action.value;
                        t.notice = 0;
                    }
                    if (action.action == Phone::Act::Buy)
                        key(SDLK_RETURN);
                    if (action.action == Phone::Act::Pause)
                        key(SDLK_ESCAPE);
                }
                else if (game.map &&
                         (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT))
                {
                    int w, h;
                    SDL_GetWindowSize(window, &w, &h);
                    if (w <= 0 || h <= 0)
                        break;
                    hud.screen(w, h);
                    double mx = e.button.x / double(w), my = e.button.y / double(h);
                    int item = hud.gridHit(mx, my);
                    if (item >= 0 && e.button.button == SDL_BUTTON_LEFT)
                    {
                        gridSelected = true;
                        game.selectDistrict(item);
                    }
                    else if (game.canVisitPier() && hud.pierHit(mx, my) && e.button.button == SDL_BUTTON_LEFT)
                        key(SDLK_3);
                    else if (game.notebookAvailable() && hud.railHit(mx, my) &&
                             e.button.button == SDL_BUTTON_LEFT)
                        key(SDLK_j);
                    else if (hud.visitHit(mx, my) && e.button.button == SDL_BUTTON_LEFT)
                    {
                        if (!game.sim.driving && !game.flying)
                            game.fastTravel(game.hover);
                        else
                            game.visit();
                        cursor();
                    }
                    else if (hud.onMap(mx, my))
                    {
                        gridSelected = false;
                        if (e.button.button == SDL_BUTTON_RIGHT)
                            game.pin(hud.mapPoint(mx, my));
                        else
                            game.fastTravel(hud.nearest(mx, my));
                        cursor();
                    }
                }
                break;
            case SDL_MOUSEMOTION:
                if (game.theatre.open())
                {
                    if (game.theatre.page == FlightStory::Focus)
                        game.theatre.move(e.motion.xrel * .00124, -e.motion.yrel * .00124);
                }
                else if (game.hands.open())
                    game.hands.look(e.motion.xrel * .0031, e.motion.yrel * .0027);
                else if (game.night.open() && !game.paused)
                    game.night.look(e.motion.xrel * .0029, e.motion.yrel * .0029);
                else if (game.lens.open())
                    game.lens.turn(e.motion.xrel * .0029, e.motion.yrel * .0029);
                else if (game.map)
                    pointer(e.motion.x, e.motion.y);
                else if (!game.paused)
                {
                    game.look += e.motion.xrel * .0029;
                    game.tiltView(e.motion.yrel * .0029);
                    game.hold = 1.45;
                }
                break;
            }
        }
    }
    void play()
    {
        game.read();
        loadGraphics();
        game.onFoot();
        sound.open();
        cursor();
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0)
            pad.connect();
        Uint64 then = SDL_GetPerformanceCounter();
        while (running)
        {
            events();
            auto now = SDL_GetPerformanceCounter();
            double dt = std::min(.125, double(now - then) / SDL_GetPerformanceFrequency());
            then = now;
            const Uint8* keys = SDL_GetKeyboardState(nullptr);
            auto axis = [&](SDL_Scancode a, SDL_Scancode b) { return double(keys[a]) - keys[b]; };
            AfterRain::Controls input{axis(SDL_SCANCODE_W, SDL_SCANCODE_S),
                                      axis(SDL_SCANCODE_D, SDL_SCANCODE_A), game.look,
                                      keys[SDL_SCANCODE_LSHIFT] != 0, keys[SDL_SCANCODE_SPACE] != 0};
            double climb = axis(SDL_SCANCODE_E, SDL_SCANCODE_Q);
            if (game.lens.open())
                game.lens.turn(dt * 2.2 * (input.turn + pad.axis(SDL_CONTROLLER_AXIS_RIGHTX)),
                               dt * 1.46 * (-input.gas + pad.axis(SDL_CONTROLLER_AXIS_RIGHTY)));
            else
                pad.apply(game, input, climb, dt);
            double impact = game.flash;
            qualityNotice = std::max(0., qualityNotice - dt);
            int beat = game.soundings.marker();
            bool train = game.rail.inside();
            double start = train ? game.rail.age : game.recital.clock;
            auto page = game.night.page;
            int flash = game.theatre.sequence;
            game.tick(input, climb, dt);
            if (pad.pad && flash != game.theatre.sequence && game.theatre.cue == 4)
                SDL_GameControllerRumble(pad.pad, 7400, 3100, 163);
            if (pad.pad && page != game.night.page && game.night.platform() >= 0)
                SDL_GameControllerRumble(pad.pad, 6300, 2900, 85);
            if (pad.pad && (train || game.recital.inside()))
            {
                double end = train ? game.rail.age : game.recital.clock;
                int notes = game.recital.strikes(start, end, train);
                if (notes)
                    SDL_GameControllerRumble(pad.pad, notes & 2 ? 10700 : notes & 1 ? 6600 : 0,
                                             notes & 4 ? 7500 : notes & 1 ? 4000 : 0, 61);
            }
            if (beat != game.soundings.marker())
                playPulse();
            if (pad.pad && game.flash > impact)
                SDL_GameControllerRumble(pad.pad, 41000, 25000, 155);
            sound.mix(game, 0);
            display();
            SDL_GL_SwapWindow(window);
            if (game.paused || game.map)
                SDL_Delay(12);
        }
        game.write();
    }
    // Fixed-step local replay. Each frame uses the same renderer and simulation as play().
    #include "night_capture.inl"
    #include "hand_capture.inl"
    #include "han_capture.inl"
    void captureRecital(const std::string& mode)
    {
        auto& g = game;
        auto& r = g.recital;
        g.startWalk(ListeningArcade::threshold, .4229);
        if (!g.atRecital())
            throw std::runtime_error("Listening room door blocked");
        key(SDLK_e);
        if (!r.mobile())
            throw std::runtime_error("Listening room did not open");
        if (mode == "domeEntry")
            return;
        if (mode == "dome" || mode == "domeSky" || mode == "domeDoor")
        {
            r.hidden = true;
            if (mode == "domeSky")
                g.pitch = -1.086;
            if (mode == "domeDoor")
            {
                g.look = 3.14159;
                r.feet = {0, -.5};
                g.pitch = -.062;
            }
            return;
        }
        for (int i : {0, 1, 2})
        {
            r.feet = Resonance::head[i] * .71;
            key(SDLK_e);
            if (r.page != Resonance::Audition)
                throw std::runtime_error("Listening station out of reach");
            if (mode == "domeTrack" && i == 1)
                return;
            key(SDLK_RETURN);
        }
        r.feet = {};
        key(SDLK_e);
        if (r.page != Resonance::Master)
            throw std::runtime_error("Listening floor out of reach");
        if (mode == "domeMix")
            return;
        key(SDLK_RIGHT);
        if (mode == "domeShare")
            return;
        key(SDLK_RETURN);
        if (mode == "domeLetter")
            return;
        key(SDLK_RETURN);
        r.feet = {-1.68, -3.89};
        g.pitch = -.237;
        g.look = .207;
        r.hidden = true;
    }
    void captureListening(const std::string& mode)
    {
        auto& g = game;
        auto d = Soundings::artist - Soundings::mark;
        g.onFoot();
        g.startWalk(Soundings::mark, std::atan2(d.x, d.y));
        if (mode == "tideSeat" || mode == "tideDesk" || mode == "tideSide")
        {
            bool desk = mode == "tideDesk";
            Pos local = mode == "tideSide" ? Pos{-2.26, -3.12} :
                        desk ? Pos{1.42, -1.68} : Pos{3.85, -4.41};
            Pos focus = desk ? Pos{-.23, -.17} : Pos{.82, .5};
            g.startWalk(Soundings::dais + local, std::atan2(focus.x - local.x, focus.y - local.y));
            g.pitch = desk ? .282 : .075;
            g.view = 2;
            g.hide = true;
            return;
        }
        if (mode == "tidePost")
            return;
        auto step = [&](Soundings::Page page) {
            key(SDLK_e);
            if (g.soundings.page != page)
                throw std::runtime_error("Listening post sequence interrupted");
        };
        step(Soundings::Invite);
        if (mode == "tideIntro")
            return;
        step(Soundings::Tune);
        if (mode == "tideTune")
            return;
        for (int i = 0; i < 4; ++i)
            key(SDLK_LEFT);
        step(Soundings::Tune);
        key(SDLK_RIGHT);
        key(SDLK_UP);
        if (mode == "tideKey")
            return;
        key(SDLK_UP);
        key(SDLK_RIGHT);
        key(SDLK_RIGHT);
        step(Soundings::Missing);
        if (mode == "tideMissing")
            return;
        step(Soundings::Preview);
        if (mode == "tideWake" || mode == "tideTape")
            key(SDLK_RIGHT);
        if (mode == "tideMix" || mode == "tideTape")
            return;
        step(Soundings::Confirm);
        if (mode == "tidePress")
            return;
        step(Soundings::Premiere);
        if (mode == "tidePremiere")
            return;
        step(Soundings::Watch);
        if (mode == "tideMother" || mode == "tidePlay" || mode == "tideLetter" || mode == "tideHome")
        {
            key(SDLK_ESCAPE);
            g.startWalk(Soundings::place(), -.524);
            if (mode == "tideHome")
                return;
            step(Soundings::Seat);
            if (mode == "tideMother")
                return;
            step(Soundings::Compose);
            for (int i = 0; i < 6; ++i)
            {
                if (i == 0 || i == 2 || i == 5)
                    key(SDLK_SPACE);
                key(SDLK_RIGHT);
            }
            if (mode == "tideLetter")
                step(Soundings::Answer);
        }
        else if (mode != "tideWatch")
            key(SDLK_SPACE);
    }
    void capture(fs::path folder, int site, int weather, int count, std::string mode, int skip = 0,
                 int fps = 20)
    {
        if (fps != 20 && fps != 30 && fps != 60)
            throw std::runtime_error("Capture rate must be 20, 30 or 60");
        if (count < 1)
            throw std::runtime_error("Capture requires at least one frame");
        capturing = true;
        fs::create_directories(folder);
        auto& g = game;
        g.weather = weather;
        const bool scenic = mode == "panorama" || mode == "panoramaUI";
        if (scenic)
        {
            if (site < 0 || site >= Panorama::count)
                throw std::runtime_error("Unknown scenic camera");
            g.onFoot();
            key(SDLK_F6);
            g.previewStop(site);
            if (!g.panorama.active())
                throw std::runtime_error("Scenic camera unavailable");
            g.lens.guides = mode == "panoramaUI";
        }
        else
        {
            if (mode == "race" || mode == "rewind")
                g.travel(course(site).site, site);
            else
                g.travel(site);
            g.city.radius = mode == "flight" ? 4 : 2;
            g.city.prime(g.sim.car, g.city.radius);
        }
        if (mode == "inquiry" || mode == "papers" || mode == "proof" || mode == "hearing" ||
            mode == "pilot" || mode == "anonymous" || mode == "staff" || mode == "plaque")
        {
            g.onFoot();
            if (mode != "inquiry" && mode != "papers")
            {
                auto mask = DistrictJournal::bit(24) | DistrictJournal::bit(26);
                g.journal.collected = mask;
                g.visits.restore(mask, 0, mask);
                g.appeal.restore(mode == "proof" ? 15 : 31, g.visits);
            }
            if (mode == "proof")
                g.startWalk(Shelter::door + Pos{0, 3.8}, 0);
            key(SDLK_e);
            key(SDLK_g);
            if (mode == "proof")
            {
                key(SDLK_DOWN);
                key(SDLK_DOWN);
            }
            if (mode == "papers")
                key(SDLK_RETURN);
            if (mode == "pilot" || mode == "anonymous" || mode == "staff" || mode == "plaque")
            {
                key(mode == "pilot" ? SDLK_1 : mode == "anonymous" ? SDLK_2 : SDLK_3);
                if (mode == "plaque")
                {
                    key(SDLK_RETURN);
                    g.startWalk(Shelter::door + Pos{-3.5, -4.5}, 0);
                    g.pitch = -.04;
                    g.view = 2;
                    g.hide = true;
                }
            }
        }
        else if (site >= DistrictStart && (mode == "twoshot" || mode == "five" || mode == "snap" ||
                                           mode == "keepsake" || mode == "smiles"))
        {
            g.onFoot();
            g.fastTravel(site);
            auto bit = DistrictJournal::bit(site);
            g.journal.collected = bit;
            g.visits.restore(bit, 0, bit);
            g.bringFriend(site);
            key(SDLK_l);
            if (!g.posing())
                throw std::runtime_error("No companion photo");
            if (mode == "five")
                key(SDLK_RIGHT);
            if (mode == "smiles")
                key(SDLK_LEFT);
            key(SDLK_UP);
            if (mode == "snap" || mode == "keepsake")
            {
                key(SDLK_RETURN);
                display();
                if (g.together.photos.page != Album::Review)
                    throw std::runtime_error("Obstructed pair");
                if (mode == "keepsake")
                    key(SDLK_RETURN);
            }
        }
        if (mode == "cart" || mode == "cartWalk" || mode == "grill" || mode == "batch" || mode == "queue" ||
            mode == "booking" || mode == "regular")
        {
            int id = site >= DistrictStart ? site : 10;
            g.onFoot();
            g.fastTravel(id);
            auto& s = g.stall;
            if (mode == "cartWalk")
                g.look =
                    std::atan2((Hotteok::point(id) - g.sim.walker).x, (Hotteok::point(id) - g.sim.walker).y);
            else
            {
                for (int i = 0; i < 120 && !g.atCart(id); ++i)
                    g.tick({1., 0, g.look}, 0, 1. / 60.);
                key(SDLK_e);
                if (!s.open())
                    throw std::runtime_error("Stall not reached");
                if (mode != "cart")
                {
                    key(SDLK_RETURN);
                    for (int frame = 0; frame < 1000 && s.page == Hotteok::Grill; ++frame)
                    {
                        g.tick({}, 0, 1. / 60.);
                        if (mode == "grill" && frame == 260)
                            break;
                        if (s.ready(s.slot) && s.cakes[s.slot].heat > s.target(s.slot) + .42)
                            key(SDLK_RETURN);
                    }
                    if (mode != "batch" && mode != "grill")
                    {
                        key(mode == "booking" ? SDLK_1 : SDLK_2);
                        if (s.page != Hotteok::Receipt)
                            throw std::runtime_error("No serving");
                        if (mode == "regular")
                        {
                            key(SDLK_RETURN);
                            g.fastTravel(id);
                            auto d = Hotteok::point(id) - g.sim.walker;
                            g.look = std::atan2(d.x, d.y);
                        }
                    }
                }
            }
        }
        if (mode == "studioFM" || mode == "onAir" || mode == "editFM" || mode == "contractFM" ||
            mode == "encoreFM")
        {
            g.onFoot();
            auto& a = g.fm;
            g.relay.restore(4, 4);
            for (auto& person : g.street.people)
                if (Request::identity(person.seed) == 2)
                {
                    g.relay.kind = 2;
                    g.relay.giver = person;
                    break;
                }
            studioVisit(2);
            if (mode != "studioFM")
            {
                a.feet = {-1.64, -.5};
                key(SDLK_e);
                if (mode != "onAir")
                {
                    key(SDLK_RETURN);
                    a.feet = {1.38, -.61};
                    key(SDLK_e);
                    for (int i = 0; i < 3; ++i)
                    {
                        for (int j = 0; j < 8; ++j)
                        {
                            if ((Airwave::required(2) | 0x48a210) & (1u << (i * 8 + j)))
                                key(SDLK_SPACE);
                            key(SDLK_RIGHT);
                        }
                        key(SDLK_DOWN);
                    }
                    if (mode != "editFM")
                    {
                        key(SDLK_RETURN);
                        if (mode == "encoreFM")
                            key(SDLK_1);
                    }
                }
            }
        }
        if (mode == "client" || mode == "streetOffer" || mode == "relay" || mode == "locker" ||
            mode == "signed" || mode == "deliveryAI" || mode == "deliveryPaper")
        {
            g.onFoot();
            bool found = false;
            for (auto& person : g.street.people)
            {
                if (Request::identity(person.seed) != 2)
                    continue;
                Pos stand = person.point + person.axis * 1.9;
                if (!g.city.world.clear(stand, .48))
                    continue;
                g.sim.walker = stand;
                g.sim.walkerZ = g.city.world.elevation(stand);
                g.look = std::atan2(-person.axis.x, -person.axis.y);
                g.pitch = .17;
                if (g.contact() != &person || g.neighbour() != -1)
                    continue;
                if (mode == "client")
                {
                    found = true;
                    break;
                }
                key(SDLK_e);
                if (g.request.phase == Request::Offer && g.relay.length > 16.)
                {
                    found = true;
                    break;
                }
                key(SDLK_ESCAPE);
            }
            if (!found)
                throw std::runtime_error("No relay client");
            if (mode != "client" && mode != "streetOffer")
            {
                key(SDLK_SPACE);
                auto& r = g.relay;
                if (!r.active())
                    throw std::runtime_error("No walking offer");
                auto walk = [&](double distance) {
                    for (int i = 0; i < 500 && !g.atRelay() && (r.goal() - g.sim.walker).length() > distance;
                         i++)
                        g.tick({1., 0, g.look, true}, 0, 1. / 60.);
                };
                walk(mode == "relay" ? 7. : 2.);
                if (mode != "relay")
                {
                    key(SDLK_e);
                    if (r.page != Relay::Decide)
                        throw std::runtime_error("Locker unreachable");
                    if (mode != "locker")
                    {
                        key(mode == "deliveryAI" ? SDLK_1 : SDLK_2);
                        if (mode == "deliveryPaper")
                        {
                            walk(3.);
                            key(SDLK_e);
                            if (r.page != Relay::Result)
                                throw std::runtime_error("Client unreachable");
                        }
                    }
                }
            }
        }
        if (mode == "salon" || mode == "curate" || mode == "opening" || mode == "visitors" ||
            mode == "labels" || mode == "visitorTalk")
        {
            // Use the normal camera, BMP codec and exhibition loader in an
            // isolated capture directory. Never read or edit the player profile.
            SDL_GL_GetDrawableSize(window, &width, &height);
            g.onFoot();
            if (mode != "salon")
            {
                for (int id : {12, 18, 17})
                {
                    g.fastTravel(id);
                    auto p = Encounters::spot(id).resident;
                    g.startWalk(p + Welcome::axis(id) * (id == 18 ? 4.2 : 7.), g.look);
                    g.weather = id == 12 ? 0 : id == 18 ? 1 : 3;
                    key(SDLK_F6);
                    if (id == 18)
                    {
                        key(SDLK_UP);
                        key(SDLK_UP);
                    }
                    g.lens.pitch = .06;
                    renderer.render(g, width, height);
                    if (!StreetLens::store(folder / "preview", width, height))
                        throw std::runtime_error("Gallery preview capture failed");
                    key(SDLK_ESCAPE);
                }
            }
            g.weather = weather;
            g.show.enter(folder / "preview", g.look, g.pitch);
            g.look = 0;
            g.pitch = .047;
            if (mode != "salon")
            {
                for (int i = 0; i < 3; i++)
                {
                    g.show.feet = {Exhibition::center(i), 1.};
                    key(SDLK_e);
                    key(SDLK_RETURN);
                }
                if (g.show.total() != 3)
                    throw std::runtime_error("Missing exhibition print");
                g.show.feet = {3.42, -3.68};
                key(SDLK_e);
                if (mode != "opening")
                {
                    key(mode == "labels" ? SDLK_2 : SDLK_1);
                    key(SDLK_RETURN);
                    g.show.feet = {0, -4.42};
                    if (mode == "visitorTalk")
                    {
                        g.show.feet = Exhibition::guests[1] + forward(Exhibition::facing[1]);
                        key(SDLK_e);
                    }
                    if (mode == "curate" || mode == "labels")
                    {
                        g.show.feet = {0, 1.};
                        key(SDLK_e);
                    }
                }
            }
        }
        // Repeatable curb-side inspection of the same vehicle that runs in traffic.
        const bool coach = mode == "riverline" || mode == "coachRear" || mode == "coachSide" ||
                           mode == "coachCab" || mode == "coachPass";
        Pos coachAxis{.93358, .35837}, coachSide{coachAxis.y, -coachAxis.x};
        Pos coachStop = Pos{4377, -7605} - coachAxis * 37.6 + coachSide * 11.;
        if (coach)
        {
            Pos eye = coachStop + coachAxis * (mode == "coachRear" ? -8.4 : mode == "coachSide" ? 1.8 :
                                              mode == "coachCab" ? 6.72 : 8.16) +
                      coachSide * (mode == "coachCab" ? 1.61 : mode == "coachSide" ? 8.22 : 5.25);
            Pos target = coachStop + coachAxis * (mode == "coachCab" ? 4.04 : mode == "coachRear" ? -.91 : 1.14);
            g.startWalk(eye, std::atan2(target.x - eye.x, target.y - eye.y));
            g.view = 2;
            g.pitch = .025;
            g.hide = true;
        }
        const bool stopView = mode == "stopFront" || mode == "stopMap" || mode == "stopRear" ||
                              mode == "stopShelf" || mode == "stopSide";
        if (stopView)
        {
            const auto& stop = RiverStops::stops[mode == "stopRear" ? 2 : mode == "stopShelf" ? 1 : 0];
            bool rear = mode == "stopRear", side = mode == "stopSide";
            Pos eye = mode == "stopMap" ? stop.at(1.07, .968)
                      : rear            ? stop.at(-4.59, 6.23)
                      : side            ? stop.at(-7.6, 1.07)
                      : stop.at(4.4, -5.3);
            Pos aim = mode == "stopMap" ? stop.at(2.21, 3.43) : stop.at(.14, 2.75);
            g.city.prime(eye);
            g.startWalk(eye, std::atan2(aim.x - eye.x, aim.y - eye.y));
            g.view = 2;
            g.pitch = mode == "stopMap" ? .021 : -.071;
            g.hide = true;
        }
        const bool highStreet = mode == "highStreet" || mode == "atrium" || mode == "riverOffice";
        if (highStreet)
        {
            Pos face{.9114, -.4115}, along{-face.y, face.x}, lobby{4319.81, -7569.43};
            Pos eye = lobby + face * (mode == "atrium" ? 3.81 : mode == "highStreet" ? 12.54 : 7.1) -
                      along * (mode == "atrium" ? .36 : mode == "highStreet" ? 14.6 : -.89);
            Pos target = lobby - along * (mode == "highStreet" ? 2.37 : 0.);
            g.startWalk(eye, std::atan2(target.x - eye.x, target.y - eye.y));
            g.view = 2;
            g.pitch = mode == "atrium" ? -.172 : mode == "highStreet" ? -.257 : -.323;
            g.hide = true;
        }
        if (mode == "avenue" || mode == "crossing")
        {
            Pos axis{.93358, .35837}, across{axis.y, -axis.x};
            Pos center{4377, -7605};
            bool cross = mode == "crossing";
            Pos eye = center - axis * (cross ? 23.5 : 43.) + across * (cross ? 16.6 : 17.);
            Pos target = center - axis * (cross ? 22. : 0.);
            g.startWalk(eye, std::atan2(target.x - eye.x, target.y - eye.y));
            g.view = 2;
            g.pitch = cross ? .12 : .02;
            g.hide = true;
        }
        if (site >= DistrictStart &&
            (mode == "signal" || mode == "moa" || mode == "moaResult" || mode == "moaSend" || mode == "brief"))
        {
            g.onFoot();
            g.fastTravel(site);
            auto bit = DistrictJournal::bit(site);
            g.visits.restore(bit, 0, bit);
            g.journal.collected = bit;
            g.startWalk(Encounters::spot(site).resident + Welcome::axis(site) * 2., g.look);
            key(SDLK_e);
            key(SDLK_o);
            if (mode != "brief")
            {
                key(SDLK_RETURN);
                auto& f = g.freq;
                f.toStart = false;
                f.leg = f.path(site).size() - 1;
                auto away = f.approach();
                g.startWalk(f.robot() + away * (mode == "signal" ? 9. : 2.), std::atan2(-away.x, -away.y));
                if (mode != "signal")
                    key(SDLK_e);
                if (mode == "moaResult" || mode == "moaSend")
                    key(mode == "moaResult" ? SDLK_2 : SDLK_1);
            }
        }
        if (site >= DistrictStart &&
            (mode == "friends" || mode == "duo" || mode == "tandem" || mode == "duoResult"))
        {
            g.onFoot();
            g.fastTravel(site);
            auto bit = DistrictJournal::bit(site);
            g.visits.restore(bit, 0, bit);
            g.journal.collected = bit;
            g.startWalk(Encounters::spot(site).resident + Welcome::axis(site) * 2., g.look);
            key(SDLK_e);
            key(SDLK_y);
            if (mode != "friends")
            {
                key(SDLK_RETURN);
                key(SDLK_m);
                key(SDLK_SPACE);
                for (int frame = 0; frame < (mode == "tandem" ? 218 : 510) && !g.canIntroduce(); ++frame)
                    g.tick({1., 0., g.look, false}, 0, 1. / 60.);
                if (mode != "tandem")
                    key(SDLK_e);
                if (mode == "duoResult")
                    key(SDLK_2);
            }
        }
        if (site >= DistrictStart && (mode == "bondmap" || mode == "bonds" || mode == "outing" ||
                                      mode == "confidence" || mode == "promise" || mode == "kept"))
        {
            g.onFoot();
            unsigned known = 0x172ecb | DistrictJournal::bit(site);
            g.journal.collected = known;
            g.visits.restore(known, 0x844, known);
            g.supper.restore(known, 0, g.visits);
            g.garden.restore(0x104ea | DistrictJournal::bit(site), 0xc2);
            g.bonds.restore(0x42 & ~DistrictJournal::bit(site), 2, g.visits);
            g.hover = site;
            key(SDLK_m);
            if (mode != "bondmap")
                key(SDLK_k);
            if (mode != "bonds" && mode != "bondmap")
            {
                key(SDLK_RETURN);
                for (int leg = 0; leg < 2; ++leg)
                {
                    for (int i = 0; i < (mode == "outing" ? 142 : 260) && g.bonds.walked < Bonds::stretch;
                         ++i)
                        g.tick({1, 0, g.look}, 0, 1. / 60);
                    if (mode == "outing")
                        break;
                    key(SDLK_e);
                    if (mode == "confidence")
                        break;
                    if (!leg)
                        key(SDLK_RETURN);
                    else if (mode == "kept")
                        key(SDLK_2);
                }
            }
        }
        if (site >= DistrictStart && (mode == "rail" || mode == "rider" || mode == "ticket" ||
                                      mode == "express" || mode == "square" || mode == "windowseat"))
        {
            g.onFoot();
            g.openMap();
            g.selectDistrict(site);
            key(SDLK_j);
            if (mode == "windowseat")
            {
                g.rail.feet = {-.25, 2.};
                g.look = 1.36;
                g.pitch = .06;
            }
            else if (mode != "rail")
            {
                for (int i = 0; i < 111; ++i)
                    g.tick({1, 0, 0}, 0, 1. / 60);
                key(SDLK_e);
                if (mode != "rider")
                {
                    key(SDLK_RETURN);
                    for (int i = 0; i < 144; ++i)
                        g.tick({1, 0, 0}, 0, 1. / 60);
                    key(SDLK_e);
                    if (mode == "express" || mode == "square")
                        key(mode == "express" ? SDLK_1 : SDLK_2);
                }
            }
        }
        if (site >= DistrictStart && (mode == "cat" || mode == "catwalk" || mode == "catcare" ||
                                      mode == "cattag" || mode == "catnote" || mode == "catmeet"))
        {
            g.onFoot();
            g.fastTravel(site);
            auto& c = g.cat;
            for (int i = 0; i < (mode == "catwalk" ? 245 : 320); ++i)
                g.tick({1, 0, g.look}, 0, 1. / 60);
            if (mode != "catwalk")
            {
                key(SDLK_e);
                if (!c.open())
                    throw std::runtime_error("Cat unreachable");
                if (mode != "cat")
                    for (int i = 0; i < 3; ++i)
                        key(SDLK_1 + c.signal() - 1);
                if (mode == "cattag" || mode == "catmeet")
                    key(SDLK_1);
                if (mode == "catnote")
                    key(SDLK_2);
                if (mode == "catmeet")
                {
                    key(SDLK_ESCAPE);
                    g.fastTravel(site);
                    for (int i = 0; i < 235; i++)
                        g.tick({1, 0, g.look}, 0, 1. / 60);
                }
                else
                    c.age = .43;
            }
        }
        if (site >= DistrictStart && (mode == "lift" || mode == "garden" || mode == "valves" ||
                                      mode == "harvest" || mode == "crate" || mode == "shelf"))
        {
            g.onFoot();
            g.fastTravel(site);
            for (int i = 0; i < (mode == "lift" ? 8 : 195); ++i)
                g.tick({1, 0, g.look}, 0, 1. / 60);
            if (mode != "lift")
                key(SDLK_e);
            auto& p = g.garden;
            if (mode == "valves")
            {
                p.feet = {0, -1.62};
                key(SDLK_e);
            }
            if (mode == "harvest" || mode == "crate" || mode == "shelf")
            {
                p.water = p.goal;
                p.age = 3.;
                if (mode != "harvest")
                {
                    p.feet = {0, 2.45};
                    key(SDLK_e);
                    if (mode == "shelf")
                        key(SDLK_2);
                }
            }
        }
        if (mode == "room" || mode == "desk" || mode == "rest")
        {
            g.onFoot();
            if (site >= DistrictStart)
                g.fastTravel(site);
            g.post.progress = {6, 7, 8};
            key(SDLK_m);
            key(SDLK_h);
            if (mode != "room")
            {
                g.room.feet = mode == "desk" ? Pos{1.63, 1.4} : Pos{-.55, 0};
                key(SDLK_e);
            }
        }
        if (mode == "post" || mode == "letter" || mode == "satchel" || mode == "postPaid")
        {
            auto& post = g.post;
            post.selected = 0;
            post.progress = {2, 6, 1};
            g.supper.restore(DistrictJournal::bit(26), 0, g.visits);
            post.bag = true;
            g.visits.restore(DistrictJournal::mask, 0, DistrictJournal::mask);
            g.journal.collected = g.visits.met;
            g.dispatch.balance = 24000;
            if (mode == "postPaid")
                post.progress[0] = 5;
            int id = post.target();
            g.startWalk(Encounters::spot(id).arrival, 0);
            g.fastTravel(id);
            if (mode == "post")
                key(SDLK_u);
            else if (mode == "satchel")
            {
                g.pitch = .22;
                for (int i = 0; i < 123; i++)
                    g.tick({1., 0., g.look, false}, 0, 1. / 60.);
            }
            else
            {
                for (int i = 0; i < 300 && !g.canSpeak(id); ++i)
                    g.tick({1., 0., g.look, true}, 0, 1. / 60.);
                key(SDLK_e);
                key(SDLK_u);
                if (mode == "postPaid")
                    key(SDLK_RETURN);
            }
        }
        const bool dinner = mode == "dinnerPublic" || mode == "dinnerPrivate";
        if (dinner || mode == "diner" || mode == "invite" || mode == "supper" || mode == "broth" ||
            mode == "cook" || mode == "receipt" || mode == "mealPass" || mode == "mealCash")
        {
            g.visitDiner();
            if (mode != "diner")
            {
                g.hover = site >= DistrictStart && site < SiteCount ? site : DistrictStart + 15;
                g.visits.restore(0x1b9f1 | DistrictJournal::bit(g.hover), 0x24, DistrictJournal::mask);
                g.dispatch.balance = 9000;
            }
            if (mode != "diner" && !dinner)
            {
                g.startWalk(Supper::door, 0);
                key(SDLK_e);
                if (mode != "invite")
                    key(SDLK_RETURN);
                if (mode != "invite" && mode != "supper")
                {
                    key(SDLK_RETURN);
                    int hits = mode == "broth" ? 1 : mode == "cook" ? 2 : 3;
                    for (int i = 0; i < hits; ++i)
                    {
                        for (int f = 0; f < 120 && g.supper.cursor() < g.supper.center(); ++f)
                            g.supper.tick(1. / 60);
                        key(SDLK_RETURN);
                    }
                    if (mode == "mealPass" || mode == "mealCash")
                    {
                        g.supper.tick(Supper::platingTime);
                        key(mode == "mealPass" ? SDLK_1 : SDLK_2);
                    }
                }
            }
        }
        if (mode.starts_with("n42"))
            captureNight(mode);
        const bool dome = mode.starts_with("dome");
        if (dome)
            captureRecital(mode);
        const bool listening = mode.starts_with("tide");
        if (listening)
            captureListening(mode);
        bool arcade = mode == "arcade" || mode == "portico" || mode == "piazza" || mode == "marketRow";
        if (arcade)
        {
            auto door = ListeningArcade::threshold;
            auto eye = mode == "marketRow" ? Shelter::door + Pos{14., 12.}
                       : mode == "piazza"  ? Shelter::door + Pos{-11., 9.}
                       : mode == "arcade"  ? door - ListeningArcade::inward * 10.6
                                           : door - ListeningArcade::inward * 4.3;
            Pos d = (mode == "marketRow" ? Shelter::door + Pos{25., 26.} : door) - eye;
            g.startWalk(eye, std::atan2(d.x, d.y));
            g.pitch = mode == "piazza" ? -.213 : mode == "marketRow" ? -.106 : -.164;
            g.hide = true;
            g.view = 2;
        }
        if (mode == "wavehall" || mode == "sounding")
        {
            bool close = mode == "sounding";
            Pos eye = close ? Pos{-17.67, .48} : Pos{-21., -12.4};
            auto d = Pos{-1., 25.} - eye;
            g.startWalk(Shelter::door + eye, std::atan2(d.x, d.y));
            g.view = 2;
            g.hide = true;
            g.pitch = close ? -.56 : -.298;
        }
        const bool pier = mode.starts_with("pier");
        if (pier)
            captureStage(mode);
        const bool clinicStory = mode.starts_with("hand") && mode != "hand";
        if (clinicStory)
            captureHands(mode);
        const bool clinicView = mode == "clinicFront" || mode == "clinicDoor" || mode == "clinicLobby" ||
                                mode == "clinicDesk" || mode == "clinicExit" || mode == "clinicWide" ||
                                mode == "clinicModel";
        if (clinicView)
        {
            Pos eye, focus;
            double height;
            if (mode == "clinicFront")
                eye = {8.27, -7.2}, focus = {.6, .45}, height = 3.337;
            else if (mode == "clinicDoor")
                eye = {.03, -2.21}, focus = {0, 5.22}, height = 1.92;
            else if (mode == "clinicWide")
                eye = {-.06, .681}, focus = {0, 6.95}, height = 2.09;
            else if (mode == "clinicLobby")
                eye = {-.239, 4.705}, focus = {.21, 8.51}, height = 1.993;
            else if (mode == "clinicModel")
                eye = {-.045, 7.64}, focus = {-.039, 8.51}, height = 1.29;
            else if (mode == "clinicExit")
                eye = {-2.32, 9.871}, focus = {.51, 4.352}, height = 1.988;
            else
                eye = {-.633, 6.923}, focus = {0, 8.73}, height = 1.393;
            auto p = Haeon::place(eye), d = Haeon::place(focus) - p;
            g.city.prime(Haeon::door);
            g.startWalk(p, std::atan2(d.x, d.y));
            g.view = 2;
            g.pitch = .13 - std::atan2(height - 1.63 - Haeon::rise(float(eye.y)), d.length());
            g.hide = true;
            g.hold = 90;
        }
        const bool treeStudy = mode == "ginkgo" || mode == "zelkova" || mode == "autumn";
        if (treeStudy)
        {
            bool amber = mode == "ginkgo";
            Pos eye = amber ? Pos{10.696, 9.31} : mode == "autumn" ? Pos{15.23, -8.51} : Pos{-10.75, -1.64};
            Pos toward = (amber ? Pos{9.48, 4.6} : mode == "autumn" ? Pos{4., 4.1} : Pos{-7.55, 1.2}) - eye;
            g.startWalk(Shelter::door + eye, std::atan2(toward.x, toward.y));
            g.view = 2;
            g.hide = true;
            g.pitch = amber ? -.51 : mode == "autumn" ? -.166 : -.55;
            g.hold = 90;
        }
        if (mode == "garden" || mode == "notice" || mode == "gallery")
        {
            bool notice = mode == "notice";
            Pos eye = notice ? Pos{3.25, -3.25} : mode == "garden" ? Pos{-5.6, -13.2} : Pos{-6.1, -15.8};
            Pos target = notice ? Pos{3.25, 0} : Pos{0, 1.};
            g.startWalk(Shelter::door + eye, std::atan2(target.x - eye.x, target.y - eye.y));
            g.view = 2;
            g.hide = true;
            g.pitch = notice ? .04 : mode == "garden" ? .055 : -.109;
        }
        if (mode == "eaves" || mode == "sundown")
        {
            g.onFoot();
            if (mode == "eaves")
            {
                g.startWalk(Shelter::door + Pos{-6.15, -9.7}, .52);
                g.pitch = .039;
            }
            else
            {
                Pos axis{.93358, .35837}, across{axis.y, -axis.x};
                g.startWalk(Pos{4377, -7605} + axis * 32. - across * 17., -1.17);
                g.pitch = -.086;
            }
            g.view = 2;
            g.hide = true;
        }
        if (mode == "maru")
        {
            g.onFoot();
            g.startWalk(g.shelter.point(Shelter::Robot) + forward(2.3) * 2., 2.3 - 3.14159265);
            key(SDLK_e);
            if (g.shelter.speaker != Shelter::Robot)
                throw std::runtime_error("Shelter attendant unavailable");
        }
        if (mode == "plaza" || mode == "shelter")
        {
            g.onFoot();
            if (mode == "shelter")
                key(SDLK_e);
        }
        if ((mode == "together" || mode == "trial" || mode == "vote" || mode == "lanterns" ||
             mode == "along") &&
            site >= DistrictStart)
        {
            const auto bit = DistrictJournal::bit(site);
            g.visits.restore(bit, 0, bit);
            g.supper.restore(bit, bit, g.visits);
            g.startWalk(Encounters::spot(site).arrival, 0);
            if (!g.beginHome(site))
                throw std::runtime_error("Home walk unavailable");
            auto go = [&](int frames) {
                for (int i = 0; i < frames && !g.besideFriend(); i++)
                    g.tick({1., 0., g.look, false}, 0, 1. / 60.);
            };
            g.pitch = .24;
            go(mode == "together" ? 135 : 360);
            if (mode != "together")
            {
                key(SDLK_e);
                if (mode != "trial")
                {
                    key(SDLK_1);
                    go(mode == "along" ? 80 : 360);
                    if (mode != "along")
                    {
                        key(SDLK_e);
                        if (mode == "lanterns")
                            key(SDLK_2);
                    }
                }
            }
        }
        if ((mode == "wave" || mode == "welcome" || mode == "hello") && site >= DistrictStart)
        {
            g.onFoot();
            g.fastTravel(site);
            auto bit = DistrictJournal::bit(site);
            g.visits.restore(bit, 0, bit);
            g.supper.restore(bit, 0, g.visits);
            g.home.restore(bit, bit, g.supper);
            g.journal.collected = bit;
            key(SDLK_q);
            int steps = mode == "wave" ? 38 : mode == "welcome" ? 483 : 680;
            while (steps-- > 0)
                g.tick({0, 0, g.look}, 0, 1. / 60);
            if (mode == "hello")
                key(SDLK_e);
        }
        if ((mode == "viewfinder" || mode == "credit" || mode == "silver" || mode == "pathlight") &&
            site >= DistrictStart)
        {
            g.onFoot();
            g.fastTravel(site);
            unsigned bit = DistrictJournal::bit(site);
            g.visits.restore(bit, 0, bit);
            g.journal.collected = bit;
            auto p = Encounters::spot(site).resident;
            g.startWalk(p + Welcome::axis(site) * 5., g.look);
            key(SDLK_F6);
            key(SDLK_UP);

            if (mode != "viewfinder")
            {
                key(SDLK_RETURN);
                display();
                if (g.lens.page != StreetLens::Credit)
                    throw std::runtime_error("Face not framed");
                if (mode == "silver")
                {
                    key(SDLK_2);
                    key(SDLK_RETURN);
                    for (int i = 0; i < 3; i++)
                        key(SDLK_t);
                    key(SDLK_SPACE);
                }
                else if (mode == "pathlight")
                {
                    key(SDLK_1);
                    key(SDLK_RETURN);
                    key(SDLK_ESCAPE);
                    g.fastTravel(site);
                }
            }
        }
        if ((mode == "witness" || mode == "witnessWalk" || mode == "witnessPress" || mode == "witnessLegal") &&
            site >= DistrictStart)
        {
            auto dir = SeoulCast::FieldContact::facing(site);
            auto p = SeoulCast::FieldContact::mark(site) + dir * (mode == "witnessWalk" ? 3.45 : 1.8);
            g.startWalk(p, std::atan2(-dir.x, -dir.y));
            if (mode == "witnessPress" || mode == "witnessLegal")
                g.dispatch.book.restore(25, 5, mode == "witnessPress" ? 31 : 0);
            if (mode != "witnessWalk")
            {
                key(SDLK_e);
                if (g.source.site != site)
                    throw std::runtime_error("Source not reachable");
            }
        }
        if ((mode == "resident" || mode == "districtWalk" || mode == "walkMap") && site >= DistrictStart)
        {
            auto spot = Encounters::spot(site);
            auto d = spot.resident - spot.arrival;
            g.startWalk(spot.arrival, std::atan2(d.x, d.y));
            g.hover = site;
            if (mode == "walkMap")
                key(SDLK_m);
            if (mode == "resident")
            {
                for (int step = 0; step < 300 && !g.canSpeak(site); ++step)
                    g.tick({1., 0., g.look, true}, 0, 1. / 60);
                key(SDLK_e);
                if (!g.visits.open())
                    throw std::runtime_error("Resident not reachable");
            }
        }
        if (mode == "studio" || mode == "film" || mode == "exhibit")
        {
            g.visits.restore(DistrictJournal::bit(Studio::district), 0, DistrictJournal::mask);
            g.journal.collected = g.visits.met;
            if (mode == "exhibit")
                g.studio.restore(2, 1);
            g.startWalk(Studio::door + Pos{mode == "film" ? -2.8 : 6.5, 0.}, -1.57079632679);
            if (mode == "film")
                key(SDLK_e);
        }
        if (mode == "encore" || mode == "rights" || mode == "duet" || mode == "concert")
        {
            constexpr int id = Busking::club;
            g.visits.restore(DistrictJournal::bit(id), DistrictJournal::bit(id), DistrictJournal::mask);
            g.journal.collected = g.visits.met;
            auto spot = Encounters::spot(id);
            auto delta = spot.resident - spot.arrival;
            g.startWalk(spot.resident - delta * (3.1 / delta.length()), std::atan2(delta.x, delta.y));
            key(SDLK_e);
            key(SDLK_SPACE);
            if (mode == "concert")
                key(SDLK_RETURN);
            else if (mode != "duet")
            {
                key(SDLK_RETURN);
                for (int i = 0; i < (mode == "rights" ? 16 : 7); ++i)
                {
                    g.gig.advance(Busking::target(i) - g.gig.time);
                    key(Busking::pattern[g.song() - 1][i] == 'R' ? SDLK_RIGHT : SDLK_LEFT);
                }
                g.gig.advance(mode == "rights" ? 1. : .09);
            }
        }
        if (mode == "album" || mode == "portrait" || mode == "window" || mode == "roomPrint")
        {
            // The capture profile has no save path. Shoot each print with the same display pass as play.
            g.onFoot();
            g.visits.restore(DistrictJournal::mask, 0, DistrictJournal::mask);
            g.journal.collected = g.visits.met;
            for (int id : {10, 14, 18, 25, 29, 17})
            {
                if ((mode == "portrait" || mode == "roomPrint") && id != 17)
                    continue;
                g.fastTravel(id);
                for (int step = 0; step < 300 && !g.canSpeak(id); ++step)
                    g.tick({1., 0., g.look, true}, 0, 1. / 60);
                key(SDLK_e);
                key(SDLK_l);
                if (g.album.page != Album::Lens)
                    throw std::runtime_error("Portrait unavailable");
                if (id == 17 && mode == "portrait")
                    break;
                if (id == 14 || id == 25)
                    key(SDLK_t);
                if (id == 10 || id == 29)
                    key(SDLK_UP);
                key(SDLK_RETURN);
                display();
                key(SDLK_RETURN);
                if (id != 17)
                    key(SDLK_ESCAPE);
            }
            if (mode == "roomPrint")
            {
                key(SDLK_ESCAPE);
                key(SDLK_m);
                key(SDLK_h);
                g.room.feet = {1.85, 0};
                key(SDLK_e);
            }
            else if (mode != "portrait")
            {
                key(SDLK_SPACE);
                key(SDLK_2);
                if (mode == "window")
                {
                    key(SDLK_ESCAPE);
                    g.fastTravel(Studio::district);
                    g.startWalk(Studio::door + Pos{6.4, -2.4}, -1.57079632679);
                    g.view = 2;
                    g.pitch = .12;
                }
            }
        }
        if (mode == "mirror" || mode == "reel" || mode == "pack" || mode == "dye" || mode == "streetlook" ||
            mode == "locks")
        {
            g.onFoot();
            if (mode != "locks")
            {
                g.visits.restore(DistrictJournal::mask, 0, DistrictJournal::mask);
                g.freq.restore(3, 1, g.visits);
                g.garden.restore(1, 1);
                g.bonds.restore(1, 0, g.visits);
            }
            key(SDLK_i);
            key(SDLK_TAB);
            g.mirror.draft = {3, 1, 1, 2, 1, 0, 2};
            if (mode == "pack" || mode == "locks")
                g.mirror.select(Mirror::Charm);
            if (mode == "reel")
            {
                g.mirror.draft = {1, 0, 2, 1, 3, 0, 3};
                g.mirror.select(Mirror::Charm);
            }
            if (mode == "dye")
            {
                g.mirror.draft = {2, 5, 2, 0, 2, 1, 4};
                g.mirror.select(Mirror::Jacket);
            }
            if (mode == "streetlook")
            {
                key(SDLK_RETURN);
                key(SDLK_ESCAPE);
                g.fastTravel(site >= DistrictStart ? site : 18);
                for (int i = 0; i < 96; i++)
                    g.tick({1, 0, g.look}, 0, 1. / 60);
            }
        }
        if (mode == "workshop" || mode == "trail" || mode == "guide")
        {
            g.onFoot();
            g.visits.restore(DistrictJournal::mask, 0, DistrictJournal::mask);
            g.journal.collected = g.visits.met;
            g.dispatch.balance = 82000;
            if (mode == "guide")
            {
                g.workshop.restore(5 | (Workshop::Guide << 4), g.visits);
                g.fastTravel(16);
            }
            else
            {
                key(SDLK_i);
                g.workshop.cursor = mode == "workshop" ? Workshop::Quilt : Workshop::Trail;
            }
        }
        if (mode == "courier")
            g.courier();
        if (mode == "walk")
            g.sim.interact();
        bool storefront = mode.rfind("store", 0) == 0;
        if (storefront)
        {
            // Inspect streamed geometry at human eye level. Choose the
            // same entrance for a straight-on view and both oblique views.
            int shift = mode.rfind("storeL", 0) == 0 ? -1 : mode.rfind("storeR", 0) == 0 ? 1 : 0;
            bool staffView = mode.rfind("storeT", 0) == 0;
            bool closeWindow = mode.rfind("storeC", 0) == 0 || staffView;
            auto label = mode.substr(shift || closeWindow ? 6 : 5);
            if (label.empty() || label.size() > 2 || label.find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("Specify store0 through store15");
            unsigned type = unsigned(std::stoi(label));
            const Pos center = g.positionNow();
            double best = 1.e9;
            for (const auto& entry : g.city.resident)
                for (const auto& shop : entry.second->displays)
                {
                    if (shop.room != type)
                        continue;
                    const Pos middle{shop.center.x, -shop.center.y};
                    const Pos normal{shop.normal.x, -shop.normal.y}, right{-normal.y, normal.x};
                    const double d = std::max(3.79, shop.half * 1.108);
                    const double out = d * .464;
                    double rank = (middle - center).length() + 52. * (4.5 - shop.half);
                    if (rank >= best)
                        continue;
                    double floor = shop.center.z - 1.59;
                    for (int side : {0, -1, 1})
                    {
                        Pos delta = normal * d + right * (side * out);
                        if (std::abs(g.city.world.elevation(middle + delta) - floor) > .56)
                        {
                            rank = 1.e9;
                            break;
                        }
                        for (double t = .09; t < 1.06; t += .06)
                            if (!g.city.world.clear(middle + delta * std::min(t, 1.), .196, true))
                            {
                                rank = 1.e9;
                                break;
                            }
                        if (rank >= best)
                            break;
                    }
                    if (rank >= best)
                        continue;
                    auto ray =
                        closeWindow ? normal * 1.217 + right * 1.521 : normal * d + right * (shift * out);
                    if (staffView)
                    {
                        const double x = SeoulCast::Retail::counters[shop.room].x;
                        ray = normal * .91 + right * x;
                    }
                    if (closeWindow && !g.city.world.clear(middle + ray, .26, true))
                        continue;
                    best = rank;
                    g.sim.driving = false;
                    g.sim.walker = middle + ray;
                    g.sim.walkerZ = g.sim.map.height(g.sim.walker);
                    g.hold = 99;
                    g.sim.heading = g.look =
                        closeWindow ? std::atan2(-normal.x, -normal.y) : std::atan2(-ray.x, -ray.y);
                    g.pitch = staffView ? .207
                              : closeWindow
                                  ? .255
                                  : .13 - std::atan2(floor + 2.31 - g.sim.walkerZ - 1.69, ray.length());
                    g.view = 2;
                    g.hide = true;
                }
            if (best == 1.e9)
                throw std::runtime_error("No clear sightline to that shop");
        }
        const bool transit = mode == "transit" || mode == "display";
        if (mode == "commute" || mode == "market" || mode == "case" || transit)
        {
            // Inspect a real walking route with the unmodified first-person
            // lens. Only the camera is positioned. Never move an NPC for QA.
            double best = 1.e9;
            for (const auto& pass : g.footTraffic.paths)
            {
                using namespace SeoulCast;
                bool vendor = Market::carrying(pass.person);
                if (transit ? !Handset::carries(pass.person)
                            : mode != "commute" && (!vendor || (mode == "case") != Market::paper(pass.person)))
                    continue;
                const auto& r = pass.walker;
                double rank = (r.point - g.sim.car).length() + (r.gait < .5 ? 49. : 0.);
                if (transit)
                {
                    auto gesture = Handset::Gesture::sample(pass.person, r.seed, r.clock, r.stride, r.gait);
                    rank += 110. * (1. - gesture.lift) + 17. * (1. - gesture.attention);
                }
                if (rank >= best)
                    continue;
                double angle = r.yaw + (mode == "display"   ? 1.54
                                        : transit           ? -.74
                                        : mode == "commute" ? -.43
                                                            : -.87);
                auto ahead = forward(angle);
                double dist = mode == "display" ? 1.16 : transit ? 1.61 : mode == "commute" ? 4.62 : 3.05;
                auto eye = r.point + ahead * dist;
                bool clear = true;
                for (double t = .1; t <= dist; t += .27)
                    clear &= g.city.world.clear(r.point + ahead * t, .23, true);
                if (!clear || std::abs(g.city.world.elevation(eye) - r.h) > .56)
                    continue;
                best = rank;
                g.sim.driving = false;
                g.sim.walker = eye;
                g.sim.walkerZ = g.sim.map.height(eye);
                g.hold = 99;
                g.look = angle + 3.14159265;
                g.pitch = mode == "display" ? .445 : transit ? .389 : mode == "commute" ? .264 : .36;
                g.view = 2;
                g.hide = true;
            }
            if (best == 1.e9)
                throw std::runtime_error("No matching pedestrian in view");
        }
        if (mode == "street" || mode == "talk" || mode == "robot" || mode == "tech")
        {
            // Reproducible on-foot close-up by the nearest occupied pavement.
            auto& people = g.street.people;
            if (people.empty())
                throw std::runtime_error("Empty street");
            auto focus = people.begin();
            if (mode == "robot" || mode == "tech")
            {
                focus = std::find_if(people.begin(), people.end(), [&](auto& candidate) {
                    return Request::identity(candidate.seed) ==
                           (mode == "robot" ? Request::courier : Request::technician);
                });
                if (focus == people.end())
                    throw std::runtime_error("No matching resident");
            }
            auto& r = *focus;
            auto facing = forward(r.yaw - .68);
            g.sim.driving = false;
            g.sim.walker = r.point + facing * 3.1;
            g.sim.walkerZ = g.sim.map.height(g.sim.walker);
            g.hold = 99;
            g.look = r.yaw - .68 + 3.14159265;
            g.pitch = .34;
            g.view = 2;
            g.hide = true;
            if (mode == "talk" || mode == "robot" || mode == "tech")
            {
                g.talk();
                g.hide = false;
                g.pitch = .24;
            }
        }
        if (mode == "map")
            g.openMap();
        if (mode == "pause")
            g.paused = true;
        if (mode == "flight")
            g.switchFlight();
        if (mode == "orbit")
        {
            g.look -= .71;
            g.pitch = .15;
            g.hold = 90;
            g.hide = true;
        }
        if (mode == "race" && count == 1 && skip == 0)
            g.race.elapsed = g.rival.clock.elapsed = 0;
        if (mode == "echo")
        {
            key(SDLK_b);
            key(SDLK_TAB);
        }
        if (mode == "board")
            key(SDLK_b);
        if (mode == "route" || mode == "routeMap")
        {
            key(SDLK_b);
            key(SDLK_RETURN);
            if (mode == "routeMap")
                key(SDLK_m);
        }
        if (mode == "story")
            g.courier(true);
        if (mode == "garage")
            key(SDLK_g);
        std::ofstream track(folder / "audio.f32", std::ios::binary);
        int choosing = 0;
        // Still images use a single deterministic update. For moving shots
        // keep the simulation at 60 Hz and the soundtrack at 48 kHz.
        const bool still = count == 1 && skip == 0;
        const int every = still ? 1 : 60 / fps;
        if (!track)
            throw std::runtime_error("Cannot open capture audio");
        if (!still)
        {
            // Start the wind-advected projection at the common origin of
            // the take, not at a different first exposure for each rate.
            SDL_GL_GetDrawableSize(window, &width, &height);
            if (width <= 0 || height <= 0)
                throw std::runtime_error("Capture has no render target");
            g.aim(double(width) / height);
            renderer.skyAt(g, width);
        }
        for (int frame = -skip; frame < count; ++frame)
        {
            const auto tick = (int64_t(frame) + skip) * every;
            if (mode == "rewind" && tick == 188 * 3)
                key(SDLK_z);
            for (int i = 0; i < every; i++)
            {
                if (dinner)
                {
                    // Play the whole visit through the same controls as a
                    // keyboard user. Don't skip the menu, stove or receipt.
                    const auto& meal = g.supper;
                    if (!meal.open() && g.atDiner() && g.sim.walker.y >= Supper::door.y - .24)
                        key(SDLK_e);
                    else if ((meal.page == Supper::Guests && ++choosing == 72) ||
                             (meal.page == Supper::Welcome && meal.clock >= 3.75) ||
                             (meal.page == Supper::Cooking && meal.cursor() >= meal.center()))
                        key(SDLK_RETURN);
                    else if (meal.page == Supper::Bill && meal.clock >= 4.65)
                        key(mode == "dinnerPublic" ? SDLK_1 : SDLK_2);
                }
                if (mode == "concert" && g.gig.page == Busking::Live)
                {
                    int next = g.gig.last + 1;
                    if (next < Busking::notes && g.gig.time >= Busking::target(next))
                        key(Busking::pattern[g.song() - 1][next] == 'R' ? SDLK_RIGHT : SDLK_LEFT);
                }
                double turn = 0;
                if (g.race.active)
                {
                    auto delta = g.race.goal().p - g.sim.car;
                    turn = std::clamp(std::remainder(std::atan2(delta.x, delta.y) - g.sim.yaw, 6.2831853) * 2.,
                                      -1., 1.);
                }
                const auto slide = int64_t(frame) * every + i;
                if (mode == "slide" && slide >= 52 * 3)
                    turn = slide < 70 * 3 ? .86 : -.28;
                if (mode == "orbit")
                    g.look += .0022;
                double gas = 1.;
                if (g.race.active && g.race.id == Neon::id)
                {
                    double target = g.race.limit();
                    gas = g.sim.velocity < target ? 1. : g.sim.velocity > target + 2 ? -1. : 0.;
                }
                bool stationary = still || (pier && mode != "pierWalk") || clinicStory || clinicView || treeStudy || coach || stopView || highStreet || storefront || transit || mode == "wave" || mode == "welcome" ||
                                  mode == "orbit" || mode == "street" || mode == "commute" ||
                                  mode == "market" || mode == "case" || mode == "crossing" ||
                                  arcade || dome || listening || mode == "wavehall" || mode == "sounding" ||
                                  mode == "avenue" || mode == "garden" || mode == "gallery" || mode == "notice";
                g.tick({stationary ? 0. : gas, turn, g.look, mode == "boost",
                        mode == "slide" && slide >= 52 * 3 && slide < 71 * 3},
                       0, 1. / 60.);
            }
            if (frame < 0)
                continue;
            if (coach)
            {
                Metro::Flow::Car bus{};
                double travel = mode == "coachPass" ? -5. + 4.64 * double(tick) / 60. : 0.;
                bus.p = coachStop + coachAxis * travel;
                bus.h = g.city.world.elevation(bus.p);
                bus.yaw = std::atan2(coachAxis.x, coachAxis.y);
                bus.roll = travel / .355;
                bus.cruise = 11.;
                bus.speed = mode == "coachPass" ? 4.64 : 0.;
                bus.paint = mode == "coachRear" ? 1 : mode == "coachSide" ? 2 : mode == "coachCab" ? 3 : 0;
                bus.bus = true;
                bus.path = {bus.p - coachAxis * 5., bus.p + coachAxis * 5., coachAxis, bus.h, bus.h, 10., 5., 1, 0};
                std::erase_if(g.flow.cars, [&](const auto& c) { return (c.p - bus.p).length() < 12.; });
                g.flow.cars.push_back(bus);
            }
            if (mode == "pierFeather" || mode == "pierPlume" || mode == "pierFamily")
                followCranes(mode);
            if (mode == "pierRise" || mode == "pierSail" || mode == "pierApproach")
                travelStage(mode, double(tick) / 60.);
            sound.mix(g, 48000 / fps, &track);
            display();
            if (glGetError())
                throw std::runtime_error("OpenGL draw failed");
            std::vector<char> pixels(width * height * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            std::ofstream out(folder / HUD::print("%05d.ppm", frame), std::ios::binary);
            out << "P6\n" << width << " " << height << "\n255\n";
            for (int y = height - 1; y >= 0; --y)
                out.write(pixels.data() + y * width * 3, width * 3);
            out.close();
            if (!out || !track)
                throw std::runtime_error("Unable to write captured frame or audio");
        }
        track.close();
        if (!track)
            throw std::runtime_error("Unable to complete capture audio");
        std::cout << "Residents " << g.street.people.size() << "  ";
        std::cout << "Frames " << count << " speed " << g.sim.velocity * 3.6 << " gates " << g.race.passed
                  << "\n";
    }
};
int main(int argc, char** argv)
{
    SDL_SetMainReady();
    bool capture = argc >= 7 && std::string_view(argv[1]) == "--capture";
    try
    {
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
            throw std::runtime_error(SDL_GetError());
        if (!fs::exists("Desktop/data"))
        {
            char* dir = SDL_GetBasePath();
            if (dir)
            {
                fs::current_path(fs::path(reinterpret_cast<const char8_t*>(dir)));
                SDL_free(dir);
            }
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "0");
        int width = capture ? std::clamp(std::atoi(argv[6]), 320, 4096) : 1440;
        SDL_Rect bounds;
        if (!capture && !SDL_GetDisplayUsableBounds(0, &bounds))
            width = std::min(width, std::min(bounds.w - 48, (bounds.h - 96) * 16 / 9));
        auto* window = SDL_CreateWindow("SeoulPlay 2035", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width,
                                        width * 9 / 16,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI |
                                            (capture ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE));
        if (!window)
            throw std::runtime_error(SDL_GetError());
        if (!capture)
            SDL_SetWindowMinimumSize(window, 800, 450);
        if (auto* icon = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_ARGB8888))
        {
            SDL_FillRect(icon, nullptr, 0xff09131d);
            for (int i = 0; i < 3; i++)
                for (int y = 0; y < 32; y++)
                {
                    SDL_Rect stripe{18 + i * 13 - y / 3, 16 + y, 8, 1};
                    SDL_FillRect(icon, &stripe, i == 2 ? 0xffffffff : 0xffc8ff3a);
                }
            SDL_SetWindowIcon(window, icon);
            SDL_FreeSurface(icon);
        }
        SDL_GLContext context = SDL_GL_CreateContext(window);
        if (!context)
            throw std::runtime_error(std::string("OpenGL 3.3 required. ") + SDL_GetError());
        SDL_GL_SetSwapInterval(capture ? 0 : 1);
        initGL();
        {
            Session session(window, capture && width < 1200 ? 1536 : 3072);
            if (capture)
            {
                auto site = std::atoi(argv[3]);
                std::string mode = argc > 7 ? argv[7] : "drive";
                if (mode.ends_with("HQ"))
                {
                    mode.resize(mode.size() - 2);
                    session.renderer.highQuality = true;
                }
                if (site < 0 || site >= ((mode == "race" || mode == "rewind") ? TotalEvents : SiteCount))
                    throw std::runtime_error("Invalid site");
                session.capture(argv[2], site, std::clamp(std::atoi(argv[4]), 0, 3), std::atoi(argv[5]), mode,
                                argc > 8 ? std::clamp(std::atoi(argv[8]), 0, 4000) : 0,
                                argc > 9 ? std::atoi(argv[9]) : 20);
            }
            else
                session.play();
        }
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << "\n";
        if (!capture)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SeoulPlay", error.what(), nullptr);
        SDL_Quit();
        return 1;
    }
    return 0;
}
