#pragma once
#include "gl.h"

// Each layer holds premultiplied HDR radiance and its visible fraction.
// One pass through the full depth buffer fills both, including partial
// coverage of nearby blades of grass against a distant bright source.
struct Defocus
{
    static constexpr int Distant = 9, Middle = 10;
    static constexpr int Slot[] = {Distant, Middle};
    GLuint film[2]{}, frame{};
    int width{}, height{};
    bool ready{};

    Defocus() = default;
    Defocus(const Defocus&) = delete;
    Defocus& operator=(const Defocus&) = delete;
    ~Defocus()
    {
        if (frame)
        {
            glDeleteTextures(2, film);
            DeleteFramebuffers(1, &frame);
        }
    }

    bool resize(int w, int h)
    {
        if (!frame)
            GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        if (w == width && h == height)
            return ready;
        width = w;
        height = h;
        glDeleteTextures(2, film);
        constexpr GLenum targets[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        for (int i = 0; i < 2; ++i)
        {
            film[i] = texture(Slot[i], w, h, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, targets[i], GL_TEXTURE_2D, film[i], 0);
        }
        DrawBuffers(2, targets);
        ready = CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        return ready;
    }

    // Called with the presentation shader, output and full-screen VAO bound.
    void draw(Program& shader, int w, int h, GLuint output, double focus)
    {
        shader.set("background", Distant);
        shader.set("middleField", Middle);
        shader.set("focus", focus);
        if (focus <= 0.)
        {
            glDrawArrays(GL_TRIANGLES, 0, 3);
            return;
        }

        GLint previous[2]{}, active{};
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        for (int i = 0; i < 2; ++i)
        {
            ActiveTexture(GL_TEXTURE0 + Slot[i]);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous[i]);
        }
        if (resize((w + 1) / 2, (h + 1) / 2))
        {
            for (int slot : Slot)
                bind(slot, 0);
            glViewport(0, 0, width, height);
            shader.set("filterStage", 1);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            shader.set("filterStage", 0);
        }
        BindFramebuffer(GL_FRAMEBUFFER, output);
        glViewport(0, 0, w, h);
        if (ready)
        {
            for (int i = 0; i < 2; ++i)
            {
                bind(Slot[i], film[i]);
                GenerateMipmap(GL_TEXTURE_2D);
            }
        }
        else
            shader.set("focus", 0.);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        for (int i = 0; i < 2; ++i)
            bind(Slot[i], GLuint(previous[i]));
        ActiveTexture(GLenum(active));
    }
};
