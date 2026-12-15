#pragma once
#include "city.h"

// A short cascade centred a few metres ahead of the player. The depth
// range still has to include high-rise casters far up the sun vector.
struct StreetSun
{
    static constexpr int Unit = 8; // borrowed from the HUD font during the outdoor colour pass
    static constexpr double Half = 16.;
    static constexpr double Depth = 1300.;
    GLuint frame{}, atlas{};
    GLint previous{};
    int size{};
    bool active{};
    V center, across, up;
    Mat map{};

    void plan(const Camera& camera, V sun, int limit)
    {
        size = std::min(2048, limit);
        across = sun.cross(Up).norm();
        up = across.cross(sun);
        center = camera.eye + camera.front * 6.25;
        // Snap the centre in light space before subtracting the camera in
        // double precision. A stationary shopfront must not crawl as we walk.
        double pitch = 2. * Half / size;
        for (V axis : {across, up})
        {
            const double x = center.dot(axis);
            center = center + axis * (std::round(x / pitch) * pitch - x);
        }
        map = Mat::rows(across * (1. / Half), up * (1. / Half), sun * (-1. / Depth), center - camera.eye);
    }
    bool includes(V p, double radius) const
    {
        V d = p - center;
        return std::abs(d.dot(across)) <= Half + radius && std::abs(d.dot(up)) <= Half + radius;
    }
    void begin()
    {
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!atlas)
        {
            GenFramebuffers(1, &frame);
            BindFramebuffer(GL_FRAMEBUFFER, frame);
            atlas = texture(Unit, size, size, GL_DEPTH_COMPONENT32F);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, atlas, 0);
            glDrawBuffer(GL_NONE);
            glReadBuffer(GL_NONE);
            bind(Unit, GLuint(previous));
        }
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        glViewport(0, 0, size, size);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    void read()
    {
        bind(Unit, atlas);
        active = true;
    }
    void apply(Program& p) const
    {
        p.set("streetDepth", Unit);
        p.set("streetSpan", active ? Half : 0.);
        if (active)
        {
            p.set("streetLight", map);
            p.set("streetRange", 2. * Depth);
        }
    }
    void restore()
    {
        if (active)
            bind(Unit, GLuint(previous));
        active = false;
    }
};
