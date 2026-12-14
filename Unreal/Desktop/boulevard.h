#pragma once

// UV 8..9 addresses the street furniture half of the sign atlas.
inline void boulevard(Tile& tile, Mesh& signs)
{
    auto panel = [&](Point a, Point b, Point c, Point d, int row, int height) {
        float top = (row + 2.f) / 4096, bottom = (row + height - 2.f) / 4096;
        auto k = signs.add(a, 0xffffff, 8.004f, bottom);
        signs.add(b, 0xffffff, 8.996f, bottom);
        signs.add(c, 0xffffff, 8.996f, top);
        signs.add(d, 0xffffff, 8.004f, top);
        signs.tri(k, k + 1, k + 2);
        signs.tri(k, k + 2, k + 3);
    };
    // Reuse the facade orientation and shop type from streetLevel. Copy
    // endpoints before growing the mesh. Never window a billboard or road sign.
    const size_t end = signs.vertices.size();
    auto& m = tile.meshes[Solid];
    for (size_t i = 0; i + 3 < end; i += 4)
    {
        auto v = signs.vertices[i];
        if (v.v >= .5f)
            continue;
        auto a = v.p, b = signs.vertices[i + 1].p;
        auto c = a, d = b;
        c.h -= 3.18f;
        d.h -= 3.18f;
        panel(c, d, b, a, int(v.v * 32) * 192, 192);
        float dx = b.x - a.x, dz = b.z - a.z;
        float width = std::hypot(dx, dz);
        if (width < .01f)
            continue;
        float w = .64f / width;
        auto lip = [&](Point p, float up) { return Point{p.x - dz * w, p.z + dx * w, p.h + up}; };
        m.quad(a, b, lip(b, 0), lip(a, 0), 0x1a252f);
        m.quad(lip(a, 0), lip(b, 0), lip(b, .092f), lip(a, .092f), 0x827668);
        // The depth of the frame stays within the existing canopy. Raised
        // bronze jambs break up the flat glass and catch the evening sun.
        auto pt = [&](float along, float out, float height) {
            return Point{a.x + (along * dx - out * dz) / width, a.z + (along * dz + out * dx) / width,
                         a.h + height};
        };
        unsigned bronze = int(v.v * 32) % 3 == 0 ? 0x967154 : 0x425263;
        for (float x : {.0f, width - .105f})
        {
            m.quad(pt(x, .12f, -3.18f), pt(x + .105f, .12f, -3.18f), pt(x + .105f, .12f, 0), pt(x, .12f, 0),
                   bronze);
            for (float edge : {x, x + .105f})
                m.quad(pt(edge, -.13f, -3.18f), pt(edge, .12f, -3.18f), pt(edge, .12f, 0), pt(edge, -.13f, 0),
                       0x293341);
        }
        m.quad(pt(0, .063f, -3.18f), pt(width, .063f, -3.18f), pt(width, .063f, -2.94f), pt(0, .063f, -2.94f),
               0x28323a);
        m.quad(lip(a, -.038f), lip(b, -.038f), lip(b, -.014f), lip(a, -.014f), 0xffe4ae, 1, 1, -5);
    }
    for (const auto& light : tile.signals)
    {
        if (light.half < 6.5)
            continue;
        float half = float(light.half), post = half + 1.06f;
        auto at = [&](float x, float z, float y) {
            Pos p = light.p + light.axis * y + Pos{light.axis.y, -light.axis.x} * x;
            return Point{float(p.x - tile.east), float(-p.y - tile.south), float(light.h + z)};
        };
        // Folded steel cantilever, following the original pole. The slim
        // centre opening leaves the existing station board and lenses clear.
        auto beam = [&](float x, float z, float u, float v, float thick, float depth, uint32_t color) {
            float w = thick * .5f / std::hypot(u - x, v - z);
            Point q[8];
            for (int i = 0; i < 8; i++)
            {
                float s = i & 2 ? w : -w;
                q[i] = at((i & 1 ? u : x) - (v - z) * s, (i & 1 ? v : z) + (u - x) * s,
                          1.4f + (i & 4 ? depth : -depth));
            }
            for (auto f : std::array<std::array<int, 4>, 6>{
                     {{0, 1, 3, 2}, {4, 6, 7, 5}, {0, 2, 6, 4}, {1, 5, 7, 3}, {0, 4, 5, 1}, {2, 3, 7, 6}}})
                m.quad(q[f[0]], q[f[1]], q[f[2]], q[f[3]], color);
        };
        beam(post, -.48f, post, 6.7f, .48f, .34f, 0x233342);
        beam(post, 5.3f, post - 2.95f, 8.28f, .49f, .32f, 0x899795);
        beam(post, 6.58f, post - 1.8f, 8.38f, .43f, .34f, 0xc3c7be);
        beam(post - 1.66f, 8.32f, -half - .2f, 8.32f, .41f, .56f, 0x303c4b);
        beam(post - 1.72f, 8.58f, -half - .25f, 8.58f, .11f, .59f, 0xb8bcb4);
        beam(post - 2.6f, 6.83f, -half + .08f, 6.83f, .18f, .25f, 0x52616b);
        for (float x : {-half + .14f, -2.45f, 2.45f, post - 2.91f})
            beam(x, 6.88f, x, 8.16f, .13f, .085f, 0x697786);
        auto board = [&](float l, float r, int row) {
            beam(l, 7.51f, r, 7.51f, 1.18f, .16f, 0x19212b);
            panel(at(l, 6.94f, 1.22f), at(r, 6.94f, 1.22f), at(r, 8.08f, 1.22f), at(l, 8.08f, 1.22f),
                  3072 + row * 128, 128);
        };
        board(-half + .22f, -2.53f, light.busLane ? 0 : 2);
        if (post > 8.9f)
            board(2.53f, post - 2.98f, 1);
        for (float x = -half + .4f; x < post - 3.f; x += 1.64f)
            m.quad(at(x, 8.19f, .83f), at(x + 1.25f, 8.19f, .83f), at(x + 1.25f, 8.26f, .83f),
                   at(x, 8.26f, .83f), 0xd1e6df, 1, 1, -8);
        // A low pedestrian repeater facing across the street.
        beam(post, 1.65f, post, 2.73f, .66f, .47f, 0x142832);
        // Two UV units per offset leave one unit for the pictogram.
        float row = 2.f * light.start();
        auto k = m.add(at(post - .34f, 1.8f, 1.06f), 0x505b60, -11, row);
        m.add(at(post - .34f, 1.8f, 1.74f), 0x505b60, -10, row);
        m.add(at(post - .34f, 2.58f, 1.74f), 0x505b60, -10, row + 1);
        m.add(at(post - .34f, 2.58f, 1.06f), 0x505b60, -11, row + 1);
        m.tri(k, k + 1, k + 2);
        m.tri(k, k + 2, k + 3);
    }
}

