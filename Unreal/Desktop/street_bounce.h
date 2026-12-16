#pragma once
#include "gl.h"
#include "cloud_deck.h"

// Project the walking camera's existing HDR reflection probe to a small
// diffuse irradiance field on the GPU. Unit 15 still holds city prints
// everywhere except during the opaque and fine-strand character passes.
struct StreetBounce
{
    static constexpr int Unit = 15;
    Program solve{"irradiance"};
    GLuint frame = 0, coefficients = 0;
    bool active = false;

    ~StreetBounce()
    {
        if (coefficients)
            glDeleteTextures(1, &coefficients);
        if (frame)
            DeleteFramebuffers(1, &frame);
    }

    void project(GLuint triangle, V sun, int weather, double time, const CloudDeck& clouds)
    {
        GLint previous = 0;
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!frame)
        {
            GenFramebuffers(1, &frame);
            BindFramebuffer(GL_FRAMEBUFFER, frame);
            coefficients = texture(Unit, 3, 3, GL_RGBA16F);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, coefficients, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Street irradiance buffer incomplete");
        }
        else
            BindFramebuffer(GL_FRAMEBUFFER, frame);
        bind(Unit, GLuint(previous));
        glViewport(0, 0, 3, 3);
        solve.use();
        clouds.apply(solve);
        solve.set("environment", 12);
        solve.set("weather", weather);
        solve.set("sun", sun);
        solve.set("time", time);
        BindVertexArray(triangle);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        active = true;
    }

    void apply(Program& program) const
    {
        program.set("irradianceField", Unit);
        program.set("hasBounce", int(active));
    }
};
