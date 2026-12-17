#pragma once
#include "city.h"

// The city shadow texels cover roughly a handspan. At talking distance
// render a second, camera-relative atlas of just the nearby people. The
// two tiles describe the broad sky key and (in daylight) the direct sun.
struct SubjectLight
{
    GLuint frame = 0, atlas = 0;
    static constexpr int Unit = 7;
    int tile = 0, count = 0;
    double radius = 0;
    V center, key;
    Mat map[2];

    void plan(const Game& game, V sun)
    {
        count = 0;
        if (game.sim.driving || game.flying || game.room.inside() || game.garden.inside() || game.map ||
            game.freq.closeup() || game.cat.open() || game.stall.open())
            return;
        const auto& c = game.camera;
        const bool inside = game.workshop.open || game.fm.inside() || game.show.inside() || game.rail.inside();
        const bool talking =
            game.soundings.face() || game.source.open() || game.shelter.open() || game.visits.open() || game.studioConversation();
        const bool posed = game.posing() || game.album.page == Album::Lens || game.bonds.scene() ||
                           game.friendWalk.pair() || game.relay.modal() || game.request.phase == Request::Offer;
        if (game.hands.speaking() || game.hands.street())
        {
            center = c.eye + c.front * game.clinicFocus();
            radius = game.hands.street() ? 1.16 : .713;
        }
        else if (game.night.speaking())
        {
            center = c.eye + c.front * (game.night.passenger ? 1.54 : .96);
            radius = .72;
        }
        else if (game.night.inCabin())
        {
            center = c.eye + c.front * 2.33;
            radius = 2.88;
        }
        else if (game.workshop.open)
        {
            const auto shot = game.mirror.open ? game.mirror.frame : Mirror::Full;
            center = {0., 0., shot == Mirror::Bag ? 1.19 : shot == Mirror::Face ? 1.56 : .94};
            radius = shot == Mirror::Bag ? .70 : shot == Mirror::Face ? .54 : 1.65;
        }
        else if (game.soundings.seated())
        {
            center = c.eye + c.front * 2.34 + Up * .11;
            radius = 1.13;
        }
        else if (talking && !game.gig.open())
        {
            center = c.eye + c.front * 1.76;
            radius = .75;
        }
        else if (game.supper.conversation() || game.supper.preview(game.visits))
        {
            center = at(Supper::seat, game.city.world.elevation(Supper::door) + 1.13);
            radius = .78;
        }
        else if (inside || posed || game.supper.open())
        {
            center = c.eye + c.front * std::clamp(c.scale * .79, 1.3, 3.05);
            radius = c.scale > 2.35 ? 1.36 : 2.7;
        }
        else
        {
            // First-person and street camera have no avatar to frame.
            center = game.atEyeLevel() || game.lens.open() ? c.eye + c.front * 2.25
                                                           : at(game.sim.walker, game.sim.walkerZ + .96);
            radius = 2.55;
        }
        count = !inside && !game.supper.atTable(game.visits) && game.weather < 2 ? 2 : 1;
        V face = c.front * -1.;
        V right = face.cross(Up);
        key = (face * .72 + right * (inside ? .84 : .68) + Up * .67).norm();
        // The open side of the diner stays on the same side of the
        // speaker when we cut from the greeting to the bill.
        if (game.hands.speaking() && !game.hands.street())
        {
            // Point the contact atlas at the high, broad doorway. It
            // remains stable as the lens drifts to the listener's shoulder.
            count = 1;
            auto source = at(Haeon::place(0., 1.122), Haeon::level + 4.18);
            key = (source - center).norm();
        }
        if (game.night.inCabin())
        {
            const double yaw = game.night.vehicle.yaw;
            key = (at(forward(yaw)) * .695 + at(AfterRain::right(yaw)) * (game.night.passenger ? .32 : -.47)
                   + Up * .769).norm();
        }
        if (game.supper.atTable(game.visits))
            key = V{-.88, .95, .558}.norm();
        for (int i = 0; i < count; ++i)
        {
            V dir = i == 0 ? key : sun;
            V row = dir.cross(Up);
            if (row.dot(row) < .00001)
                row = V{1., 0., 0.};
            row = row.norm();
            map[i] = Mat::rows(row * (1. / radius), row.cross(dir) * (1. / radius), dir * (-1. / 4.),
                               center - c.eye);
        }
    }
    void create(int maximum)
    {
        if (frame)
            return;
        tile = std::min(maximum / 2, 1280);
        GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        ActiveTexture(GL_TEXTURE0 + Unit);
        GLint saved;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &saved);
        atlas = texture(Unit, tile * 2, tile, GL_DEPTH_COMPONENT32F);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, atlas, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        bind(Unit, GLuint(saved));
    }

    bool includes(V pos) const
    {
        auto delta = center - pos;
        return delta.dot(delta) < (radius + 1.45) * (radius + 1.45);
    }
    void apply(Program& shader, bool rendering)
    {
        shader.set("contactMap", Unit);
        shader.set("contactCount", rendering ? 0 : count);
        if (!rendering && count)
        {
            shader.set("contactKey", key);
            shader.set("contactRadius", radius);
            shader.set("contactLight[0]", map[0]);
            shader.set("contactLight[1]", map[1]);
        }
    }
};
