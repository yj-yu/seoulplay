#pragma once
#include "cloud_volume.h"

// Each half of this atlas is a hemi-octahedral sky, in scene-linear
// radiance plus remaining transmittance. At street level a full second
// of walking is less than a texel of parallax. Distribute refreshes
// across frames, advect both projections throughout the transition, and
// never sample an unfinished strip. A teleport gets a new sky immediately.
struct CloudDeck
{
    // These are *combined* texture units (at least 48 on GL 3.3). The
    // busiest fragment program still uses fewer than 16 active samplers.
    static constexpr int Unit = 16, VolumeUnit = 17;
    static constexpr double Altitude = 2460.;
    Program integrate{"cloud", false};
    GLuint atlas = 0, frame = 0, volume = 0;
    int edge = 0, weather = -1, current = 0, row = 0;
    bool failed = false, ready = false;
    V origin[2]{}, observer{}, key{}, wind{};
    double blend = 0., lastTime = 0.;

    ~CloudDeck()
    {
        if (atlas)
            glDeleteTextures(1, &atlas);
        if (volume)
            glDeleteTextures(1, &volume);
        if (frame)
            DeleteFramebuffers(1, &frame);
    }

    bool allocate(int size)
    {
        if (size < 16)
        {
            edge = 0;
            failed = true;
            return false;
        }
        if (edge == size)
            return !failed;
        if (!frame)
        {
            GenFramebuffers(1, &frame);
            volume = CloudVolume::upload(VolumeUnit);
        }
        if (atlas)
            glDeleteTextures(1, &atlas);
        edge = size;
        weather = -1;
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        atlas = texture(Unit, edge, edge * 2 + edge / 4, GL_RGBA16F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, atlas, 0);
        failed = CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE;
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        return !failed;
    }

    void project(GLuint vao, int page, int y, int rows)
    {
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        glViewport(0, page * edge + y, edge, rows);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        integrate.use();
        integrate.set("volume", VolumeUnit);
        integrate.set("weather", weather);
        integrate.set("key", key);
        integrate.set("origin", origin[page] * .001);
        integrate.set("raster", V{1. / edge, double(page), 0.});
        BindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if (weather < 2 && y + rows == edge)
        {
            // Small orthographic transmission maps below the two hemispheres.
            int size = edge / 4;
            glViewport(page * size, 2 * edge, size, size);
            integrate.set("raster", V{1. / size, double(page), 1.});
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void update(GLuint vao, V eye, V sun, int sky, double time, int width, int maxTexture)
    {
        int requested = width >= 1600 ? 1536 : width >= 900 ? 1024 : 640;
        if (!allocate(std::min(maxTexture / 9 * 4, requested)))
            return;
        // Work in metres on the CPU so a long session cannot slowly
        // quantise the apparent velocity of a distant bank.
        wind = V{-8.7, 3.1, 0.} * time;
        V move = eye + wind - observer;
        observer = eye + wind;
        double travel = std::sqrt(move.dot(move));
        auto delta = observer - origin[current];
        auto angle = key - sun;
        double dt = time - lastTime;
        lastTime = time;
        key = sun;
        if (sky != weather || angle.dot(angle) > .000001 || dt < 0. || delta.dot(delta) > 350. * 350.)
        {
            current = 0;
            origin[0] = origin[1] = observer;
            weather = sky;
            blend = 0.;
            ready = false;
            row = 0;
            project(vao, current, 0, edge);
        }
        else if (ready)
        {
            blend = std::min(1., blend + std::min(.4, std::max(dt * 4., travel / 38.)));
            if (blend >= 1.)
            {
                current = 1 - current;
                ready = false;
                row = 0;
                blend = 0.;
            }
        }
        else if (row > 0 || delta.dot(delta) > 36.)
        {
            if (!row)
                origin[1 - current] = observer;
            // A drone at 240 m/s would outrun a pedestrian refresh.
            // Finish the new projection over at most 95 m of travel.
            double work = std::clamp(travel / 95., 1. / 32., .25);
            const int rows = std::min(edge - row, int(std::ceil(edge * work)));
            project(vao, 1 - current, row, rows);
            row += rows;
            ready = row == edge;
        }
    }

    void apply(Program& p) const
    {
        GLint sampler = p.loc("cloudDeck");
        if (sampler < 0)
            return;
        Uniform1i(sampler, Unit);
        auto warp = [&](int page) {
            double h = 1. / std::max(100., Altitude - observer.z);
            V d = (observer - origin[page]) * h;
            d.z += 1.;
            return d;
        };
        p.set("skyGrid", V{failed || !edge ? 0. : 1. / edge, double(current), blend});
        p.set("skyWarp", warp(current));
        p.set("nextWarp", warp(1 - current));
        // Ground position in metres corresponding to each shadow map centre.
        p.set("cloudCentre", origin[current] - wind);
        p.set("nextCentre", origin[1 - current] - wind);
    }
};
