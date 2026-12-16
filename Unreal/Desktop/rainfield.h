#pragma once
#include "puddle.h"
#include "street_sky.h"

// Resolve precipitation independently of the surface behind each drop.
// A single R8 layer shares opaque depth. It never writes the depth used by
// photo mode, the HDR skin mask or the reflection buffers.
struct RainField
{
    Program program{"rain", false};
    GLuint target{}, signal{};
    static constexpr int Unit = 11;
    static constexpr int Drops = 18432;
    std::array<Mat, 16> covers{};
    int count{};
    GLint previous{};
    Puddles puddles;

    void release()
    {
        if (target)
            DeleteFramebuffers(1, &target);
        if (signal)
            glDeleteTextures(1, &signal);
        target = signal = 0;
    }
    ~RainField() { release(); }

    void shelter(Mat frame, V eye)
    {
        if (count == int(covers.size()))
            return;
        V delta{frame.v[3] - eye.x, frame.v[7] - eye.y, frame.v[11] - eye.z};
        if (delta.dot(delta) > 14. * 14.)
            return;
        frame.v[3] = float(delta.x);
        frame.v[7] = float(delta.y);
        frame.v[11] = float(delta.z);
        covers[count++] = frame;
    }

    void draw(const Camera& cam, GLuint vao, GLuint depth, int w, int h, double clock, double focus, V travel,
              bool inside, const StreetSky& roofs)
    {
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!target)
        {
            GenFramebuffers(1, &target);
            BindFramebuffer(GL_FRAMEBUFFER, target);
            signal = texture(Unit, w, h, GL_R8);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, signal, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Rain depth attachment does not match the scene");
        }
        BindFramebuffer(GL_FRAMEBUFFER, target);
        bind(Unit, signal);
        glClear(GL_COLOR_BUFFER_BIT);
        program.use();
        program.set("vp", cam.vp);
        program.set("eye", cam.eye);
        program.set("across", cam.across);
        program.set("up", cam.up);
        program.set("viewport", .5 * h * cam.scale);
        program.set("time", clock);
        program.set("focus", focus);
        program.set("indoors", int(inside));
        program.set("travel", travel);
        // Keep the previous 2D binding until the sky pass restores it.
        // The rain volume extends only 41 m, inside the cached 340 m span.
        static_assert(StreetSky::Field * StreetSky::Pitch * .5 > 41 + 2 + StreetSky::Snap);
        program.set("skyline", StreetSky::Unit);
        program.set("rainGrid", V{cam.eye.x - roofs.center.x, cam.eye.y - roofs.center.y,
                                  roofs.active ? 1. / StreetSky::Pitch : 0.});
        if (roofs.active)
            bind(StreetSky::Unit, roofs.map);
        program.set("covers", count);
        program.set("drops", Drops);
        puddles.collect(cam.eye);
        puddles.upload(program);
        static_assert(sizeof(Mat) == sizeof(float) * 16);
        if (count)
            UniformMatrix4fv(program.loc("canopies[0]"), count, GL_TRUE, covers.front().v);
        BindVertexArray(vao);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDrawArrays(GL_TRIANGLES, 0, (Drops + 8 * count + 16 * puddles.count) * 6);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    }
    void restore() const { bind(Unit, GLuint(previous)); }
};
