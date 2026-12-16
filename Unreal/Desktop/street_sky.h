#pragma once

#include "city.h"

// A cache of the visible hemisphere in the walking area. Unlike a camera
// depth sample it includes buildings and foliage behind the viewer. Unit 14
// returns to the phone atlas before any UI or offscreen album pass.
struct StreetSky
{
    static constexpr int Unit = 14;
    static constexpr int Size = 288;
    static constexpr int Border = 128;
    static constexpr int Field = Size + 2 * Border;
    static_assert(Border >= 123); // maximum skyline ray extent
    static constexpr double Pitch = .625;
    static constexpr double Snap = 32 * Pitch;
    Program solve{"skylight", false};
    GLuint map{}, plan{}, depth{}, sky{}, spare{}, light{};
    V center{};
    bool active = false;
    GLint previous{};
    std::vector<Key> included;

    void allocate()
    {
        GenFramebuffers(1, &plan);
        BindFramebuffer(GL_FRAMEBUFFER, plan);
        map = texture(Unit, Field, Field, GL_RGBA16F);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, map, 0);
        depth = texture(Unit, Field, Field, GL_DEPTH_COMPONENT32F);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Skylight surface atlas");
        GenFramebuffers(1, &light);
        BindFramebuffer(GL_FRAMEBUFFER, light);
        auto irradiance = [] {
            GLuint id = texture(Unit, Size, Size * 2, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            return id;
        };
        sky = irradiance();
        spare = irradiance();
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sky, 0);
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Skylight hemisphere texture");
    }

    // The camera advances in whole texels. An unchanged set of static
    // tiles means the overlap is exactly the same in both height slices.
    // Copy those texels once, then only solve the newly exposed strips.
    void integrate(GLuint blank, int dx, int dy)
    {
        BindFramebuffer(GL_FRAMEBUFFER, light);
        glViewport(0, 0, Size, 2 * Size);
        solve.set("stage", 3);
        BindVertexArray(blank);
        const int w = Size - std::abs(dx), h = Size - std::abs(dy);
        if (w <= 0 || h <= 0)
        {
            bind(Unit, map);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            return;
        }
        int x = std::max(0, -dx), y = std::max(0, -dy);
        bind(Unit, spare);
        for (int slice : {0, Size})
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, x, y + slice, x + dx, y + dy + slice, w, h);
        std::swap(sky, spare);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sky, 0);
        bind(Unit, map);
        glEnable(GL_SCISSOR_TEST);
        if (dx)
        {
            glScissor(x ? 0 : w, 0, Size - w, 2 * Size);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        if (dy)
        {
            for (int slice : {0, Size})
            {
                glScissor(x, (y ? 0 : h) + slice, w, Size - h);
                glDrawArrays(GL_TRIANGLES, 0, 3);
            }
        }
        glDisable(GL_SCISSOR_TEST);
    }

    void build(const CityStream& city, GLuint blank, int dx, int dy)
    {
        BindFramebuffer(GL_FRAMEBUFFER, plan);
        glViewport(0, 0, Field, Field);
        glEnable(GL_DEPTH_TEST);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        solve.use();
        solve.set("elevation", Unit);
        solve.set("center", center);
        solve.set("span", Field * Pitch);
        solve.set("pitch", Pitch);
        solve.set("samples", Size);
        // Do not bind a target for reading while drawing into it.
        bind(Unit, 0);
        solve.set("stage", 0);
        glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE);
        for (auto key : included)
        {
            auto& batches = city.resident.at(key)->batches;
            batches[Ground].draw();
            batches[Asphalt].draw();
        }
        glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_FALSE);
        glClear(GL_DEPTH_BUFFER_BIT);
        solve.set("stage", 1);
        for (auto key : included)
        {
            auto& batches = city.resident.at(key)->batches;
            for (int layer : {Solid, Office, Wall})
                batches[layer].draw(true);
        }
        glColorMask(GL_FALSE, GL_FALSE, GL_TRUE, GL_FALSE);
        glClear(GL_DEPTH_BUFFER_BIT);
        solve.set("stage", 2);
        for (auto key : included)
            city.resident.at(key)->crowns.draw();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        integrate(blank, dx, dy);
        glEnable(GL_DEPTH_TEST);
    }

    void read(const CityStream& city, V eye, GLuint blank, int limit)
    {
        if (limit < std::max(Field, 2 * Size))
            return;
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        // 2.5 m of hysteresis prevents toggling when the camera bobs
        // on a cell boundary. The visible field fades inside this margin.
        auto snap = [this](double d, double old) {
            return sky && std::abs(d - old) < Snap * .625 ? old : std::round(d / Snap) * Snap;
        };
        V next{snap(eye.x, center.x), snap(eye.y, center.y), 0.};
        std::vector<Key> local;
        for (auto& [key, b] : city.resident)
            if (std::abs(b->center.x - next.x) < Field * Pitch * .5 + 370. &&
                std::abs(b->center.y - next.y) < Field * Pitch * .5 + 370.)
                local.push_back(key);
        if (!sky || next.x != center.x || next.y != center.y || included != local)
        {
            int dx = Size, dy = Size;
            if (sky && included == local)
            {
                dx = int(std::round((next.x - center.x) / Pitch));
                dy = int(std::round((next.y - center.y) / Pitch));
            }
            if (!sky)
                allocate();
            center = next;
            included = std::move(local);
            build(city, blank, dx, dy);
        }
        bind(Unit, sky);
        active = true;
    }
    void apply(Program& p) const
    {
        p.set("skyField", Unit);
        p.set("skyOrigin", V{center.x, center.y, active ? 1. / (Size * Pitch) : 0.});
    }
    void restore()
    {
        if (active)
            bind(Unit, GLuint(previous));
        active = false;
    }
};
