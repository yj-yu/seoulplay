// Project soft ambient contacts onto the visible receiver. All geometry
// is relative to the eye, including the sub-centimetre sole elevations.
struct Occluder
{
    float x, y, z, fx, fy, grade, bank, scale, lift, roll, weight;
};
Program contactShader{"pavement_contact"};
Geometry contactBuffer;
std::vector<Occluder> footprints;
// A negative weight denotes the softer body penumbra. Sole pitch is
// relative to the floor, so a flat foot on an incline stays planted.
void markContact(V point, V axis, double forwardSlope, double sideSlope, double scale, double distance,
                 const SeoulCast::Motion::Leg* foot = nullptr)
{
    double amount = std::clamp((44. - distance) / 15., 0., 1.);
    footprints.push_back({float(point.x), float(point.y), float(point.z), float(axis.x), float(axis.y),
                          float(forwardSlope), float(sideSlope), float(scale),
                          foot ? float(foot->clearance) : 0.f, foot ? float(foot->pitch - foot->grade) : 0.f,
                          float(foot ? amount : -amount)});
}

void shadePavement(const Game& g)
{
    if (footprints.empty())
        return;
    if (!contactBuffer.vao)
    {
        contactBuffer.start();
        contactBuffer.attrib(0, 3, 0, sizeof(Occluder));
        contactBuffer.attrib(1, 4, sizeof(float) * 3, sizeof(Occluder));
        contactBuffer.attrib(2, 4, sizeof(float) * 7, sizeof(Occluder));
        for (int i = 0; i < 3; ++i)
            VertexAttribDivisor(i, 1);
    }
    BindVertexArray(contactBuffer.vao);
    BindBuffer(GL_ARRAY_BUFFER, contactBuffer.buffers[0]);
    BufferData(GL_ARRAY_BUFFER, footprints.size() * sizeof(Occluder), footprints.data(), GL_STREAM_DRAW);
    const auto& cam = g.camera;
    prepare(contactShader, g);
    contactShader.set("front", cam.front);
    contactShader.set("across", cam.across * (cam.aspect / cam.scale));
    contactShader.set("up", cam.up * (1. / cam.scale));
    contactShader.set("terrain", 4);
    // There must not be a feedback loop with the depth sampler. Colour is
    // attenuated in linear space, leaving the wet reflection mask untouched.
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
    bind(4, z);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
    DrawArraysInstanced(GL_TRIANGLES, 0, 6, GLsizei(footprints.size()));
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
}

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
    // Change only the reflective film, leaving road lettering, lane paint
    // and the underlying dirt visible as the tread channels drain water.
    auto water = [&](const Tread& rubber) {
        for (const auto& m : rubber.wakes)
        {
            V r = m.a - c.eye;
            if (r.dot(r) > 74. * 74.)
                continue;
            double wet = std::clamp(1. - (g.time - m.born) / Tread::refill, 0., 1.);
            quad(m.a, m.b, Up.cross(m.b - m.a).norm() * (.25 - .068 * wet),
                 m.strength * wet * wet * (3. - 2. * wet), -2);
        }
    };
    bool opposing = g.weather == 2 && g.race.active && g.rival.clock.active && g.rival.clearOf(g.sim);
    if (g.weather == 2)
    {
        water(g.tread);
        if (opposing)
            water(g.opponentTread);
        // Ambient traffic owns short lane segments. Stop at the segment
        // boundary rather than projecting a straight trail across a turn.
        for (const auto& car : g.vehicles())
        {
            if (car.speed < 2.8 || car.path.len < .001)
                continue;
            V r = at(car.p, car.h) - c.eye;
            if (r.dot(r) > 57. * 57.)
                continue;
            const double back = car.bus ? 2.83 : 1.425;
            const double len = std::min(car.along - back, car.speed * 1.18);
            if (len < .1)
                continue;
            V axis = at(car.path.axis, (car.path.h1 - car.path.h0) / car.path.len);
            V side = Up.cross(axis);
            for (double q : {-1., 1.})
            {
                V p = at(car.p, car.h + .044) - axis * back + side * (q * (car.bus ? 1.054 : .91));
                quad(p, p - axis * len, side * (car.bus ? .26 : .187), std::min(1., car.speed * .053), -3);
            }
        }
    }
    const auto worn = GLsizei(particles.size());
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
    auto spray = [&](const Tread& rubber) {
        for (const auto& m : rubber.marks)
        {
            double fade = std::clamp((11. - g.time + m.born) / 4., 0., 1.);
            auto d = m.b - c.eye;
            if (d.dot(d) < 190. * 190.)
                quad(m.a, m.b, Up.cross(m.b - m.a).norm() * .138, fade * m.strength, 0);
        }
        for (const auto& p : rubber.puffs)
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
        if (g.weather != 2)
            return;
        for (const auto& bead : rubber.drops)
        {
            const double age = g.time - bead.born;
            V p = bead.p + bead.drift * age - Up * (4.905 * age * age);
            if (age < 0. || p.z < bead.p.z - .11 || !c.visible(p, .48))
                continue;
            V relative = p - c.eye;
            double range = std::sqrt(relative.dot(relative));
            if (range > 29.)
                continue;
            V trail = (bead.drift - Up * (9.81 * age)) * .0084;
            V cross = c.front.cross(trail).norm();
            double width = std::max(bead.radius, range * .0011);
            double alpha = .66 * bead.radius / width * std::clamp((29. - range) * .13, 0., 1.);
            quad(p - trail, p + trail, cross * width, alpha, 7);
        }
    };
    spray(g.tread);
    if (opposing)
        spray(g.opponentTread);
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
    glDepthMask(GL_FALSE);
    if (worn)
    {
        glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
        glDrawArrays(GL_TRIANGLES, 0, worn);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glDrawArrays(GL_TRIANGLES, worn, int(particles.size()) - worn);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    particles.clear();
}
