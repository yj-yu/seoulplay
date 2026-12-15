// Included inside Metro after Point. The renderers release CPU vertices at
// upload. Keep a compact spatial lookup for the *drawn* pavement, including
// footpaths not present in the vehicle graph. No simulation or save data.
struct Pavement
{
    struct Quad
    {
        Point a, b, c, d;
    };
    static constexpr int span = 24;
    std::vector<Quad> panels;
    std::array<std::vector<unsigned>, span * span> cells;

    static int cell(float v) { return std::clamp(int(v * (span / 500.f)), 0, span - 1); }
    void add(Point a, Point b, Point c, Point d)
    {
        auto k = unsigned(panels.size());
        panels.push_back({a, b, c, d});
        int x0 = cell(std::min({a.x, b.x, c.x, d.x})), x1 = cell(std::max({a.x, b.x, c.x, d.x}));
        int z0 = cell(std::min({a.z, b.z, c.z, d.z})), z1 = cell(std::max({a.z, b.z, c.z, d.z}));
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x)
                cells[z * span + x].push_back(k);
    }

    void support(float x, float z, double floor, double& high) const
    {
        // Barycentric interpolation uses the same diagonal as Mesh::quad.
        // Ignore the deck above the current level when walking below it.
        auto test = [&](Point a, Point b, Point c) {
            float u = x - a.x, v = z - a.z;
            float ax = b.x - a.x, az = b.z - a.z, bx = c.x - a.x, bz = c.z - a.z;
            float det = ax * bz - az * bx;
            if (std::abs(det) < 1.e-7f)
                return;
            float r = (u * bz - v * bx) / det;
            float s = (ax * v - az * u) / det;
            if (r < -.0001f || s < -.0001f || r + s > 1.0001f)
                return;
            double h = a.h + r * (b.h - a.h) + s * (c.h - a.h);
            if (h > high && h < floor + .302)
                high = h;
        };
        for (auto k : cells[cell(z) * span + cell(x)])
        {
            const auto& q = panels[k];
            test(q.a, q.b, q.c);
            test(q.a, q.c, q.d);
        }
    }
};
