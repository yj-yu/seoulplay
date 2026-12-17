#pragma once
#include "flight_story.h"

// Close bird passes share the same approach with the sound and scope.
// Build the feather vanes only if a bird is large enough to see.
struct RiverCranes
{
    Program shader{"flock", false};
    Passage::Flock flock;
    Geometry buffer;
    void draw(const Camera& cam, double t, int weather, V sun)
    {
        using namespace Passage;
        flock.mesh.clear();
        for (int i = 0; i < family; ++i)
        {
            Bird bird(i, t);
            auto p = bird.position;
            V pos = at(HanStage::place(p.x, p.y), p.z);
            auto d = pos - cam.eye;
            if (cam.visible(pos, 1.49) && d.dot(d) < 512. * 512.)
                flock.append(bird, i);
        }
        if (flock.mesh.empty())
            return;
        using Feather = Passage::Vertex;
        if (!buffer.vao)
        {
            buffer.start();
            buffer.attrib(0, 3, offsetof(Feather, x), sizeof(Feather));
            buffer.attrib(1, 4, offsetof(Feather, r), sizeof(Feather));
            buffer.attrib(2, 3, offsetof(Feather, nx), sizeof(Feather));
            buffer.attrib(3, 3, offsetof(Feather, u), sizeof(Feather));
        }
        BindVertexArray(buffer.vao);
        BindBuffer(GL_ARRAY_BUFFER, buffer.buffers[0]);
        BufferData(GL_ARRAY_BUFFER, flock.mesh.size() * sizeof(Feather), flock.mesh.data(), GL_STREAM_DRAW);
        shader.use();
        shader.set("vp", cam.vp);
        shader.set("eye", cam.eye);
        shader.set("origin", at(HanStage::origin));
        shader.set("weather", weather);
        shader.set("sun", sun);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(flock.mesh.size()));
    }
};

// One instance stream, two views. Reflect the whole formation in the
// river, including the lights above and to either side of the screen.
// The small angular atlas is allocated only on the first visit.
struct FlightDisplay
{
    static constexpr int unit = 6, span = 1536;
    Program dots{"constellation", false};
    HanFlight::Score score;
    Geometry buffer;
    bool ripples = false;
    V axis{};
    GLuint pool = 0, film = 0, eyeFrame = 0, eyeFilm = 0;
    bool reflecting = false;
    V incident{};
    GLint previous = 0;

