#pragma once
#include "HanFlight.h"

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
    GLuint pool = 0, film = 0;
    GLint previous = 0;

    ~FlightDisplay()
    {
        if (pool)
            DeleteFramebuffers(1, &pool);
        if (film)
            glDeleteTextures(1, &film);
    }
    void atlas()
    {
        ActiveTexture(GL_TEXTURE0 + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!pool)
        {
            GenFramebuffers(1, &pool);
            BindFramebuffer(GL_FRAMEBUFFER, pool);
            film = texture(unit, span, span / 4, GL_R11F_G11F_B10F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 4);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, film, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("River light target incomplete");
        }
        else
        {
            BindFramebuffer(GL_FRAMEBUFFER, pool);
            bind(unit, film);
        }
        glViewport(0, 0, span, span / 4);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        dots.set("pool", 1);
        Uniform2f(dots.loc("viewport"), span, span / 4);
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
    void draw(const Camera& cam, GLuint frame, int w, int h, double time, int weather)
    {
        using namespace HanFlight;
        auto c = Score::centre;
        V mid = at(HanStage::place(c.x, c.y), c.z);
        V d = mid - cam.eye;
        constexpr double range = 1960.;
        if (d.dot(d) > range * range)
            return;
        bool front = cam.visible(mid, 211.);
        ripples = cam.eye.z > 3.2 && d.dot(d) < 810. * 810. && cam.visible({mid.x, mid.y, 6.4 - mid.z}, 245.);
        if (!front && !ripples)
            return;
        score.play(time);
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
        double fade = HanStage::ease((range - std::sqrt(d.dot(d))) / 470.);
        dots.set("gain", fade * (weather == 0 ? 2.21 : weather == 1 ? 2.11 : weather == 2 ? 1.76 : 1.27));
        dots.set("day", fade * (weather == 0 ? 1. : weather == 1 ? .82 : weather == 2 ? .69 : .0));
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        if (ripples)
        {
            atlas();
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
