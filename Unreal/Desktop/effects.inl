struct FXVertex
{
    float x, y, z, u, v, alpha, mode;
};
Program effects{"effects"};
Geometry ribbons;
// Collect foot contacts during the colour pass, after culling. Keep the
// soft footprint separate from the directional shadow map and wet alpha.
struct FootContact
{
    V point, axis;
    double weight;
};
std::vector<FootContact> contacts;
std::vector<FXVertex> particles;
void trails(const Game& g)
{
    const auto& c = g.camera;
    auto quad = [&](V a, V b, V right, double alpha, int mode) {
        for (int i : {0, 1, 2, 0, 2, 3})
        {
            float u = (i == 1 || i == 2) ? 1.f : -1.f, v = i >= 2 ? 1.f : -1.f;
            V p = (i >= 2 ? b : a) + right * u;
            particles.push_back({float(p.x), float(p.y), float(p.z), u, v, float(alpha), float(mode)});
        }
    };
    for (const auto& foot : contacts)
    {
        auto spread = foot.axis * .31;
        quad(foot.point - spread, foot.point + spread, Up.cross(foot.axis) * .18, foot.weight, -1);
    }
    // Project route chevrons into the depth-tested world so buildings occlude them.
    auto& route = g.dispatch.directions;
    if (route.live() && g.sim.driving && !g.hide)
    {
        const auto cue = route.advice(g.sim.velocity, g.stopping());
        for (size_t i = route.at + 1; i < route.path.size(); i++)
        {
            double ahead = route.left - route.remaining[i];
            if (ahead > 126)
                break;
            auto& a = route.path[i - 1];
            auto& b = route.path[i];
            auto d = b.p - a.p;
            double len = d.length();
            if (len < .1)
                continue;
            double spacing = 10.;
            double back = std::fmod(route.remaining[i], spacing);
            back = back < .001 ? 0. : spacing - back;
            for (; back < len; back += spacing)
            {
                double t = 1 - back / len;
                Pos center = a.p + d * t;
                if ((center - g.sim.car).length() < 6.)
                    continue;
                double z = a.height + (b.height - a.height) * t;
                V p = at(center, g.city.world.heightAt(center, z) + .26);
                V front = at(d, b.height - a.height).norm();
                double weight = std::clamp((126. - ahead) / 36., .0, 1.);
                quad(p - front * 1.12, p + front * 1.12, Up.cross(front).norm() * 1.39, weight,
                     cue.slow && ahead - back <= cue.distance + 6 ? 6 : 4);
            }
        }
    }
    if (g.stopping() && route.live() && g.sim.driving && !g.hide && route.left < 140.)
    {
        // A projected stopping area stays on the destination's deck at interchanges.
        double h = route.path.back().height;
        for (int i = 0; i < 56; i++)
        {
            auto onRoad = [&](double angle) {
                auto p = route.destination + forward(angle) * 20.;
                auto z = g.city.world.heightAt(p, h);
                return at(p, (std::abs(z - h) < 1.5 ? z : h) + .21);
            };
            auto a = onRoad(i * .11219974), b = onRoad((i + .85) * .11219974);
            quad(a, b, Up.cross(b - a).norm() * .255, .82, 5);
        }
    }
    for (const auto& m : g.tread.marks)
    {
        double fade = std::clamp((11. - g.time + m.born) / 4., 0., 1.);
        auto d = m.b - c.eye;
        if (d.dot(d) < 190. * 190.)
            quad(m.a, m.b, Up.cross(m.b - m.a).norm() * .138, fade * m.strength, 0);
    }
    for (const auto& p : g.tread.puffs)
    {
        double age = g.time - p.born;
        if (age < 0 || age >= p.life)
            continue;
        auto center = p.initial + p.drift * (1. - std::exp(-age * 1.84)) * .543 +
                      Up * (age * age * (p.spray ? -1.46 : .45));
        double width = p.width + age * (p.spray ? .94 : 1.28);
        V height = c.up * (width * (p.spray ? .75 : 1.));
        quad(center - height, center + height, c.across * width, p.density * (1 - age / p.life),
             p.spray ? 2 : 1);
    }
    const auto& s = g.sim;
    if (s.boosting && s.driving && !g.flying && g.view != 2)
    {
        auto nose = forward(s.yaw);
        for (double side : {-.761, .761})
        {
            Pos tail = s.car - nose * 2.32 + right(s.yaw) * side;
            V p = at(tail, s.map.height(tail, s.carZ) + .307);
            double fire = .22 + .06 * std::sin(g.time * 71.);
            quad(p - c.up * fire, p + c.up * fire, c.across * fire, .82, 3);
        }
    }
    if (particles.empty())
        return;
    if (!ribbons.vao)
    {
        ribbons.start();
        ribbons.attrib(0, 3, 0, sizeof(FXVertex));
        ribbons.attrib(1, 4, 12, sizeof(FXVertex));
    }
    prepare(effects, g);
    BindVertexArray(ribbons.vao);
    BindBuffer(GL_ARRAY_BUFFER, ribbons.buffers[0]);
    BufferData(GL_ARRAY_BUFFER, particles.size() * sizeof(FXVertex), particles.data(), GL_STREAM_DRAW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glDrawArrays(GL_TRIANGLES, 0, int(particles.size()));
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    particles.clear();
}
