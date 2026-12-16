#pragma once
#include "portrait.h"

// Focused hairs cross the silhouette, where the opaque depth can belong to a
// different building or to the sky. Draw their premultiplied colour into a
// tight crop of the original sensor. Keep the actual subpixel positions and
// test against the completed opaque scene, including later hats, props and walls.
struct LensEdges
{
    static constexpr int Unit = 1;
    GLuint target{}, light{};
    int width{}, height{}, x{}, y{};
    bool active{};
    GLint previous{};
    void release()
    {
        if (target)
            DeleteFramebuffers(1, &target);
        if (light)
            glDeleteTextures(1, &light);
        target = light = 0;
        width = height = 0;
        active = false;
    }
    ~LensEdges() { release(); }

    bool crop(const Camera& cam, const Portraits& cast, int w, int h)
    {
        if (cast.queue.empty())
            return false;
        int right = 0, top = 0;
        x = w;
        y = h;
        for (const auto& s : cast.queue)
        {
            const auto& mesh = cast.meshes[s.id];
            auto& m = s.model.v;
            V origin = V{m[3], m[7], m[11]} - cam.eye;
            // Include the sway of the unbound tips and one reconstruction tap.
            for (int i = 0; i < 8; ++i)
            {
                V bounds{(i & 1) ? mesh.high.x + .047 : mesh.low.x - .047,
                         (i & 2) ? mesh.high.y + .047 : mesh.low.y - .047,
                         (i & 4) ? mesh.high.z + .047 : mesh.low.z - .047};
                V p = origin + V{m[0], m[4], m[8]} * bounds.x + V{m[1], m[5], m[9]} * bounds.y +
                      V{m[2], m[6], m[10]} * bounds.z;
                auto lens = cam.scale / std::max(.18, p.dot(cam.front));
                int u = int(std::clamp(.5 + .5 * lens * p.dot(cam.across) / cam.aspect, 0., 1.) * w);
                int v = int(std::clamp(.5 + .5 * lens * p.dot(cam.up), 0., 1.) * h);
                x = std::min(x, u);
                y = std::min(y, v);
                right = std::max(right, u);
                top = std::max(top, v);
            }
        }
        if (right == 0 || top == 0 || x == w || y == h)
            return false;
        x = std::max(0, x - 4);
        y = std::max(0, y - 4);
        // Bucket the allocations so breathing or one step closer to a
        // subject does not resize a texture on every frame.
        auto extent = [](int n, int limit) { return std::min((n + 5 + 127) / 128 * 128, limit); };
        int needW = extent(right - x, w), needH = extent(top - y, h);
        ActiveTexture(GL_TEXTURE0 + Unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!target)
            GenFramebuffers(1, &target);
        BindFramebuffer(GL_FRAMEBUFFER, target);
        if (needW > width || needH > height)
        {
            width = std::max(needW, width);
            height = std::max(needH, height);
            if (light)
                glDeleteTextures(1, &light);
            light = texture(Unit, width, height, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, light, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Invalid portrait lens target");
        }
        bind(Unit, GLuint(previous));
        return true;
    }

    void draw(const Camera& cam, Portraits& cast, int w, int h)
    {
        active = crop(cam, cast, w, h);
        if (!active)
            return;
        glViewport(-x, -y, w, h);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        cast.program.use();
        Uniform2f(cast.program.loc("edgeOrigin"), float(x), float(y));
        cast.paintLens();
        glViewport(0, 0, w, h);
        bind(Unit, light);
    }

    void upload(Program& sky)
    {
        sky.set("sharpEdges", Unit);
        sky.set("resolveEdges", int(active));
        if (active)
            Uniform2f(sky.loc("edgeOrigin"), float(x), float(y));
    }
    void restore() const
    {
        if (active)
            bind(Unit, GLuint(previous));
    }
};
