#pragma once
#include "gl.h"
#include "CastDrape.h"

// A half millimetre per bucket at the head pivot. The fine strips
// share one piece of topology per haircut, even across different faces.
// The main depth and shadow draws keep using the original element buffer.
struct LockOrder
{
    struct Topology
    {
        std::vector<uint16_t> stock, strips, points;
        void init(const SeoulCast::Surface& surface)
        {
            auto lock = [&](unsigned i) {
                constexpr float size = 4096.f / 65535.f;
                const auto& uv = surface.corners[i];
                return uv.v * size > 3946.f && uv.u * size < 2065.f;
            };
            for (unsigned i = 0; i < surface.corners.size(); ++i)
                if (lock(i))
                    points.push_back(uint16_t(i));
            for (size_t i = 0; i < surface.detail.size(); i += 3)
            {
                const auto* t = surface.detail.data() + i;
                auto& list = lock(t[0]) && lock(t[1]) && lock(t[2]) ? strips : stock;
                list.insert(list.end(), t, t + 3);
            }
        }
    };
    std::array<Topology, SeoulCast::StyleCount> topology;
    std::vector<uint16_t> indices, bins;
    std::vector<float> depth;

    static SeoulCast::Point localEye(const Mat& model, V viewer)
    {
        const auto& m = model.v;
        V relative = viewer - V{m[3], m[7], m[11]};
        auto project = [&](int axis) {
            V dir{m[axis], m[axis + 4], m[axis + 8]};
            return float(relative.dot(dir) / std::max(1.e-9, dir.dot(dir)));
        };
        return {project(0), project(1), project(2)};
    }

    void append(const SeoulCast::Surface& surface, const SeoulCast::Actor& actor,
                const SeoulCast::Expression& pose, const SeoulCast::Drape* collar, SeoulCast::Point eye)
    {
        auto cut = actor.look.cut;
        auto& mesh = topology[cut];
        if (mesh.stock.empty() && mesh.strips.empty())
            mesh.init(surface);
        depth.resize(actor.hair.size());
        const float scale = 1000.f / std::max(.12f, std::sqrt(eye.x * eye.x + eye.y * eye.y + eye.z * eye.z));
        for (auto i : mesh.points)
        {
            auto rest = actor.hair[i].point();
            auto p = pose.hair.apply(rest, cut);
            if (collar && rest.z < -.016f)
                p = collar->slide(pose, rest, p);
            // Difference of squared distances from the eye, relative
            // to the pivot. Nearer vertices have larger values.
            auto q = eye * 2.f - p;
            depth[i] = scale * (q.x * p.x + q.y * p.y + q.z * p.z);
        }
        constexpr int Bins = 1536;
        std::array<unsigned, Bins> offsets{};
        bins.resize(mesh.strips.size() / 3);
        for (size_t i = 0; i < bins.size(); ++i)
        {
            const auto* t = mesh.strips.data() + 3 * i;
            float z = (depth[t[0]] + depth[t[1]] + depth[t[2]]) * (1.f / 3.f);
            bins[i] = uint16_t(std::clamp(z + Bins * .5f, 0.f, float(Bins - 1)));
            offsets[bins[i]] += 3;
        }
        size_t base = indices.size();
        unsigned at = unsigned(base + mesh.stock.size());
        for (auto& offset : offsets)
        {
            auto count = offset;
            offset = at;
            at += count;
        }
        indices.resize(at);
        std::copy(mesh.stock.begin(), mesh.stock.end(), indices.begin() + base);
        for (size_t i = 0; i < bins.size(); ++i)
        {
            auto& offset = offsets[bins[i]];
            std::copy_n(mesh.strips.data() + 3 * i, 3, indices.data() + offset);
            offset += 3;
        }
    }
};
