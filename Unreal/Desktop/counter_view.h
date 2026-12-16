#pragma once
#include "city.h"
#include "CastRetail.h"

// Project a skinned person from the current eye onto a small off-axis
// frustum in shop coordinates. This preserves the full perspective of
// the head and arms through the glazing, even at a grazing angle.
struct CounterView
{
    static constexpr int Limit = 4;
    static constexpr int Slot = 9;
    static constexpr int Wide = 288, Tall = 384;
    GLuint frame = 0, people = 0, depth = 0;
    struct View
    {
        V center, axis, normal;
        double x = 0., weight = 0., angle = 0., distance = 0.;
        unsigned seed = 0, room = 0;

        Mat projection(V eye) const
        {
            using namespace SeoulCast::Retail;
            const V origin = center + axis * x - normal * Depth + Up * (FrameCenter - 1.59);
            const V forwardAxis = normal * (-1.);
            const V ray = origin - eye;
            const double d = forwardAxis.dot(ray);
            auto row = [&](V a, double half) { return (a * d - forwardAxis * ray.dot(a)) * (1. / half); };
            constexpr double lo = .18, hi = 64.;
            Mat m = Mat::rows(row(axis, HalfWidth), row(Up, HalfHeight), forwardAxis * ((hi + lo) / (hi - lo)));
            m.v[11] = float(-2. * lo * hi / (hi - lo));
            m.v[12] = float(forwardAxis.x);
            m.v[13] = float(forwardAxis.y);
            m.v[14] = float(forwardAxis.z);
            m.v[15] = 0;
            return m;
        }
    };
    std::array<View, Limit> active{};
    int count = 0;

    void consider(const Camera& camera, const Block::Display& front, double range, bool night)
    {
        using namespace SeoulCast::Retail;
        const auto& counter = counters[front.room];
        if (count >= Limit || range >= 17.8 || (night && !counter.late))
            return;
        V n = front.normal, axis = n.cross(Up);
        V ray = camera.eye - front.center;
        const double face = n.dot(ray);
        if (face <= .09 || face >= 20.)
            return;
        // Leave enough room for the shoulders at a narrow shop.
        double extent = front.half - .54;
        double x = std::clamp(double(counter.x), -extent, extent);
        V body = front.center + axis * x - n * Depth;
        if (!camera.visible(body - Up * .59, 1.32))
            return;
        // Reject sight lines intercepted by the shop next door.
        const double lateral = axis.dot(ray) - x;
        const double crossing = Depth / (face + Depth);
        if (std::abs(x + lateral * crossing) > front.half + .61 ||
            std::abs(ray.z * crossing - .51 * (1. - crossing)) > 2.36)
            return;
        const double side = std::atan2(-lateral, face + Depth);
        double weight = SeoulCast::Motion::ease((17.8 - range) / 4.) *
                        SeoulCast::Motion::ease((face - .09) * 6.) *
                        SeoulCast::Motion::ease((1.33 - std::abs(side)) * 4.6);
        if (weight <= .001)
            return;
        const V delta = camera.eye - body;
        active[count++] = {front.center, axis,      n, x, weight, side, std::sqrt(delta.dot(delta)),
                           front.finish, front.room};
    }
    void target()
    {
        if (!frame)
        {
            GenFramebuffers(1, &frame);
            BindFramebuffer(GL_FRAMEBUFFER, frame);
            people = texture(Slot, 2 * Wide, 2 * Tall, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 4);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            depth = texture(Slot, 2 * Wide, 2 * Tall, GL_DEPTH_COMPONENT32F);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, people, 0);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Shopkeeper view");
        }
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    void upload(Program& p, V eye, bool capture) const
    {
        p.set("workers", Slot);
        p.set("workerCount", capture ? 0 : count);
        if (capture || !count)
            return;
        bind(Slot, people);
        GenerateMipmap(GL_TEXTURE_2D);
        for (int j = 0; j < count; ++j)
        {
            auto suffix = "[" + std::to_string(j) + "]";
            const auto& c = active[j];
            p.set(("workOrigin" + suffix).c_str(), c.center - eye);
            p.set(("workShift" + suffix).c_str(), V{c.x, c.weight, SeoulCast::Retail::Depth});
        }
    }
};
