#pragma once
#include "acoustic_shell.h"
#include "tide_pool.h"

// The listening dome is a projection space. Draw both the real and
// reflected observer through the same glass and moving marine sculpture.
struct RecitalRenderer
{
    Program openWater{"abyss", false}, timber{"recital", false}, medusa{"medusa", false};
    Geometry room, floor;
    GLuint frame = 0, image = 0, depth = 0;
    int w = 0, h = 0;
    ~RecitalRenderer()
    {
        if (frame)
            DeleteFramebuffers(1, &frame);
        if (image)
            glDeleteTextures(1, &image);
        if (depth)
            glDeleteTextures(1, &depth);
    }
    void reflection(int width, int height)
    {
        if (!frame)
            GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        if (w == width && h == height)
            return;
        if (image)
            glDeleteTextures(1, &image);
        if (depth)
            glDeleteTextures(1, &depth);
        w = width;
        h = height;
        depth = texture(0, w, h, GL_DEPTH_COMPONENT32F);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
        image = texture(0, w, h, GL_R11F_G11F_B10F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image, 0);
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Incomplete recital reflection");
    }
    void draw(const Camera& cam, const Resonance& r, TidePool& pool, GLuint triangle, GLuint lettering,
              GLuint scene, int width, int height, int cut)
    {
        if (!room.count)
        {
            Mesh m = AcousticShell::build();
            room.load(m, 0, 0);
            m = AcousticShell::pavement();
            floor.load(m, 0, 0);
        }
        if (!pool.animal.count)
            pool.sculpt();
        GLint old[2]{};
        for (int i = 0; i < 2; ++i)
        {
            ActiveTexture(GL_TEXTURE0 + i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &old[i]);
        }
        double scale = std::min(.69, 1280. / width);
        reflection(std::max(1, int(width * scale)), std::max(1, int(height * scale)));
        bind(1, lettering);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        auto level = [&](int i) {
            return r.page == Resonance::Audition ? (i == r.source ? 1. : .0) : (r.active(i) ? 1. : .0);
        };
        V notes{level(0), level(1), level(2)};
        V hit{r.accent(0), r.accent(1), r.accent(2)};
        V lamp = V{1.69, 3.18, 4.09} + V{1.71, .47, .16} * (notes.x * (.57 + .39 * hit.x)) +
                 V{.24, 1.17, 1.456} * (notes.y * (.74 + .26 * hit.y)) +
                 V{1.72, .99, .31} * (notes.z * (.71 + .39 * hit.z));
        for (bool mirror : {true, false})
        {
            BindFramebuffer(GL_FRAMEBUFFER, mirror ? frame : scene);
            glViewport(0, 0, mirror ? w : width, mirror ? h : height);
            glClearColor(0, 0, 0, 0);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            auto flip = [&](V p) { return mirror ? V{p.x, p.y, -p.z} : p; };
            V eye = flip(cam.eye);
            Mat vp = cam.vp * Mat::axes({1, 0, 0}, {0, 1, 0}, flip(Up));
            auto use = [&](Program& s) {
                s.use();
                s.set("vp", vp);
                s.set("eye", eye);
                s.set("seconds", r.clock);
            };
            use(openWater);
            openWater.set("front", flip(cam.front));
            openWater.set("across", flip(cam.across) * (cam.aspect / cam.scale));
            openWater.set("above", flip(cam.up) * (1. / cam.scale));
            openWater.set("light", lamp);
            BindVertexArray(triangle);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            use(pool.school);
            pool.school.set("ocean", 1);
            pool.school.set("recovered", cut);
            DrawArraysInstanced(GL_TRIANGLES, 0, 216, 152 + int(112 * notes.y));
            use(pool.breach);
            pool.breach.set("ocean", 1);
            pool.breach.set("lamp", lamp);
            pool.breach.set("juvenile", 0);
            pool.animal.draw();
            if (cut == 1)
            {
                pool.breach.set("juvenile", 1);
                pool.animal.draw();
            }
            use(timber);
            timber.set("hit", hit);
            timber.set("activeNotes", notes);
            timber.set("stepPoint", at(r.feet, r.pulse));
            timber.set("viewport", V{double(width), double(height), 0});
            timber.set("mirrorImage", 0);
            timber.set("lettering", 1);
            // Avoid sampling a surface that is attached to the current FBO.
            bind(0, mirror ? lettering : image);
            room.draw();
            if (!mirror)
                floor.draw();
            if (notes.dot(notes) > 0.)
            {
                // The projected comb jellies light through each other. Add
                // radiance while keeping the underlying opaque depth intact.
                use(medusa);
                medusa.set("hit", hit);
                medusa.set("activeNotes", notes);
                medusa.set("solo", r.page == Resonance::Audition ? r.source : -1);
                BindVertexArray(triangle);
                glDepthMask(GL_FALSE);
                glEnable(GL_BLEND);
                glBlendFunc(GL_ONE, GL_ONE);
                constexpr int facets = 80 * 25 + 4 * 52 * 4 + 22 * 37;
                DrawArraysInstanced(GL_TRIANGLES, 0, facets * 6, 12);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDisable(GL_BLEND);
                glDepthMask(GL_TRUE);
            }
            if (mirror)
            {
                BindFramebuffer(GL_FRAMEBUFFER, scene);
                bind(0, image);
                GenerateMipmap(GL_TEXTURE_2D);
            }
        }
        for (int i = 0; i < 2; ++i)
            bind(i, GLuint(old[i]));
    }
};
