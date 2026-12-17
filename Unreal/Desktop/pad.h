#pragma once
#include "city.h"
// Hot-plug one SDL controller. Keyboard remains usable when a controller is connected.
struct Pad
{
    SDL_GameController* pad = nullptr;
    ~Pad()
    {
        if (pad)
            SDL_GameControllerClose(pad);
    }
    bool waving = false, boarding = false;
    bool railPressed(const SDL_ControllerAxisEvent& e)
    {
        if (!pad || e.axis != SDL_CONTROLLER_AXIS_TRIGGERRIGHT ||
            SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) != e.which)
            return false;
        if (e.value < 9000)
            boarding = false;
        if (e.value < 18000 || boarding)
            return false;
        boarding = true;
        return true;
    }
    bool wavePressed(const SDL_ControllerAxisEvent& e)
    {
        if (!pad || e.axis != SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
            SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) != e.which)
            return false;
        if (e.value < 9000)
            waving = false;
        if (e.value < 18000 || waving)
            return false;
        waving = true;
        return true;
    }
    void connect()
    {
        if (pad && SDL_GameControllerGetAttached(pad))
            return;
        waving = boarding = false;
        if (pad)
        {
            SDL_GameControllerClose(pad);
            pad = nullptr;
        }
        for (int i = 0; i < SDL_NumJoysticks() && !pad; ++i)
            if (SDL_IsGameController(i))
                pad = SDL_GameControllerOpen(i);
    }
    double axis(SDL_GameControllerAxis key) const
    {
        if (!pad)
            return 0;
        double v = SDL_GameControllerGetAxis(pad, key) / 32768.;
        return std::copysign(std::clamp((std::abs(v) - .145) / .855, 0., 1.), v);
    }
    bool held(SDL_GameControllerButton key) const
    {
        return pad && SDL_GameControllerGetButton(pad, key);
    }
    SDL_Keycode key(const SDL_ControllerButtonEvent& event, const Game& game) const
    {
        if (!pad || SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) != event.which)
            return SDLK_UNKNOWN;
        if (game.theatre.open() || game.hands.open() || game.soundings.open() || game.recital.inside() || game.night.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return game.recital.inside() || game.night.open() ? SDLK_e : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_TAB;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_n;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.source.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_f;
            case SDL_CONTROLLER_BUTTON_START:
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.appeal.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_A:
                return game.appeal.page == Appeal::Verdict ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_3;
            case SDL_CONTROLLER_BUTTON_START:
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (event.button == SDL_CONTROLLER_BUTTON_BACK &&
            (game.post.page == Post::Book || game.appealContact() >= 0))
            return SDLK_g;
        if (game.together.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_a;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_d;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_t;
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (event.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER &&
            (game.bonds.page == Bonds::Book || game.canPoseTogether()))
            return SDLK_l;
        if (game.stall.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_START:
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_A:
                return game.stall.page == Hotteok::Share && !game.stall.policy(game.stall.id) ? SDLK_1
                                                                                              : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return game.stall.page == Hotteok::Break   ? SDLK_BACKSPACE
                       : game.stall.page == Hotteok::Share ? SDLK_2
                                                           : SDLK_UNKNOWN;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_TAB;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.fm.inside())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.fm.page == Airwave::Consent ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return game.fm.page == Airwave::Consent ? SDLK_2 : SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.relay.active())
        {
            if (event.button == SDL_CONTROLLER_BUTTON_START)
                return SDLK_ESCAPE;
            if (event.button == SDL_CONTROLLER_BUTTON_B)
                return game.relay.modal() ? SDLK_ESCAPE : SDLK_BACKSPACE;
            if (event.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
                return SDLK_e;
            if (event.button == SDL_CONTROLLER_BUTTON_A && game.relay.modal())
                return game.relay.page == Relay::Decide ? SDLK_1 : SDLK_RETURN;
            if (event.button == SDL_CONTROLLER_BUTTON_X)
                return game.relay.page == Relay::Result ? SDLK_SPACE : SDLK_2;
            if (event.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
                return SDLK_c;
            if (event.button == SDL_CONTROLLER_BUTTON_DPAD_UP)
                return SDLK_t;
            return SDLK_UNKNOWN;
        }
        if (game.show.inside())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.show.page == Exhibition::Opening && game.show.total() == 3 ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.lens.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_LEFTSTICK:
                return SDLK_v;
            case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
                return game.panorama.active() ? SDLK_r : SDLK_UNKNOWN;
            case SDL_CONTROLLER_BUTTON_BACK:
                return SDLK_g;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_F7;
            case SDL_CONTROLLER_BUTTON_A:
                return game.lens.page == StreetLens::Credit ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return game.lens.page == StreetLens::Credit ? SDLK_2 : SDLK_t;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_f;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.rail.inside())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.rail.page == Rail::Ballot ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_TAB;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_n;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.cat.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.cat.page == AlleyCat::Journal ? SDLK_RETURN : SDLK_1;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_3;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.bonds.page != Bonds::Closed)
        {
            auto page = game.bonds.page;
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_A:
                return page == Bonds::Choice ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return page == Bonds::Choice ? SDLK_2 : SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_y;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_e;
            case SDL_CONTROLLER_BUTTON_B:
                return page == Bonds::Walk && !game.paused ? SDLK_BACKSPACE : SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.map && game.walkingFree() && event.button == SDL_CONTROLLER_BUTTON_LEFTSTICK)
            return SDLK_h;
        if (game.friendWalk.active() && !game.map)
        {
            auto page = game.friendWalk.page;
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return page == Companion::Meet   ? SDLK_1
                       : page == Companion::Walk ? SDLK_UNKNOWN
                                                 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return page == Companion::Meet ? SDLK_2 : SDLK_UNKNOWN;
            case SDL_CONTROLLER_BUTTON_B:
                return page == Companion::Walk && !game.paused ? SDLK_BACKSPACE : SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_e;
            case SDL_CONTROLLER_BUTTON_BACK:
                return SDLK_m;
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_t;
            case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
                return SDLK_c;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (event.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN && game.freq.page == Frequency::Closed &&
            game.canSurvey())
            return SDLK_y;
        if (game.freq.page != Frequency::Closed)
        {
            bool vote = game.freq.page == Frequency::Choice;
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return vote ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return vote ? SDLK_2 : SDLK_UNKNOWN;
            case SDL_CONTROLLER_BUTTON_B:
                return game.freq.page == Frequency::Field && !game.paused ? SDLK_BACKSPACE : SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
                return SDLK_c;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_e;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (event.button == SDL_CONTROLLER_BUTTON_DPAD_UP && game.canSurvey())
            return SDLK_o;
        if (game.garden.inside())
        {
            bool offer = game.garden.page == Greenhouse::Dispatch;
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return SDLK_e;
            case SDL_CONTROLLER_BUTTON_A:
                return offer ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return offer ? SDLK_2 : SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.room.inside())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.map && game.walkingFree() && event.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
            return SDLK_d;
        if (game.post.page != Post::Closed)
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.post.page == Post::Scene && game.post.stage() == 2 ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return game.post.page == Post::Book ? SDLK_SPACE : SDLK_2;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_3;
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_DOWN;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.walkingFree() && !game.home.active() && !game.map && !game.paused &&
            event.button == SDL_CONTROLLER_BUTTON_B)
            return SDLK_u;
        if (game.visits.open() && !game.visits.choosing() && !game.gig.open() &&
            game.post.routeFor(game.visits.speaker) >= 0 && event.button == SDL_CONTROLLER_BUTTON_X)
            return SDLK_u;
        if (game.home.open())
        {
            if (event.button == SDL_CONTROLLER_BUTTON_A)
                return game.home.page == HomeWalk::Result ? SDLK_RETURN : SDLK_1;
            if (event.button == SDL_CONTROLLER_BUTTON_X)
                return SDLK_2;
            if (event.button == SDL_CONTROLLER_BUTTON_B)
                return SDLK_ESCAPE;
            return SDLK_UNKNOWN;
        }
        if (event.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER &&
            (game.supper.page == Supper::Memory || game.studioConversation() ||
             (game.visits.open() && !game.visits.choosing() && !game.gig.open())))
            return SDLK_TAB;
        if (game.home.active() && !game.paused && !game.map && event.button == SDL_CONTROLLER_BUTTON_B)
            return SDLK_BACKSPACE;
        if (game.supper.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return game.supper.page == Supper::Bill ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_m;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            default:
                return SDLK_UNKNOWN;
            }
        }
        const auto page = game.album.page;
        if (page != Album::Closed)
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_A:
                return page == Album::Exhibit ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return page == Album::Exhibit ? SDLK_2 : page == Album::Lens ? SDLK_t : SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_g;
            case SDL_CONTROLLER_BUTTON_Y:
                return page == Album::Exhibit ? SDLK_BACKSPACE : SDLK_m;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (event.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER && game.walkingFree() &&
            (game.map || game.studioConversation() ||
             (game.visits.open() && !game.visits.choosing() && !game.gig.open())))
            return SDLK_l;
        if (game.mirror.open)
        {
            if (event.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
                return SDLK_q;
            if (event.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
                return SDLK_e;
            if (event.button == SDL_CONTROLLER_BUTTON_Y)
                return SDLK_SPACE;
        }
        if (game.workshop.open && event.button == SDL_CONTROLLER_BUTTON_X)
            return SDLK_TAB;
        if (game.workshop.open)
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return SDLK_i;
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_Y:
                return SDLK_m;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (!game.map && !game.paused && game.walkingFree() &&
            event.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
            return SDLK_i;
        if (game.studio.open())
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_A:
                return game.studio.page == Studio::Offer ? SDLK_1 : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_2;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.visits.open())
        {
            if (event.button == SDL_CONTROLLER_BUTTON_Y)
                return SDLK_SPACE;
            if (game.gig.open())
            {
                if (event.button == SDL_CONTROLLER_BUTTON_DPAD_LEFT)
                    return SDLK_LEFT;
                if (event.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                    return SDLK_RIGHT;
                if (event.button == SDL_CONTROLLER_BUTTON_X && game.gig.page == Busking::Result)
                    return SDLK_m;
                if (event.button == SDL_CONTROLLER_BUTTON_A && game.gig.page == Busking::Offer)
                    return SDLK_1;
            }
            if (event.button == SDL_CONTROLLER_BUTTON_B)
                return SDLK_ESCAPE;
            if (event.button == SDL_CONTROLLER_BUTTON_A)
                return game.visits.choosing() ? SDLK_1 : SDLK_RETURN;
            if (event.button == SDL_CONTROLLER_BUTTON_X)
                return SDLK_2;
            return SDLK_UNKNOWN;
        }
        if (game.shelter.open())
        {
            if (event.button == SDL_CONTROLLER_BUTTON_B)
                return SDLK_ESCAPE;
            if (event.button == SDL_CONTROLLER_BUTTON_A)
                return game.shelter.choice() ? SDLK_1 : SDLK_RETURN;
            if (event.button == SDL_CONTROLLER_BUTTON_X)
                return SDLK_2;
            if (event.button == SDL_CONTROLLER_BUTTON_Y)
                return SDLK_3;
            return SDLK_UNKNOWN;
        }
        if (game.request.phase == Request::Offer)
        {
            if (game.relay.ledger)
            {
                if (event.button == SDL_CONTROLLER_BUTTON_DPAD_UP)
                    return SDLK_UP;
                if (event.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN)
                    return SDLK_DOWN;
                if (event.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
                    return SDLK_r;
            }
            if (event.button == SDL_CONTROLLER_BUTTON_Y)
                return SDLK_TAB;
            if (event.button == SDL_CONTROLLER_BUTTON_X)
                return SDLK_SPACE;
            if (event.button == SDL_CONTROLLER_BUTTON_A)
                return SDLK_RETURN;
            if (event.button == SDL_CONTROLLER_BUTTON_B)
                return SDLK_ESCAPE;
            return SDLK_UNKNOWN;
        }
        if (game.board)
        {
            if (event.button == SDL_CONTROLLER_BUTTON_Y)
                return SDLK_TAB;
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_X:
                return SDLK_SPACE;
            case SDL_CONTROLLER_BUTTON_B:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_1;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_2;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.paused && event.button == SDL_CONTROLLER_BUTTON_Y)
            return SDLK_b;
        if (game.touch.page == Phone::Page::Garage)
        {
            switch (event.button)
            {
            case SDL_CONTROLLER_BUTTON_A:
                return SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return SDLK_RIGHT;
            default:
                return SDLK_UNKNOWN;
            }
        }
        if (game.race.active && !game.paused && event.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
            return SDLK_z;
        if (game.paused && event.button == SDL_CONTROLLER_BUTTON_X)
            return SDLK_g;
        switch (event.button)
        {
        case SDL_CONTROLLER_BUTTON_START:
            return SDLK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_Y:
            return SDLK_f;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            return SDLK_e;
        case SDL_CONTROLLER_BUTTON_X:
            return SDLK_k;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
            return SDLK_c;
        case SDL_CONTROLLER_BUTTON_BACK:
            return SDLK_m;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:
            return game.paused ? SDLK_F1 : SDLK_t;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            return game.paused ? SDLK_F3 : SDLK_p;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            return game.paused ? SDLK_F4 : SDLK_v;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            return game.paused ? SDLK_F2 : SDLK_j;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK:
            return SDLK_r;
        default:
            return SDLK_UNKNOWN;
        }
    }
    void apply(Game& g, AfterRain::Controls& controls, double& up, double dt)
    {
        if (!pad || g.map)
            return;
        double x = axis(SDL_CONTROLLER_AXIS_RIGHTX), y = axis(SDL_CONTROLLER_AXIS_RIGHTY);
        if (g.theatre.open())
        {
            if (g.theatre.page == FlightStory::Focus || g.theatre.inspecting())
            {
                x += axis(SDL_CONTROLLER_AXIS_LEFTX);
                y += axis(SDL_CONTROLLER_AXIS_LEFTY);
                g.theatre.move(x * dt * .54, -y * dt * .54);
            }
            return;
        }
        if (g.hands.open())
            return g.hands.look(x * dt * 1.46, y * dt * .75);
        if (g.paused)
            return;
        if (g.night.open())
            return g.night.look(x * dt * 2.26, y * dt * 1.52);
        if (x != 0 || y != 0)
        {
            g.look += x * dt * 2.75;
            g.tiltView(y * dt * 1.55);
            g.hold = 1.2;
            controls.view = g.look;
        }
        auto gas = g.sim.driving && !g.flying
                       ? axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) - axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)
                       : -axis(SDL_CONTROLLER_AXIS_LEFTY);
        double steer = axis(SDL_CONTROLLER_AXIS_LEFTX);
        controls.gas = std::clamp(controls.gas + gas, -1., 1.);
        controls.turn = std::clamp(controls.turn + steer * (.54 + .46 * std::abs(steer)), -1., 1.);
        controls.boost |= held(SDL_CONTROLLER_BUTTON_A);
        controls.brake |= held(SDL_CONTROLLER_BUTTON_B);
        up = std::clamp(
            up + held(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) - held(SDL_CONTROLLER_BUTTON_LEFTSHOULDER), -1., 1.);
    }
};
