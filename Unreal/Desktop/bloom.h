#pragma once
#include "gl.h"

// Accumulate a normalized HDR point spread at several angular scales.
// The scene is still linear here. The HUD, print textures and colour
// transform are downstream and must never leave trails in this pass.
struct Bloom
{
    static constexpr int Unit = 0;
    static constexpr int Steps = 5;
    Program scatter{"bloom", false};
    struct Size
    {
        int w{}, h{};
    };
    std::array<Size, Steps> level{};
    std::array<GLuint, Steps> light{};
    GLuint frame = 0;
    int count = 0;
    GLint previous = 0;

    void release()
    {
        glDeleteTextures(Steps, light.data());
        light.fill(0);
        level.fill({});
        count = 0;
    }

    bool allocate(int width, int height)
    {
        // GL_R11F_G11F_B10F is filterable and colour-renderable in 3.3.
        // Five levels cost < 11 MiB at 3840x2160, regardless of SSAA.
        int w = (width + 1) / 2, h = (height + 1) / 2;
        if (level[0].w == w && level[0].h == h)
            return count > 0;
        release();
        while (count < Steps)
        {
            level[count] = {w, h};
            light[count] = texture(Unit, w, h, GL_R11F_G11F_B10F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, light[count], 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            {
                // Leave the main pass usable on a memory-constrained card.
                FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
                const auto requested = level[0];
                release();
                // Avoid retrying an unsupported format every frame.
                level[0] = requested;
                return false;
            }
            ++count;
            if (w <= 8 || h <= 8)
                break;
            w = (w + 1) / 2;
            h = (h + 1) / 2;
        }
        return true;
    }

    // Caller has finished geometry, disabled depth and will bind its
    // output and viewport after this pass. Restore the borrowed texture
    // unit immediately after composition.
    bool filter(GLuint source, GLuint vao, int width, int height, bool supersampled, int weather)
    {
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!frame)
            GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        if (!allocate(width, height))
        {
            restore();
            return false;
        }
        BindVertexArray(vao);
        scatter.use();
        scatter.set("image", Unit);
        scatter.set("threshold", weather == 3 ? .61 : weather == 1 ? .92 : weather == 2 ? .83 : 1.17);
        scatter.set("supersampled", int(supersampled));
        auto pass = [&](int i, GLuint src, int mode) {
            const auto dst = level[i];
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, light[i], 0);
            bind(Unit, src);
            glViewport(0, 0, dst.w, dst.h);
            scatter.set("stage", mode);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        };
        glDisable(GL_BLEND);
        pass(0, source, 0);
        for (int i = 1; i < count; ++i)
            pass(i, light[i - 1], 1);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        for (int i = count - 2; i >= 0; --i)
            pass(i, light[i + 1], 2);
        glDisable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        bind(Unit, light[0]);
        return true;
    }

    void restore() const { bind(Unit, GLuint(previous)); }
};