    ~FlightDisplay()
    {
        if (eyeFrame)
            DeleteFramebuffers(1, &eyeFrame);
        if (eyeFilm)
            glDeleteTextures(1, &eyeFilm);
        if (pool)
            DeleteFramebuffers(1, &pool);
        if (film)
            glDeleteTextures(1, &film);
    }
    // Render the water from the virtual camera below the river. The
    // narrower field for the curved lenses is centred on the wearer.
    // A dialogue camera may face away from the formation entirely.
    void atlas(bool glasses)
    {
        GLuint& target = glasses ? eyeFrame : pool;
        GLuint& image = glasses ? eyeFilm : film;
        const int w = glasses ? 1024 : span, h = glasses ? 512 : span / 4;
        ActiveTexture(GL_TEXTURE0 + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!target)
        {
            GenFramebuffers(1, &target);
            BindFramebuffer(GL_FRAMEBUFFER, target);
            image = texture(unit, w, h, GL_R11F_G11F_B10F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, glasses ? 6 : 4);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glasses ? GL_CLAMP_TO_EDGE : GL_REPEAT);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("River light target incomplete");
        }
        else
        {
            BindFramebuffer(GL_FRAMEBUFFER, target);
            bind(unit, image);
        }
        glViewport(0, 0, w, h);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        dots.set("pool", glasses ? 2 : 1);
        Uniform2f(dots.loc("viewport"), float(w), float(h));
        DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, buffer.count);
        GenerateMipmap(GL_TEXTURE_2D);
        bind(unit, GLuint(previous));
        glEnable(GL_DEPTH_TEST);
    }
    void sample(Program& sky)
    {
        sky.set("riverStars", unit);
        sky.set("poolAxis", ripples ? axis : V{});
        if (ripples)
        {
            ActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
            bind(unit, film);
        }
    }
    void restore()
    {
        if (ripples)
            bind(unit, GLuint(previous));
    }
    void draw(const Camera& cam, GLuint frame, int w, int h, double time, int weather,
              Passage::Blackout::Plan rule, bool observing)
    {
        using namespace HanFlight;
        auto c = Score::centre;
        V mid = at(HanStage::place(c.x, c.y), c.z);
        V d = mid - cam.eye;
        incident = {};
        reflecting = ripples = false;
        constexpr double range = 1960.;
        if (d.dot(d) > range * range)
            return;
        bool front = cam.visible(mid, 211.);
        ripples = cam.eye.z > 3.2 && d.dot(d) < 810. * 810. && cam.visible({mid.x, mid.y, 6.4 - mid.z}, 245.);
        auto seat = FlightStory::point(FlightStory::Dokyeong);
        V wearer = at(HanStage::place(seat), HanStage::level + 1.602);
        auto gap = wearer - cam.eye;
        bool nearby = gap.dot(gap) < 28. * 28.;
        reflecting = gap.dot(gap) < 8. * 8. && cam.visible(wearer, .37);
        if (!front && !ripples && !nearby)
            return;
        score.play(time);
        Passage::Blackout(rule, time).shade(score);
        // Integrate the lit area seen from the apron. The warm moon and
        // blue wake do not have the same spectrum. The dimming mask must
        // affect the stage lights in a close shot even when off screen.
        if (nearby)
        {
            for (const auto& l : score.lamps)
            {
                V d{l.x - seat.x, l.y - seat.y, l.z - wearer.z};
                double area = l.diameter * l.diameter;
                incident = incident + V{l.r, l.g, l.b} * (area / std::max(1., d.dot(d)));
            }
            if (!front && !ripples && !reflecting)
                return;
        }
        if (!buffer.vao)
        {
            buffer.start();
            buffer.attrib(0, 3, offsetof(Lamp, x), sizeof(Lamp));
            buffer.attrib(1, 4, offsetof(Lamp, r), sizeof(Lamp));
            VertexAttribDivisor(0, 1);
            VertexAttribDivisor(1, 1);
        }
        BindVertexArray(buffer.vao);
        BindBuffer(GL_ARRAY_BUFFER, buffer.buffers[0]);
        buffer.count = int(score.lamps.size());
        BufferData(GL_ARRAY_BUFFER, buffer.count * sizeof(Lamp), score.lamps.data(), GL_STREAM_DRAW);
        dots.use();
        dots.set("vp", cam.vp);
        dots.set("lens", cam.scale);
        dots.set("eye", cam.eye);
        dots.set("origin", at(HanStage::origin));
        axis = std::hypot(d.x, d.y) > .001 ? V{d.x, d.y, 0.}.norm() : V{1., 0., 0.};
        dots.set("axis", axis);
        double fade = (observing ? .176 : 1.) * HanStage::ease((range - std::sqrt(d.dot(d))) / 470.);
        dots.set("gain", fade * (weather == 0 ? 2.21 : weather == 1 ? 2.11 : weather == 2 ? 1.76 : 1.27));
        dots.set("day", fade * (weather == 0 ? 1. : weather == 1 ? .82 : weather == 2 ? .69 : .0));
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        if (ripples || reflecting)
        {
            if (ripples)
                atlas(false);
            if (reflecting)
            {
                dots.set("collector", V{seat.x, seat.y, wearer.z});
                atlas(true);
            }
            BindFramebuffer(GL_FRAMEBUFFER, frame);
            glViewport(0, 0, w, h);
        }
        if (front)
        {
            if (weather != 3)
            {
                // Mask the procedural daylight behind the physical shells.
                glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
                glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }
            dots.set("pool", 0);
            Uniform2f(dots.loc("viewport"), float(w), float(h));
            DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, buffer.count);
        }
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
