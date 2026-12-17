#pragma once
#include "city.h"

// Bounded planar views for a street window and the wet pavement. On
// the plane the reflection shares screen coordinates with the main lens.
// The clip and view matrices stay relative to the eye, even on a slope.
struct ShopMirror
{
    GLuint frame = 0, film = 0, depth = 0;
    int width = 0, height = 0;
    V plane, observer;
    double strength = 0.;
    bool drawing = false;

    static Camera reflected(const Camera& view, V n, double distance)
    {
        Camera result = view;
        result.eye = view.eye - n * (2. * distance);
        auto reflect = [&](V v) { return v - n * (2. * n.dot(v)); };
        result.front = reflect(view.front);
        result.across = reflect(view.across);
        result.up = reflect(view.up);
        result.vp = view.vp * Mat::rows(reflect({1, 0, 0}), reflect({0, 1, 0}), reflect(Up));
        // Clip 25 mm in front of the glass. A plane coincident with a
        // storefront could otherwise render into its own reflection.
        // The reflected near plane
        // then clips geometry inside the building even at grazing angles.
        // Leave x, y, w unchanged. Map the furthest corner ray to z=w.
        const double extent =
            n.dot(result.front) +
            (view.aspect * std::abs(n.dot(result.across)) + std::abs(n.dot(result.up))) / view.scale;
        const double scale = 2. / std::max(.01, extent);
        auto* m = result.vp.v;
        m[8] = float(n.x * scale) - m[12];
        m[9] = float(n.y * scale) - m[13];
        m[10] = float(n.z * scale) - m[14];
        m[11] = -float((distance + .025) * scale);
        return result;
    }

    // Express the plane as (unit normal) * eye distance for the composite.
    // Estimate grade across the patch in front of the lens. Ignore curbs,
    // jumps to another deck and ground too far below a bridge.
    template <class Sample>
    static V roadPlane(const Camera& lens, double level, Sample height)
    {
        if (lens.front.z >= lens.up.z / lens.scale || lens.eye.z - level > 17.)
            return {};
        V axis = V{lens.front.x, lens.front.y, 0.}.norm();
        V atGround = lens.eye + axis * std::clamp(3.4 * (lens.eye.z - level), 2., 9.);
        const Pos p{atGround.x, -atGround.y};
        const double h = height(p, level);
        if (std::abs(h - level) > 2.15)
            return {};
        auto grade = [&](Pos d) {
            double a = height(p - d, h), b = height(p + d, h);
            return std::abs(a + b - 2. * h) < .053 && std::abs(a - b) < 1.55 ? (b - a) / 8. : 0.;
        };
        V normal = V{-grade({4., 0.}), grade({0., 4.}), 1.}.norm();
        atGround.z = h;
        double gap = normal.dot(lens.eye - atGround);
        return gap > .25 && gap <= 16. ? normal * gap : V{};
    }

    static double score(const Camera& lens, const Block::Display& pane)
    {
        const V ray = pane.center - lens.eye;
        const double face = -ray.dot(pane.normal), range = ray.dot(ray);
        if (face <= .115 || range >= 156.25 || !lens.visible(pane.center, pane.half + 1.54))
            return 0.;
        const V tangent{pane.normal.y, -pane.normal.x, 0};
        // Between both jambs and vertically inside the glass. Test
        // the centre ray too, so very close windows remain continuous.
        const double aim = -lens.front.dot(pane.normal);
        const V hit = lens.front * (face / std::max(.01, aim)) - ray;
        double coverage = 0.;
        if (aim > .01 && std::abs(hit.dot(tangent)) < pane.half && std::abs(hit.z) < 1.57)
            coverage = 1.;
        for (int i = -3; i <= 3; ++i)
        {
            const V p = ray + tangent * (i * pane.half / 3.);
            double z = p.dot(lens.front);
            if (z <= 0.)
                continue;
            double x = std::abs(p.dot(lens.across)) * lens.scale / (z * lens.aspect);
            double y = std::abs(p.dot(lens.up)) * lens.scale / (z + 1.67);
            coverage += std::max(0., 1.1 - x) * std::max(0., 1.1 - y);
        }
        return coverage * pane.half * face / ((range + 1.) * std::sqrt(range + 1.));
    }

    void target(int w, int h, bool fine)
    {
        // Limit bandwidth on large displays. No mip chain is needed.
        const double factor = std::min(fine ? .55 : .49, (fine ? 1120. : 672.) / double(std::max(w, h)));
        const int x = std::max(1, int(w * factor)), y = std::max(1, int(h * factor));
        if (!frame)
            GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        if (width != x || height != y)
        {
            if (film)
                glDeleteTextures(1, &film);
            if (depth)
                glDeleteTextures(1, &depth);
            width = x;
            height = y;
            film = texture(5, width, height, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            depth = texture(5, width, height, GL_DEPTH_COMPONENT32F);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, film, 0);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Shop reflection target");
        }
        glViewport(0, 0, width, height);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
};