// The four rebuilt approaches at Gangnam have paired carriageways of
// known width. Keep commuters independent of the conversation roster so
// changing a light never invalidates a conversation or a delivery.
inline void crossingCrowd(std::vector<Sidewalk::Resident>& crowd, const Flow& flow, const Surface& world,
                          Pos eye)
{
    crowd.clear();
    constexpr Pos center{4377, -7605};
    if ((eye - center).length() > 155)
        return;
    for (const auto& light : flow.signals)
    {
        if (!light.busLane || (light.p - center).length() > 32)
            continue;
        auto right = Pos{light.axis.y, -light.axis.x};
        const double lateral = Flow::dot(light.p - center, right);
        if (lateral < 6 || lateral > 10)
            continue;
        double t = std::fmod(flow.elapsed + light.start() + 54., 72.);
        bool reverse = t >= 36.;
        double phase = std::fmod(t, 36.);
        for (int i = 0; i < 4; ++i)
        {
            unsigned id = Sidewalk::hash(light.p) + unsigned(i) * 0x9e3779b9u;
            double direction = ((i % 2 == 0) != reverse) ? 1. : -1.;
            double delay = .23 + .19 * (id % 5);
            double duration = 13.9 - .19 * ((id >> 7) % 6);
            double along = std::clamp((phase - delay) / duration, 0., 1.);
            double span = lateral + light.half + 1.68 + .26 * (i % 3);
            double lane = 2.10 + .86 * i;
            auto& r = crowd.emplace_back();
            r.seed = id;
            r.point = light.p + light.axis * lane + right * ((2. * along - 1.) * span * direction - lateral);
            r.h = world.elevation(r.point);
            r.clock = flow.elapsed + (id % 17);
            double turn = std::clamp((phase - 16. - i * .38) / 1.5, 0., 1.);
            r.yaw = std::atan2(right.x * direction, right.y * direction) +
                    3.14159265 * turn * turn * (3. - 2. * turn);
            r.gait = std::min({1., along * 34., (1. - along) * 34.});
            r.stride = along * span * 2. * 4.17 + id % 11;
            r.glance = .19 * std::sin(r.clock * 1.7);
        }
    }
}
