// Run through Tests/desktop_test.py with an empty, isolated profile.
#define main TestEntrypoint
#include "../Desktop/main.cpp"
#undef main
#include <cassert>
#include <tuple>
#include <sstream>

// Project the moving umbrella shaft and sliding collar in the same
// camera as the speaker. Measure the clear view across the face back
// in metres at the eye plane, so that the bound is resolution independent.
static void rainFraming(Game& g, Pos point, Pos forward, unsigned key, unsigned seed)
{
    const auto savedWeather = g.weather;
    const auto clock = g.expressionTime;
    const auto camera = g.camera;
    g.weather = 2;
    const double size = Encounters::scale(seed);
    const auto style = SeoulCast::outfitFor(key);
    const auto grip = SeoulCast::Rainwear::grip(style & 1);
    const auto location = at(point, g.city.world.elevation(point));
    const auto place = [&](SeoulCast::Point p) {
        return location + at(forward * p.x + Pos{forward.y, -forward.x} * p.y, p.z) * size;
    };
    for (double elapsed : {0., .32, 1.2, 3.1, 5.8, 10.9})
    {
        g.expressionTime = clock + elapsed;
        const double t = g.expressionTime + key;
        auto walk = SeoulCast::Motion::sample(0, 0, 1.44, 2.85, size, t, style, 0.);
        SeoulCast::Acting::stand(walk, key, t, 1.);
        SeoulCast::Acting::Hands hands;
        auto speech = SeoulCast::Speech::sample(Performance::line(g), elapsed, seed);
        SeoulCast::Acting::tell(walk, hands, key, speech.cue, true);
        const auto body = SeoulCast::pose(walk, true);
        const auto center = SeoulCast::pivots[11] + grip.offset;
        const auto face = place(body[1].apply({.13f, 0.f, 1.61f}));
        for (double aspect : {4. / 3., 16. / 9., 21. / 9.})
        {
            g.aim(aspect);
            const auto& c = g.camera;
            const auto eyes = face - c.eye;
            const double depth = eyes.dot(c.front);
            assert(depth > .3);
            for (float h : {.28f, .35f, .433f, .50f, .57f})
            {
                const auto pole = place(body[11].apply(center + grip.axisZ * h)) - c.eye;
                assert(pole.dot(c.front) > .10);
                double gap =
                    std::abs(pole.dot(c.across) * depth / pole.dot(c.front) - eyes.dot(c.across)) / size;
                assert(gap > .102);
            }
        }
    }
    g.weather = savedWeather;
    g.expressionTime = clock;
    g.camera = camera;
}

// Check projection and collision in metres, across the normal walking
// lens, its shoulder reversal, a narrowing alley and a wall at the back.
static void checkWalkCamera()
{
    struct Lane final : AfterRain::Surface
    {
        double extent = 12., rear = 12.;
        bool clear(Pos p, double radius, bool walls) const override
        {
            assert(walls);
            return p.y + rear > radius && extent - std::abs(p.x) > radius;
        }
        double elevation(Pos) const override { return 23.; }
        bool offRoad(Pos) const override { return true; }
    } street;
    Camera c;
    WalkCamera frame;
    auto line = [&](double t, double ratio = 1.78, double pitch = .16, double lobby = 0., double speed = 0.) {
        frame.frame(c, street, {}, 23., 0., pitch, ratio, lobby, speed, t);
        assert(street.clear({c.eye.x, -c.eye.y}, .25, true));
        assert(c.eye.z >= 23.42 && frame.active);
    };
    for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
        for (double pitch : {.14, .19})
            for (double lobby : {0., 1.})
            {
                frame = {};
                line(0., ratio, pitch, lobby);
                const auto vertical = [&](double z) {
                    auto d = V{0., 0., 23. + z} - c.eye;
                    return d.dot(c.up) * c.scale / d.dot(c.front);
                };
                assert(vertical(0.) > -.88 && vertical(1.82) < .81);
                // The two head centres stay separated even with a third,
                // stationary person only 2.8 m in front of the walker.
                auto x = [&](double distance) {
                    auto d = V{0., -distance, 24.6} - c.eye;
                    return d.dot(c.across) / d.dot(c.front);
                };
                assert(std::abs(x(2.8) - x(0.)) > .12);
            }
    frame = {};
    line(0.);
    street.extent = .61;
    line(.016);
    assert(frame.reach > 2.8 && c.eye.x > .28 && c.eye.x < .36);
    street.rear = .82;
    line(.032);
    assert(frame.close && std::abs(c.eye.y) < .01);
    street.rear = street.extent = 12.;
    double old = frame.reach;
    for (int i = 1; i <= 48; ++i)
    {
        line(.032 + i / 60.);
        assert(frame.reach >= old && frame.reach - old < .35);
        old = frame.reach;
    }
    assert(!frame.close && frame.reach > 2.8 && c.eye.x > .8);
    line(.85, 1.78, -.45, 0., 6.6);
    assert(frame.pace > 0. && frame.pace < .5);
    line(2., 1.78, .85, 0., 6.6);
    assert(frame.pace == 1. && frame.reach > 3.36);
}

// Reproject the moving people at three aspect ratios. Check the actual
// name placements against faces, fixed readouts and every previous label.
static void checkStreetLabels(Game& g, HUD& hud, int id)
{
    Camera camera = g.camera;
    WalkCamera walking = g.follow;
    const auto width = hud.width, height = hud.height;
    assert(hud.vertices.empty());
    for (auto [w, h] : {std::pair{1024, 768}, std::pair{1280, 720}, std::pair{2560, 1080}})
    {
        hud.screen(w, h);
        g.aim(double(w) / h);
        hud.streetStatus(g, id, "맑음");
        auto& labels = hud.tags;
        const size_t protectedAreas = labels.avoid.size();
        hud.foot(g);
        assert(labels.avoid.size() > protectedAreas);
        for (size_t i = protectedAreas; i < labels.avoid.size(); ++i)
        {
            auto r = labels.avoid[i];
            assert(r.left >= 14 && r.right <= hud.width - 14 && r.top >= 16 && r.bottom <= hud.height - 99);
            for (size_t j = 0; j < i; ++j)
                assert(!r.overlaps(labels.avoid[j]));
        }
        for (const auto& v : hud.vertices)
            assert(std::isfinite(v.x) && std::isfinite(v.y));
        hud.vertices.clear();
    }
    hud.width = width;
    hud.height = height;
    g.camera = camera;
    g.follow = walking;
}

static void checkStreetSun()
{
    StreetSun local;
    Camera c;
    c.view({18791.421, -14222.3, 17.3}, {-.4, -.8, -.18}, 1.77, 1.2);
    for (V sun : {V{-.61, -.57, .91}.norm(), V{-.84, -.34, .31}.norm()})
        for (int size : {1536, 3072})
        {
            const V start = c.eye;
            for (int i = 0; i < 51; ++i)
            {
                c.eye = start + c.across * (.0071 * i);
                local.plan(c, sun, size);
                assert(local.size == std::min(size, 2048));
                const double pitch = 2 * StreetSun::Half / local.size;
                for (V v : {local.across, local.up})
                {
                    double cell = local.center.dot(v) / pitch;
                    assert(std::abs(cell - std::round(cell)) < .00001);
                    assert(!local.includes(local.center + v * 19., 2.));
                    assert(local.includes(local.center - v * 17., 2.));
                }
                assert(local.includes(c.eye, 0.) && local.includes(c.eye + sun * 840., 0.));
            }
        }
    // Stable partitioning only changes the draw order. It must retain
    // all of the colour triangles including those in the last marking.
    Mesh m;
    for (int i = 0; i < 4; ++i)
        m.quad({}, {}, {}, {}, 0xdec123 | (i % 2 ? Mesh::Inlay : 0u));
    auto before = m.indices;
    auto end = m.orderCasters();
    assert(end == 12 && m.indices.size() == before.size());
    for (size_t i = 0; i < m.indices.size(); ++i)
    {
        size_t group = i / 6;
        size_t source = (group % 2) * 2 + group / 2;
        assert(m.indices[i] == before[source * 6 + i % 6]);
    }
}

// Sort multiple heads in one submission. Preserve the winding, the
// opaque subsequence and every triangle, including at the far shoulder.
static void checkLocks(Renderer& renderer)
{
    auto& cast = renderer.cast;
    assert(!cast.orderLens().valid());
    cast.viewer = {4263.5, -9132.25, 1.46};
    auto head = Mat::axes({0, 1.125, 0}, {-1.125, 0, 0}, {0, 0, 1.125}, {4264, -9133.5, 1.56});
    auto eye = LockOrder::localEye(head, cast.viewer);
    assert(std::abs(eye.x - 1.25 / 1.125) < .00001 && std::abs(eye.y - .5 / 1.125) < .00001 &&
           std::abs(eye.z + .1 / 1.125) < .00001);
    std::array<bool, SeoulCast::StyleCount> seen{};
    for (auto& actor : cast.art.cast)
    {
        unsigned cut = actor.look.cut;
        if (actor.hair.empty() || seen[cut])
            continue;
        seen[cut] = true;
        SeoulCast::Expression face;
        face.hair = SeoulCast::HairMotion::sample(1.93, actor.look.id, 2., .84, 1.61, 3.7);
        SeoulCast::bindCollar(face, .17, -.43, -.08);
        auto collar = renderer.clothes.collar(cut, 3, SeoulCast::Kit::Pack, actor.look.id);
        cast.queue.push_back({head, actor.look.id, face, false, {}, {}, 1. + cut, collar});
    }
    assert(cast.queue.size() == seen.size());
    cast.orderLens().get();
    size_t first = 0;
    unsigned count = seen.size();
    for (auto& s : cast.queue)
    {
        auto& actor = cast.art.cast[s.id];
        const auto cut = actor.look.cut;
        const auto& style = cast.art.styles[cut];
        assert(s.first == first && s.depth == double(count));
        --count;
        assert(first + style.detail.size() <= cast.locks.indices.size());
        assert(seen[cut]);
        seen[cut] = false;
        auto sorted = cast.locks.indices.data() + first;
        using Tri = std::array<uint16_t, 3>;
        std::vector<Tri> original, output;
        size_t stock = 0;
        bool started = false;
        float previous = 100.f;
        for (size_t i = 0; i < style.detail.size(); i += 3)
        {
            auto tri = sorted + i;
            const auto* t = style.detail.data() + i;
            original.push_back({t[0], t[1], t[2]});
            output.push_back({tri[0], tri[1], tri[2]});
            auto fine = [&](unsigned j) {
                auto uv = style.corners[j];
                return uv.v / 65535.f * 4096.f > 3946 && uv.u / 65535.f * 4096.f < 2065;
            };
            if (!fine(t[0]))
            {
                assert(!fine(t[1]) && !fine(t[2]) && std::equal(t, t + 3, sorted + stock));
                stock += 3;
            }
            else
                assert(fine(t[1]) && fine(t[2]));
            assert(fine(tri[0]) == fine(tri[1]) && fine(tri[0]) == fine(tri[2]));
            if (!fine(tri[0]))
            {
                assert(!started);
                continue;
            }
            started = true;
            float distance = 0;
            for (auto j : output.back())
            {
                auto rest = actor.hair[j].point();
                auto p = s.performance.hair.apply(rest, cut);
                if (s.collar)
                    p = s.collar->slide(s.performance, rest, p);
                auto d = p - eye;
                distance += (d.x * d.x + d.y * d.y + d.z * d.z) / 3.f;
            }
            // A bucket spans 0.5 mm at the pivot (1.20 m away).
            assert(distance <= previous + .00121f);
            previous = distance;
        }
        std::sort(original.begin(), original.end());
        std::sort(output.begin(), output.end());
        assert(started && original == output);
        first += style.detail.size();
    }
    assert(first == cast.locks.indices.size());
    cast.queue.clear();
    std::cout << "Verified lens order and winding for " << first / 3
              << " triangles and eight moving haircuts\n";
}

// Feed the GPU a constant cube, then isolate three different cardinal
// directions. This checks the normalization, handedness and signed
// coefficients without depending on a particular sky or neighbourhood.
static void checkBounce(Renderer& r)
{
    auto& bounce = r.bounce;
    GLuint cube = 0;
    ActiveTexture(GL_TEXTURE0 + 12);
    GLint original = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &original);
    glGenTextures(1, &cube);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    auto read = [&](bool isolated) {
        ActiveTexture(GL_TEXTURE0 + 12);
        for (int face = 0; face < 6; face++)
        {
            std::array<float, 4> c{.40f, .65f, .90f, 1.f};
            if (isolated)
                c = {float(face == 0), float(face == 3), float(face == 4), 1.f};
            std::vector<std::array<float, 4>> tile(24 * 24, c);
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA16F, 24, 24, 0, GL_RGBA, GL_FLOAT,
                         tile.data());
        }
        GenerateMipmap(GL_TEXTURE_CUBE_MAP);
        bounce.project(r.blank, {0., 0., 1.}, 0, .5, r.clouds);
        assert(bounce.active);
        BindFramebuffer(GL_FRAMEBUFFER, bounce.frame);
        std::array<std::array<float, 4>, 9> coefficients{};
        glReadPixels(0, 0, 3, 3, GL_RGBA, GL_FLOAT, coefficients.data());
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        for (auto rgb : coefficients)
        {
            for (auto c : rgb)
                assert(std::isfinite(c));
            assert(std::abs(rgb[3]) < 1.e-5f);
        }
        return coefficients;
    };
    auto flat = read(false);
    auto split = read(true);
    for (int c = 0; c < 3; c++)
    {
        assert(std::abs(flat[0][c] - (.4f + .25f * c)) < .001f);
        assert(std::abs(split[0][c] - 1.f / 6.f) < .001f);
        for (int i = 1; i < 9; i++)
            assert(std::abs(flat[i][c]) < .0001f);
        for (int i = 0; i < 3; i++)
            if (i == c)
                assert(split[1 + i][c] * (c == 1 ? -1 : 1) > .26f);
            else
                assert(std::abs(split[1 + i][c]) < .0001f);
    }
    assert(split[7][0] > .074f && split[7][1] < -.074f && split[8][2] > .046f);
    ActiveTexture(GL_TEXTURE0 + 12);
    glBindTexture(GL_TEXTURE_CUBE_MAP, GLuint(original));
    glDeleteTextures(1, &cube);
    bounce.active = false;
    assert(glGetError() == GL_NO_ERROR);
}

// An off-camera tower east of the origin blocks almost half the sky.
// Adding an artificial street tree lets us distinguish a crown from a slab.
// Count actual driver submissions through a near/far round trip. The
// independent roof card must survive both levels and never be doubled.
static void checkGrove(Renderer& r)
{
    auto generate = reinterpret_cast<PFNGLGENQUERIESPROC>(SDL_GL_GetProcAddress("glGenQueries"));
    auto release = reinterpret_cast<PFNGLDELETEQUERIESPROC>(SDL_GL_GetProcAddress("glDeleteQueries"));
    auto begin = reinterpret_cast<PFNGLBEGINQUERYPROC>(SDL_GL_GetProcAddress("glBeginQuery"));
    auto end = reinterpret_cast<PFNGLENDQUERYPROC>(SDL_GL_GetProcAddress("glEndQuery"));
    auto result = reinterpret_cast<PFNGLGETQUERYOBJECTUIVPROC>(SDL_GL_GetProcAddress("glGetQueryObjectuiv"));
    assert(generate && release && begin && end && result);
    GLuint query = 0;
    generate(1, &query);
    glEnable(GL_RASTERIZER_DISCARD);
    r.depth.use();
    r.depth.set("origin", V{});
    r.depth.set("model", Mat::axes());
    r.depth.set("light", Mat::axes());
    r.depth.set("posed", 0);
    r.depth.set("trees", 10);

    CityStream city;
    auto b = std::make_shared<Block>();
    b->tile = std::make_shared<Tile>();
    b->tile->east = 500.f;
    b->tile->south = -1000.f;
    b->center = {750, -750, 80};
    b->saplings.push_back({{33, 42, 0}, 8.f, .33f, .25f, true});
    b->saplings.back().skyline(b->trees);
    b->trees.quad({28, 0, 0}, {30, 0, 0}, {30, 0, 4}, {28, 0, 4}, 0xffffff);
    city.moveTo({505., 983.});
    city.install({1, -2}, b);
    auto triangles = [&](int layer, bool shadows = false) {
        begin(GL_PRIMITIVES_GENERATED, query);
        b->draw(layer, shadows);
        end(GL_PRIMITIVES_GENERATED);
        GLuint count = 0;
        result(query, GL_QUERY_RESULT, &count);
        return count;
    };
    unsigned cards = 2 * (Arbor::StreetArms + 2) + 2;
    Mesh leaves;
    Arbor::Crown(b->saplings.front(), leaves).grow();
    unsigned nearCount = cards + unsigned(leaves.indices.size() / 3);
    assert(b->detail && b->detail->crowns.size() == 1 && triangles(Count + 1) == nearCount);
    assert(triangles(Count + 1, true) == nearCount);
    // A walk along the tile boundary should neither release a crown
    // at the start of its fade nor duplicate it on the return trip.
    city.moveTo({474., 958.});
    assert(triangles(Count + 1) == nearCount);
    city.moveTo({466., 958.});
    assert(b->detail->crowns.empty() && triangles(Count + 1) == cards);
    city.moveTo({474., 958.});
    assert(triangles(Count + 1) == cards);
    city.moveTo({505., 983.});
    assert(triangles(Count + 1) == nearCount);
    GLuint close = triangles(Solid);
    assert(close > 100 && triangles(Solid, true) == close - 8);
    city.moveTo({117., 740.});
    assert(b->detail);
    city.moveTo({78., 740.});
    assert(!b->detail && triangles(Count + 1) == 6 && triangles(Solid) == 0);
    city.moveTo({117., 740.});
    assert(!b->detail);
    city.moveTo({188., 740.});
    assert(b->detail && b->detail->crowns.empty() && triangles(Count + 1) == cards && triangles(Solid) == close);
    city.moveTo({768., 1420.});
    assert(!b->detail);
    city.moveTo({768., 1230.});
    assert(b->detail);
    release(1, &query);
    glDisable(GL_RASTERIZER_DISCARD);
    assert(glGetError() == GL_NO_ERROR);
}

// Read back the volume used by the street and resident passes.
// The three bricks are direct illumination, incident direction and rebound.
static void checkConcourse(Renderer& r)
{
    auto& field = r.concourse;
    using Map = ConcourseLight;
    ActiveTexture(GL_TEXTURE0 + Map::Unit);
    GLint binding = 0, depth = 0, filter = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_3D, &binding);
    assert(field.volume && GLint(field.volume) == binding);
    glGetTexLevelParameteriv(GL_TEXTURE_3D, 0, GL_TEXTURE_DEPTH, &depth);
    glGetTexParameteriv(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, &filter);
    assert(depth == Map::Depth && filter == GL_LINEAR);
    std::vector<uint8_t> voxels(4 * Map::Width * Map::Length * depth);
    glGetTexImage(GL_TEXTURE_3D, 0, GL_RGBA, GL_UNSIGNED_BYTE, voxels.data());
    ActiveTexture(GL_TEXTURE0 + Map::HairUnit);
    glGetIntegerv(GL_TEXTURE_BINDING_3D, &binding);
    assert(GLint(field.volume) == binding && Map::HairUnit != 4);
    auto read = [&](int x, int y, int z, int slab, int channel) {
        size_t at = x + Map::Width * (y + Map::Length * (z + slab * Map::Height));
        return voxels.at(4 * at + channel);
    };
    // Behind the desk, most light comes from overhead and the sky is occluded.
    assert(read(56, 25, 10, 1, 2) > 180 && read(56, 25, 10, 1, 3) < 38);
    assert(read(56, 25, 10, 0, 0) > read(56, 25, 10, 0, 2));
    assert(read(56, 25, 10, 2, 0) > 22);
    // Across the threshold under the open sky the sign sits to the north.
    assert(read(56, 61, 10, 1, 1) < 92 && read(56, 61, 10, 1, 3) > 135);
    assert(read(56, 61, 10, 0, 0) < read(56, 25, 10, 0, 0));
    // A point behind the closed rear wall stays dark.
    assert(read(56, 6, 10, 0, 0) < 10);
    // Clinic. The spindle sees the overhead diffusers. A receiver
    // inside the cabinet must not take their direct or reflected light.
    auto clinic = [&](int x, int y, int z, int slab, int channel) {
        return read(x, y, z + Map::Height * 3 + slab * Map::ClinicHeight, 0, channel);
    };
    assert(clinic(148, 46, 16, 0, 1) > 70 && clinic(148, 46, 16, 1, 2) > 180);
    assert(clinic(148, 46, 16, 2, 0) > 80 && clinic(148, 46, 16, 1, 3) < 40);
    assert(clinic(149, 46, 9, 0, 0) < 5 && clinic(149, 46, 9, 2, 0) < 12);
    assert(clinic(61, 46, 16, 1, 3) > 130);
    auto tile = std::make_shared<Tile>();
    tile->key = tileOf(ShelterDoor);
    tile->east = tile->key.first * Size;
    tile->south = tile->key.second * Size;
    Surface world;
    field.locate(world, true);
    assert(!field.door.x);
    world.tiles[tile->key] = tile;
    field.locate(world, true);
    assert(field.door.x == ShelterDoor.x && field.door.y == -ShelterDoor.y);
    field.locate(world, false);
    assert(!field.door.x);
    auto lab = std::make_shared<Tile>();
    lab->clinic = true;
    world.tiles[Haeon::block] = lab;
    field.locate(world, true);
    assert(field.clinic.x == Haeon::door.x && field.clinic.y == -Haeon::door.y);
    field.locate(world, false);
    assert(!field.clinic.x);
    for (auto* program : {&r.city, &r.scene, &r.cast.program, &r.clothes.cloth})
        assert(program->loc("concourseDoor") >= 0 && program->loc("concourse") >= 0 &&
               program->loc("clinicOrigin") >= 0);
    assert(glGetError() == GL_NO_ERROR);
}

// Drive the shipping contact shader with known receiver elevations.
// Keep coordinates far from the origin to exercise the camera-relative path.
static void checkPavement(Session& app)
{
    auto& r = app.renderer;
    auto& cam = app.game.camera;
    const Camera saved = cam;
    cam.view({12987.4, -15508.1, 62.3}, {0., -.0001, -1.}, 1., 4.);
    for (int quality = 0; quality < 2; ++quality)
    {
        r.highQuality = quality != 0;
        r.sizeScene(192, 192);
        int n = r.w;
        assert(n == (quality ? 384 : 192));
        glViewport(0, 0, n, n);
        BindFramebuffer(GL_FRAMEBUFFER, r.frame);
        std::vector<float> heights(size_t(n * n));
        auto show = [&](double grade, double bank, double height, double pitch, double lift,
                        bool body = false) {
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x)
                {
                    V ray = cam.front + cam.across * (((x + .5) / n * 2. - 1.) / cam.scale) +
                            cam.up * (((y + .5) / n * 2. - 1.) / cam.scale);
                    double z = (2. - height) / (grade * ray.x + bank * ray.y - ray.z);
                    heights[y * n + x] = float((4400. - .18 * 4400. / z) / 4399.82);
                }
            bind(4, r.z);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, n, n, GL_DEPTH_COMPONENT, GL_FLOAT, heights.data());
            glClearColor(1.f, .5f, .25f, .875f);
            glClear(GL_COLOR_BUFFER_BIT);
            r.footprints.clear();
            SeoulCast::Motion::Leg leg{};
            leg.grade = std::atan(grade);
            leg.bank = std::atan(bank);
            leg.pitch = pitch + leg.grade;
            leg.clearance = lift;
            r.markContact({0., 0., -2.}, {1., 0., 0.}, grade, bank, 1., 2., body ? nullptr : &leg);
            r.shadePavement(app.game);
            assert(CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
            auto atSole = [&](double dx) {
                float out[4]{};
                glReadPixels(int((dx + .5) * n), n / 2, 1, 1, GL_RGBA, GL_FLOAT, out);
                assert(out[0] >= 0 && out[0] <= 1 && out[3] == .875f);
                return out[0];
            };
            return std::array<float, 3>{atSole(-.027), atSole(.129), atSole(.38)};
        };
        auto flat = show(0., 0., 0., 0., 0.);
        auto ramp = show(.216, -.14, 0., 0., 0.);
        auto heel = show(.216, -.14, 0., .25, 0.);
        auto toe = show(-.21, .13, 0., -.31, 0.);
        auto rising = show(.1, .08, 0., .03, .24);
        auto body = show(.1, .08, 0., 0., 0., true);
        for (int i = 0; i < 2; ++i)
        {
            assert(flat[i] < .24 && std::abs(flat[i] - ramp[i]) < .025);
            assert(rising[i] > .94);
        }
        assert(heel[0] + .39 < heel[1] && toe[1] + .39 < toe[0]);
        assert(body[2] > .66 && body[2] < .94);
        for (bool shape : {true, false})
            for (double step : {-.32, .083})
                for (float channel : show(.08, .04, step, 0., 0., shape))
                    assert(channel == 1.);
        assert(glGetError() == GL_NO_ERROR);
    }
    glClearColor(0, 0, 0, 0);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    cam = saved;
    r.highQuality = false;
    r.footprints.clear();
}

// A queued audio callback may straddle a frame, a pause, or a meal choice.
static void checkKitchenAudio()
{
    Supper meal;
    KitchenAudio dining, split;
    std::vector<float> buffer(96000), other(buffer.size());
    auto silent = [](const auto& samples) {
        return std::all_of(samples.begin(), samples.end(), [](float s) { return s == 0; });
    };
    dining.render(meal, false, false, buffer.data(), 48000);
    assert(silent(buffer));
    meal.page = Supper::Welcome;
    dining.render(meal, true, false, buffer.data(), 48000);
    for (int offset = 0; offset < 48000; offset += 701)
        split.render(meal, true, false, other.data() + 2 * offset, std::min(701, 48000 - offset));
    assert(buffer == other && !silent(buffer));
    auto energy = [](const auto& samples) {
        double power = 0, side = 0;
        for (size_t i = 0; i < samples.size(); i += 2)
        {
            float l = samples[i], r = samples[i + 1];
            assert(std::abs(l) < .45 && std::abs(r) < .45);
            power += l * l + r * r;
            side += (l - r) * (l - r);
        }
        assert(side > power * .04 && power > 1.);
        return power;
    };
    KitchenAudio dry;
    std::fill(other.begin(), other.end(), 0.f);
    dry.render(meal, false, false, other.data(), 48000);
    assert(energy(buffer) > energy(other));
    meal.cook();
    for (int step = 1; step <= 3; ++step)
    {
        for (int j = 0; j < 120 && meal.cursor() < meal.center(); ++j)
            meal.tick(1. / 60.);
        meal.cook();
        assert(meal.step == step);
        auto bed = dining;
        bed.stage = step;
        std::fill(buffer.begin(), buffer.end(), 0.f);
        std::fill(other.begin(), other.end(), 0.f);
        dining.render(meal, false, false, buffer.data(), 48000);
        bed.render(meal, false, false, other.data(), 48000);
        assert(energy(buffer) > energy(other));
        meal.tick(.02);
    }
    std::fill(buffer.begin(), buffer.end(), 0.f);
    dining.render(meal, true, true, buffer.data(), 48000);
    assert(silent(buffer));
    meal.page = Supper::Closed;
    dining.render(meal, true, false, buffer.data(), 48000);
    assert(silent(buffer));
}

static void checkStreetSky(Renderer& r)
{
    CityStream city;
    auto block = std::make_shared<Block>();
    block->center = {0., 0., 0.};
    block->tile = std::make_shared<Tile>();
    auto& m = block->tile->meshes;
    m[Ground].quad({-220, -220, 23}, {220, -220, 23}, {220, 220, 23}, {-220, 220, 23}, 0xffffff);
    m[Office].quad({4, -156, 64}, {156, -156, 64}, {156, 156, 64}, {4, 156, 64}, 0xffffff);
    block->trees.quad({-36, 0, 23}, {-28, 0, 23}, {-28, 0, 31}, {-36, 0, 31}, 0xffffff);
    city.install({0, 0}, block);
    auto& sky = r.streetSky;
    auto sample = [&](int x, int z) {
        std::array<float, 4> out{};
        BindFramebuffer(GL_FRAMEBUFFER, sky.light);
        const int i = int((x - sky.center.x) / StreetSky::Pitch);
        glReadPixels(StreetSky::Size / 2 + i, StreetSky::Size / 2 + z * StreetSky::Size, 1, 1, GL_RGBA,
                     GL_FLOAT, out.data());
        return out;
    };
    auto read = [&](double x, double y = 0.) {
        sky.read(city, {x, y, 24.6}, r.blank, r.maxTexture);
        assert(sky.active);
        sky.restore();
    };
    sky.read(city, {0., 0., 24.6}, r.blank, 128);
    assert(!sky.active);
    read(0.);
    const auto west = sample(-74, 1), tree = sample(-32, 1), foot = sample(0, 0), head = sample(0, 1);
    assert(west[0] > .91 && west[3] == 23.f);
    assert(tree[0] > .32 && tree[0] < .64);
    assert(head[0] > .44 && head[0] < .71 && head[0] >= foot[0]);
    assert(head[1] < -.19 && std::abs(head[2]) < .052 && head[3] == 23.f);
    // Cross both axes, including negative directions. Compare every
    // texel with the same scene baked from scratch at the new origin.
    auto all = [&] {
        std::vector<float> pixels(StreetSky::Size * StreetSky::Size * 8);
        BindFramebuffer(GL_FRAMEBUFFER, sky.light);
        glReadPixels(0, 0, StreetSky::Size, 2 * StreetSky::Size, GL_RGBA, GL_FLOAT, pixels.data());
        return pixels;
    };
    read(11.);
    assert(sky.center.x == 0.);
    read(14.);
    assert(sky.center.x == 20. && sample(0, 1) == head);
    for (auto [x, y] : {std::pair{-14., 22.}, std::pair{-14., -4.}, std::pair{17., -21.}})
    {
        read(x, y);
        auto rolled = all();
        sky.included.clear();
        read(x, y);
        assert(rolled == all());
    }
    // Use an isolated depth texture. Other tests exercise the renderer's
    // first allocation and fallback to native resolution.
    constexpr int width = 512, height = 288;
    GLint before;
    ActiveTexture(GL_TEXTURE0 + RainField::Unit);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &before);
    const std::vector<float> clear(width * height, 1.f);
    const GLuint depth = texture(RainField::Unit, width, height, GL_DEPTH_COMPONENT32F, clear.data());
    bind(RainField::Unit, GLuint(before));
    RainField shower;
    auto rainPixels = [&](double x, double z, bool mapped) {
        Camera view;
        view.view({x, 0., z}, {0., 1., 0.}, 16. / 9., 1.77);
        if (mapped)
            sky.read(city, view.eye, r.blank, r.maxTexture);
        glViewport(0, 0, width, height);
        shower.draw(view, r.blank, depth, width, height, .72, 0., V{}, false, sky);
        sky.restore();
        std::vector<uint8_t> pixels(width * height);
        glReadPixels(0, 0, width, height, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        shower.restore();
        assert(glGetError() == GL_NO_ERROR);
        return std::count_if(pixels.begin(), pixels.end(), [](uint8_t red) { return red > 1; });
    };
    assert(rainPixels(65., 24., false) > 100);
    assert(rainPixels(65., 24., true) == 0);
    assert(rainPixels(65., 102., true) > 100);
    assert(rainPixels(-80., 24., true) > 100);
    assert(rainPixels(65., 24., false) > 100);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteTextures(1, &depth);
    city.resident.clear();
    read(17., -21.);
    assert(sample(0, 0)[0] == 1.f && sample(0, 1)[1] == 0.f);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    assert(glGetError() == GL_NO_ERROR);
}

// Use metre-scale world points just inside the metro bounds. A splash
// survives subsequent camera motion, with no repeats or off-screen catch-up.
static void checkFootfalls()
{
    Puddles drops;
    V axis{1., 0., 0.}, p{12100.32, -13014.66, 9.};
    auto plant = [&](double t, double angle, V point, double amount = 1.) {
        drops.begin(t, true);
        for (int side : {0, 1})
            drops.step(123, side, point, axis, angle, amount, 0.);
        drops.collect(p);
    };
    plant(2.5, -.17, p);
    assert(drops.count == 0);
    plant(2.55, .17, p);
    assert(drops.count == 1 && std::abs(drops.inputs[0].v[12] - .025) < .00001);
    plant(2.55, .17, p);
    plant(2.60, .54, p + axis * .03);
    assert(drops.count == 1 && drops.inputs[0].v[0] == 0);
    drops.collect(p - axis);
    assert(drops.count == 1 && drops.inputs[0].v[0] == 1);
    plant(2.93, 3., p);
    plant(2.98, 3.34, p);
    assert(drops.count == 2);
    plant(3.25, 6.2, p);
    plant(3.30, 6.5, p + axis * 2);
    assert(drops.count == 1);
    plant(3.71, -.2, p);
    plant(3.76, .21, p, 0.);
    assert(drops.count == 0);
    plant(3.99, -.08, p);
    plant(4.04, .24, p);
    assert(drops.count == 1);
    drops.begin(4.05, false);
    drops.collect(p);
    assert(drops.count == 0);
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    checkKitchenAudio();
    checkFootfalls();
    checkStreetSun();
    checkWalkCamera();
    fs::path root(argv[1]);
    SDL_SetMainReady();
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window* win = SDL_CreateWindow("QA", 0, 0, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(win);
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    assert(ctx);
    initGL();
    {
        Session app(win, 1536);
        checkGrove(app.renderer);
        checkPavement(app);
        checkConcourse(app.renderer);
        checkStreetSky(app.renderer);
        checkBounce(app.renderer);
        checkLocks(app.renderer);
        app.sound.open();
        assert(app.sound.device);
        app.sound.mix(app.game, 0);
        auto& g = app.game;
        auto press = [&](SDL_Keycode key) {
            SDL_Event e{};
            e.type = SDL_KEYDOWN;
            e.key.keysym.sym = key;
            assert(SDL_PushEvent(&e) == 1);
            app.events();
        };
        auto bound = [](int unit) {
            GLint slot = 0, id = 0;
            glGetIntegerv(GL_ACTIVE_TEXTURE, &slot);
            ActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
            ActiveTexture(slot);
            return id;
        };
        const GLint atlas = bound(StreetSun::Unit), phone = bound(StreetSky::Unit);
        const GLint prints = bound(StreetBounce::Unit);
        assert(atlas && phone && atlas != phone && prints);
        auto snap = [&](std::string name) {
            app.display();
            assert(!app.renderer.streetSun.active && bound(StreetSun::Unit) == atlas);
            assert(!app.renderer.streetSky.active && bound(StreetSky::Unit) == phone);
            assert(bound(StreetBounce::Unit) == prints);
            assert(glGetError() == 0);
            std::vector<char> px(1280 * 720 * 3);
            glReadPixels(0, 0, 1280, 720, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            std::ofstream f(root / (name + ".ppm"), std::ios::binary);
            f << "P6\n1280 720\n255\n";
            for (int i = 719; i >= 0; --i)
                f.write(px.data() + i * 3840, 3840);
        };
        g.read();
        // Use a separate profile. Quality follows the PC across restarts, while recording
        // a replay and toggling the lens never have to rewrite a character or a photo.
        {
            auto original = g.save;
            g.save = root / "quality" / "records.txt";
            fs::create_directories(g.save.parent_path());
            std::ofstream(g.save) << "resident";
            const auto settings = g.save.parent_path() / "graphics.txt";
            auto& view = app.renderer;
            app.loadGraphics();
            assert(view.highQuality && !fs::exists(settings));
            press(SDLK_F7);
            assert(!view.highQuality && app.qualitySaved);
            view.highQuality = true;
            app.loadGraphics();
            assert(!view.highQuality);
            app.capturing = true;
            press(SDLK_F7);
            assert(view.highQuality && !app.qualityNotice);
            app.capturing = false;
            app.loadGraphics();
            assert(!view.highQuality);
            press(SDLK_F7);
            assert(view.highQuality && app.qualitySaved);
            view.highQuality = false;
            app.loadGraphics();
            assert(view.highQuality);
            for (const auto* invalid : {"fxaa", "fxaa\nextra", "0", ""})
            {
                std::ofstream(settings, std::ios::binary) << invalid;
                view.highQuality = false;
                app.loadGraphics();
                assert(view.highQuality);
            }
            g.save /= "invalid";
            press(SDLK_F7);
            assert(!view.highQuality && !app.qualitySaved);
            g.save = original;
            std::ifstream saved(root / "quality" / "records.txt");
            std::string name;
            assert(std::getline(saved, name) && name == "resident" && saved.eof());
            app.qualityNotice = 0;

            const int maxTexture = view.maxTexture;
            view.maxTexture = 8192;
            assert(view.supportsHigh(2560, 1440) && !view.supportsHigh(3840, 2160));
            assert(!view.supportsHigh(4097, 800) && !view.supportsHigh(300, -1));
            view.maxTexture = maxTexture;
            const auto limit = view.sampleLimit;
            // Simulate one driver rejecting the 4x target despite a sufficient texture limit.
            static const auto realCheck = CheckFramebufferStatus;
            CheckFramebufferStatus = [](GLenum) -> GLenum {
                CheckFramebufferStatus = realCheck;
                return GL_FRAMEBUFFER_UNSUPPORTED;
            };
            view.highQuality = true;
            view.sizeScene(256, 144);
            assert(CheckFramebufferStatus == realCheck && !view.supersampled && view.w == 256 && view.h == 144);
            assert(!view.supportsHigh(256, 144) && view.supportsHigh(128, 72));
            view.sizeScene(128, 72);
            assert(view.supersampled && view.w == 256 && view.h == 144);
            view.highQuality = false;
            view.sampleLimit = limit;
            BindFramebuffer(GL_FRAMEBUFFER, 0);
            assert(glGetError() == GL_NO_ERROR);
        }
        g.travel(3);
        // Two full light cycles. All commuters wait for their own green,
        // reach the opposite pavement, then come back without teleporting.
        {
            Flow lights;
            lights.signals = g.flow.signals;
            std::vector<Sidewalk::Resident> crowd;
            std::vector<Pos> previous, initial;
            for (int step = 0; step <= 720; ++step)
            {
                lights.elapsed = step * .1;
                crossingCrowd(crowd, lights, g.city.world, g.sim.player());
                assert(crowd.size() == 16);
                for (size_t i = 0; i < crowd.size(); ++i)
                {
                    auto p = crowd[i].point;
                    if (!step)
                    {
                        previous.push_back(p);
                        initial.push_back(p);
                    }
                    double d = (previous[i] - p).length();
                    assert(d < .34 && std::isfinite(crowd[i].h));
                    if (d > .0001)
                    {
                        auto axis = (p - previous[i]) * (1. / d);
                        bool eastWest = std::abs(axis.y) > std::abs(axis.x);
                        double phase = std::fmod(lights.elapsed + Signal::startFor(eastWest, 0), 36.);
                        assert(phase >= 18 && phase < 33);
                    }
                    if (step == 360)
                        assert((p - initial[i]).length() > 30);
                    if (step == 720)
                        assert((p - initial[i]).length() < .01);
                    previous[i] = p;
                }
            }
        }
        assert(g.save == root / "SeoulPlay" / "SeoulPlay" / "records.txt");
        for (int a : {1, 2})
            for (int b : {1, 2})
            {
                Echo story;
                assert(story.choose(a) && story.pending() && !story.choose(b));
                story.arrive();
                assert(story.choose(b) && !story.choose(a));
                Echo saved;
                saved.restore(story.state);
                assert(saved.state == 5 + 2 * (a - 1) + b - 1 && !saved.page().left);
            }
        press(SDLK_b);
        press(SDLK_TAB);
        assert(g.board && g.echo.open);
        snap("echo");
        press(SDLK_1);
        assert(g.echo.pending());
        press(SDLK_ESCAPE);
        assert(g.board && !g.echo.open);
        press(SDLK_b);
        g.city.radius = 2;
        press(SDLK_g);
        snap("pit");
        press(SDLK_RIGHT);
        press(SDLK_RETURN);
        assert(g.touch.notice > 0 && g.paint == 0);
        press(SDLK_ESCAPE);
        assert(!g.paused);
        press(SDLK_t);
        press(SDLK_t);
        press(SDLK_t);
        assert(g.weather == 3);
        press(SDLK_F1);
        assert(g.race.active && g.flow.cars.empty());
        for (int f = 0; f < 3600 && g.race.active; f++)
        {
            Pos d = g.race.goal().p - g.sim.car;
            const double turn =
                std::clamp(std::remainder(std::atan2(d.x, d.y) - g.sim.yaw, 6.2831853) * 3., -1., 1.);
            g.tick({1., turn, g.look, f >= 232 && f < 344, false}, 0, 1. / 60);
            assert(g.flash == 0);
            if (f == 295)
                snap("nitro");
            if (g.race.pulse > .83 && g.race.passed == 2)
                snap("gate");
        }
        std::cout << "HAN race " << g.race.elapsed << "s, " << g.prize << " KRW, " << g.race.perfect
                  << " perfect\n";
        assert(g.race.finished && g.prize == 40000 && g.race.perfect > 0 && !g.rival.ahead(g.race, g.sim));
        snap("victory");
        assert(g.echo.state == 3);
        press(SDLK_b);
        press(SDLK_TAB);
        press(SDLK_2);
        assert(g.echo.state == 6);
        press(SDLK_b);
        press(SDLK_g);
        snap("funds");
        auto mouse = [&](Phone::Act a, int id) {
            auto& hits = g.touch.hits;
            auto b = std::find_if(hits.begin(), hits.end(),
                                  [&](auto& item) { return item.key == Phone::Button{a, id}; });
            assert(b != hits.end());
            auto at = b->area.middle() * g.touch.scale;
            SDL_Event e{};
            e.type = SDL_MOUSEBUTTONDOWN;
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = at.x;
            e.button.y = at.y;
            SDL_PushEvent(&e);
            app.events();
        };
        mouse(Phone::Act::Paint, 2);
        mouse(Phone::Act::Buy, 0);
        assert(g.paint == 2 && g.dispatch.balance == 15000 && !g.paused);
        press(SDLK_F1);
        assert(!g.ghost.previous.empty());
        press(SDLK_r);
        press(SDLK_m);
        assert(g.map);
        press(SDLK_ESCAPE);
        press(SDLK_ESCAPE);
        assert(g.paused);
        snap("keys");
        press(SDLK_ESCAPE);
        press(SDLK_k);
        assert(g.dispatch.active);
        press(SDLK_k);
        press(SDLK_v);
        assert(g.flying);
        press(SDLK_v);
        assert(!g.flying);
        press(SDLK_m);
        SDL_Event pin{};
        pin.type = SDL_MOUSEBUTTONDOWN;
        pin.button.button = SDL_BUTTON_RIGHT;
        pin.button.x = 640;
        pin.button.y = 360;
        SDL_PushEvent(&pin);
        app.events();
        assert(!g.map && g.dispatch.directions.live());
        press(SDLK_m);
        press(SDLK_BACKSPACE);
        assert(!g.dispatch.directions.live());
        press(SDLK_m);
        auto origin = g.sim.car;
        press(SDLK_b);
        assert(g.board && g.preview.live());
        snap("board");
        press(SDLK_RETURN);
        assert(g.dispatch.inbound() && (origin - g.sim.car).length() == 0);
        auto originalGoal = g.dispatch.directions.destination;
        press(SDLK_m);
        press(SDLK_RIGHT);
        press(SDLK_RETURN);
        press(SDLK_BACKSPACE);
        assert(g.map && g.dispatch.inbound() &&
               (g.dispatch.directions.destination - originalGoal).length() < .01);
        press(SDLK_ESCAPE);
        assert(!g.dispatch.scanning() && g.dispatch.time == 0);
        snap("route");
        {
            auto& nav = g.dispatch.directions;
            auto original = nav;
            float samples[128]{};
            Audio chime;
            nav.bend = 1.57;
            nav.wrongWay = false;
            nav.untilTurn = 35;
            chime.ambience(g, samples, 64);
            assert(chime.cuePan > 0);
            auto level = chime.signal;
            nav.untilTurn -= 2;
            nav.left -= 2;
            chime.ambience(g, samples, 64);
            assert(chime.signal < level);
            nav.bend = -1.57;
            nav.untilTurn = 42;
            chime.ambience(g, samples, 64);
            assert(chime.cuePan < 0);
            nav = original;
        }
        press(SDLK_b);
        press(SDLK_SPACE);
        assert(g.dispatch.story && g.site == 16 && !g.dispatch.inbound());
        snap("story");
        for (int i = 0; i < 2; i++)
        {
            g.sim.car = g.dispatch.marker();
            g.sim.carZ = g.sim.map.height(g.sim.car);
            g.dispatch.update(g.sim, .1);
        }
        g.sim.driving = false;
        // The test jumps roughly a kilometre past two scans.
        // Fill the destination tiles as a normal drive would.
        g.city.prime(g.dispatch.job().door);
        g.sim.walker = g.dispatch.job().door;
        g.sim.walkerZ = g.sim.map.height(g.sim.walker);
        assert(g.dispatch.ready(g.sim) && g.nearbySource() == 16);
        press(SDLK_e);
        assert(g.source.site == 16 && g.paused && !g.board);
        assert((Testimony::point(16, g.dispatch) - g.sim.walker).length() < .001);
        press(SDLK_ESCAPE);
        assert(g.dispatch.book.done == 0 && g.dispatch.ready(g.sim));
        press(SDLK_f);
        assert(g.board && g.dispatch.book.done == 1);
        Game restored;
        restored.read();
        assert(restored.echo.state == 6);
        assert(restored.paint == 2 && restored.weather == 3 && restored.garage.medals == 17 &&
               restored.dispatch.balance == 40000 && restored.dispatch.book.done == 1);
        press(SDLK_ESCAPE);
        g.travel(3);
        assert(g.street.people.size() >= 10);
        press(SDLK_f);
        assert(!g.sim.driving);
        const auto& npc = g.street.people.front();
        g.sim.walker = npc.point + AfterRain::forward(npc.yaw) * 1.9;
        g.sim.walkerZ = npc.h;
        assert(g.contact());
        press(SDLK_e);
        assert(g.paused && g.request.phase == Request::Offer);
        snap("request");
        press(SDLK_ESCAPE);
        assert(!g.paused && !g.request.active());
        press(SDLK_e);
        press(SDLK_RETURN);
        assert(!g.paused && g.request.active() && g.dispatch.directions.live());
        g.tick({}, 0, .05);
        assert(g.request.left == g.request.budget);
        g.sim.walker = g.sim.car + AfterRain::right(g.sim.yaw) * 1.9;
        g.sim.walkerZ = g.sim.carZ;
        press(SDLK_f);
        assert(g.sim.driving);
        g.tick({}, 0, .05);
        assert(g.request.phase == Request::Running && g.request.left < g.request.budget);
        auto late = g.request;
        auto job = g.dispatch;
        late.advance(g.roads, g.sim, job, late.left + .1, false);
        assert(late.phase == Request::Late && !job.directions.live() && job.balance == 40000);
        int cash = g.request.pay;
        auto last = g.dispatch.directions.path.back();
        g.city.prime(last.p);
        g.sim.car = last.p;
        g.sim.carZ = last.height;
        g.sim.velocity = 8.;
        g.tick({}, 0, .01);
        assert(g.request.active());
        g.sim.velocity = 0;
        g.tick({}, 0, .01);
        g.tick({}, 0, .01);
        assert(g.request.phase == Request::Complete && g.dispatch.balance == 45000 + cash && g.helped == 1);
        restored.read();
        assert(restored.helped == 1 && restored.dispatch.balance == g.dispatch.balance);
        assert(restored.receipts == Game::evidence(g.request.kind));
        for (int kind : {Request::courier, Request::technician})
        {
            g.travel(3);
            auto it = std::find_if(g.street.people.begin(), g.street.people.end(),
                                   [&](auto& r) { return Request::identity(r.seed) == kind; });
            assert(it != g.street.people.end());
            g.sim.driving = false;
            g.sim.walker = it->point + AfterRain::forward(it->yaw) * .6;
            g.sim.walkerZ = it->h;
            press(SDLK_e);
            assert(g.request.phase == Request::Offer && g.request.kind == kind);
            press(SDLK_RETURN);
            g.sim.driving = true;
            g.tick({}, 0, .05);
            auto destination = g.dispatch.directions.path.back();
            g.city.prime(destination.p);
            g.sim.car = destination.p;
            g.sim.carZ = destination.height;
            g.tick({}, 0, .05);
            g.tick({}, 0, .05);
            assert(g.request.phase == Request::Complete);
        }
        assert(g.receipts == 3 && !g.linked());
        press(SDLK_F5);
        assert(g.race.id == Neon::id && g.weather == 3 && g.race.active);
        assert(g.race.gridLights() == 1);
        press(SDLK_t);
        assert(g.weather == 0 && g.race.gridLights() == 1);
        for (int step = 0; step < 3; ++step)
            press(SDLK_t);
        assert(g.weather == 3);
        const auto before = g.dispatch.balance;
        for (int f = 0; g.race.active && f < 60 * 140; ++f)
        {
            auto d = g.race.goal().p - g.sim.car;
            double e = std::remainder(std::atan2(d.x, d.y) - g.sim.yaw, 6.2831853);
            double speed = g.race.limit();
            double gas = g.sim.velocity < speed ? 1. : g.sim.velocity > speed + 2. ? -1. : 0.;
            g.tick({gas, std::clamp(e * 2., -1., 1.), g.look}, 0, 1. / 60);
            if (f == 90)
                assert(g.race.gridLights() == 2);
            if (f == 210)
                assert(g.race.gridLights() == 4);
            if (f == 480)
            {
                assert(!g.race.gridLights());
                snap("skyline");
            }
        }
        std::cout << "Skyline " << g.race.passed << " gates in " << g.race.elapsed << "s, rival "
                  << g.rival.clock.passed << std::endl;
        assert(g.race.finished && g.race.passed == 100 && g.dispatch.balance >= before + 15000);
        restored.read();
        assert(restored.linked() && restored.helped == 3 && restored.dispatch.book.done == 1 &&
               restored.garage.medals == g.garage.medals);
        assert(std::abs(restored.race.best[Neon::id] - g.race.elapsed) < .001);
        press(SDLK_F5);
        assert(!g.ghost.previous.empty());
        press(SDLK_r);
        assert(!g.race.active && tileOf(g.sim.car) != Neon::key);
        // A new attempt must not overwrite either the official time or the ghost.
        press(SDLK_z);
        assert(!g.replay.busy());
        for (int id = 0; id < TotalEvents; ++id)
        {
            press(SDLK_F1 + id);
            assert(g.race.id == id && g.replay.used == 0 && g.replay.frames.empty());
            press(SDLK_z);
            assert(!g.race.assisted);
            for (int i = 0; i < 390; ++i)
                g.tick({1., 0., g.look, i > 230}, 0., 1. / 60);
            assert(g.replay.available(g.race));
            auto restore = g.replay.frames.front();
            auto stamp = g.race.elapsed;
            press(SDLK_z);
            g.tick({}, 0, .1);
            assert(g.race.elapsed < stamp && g.replay.playing && g.race.assisted);
            if (id == 0)
                snap("rewind");
            press(SDLK_ESCAPE);
            double paused = g.race.elapsed;
            g.tick({}, 0, .1);
            assert(g.race.elapsed == paused);
            press(SDLK_ESCAPE);
            for (int i = 0; i < 200 && g.replay.busy(); ++i)
                g.tick({}, 0, 1. / 60);
            assert(!g.replay.busy() && g.replay.used == 1);
            assert(g.race.elapsed == restore.player.elapsed && g.race.passed == restore.player.passed);
            assert(g.sim.energy == restore.car.energy && g.sim.velocity == restore.car.velocity);
            assert((g.sim.car - restore.car.car).length() < 1.e-6);
            assert(g.rival.times == restore.opponent.times &&
                   g.rival.clock.elapsed == restore.opponent.clock.elapsed);
            assert(g.ghost.lap.empty() || g.ghost.lap.back().time <= g.race.elapsed);
        }
        auto official = g.race.best[Neon::id];
        assert(official > 0 && !g.ghost.previous.empty());
        auto original = bytes(g.ghost.path.string());
        // Exercise a second rewind on a virtual Xbox-style controller.
        assert(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0);
        int virtualId = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                                  SDL_CONTROLLER_BUTTON_MAX, 0);
        assert(virtualId >= 0);
        app.pad.pad = SDL_GameControllerOpen(virtualId);
        assert(app.pad.pad);
        auto button = [&](int which = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
            SDL_Event e{};
            e.type = SDL_CONTROLLERBUTTONDOWN;
            e.cbutton.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
            e.cbutton.button = which;
            assert(SDL_PushEvent(&e) == 1);
            app.events();
        };
        for (int i = 0; i < 100; i++)
            g.tick({1.}, 0, 1. / 60);
        button();
        g.tick({}, 0, .1);
        button();
        assert(!g.replay.playing && g.replay.ready > 0 && g.replay.used == 2);
        for (int i = 0; i < 70; ++i)
            g.tick({1.}, 0, 1. / 60);
        press(SDLK_z);
        assert(!g.replay.busy());
        for (int i = 0; g.race.active && i < 60 * 140; ++i)
        {
            auto d = g.race.goal().p - g.sim.car;
            double e = std::remainder(std::atan2(d.x, d.y) - g.sim.yaw, 6.2831853);
            double speed = g.race.limit();
            double gas = g.sim.velocity < speed ? 1. : g.sim.velocity > speed + 2. ? -1. : 0.;
            g.tick({gas, std::clamp(e * 2., -1., 1.), g.look}, 0, 1. / 60);
        }
        assert(g.race.finished && g.race.assisted && !g.race.record && g.race.best[Neon::id] == official);
        assert(original == bytes(g.ghost.path.string()));
        Phone::Garage separate;
        Dispatch payout;
        assert(g.race.elapsed <= g.race.route().gold);
        assert(separate.award(g.race, payout) == 15000 && separate.medals == 256);
        assert(separate.award(g.race, payout) == 0);
        press(SDLK_F5);
        assert(!g.race.assisted && !g.replay.used);
        press(SDLK_r);
        assert(!g.journal.collected);
        auto startCash = g.dispatch.balance;
        button(SDL_CONTROLLER_BUTTON_BACK);
        assert(g.map);
        int previous = g.hover;
        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        assert(g.hover != previous && g.districtRoute.live());
        button(SDL_CONTROLLER_BUTTON_X);
        assert(!g.map && g.journal.target == g.hover);
        button(SDL_CONTROLLER_BUTTON_BACK);
        button(SDL_CONTROLLER_BUTTON_Y);
        assert(g.journal.target < 0 && !g.dispatch.directions.live());
        button(SDL_CONTROLLER_BUTTON_B);
        assert(!g.map);
        press(SDLK_m);
        snap("district");
        SDL_Event click{};
        click.type = SDL_MOUSEBUTTONDOWN;
        click.button.button = SDL_BUTTON_LEFT;
        click.button.x = 100;
        click.button.y = 220;
        assert(SDL_PushEvent(&click) == 1);
        app.events();
        assert(g.map && g.hover == DistrictStart && g.districtRoute.live());
        const auto carOrigin = g.sim.car;
        g.sim.car = DistrictJournal::stop(g.hover);
        press(SDLK_RETURN);
        assert(g.map && !g.dispatch.directions.live());
        g.sim.car = carOrigin;
        click.button.x = 1150;
        click.button.y = 590;
        assert(SDL_PushEvent(&click) == 1);
        app.events();
        assert(!g.map && g.journal.target == DistrictStart);
        press(SDLK_m);
        press(SDLK_SPACE);
        assert(!g.map && !g.journal.collected && g.journal.target < 0);
        g.travel(3);
        for (int id = DistrictStart; id < SiteCount; ++id)
        {
            press(SDLK_m);
            if (id != DistrictStart)
                press(SDLK_RIGHT);
            assert(g.hover == id && g.districtRoute.live());
            auto dest = g.districtRoute.path.back();
            press(SDLK_RETURN);
            assert(!g.map && g.journal.target == id);
            g.city.prime(dest.p);
            g.sim.car = dest.p;
            g.sim.carZ = dest.height;
            g.sim.velocity = 8;
            g.tick({}, 0, .01);
            assert(g.journal.target == id && !g.journal.owns(id));
            g.sim.velocity = 0;
            g.tick({}, 0, .01);
            assert(g.journal.owns(id) && g.journal.notice > 0 && g.journal.target < 0);
            if (id == 16)
                snap("voice");
            if (id == DistrictStart)
            {
                press(SDLK_m);
                press(SDLK_RETURN);
                g.tick({}, 0, .01);
                assert(g.dispatch.balance == startCash + 3000 && g.journal.target < 0);
            }
            g.travel(3);
        }
        restored.read();
        assert(restored.journal.total() == 25 && restored.dispatch.balance == startCash + 100000);
        // Alpha 10 ended at the private inbox state. Load it without resetting other progress.
        std::ifstream modern(g.save);
        std::string data((std::istreambuf_iterator<char>(modern)), {});
        modern.close();
        auto alpha12 = data.substr(0, data.rfind('\n', data.size() - 2));
        auto alpha11 = alpha12.substr(0, alpha12.rfind(' '));
        std::ofstream(g.save) << alpha11 << "\n";
        restored.shelter.accepted = true;
        restored.read();
        assert(!restored.shelter.save() && restored.journal.total() == 25);
        std::ofstream(g.save) << alpha11.substr(0, alpha11.rfind(' ')) << "\n";
        restored.read();
        assert(!restored.journal.total() && restored.echo.state == g.echo.state &&
               restored.dispatch.balance == g.dispatch.balance);
        g.write();
        std::cout
            << "Verified 25 district routes, stopping, first rewards, collection save and virtual controller"
            << std::endl;
        // Play the complete quest by walking, with the car parked at the original spawn.
        press(SDLK_4);
        assert(g.localWalk() && g.neighbour() == Shelter::Host);
        const auto parked = g.sim.car;
        const auto startingBalance = g.dispatch.balance;
        auto walkTo = [&](double x, double y) {
            const Pos goal = Shelter::door + Pos{x, y};
            for (int i = 0; i < 900; ++i)
            {
                auto dir = goal - g.sim.walker;
                if (dir.length() < .1)
                    return;
                g.look = std::atan2(dir.x, dir.y);
                g.tick({1., 0., g.look, true}, 0, 1. / 60);
            }
            auto pos = g.sim.walker - Shelter::door;
            std::cerr << "Blocked at " << pos.x << ", " << pos.y << " toward " << x << ", " << y << '\n';
            assert(false);
        };
        press(SDLK_e);
        assert(g.shelter.open() && g.paused);
        button(SDL_CONTROLLER_BUTTON_B);
        assert(!g.shelter.accepted && !g.paused);
        button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        button(SDL_CONTROLLER_BUTTON_A);
        assert(g.shelter.accepted && !g.paused);
        snap("plaza");
        walkTo(-8, -4);
        walkTo(-21, 10);
        press(SDLK_e);
        assert(g.shelter.speaker == Shelter::Robot);
        snap("maru");
        press(SDLK_RETURN);
        restored.read();
        assert(restored.shelter.heard(Shelter::Robot) && !restored.shelter.ready());
        walkTo(12, 10);
        button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(g.shelter.speaker == Shelter::Guest);
        button(SDL_CONTROLLER_BUTTON_A);
        assert(g.shelter.ready());
        walkTo(8, -3);
        walkTo(0, -2);
        press(SDLK_e);
        assert(g.shelter.choice());
        press(SDLK_3);
        assert(g.shelter.choice() && !g.shelter.ending);
        for (int branch : {1, 2})
        {
            Shelter route = g.shelter;
            assert(!route.respond(branch) && route.ending == branch);
            route.speaker = branch == 1 ? Shelter::Robot : Shelter::Guest;
            assert(route.respond(1) == 12000 && route.reported);
            Shelter resumed;
            resumed.restore(route.save());
            assert(resumed.reported && resumed.ending == branch);
            resumed.speaker = route.follow();
            assert(!resumed.respond(1));
        }
        press(SDLK_ESCAPE);
        walkTo(0, 3.8);
        press(SDLK_e);
        assert(g.shelter.speaker == Shelter::Book);
        snap("ledger");
        press(SDLK_RETURN);
        press(SDLK_ESCAPE);
        snap("notes");
        press(SDLK_ESCAPE);
        walkTo(0, -2);
        press(SDLK_e);
        assert(g.shelter.choice() && g.shelter.extra());
        snap("choice");
        button(SDL_CONTROLLER_BUTTON_Y);
        restored.read();
        assert(restored.shelter.ending == 3 && !restored.shelter.reported);
        walkTo(0, 1.65);
        press(SDLK_e);
        assert(g.shelter.speaker == Shelter::Guest);
        snap("guest");
        press(SDLK_RETURN);
        press(SDLK_e);
        press(SDLK_RETURN);
        restored.read();
        assert(restored.shelter.reported && restored.dispatch.balance == startingBalance + 12000);
        assert(g.localWalk() && (g.sim.car - parked).length() < .01);
        std::cout << "Verified walking quest, three outcomes, save and one-time payment\n";
        // An Alpha 12 profile has shelter choices but no interviews. The district
        // recordings earned above must not count as answers or pay a second time.
        std::ifstream saved12(g.save);
        std::string full((std::istreambuf_iterator<char>(saved12)), {});
        saved12.close();
        std::ofstream(g.save) << full.substr(0, full.rfind('\n', full.size() - 2) + 1);
        g.visits.met = DistrictJournal::mask;
        g.read();
        assert(!g.visits.count() && g.shelter.ending == 3 && g.shelter.reported);
        auto oldBalance = g.dispatch.balance;
        press(SDLK_m);
        snap("walkMap");
        click.button.x = 1150;
        click.button.y = 590;
        assert(SDL_PushEvent(&click) == 1);
        app.events();
        assert(!g.map && !g.sim.driving && g.nearbyResident() == g.hover);
        auto approach = [&](int id) {
            assert(!g.map && g.walkingFree() && g.nearbyResident() == id && !g.canSpeak(id));
            auto parkedCar = g.sim.car;
            for (int step = 0; step < 300 && !g.canSpeak(id); ++step)
            {
                auto surface = g.city.world.floorAt(g.sim.walker);
                assert(!surface.road && !surface.water);
                g.tick({1., 0., g.look, true}, 0, 1. / 60);
            }
            if (!g.canSpeak(id))
                std::cerr << "Unreachable resident " << id << std::endl;
            assert(g.canSpeak(id) && !g.sim.driving && (g.sim.car - parkedCar).length() < .01);
            button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            assert(g.visits.speaker == id && g.paused);
        };
        approach(g.hover);
        button(SDL_CONTROLLER_BUTTON_X);
        assert(g.visits.answer(g.hover) == 2 && g.dispatch.balance == oldBalance);
        button(SDL_CONTROLLER_BUTTON_A);
        assert(!g.visits.open() && !g.paused);
        // A fresh collection on foot, alternating keyboard and virtual controller.
        g.journal = {};
        g.visits = {};
        g.echo.restore(1);
        for (int id = DistrictStart; id < SiteCount; ++id)
        {
            button(SDL_CONTROLLER_BUTTON_BACK);
            while (g.hover != id)
                button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            if (id % 2)
                press(SDLK_SPACE);
            else
                button(SDL_CONTROLLER_BUTTON_A);
            assert(!g.journal.owns(id) && !g.visits.answer(id));
            if (id == 16)
                snap("districtWalk");
            // The same person is on duty at the hand-off and can be
            // approached independently from a fresh pedestrian arrival.
            const auto before = g.dispatch.book;
            const auto funds = g.dispatch.balance;
            const auto start = g.sim.walker;
            const auto angle = g.look;
            auto point = SeoulCast::FieldContact::mark(id);
            auto dir = SeoulCast::FieldContact::facing(id);
            auto face = SeoulCast::FieldContact::at(id);
            g.look = std::atan2(-dir.x, -dir.y);
            // Measure the horizontal space between the two head envelopes
            // at the other person's eye plane, including the last approach
            // step before the interview camera takes over.
            for (double distance : {1.57, 2.18, 3.45})
                for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
                {
                    Camera c;
                    WalkCamera follow;
                    auto p = point + dir * distance;
                    const double height = g.city.world.elevation(p);
                    follow.frame(c, g.city.world, p, height, g.look, .14, ratio, 0., 2.42, 0.);
                    auto a = at(p, height + 1.6) - c.eye;
                    auto b = at(point, g.city.world.elevation(point) + 1.6) - c.eye;
                    auto x = [&](V delta) { return delta.dot(c.across) / delta.dot(c.front); };
                    const double depth = b.dot(c.front);
                    double gap = std::abs(x(a) - x(b)) * depth - .134 - .142 * depth / a.dot(c.front);
                    assert(!follow.close && depth > 3. && gap > .035);
                    assert(std::abs(b.dot(c.up) * c.scale / depth) < .65);
                }
            for (int i = 0; i < 210 && g.nearbySource() != id; ++i)
                g.tick({1., 0., g.look, true}, 0., 1. / 60.);
            if (g.nearbySource() != id)
                std::cerr << "Unreachable witness " << id << ", " << (point - g.sim.walker).length() << " m\n";
            assert(g.nearbySource() == id);
            checkStreetLabels(g,app.hud,id);
            if (id % 2)
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            else
                press(SDLK_e);
            assert(g.source.site == id && g.paused);
            auto& script = Testimony::at(id);
            assert(Testimony::step(id) >= 0 && leads[Testimony::step(id)].site == id);
            auto spoken = Performance::line(g);
            assert(spoken[0] == script.first && spoken[1] == script.second);
            assert(SeoulCast::Speech::sample(spoken, .4, face.seed()).duration > 1.);
            g.tick({}, 0., .43);
            assert(g.interviewAge >= .43);
            for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
            {
                g.aim(ratio);
                auto top = at(point, g.city.world.elevation(point) + 1.62 * Encounters::scale(face.seed()));
                auto ray = top - g.camera.eye;
                auto depth = ray.dot(g.camera.front);
                assert(depth > 1.2 && depth < 2.5);
                assert(std::abs(ray.dot(g.camera.across) * g.camera.scale / (depth * ratio)) < .4);
                assert(std::abs(ray.dot(g.camera.up) * g.camera.scale / depth) < .58);
            }
            if (face.person != SeoulCast::Robot)
            {
                auto away = g.sim.walker - point;
                away = away.length() > .1 ? away * (1. / away.length()) : SeoulCast::FieldContact::facing(id);
                rainFraming(g, point, away, face.person, face.seed());
            }
            if (id == 16 || id == 31)
                snap(id == 16 ? "mira" : "freight");
            auto initial = Performance::direction(g);
            auto covered = initial;
            for (int i = 0; i < 2; ++i)
            {
                const int chapter = Testimony::step(id) / 5;
                g.dispatch.book.restore((chapter + 1) * 5, chapter + 1, i << chapter);
                auto coda = Performance::line(g);
                assert(coda[0] == spoken[0]);
                assert(coda[1] == (i ? script.published : script.protectedSource));
                assert(coda[1] != script.second);
                const auto beat = Performance::direction(g);
                assert(beat.first == initial.first);
                if (i && id != 31)
                    assert(beat.second != covered.second);
                covered = beat;
            }
            g.dispatch.book = before;
            if (id % 2)
                button(id % 4 == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_B);
            else
                press(SDLK_ESCAPE);
            assert(!g.source.open() && !g.paused && g.dispatch.balance == funds);
            assert(!g.journal.owns(id) && !g.visits.answer(id));
            g.startWalk(start, angle);
            approach(id);
            assert(g.visits.choosing());
            press(SDLK_ESCAPE);
            assert(!g.visits.open() && !g.journal.owns(id));
            press(SDLK_e);
            assert(g.visits.choosing());
            auto heard = Performance::line(g);
            assert(heard[0] == DistrictJournal::entry(id).line1 && heard[1] == DistrictJournal::entry(id).line2 &&
                   heard[2] == Encounters::story(id).question);
            assert(SeoulCast::Speech::sample(heard, 0., Encounters::seed(id)).duration > 3.15);
            rainFraming(g, g.welcome.point(id), Welcome::axis(id), id, Encounters::seed(id));
            // Keep every resident inside the speaking area as the lens
            // moves, including the tallest hair and hard-hat silhouettes.
            for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
            {
                const double savedTime = g.expressionTime;
                for (double moment : {0., 2.4, 8.6})
                {
                    g.expressionTime = savedTime + moment;
                    g.aim(ratio);
                    auto point = g.welcome.point(id);
                    auto height = g.city.world.elevation(point);
                    for (double h : {1.54, 1.62, 1.815})
                    {
                        auto delta = at(point, height + Encounters::scale(Encounters::seed(id)) * h)
                                     - g.camera.eye;
                        auto depth = delta.dot(g.camera.front);
                        assert(depth > .8 && depth < 2.5);
                        auto x = delta.dot(g.camera.across) * g.camera.scale / (depth * ratio);
                        auto y = delta.dot(g.camera.up) * g.camera.scale / depth;
                        assert(std::abs(x) < .36 && y > -.16 && y < .965);
                    }
                }
                g.expressionTime = savedTime;
            }
            if (id == 16)
            {
                // A silent frame must not expose the corners of the teeth.
                // Test the enamel channel on a real open vowel in the same line.
                const auto age = g.interviewAge;
                const auto speaker = Encounters::seed(id);
                assert(SeoulCast::Speech::sample(heard, age, speaker).jaw == 0.f);
                snap("resident");
                auto& r = app.renderer;
                BindFramebuffer(GL_FRAMEBUFFER, r.frame);
                {
                    std::vector<float> frame(size_t(r.w) * r.h * 4);
                    glReadPixels(0, 0, r.w, r.h, GL_RGBA, GL_FLOAT, frame.data());
                    assert(glGetError() == GL_NO_ERROR);
                    for (size_t k = 3; k < frame.size(); k += 4)
                        assert(frame[k] <= 2.001f);
                }
                BindFramebuffer(GL_FRAMEBUFFER, 0);
                for (int frame = 1; frame <= 240; ++frame)
                {
                    const double t = frame / 60.;
                    if (SeoulCast::Speech::sample(heard, t, speaker).jaw > .58f)
                    {
                        g.interviewAge = t;
                        break;
                    }
                }
                assert(g.interviewAge > age);
                snap("resident-vowel");
                g.interviewAge = age;
                // A constant UV on a narrow seam must not poison a whole
                // block of pixels when the defocused mip chain is made.
                auto& local = r.subjectLight;
                assert(local.frame && local.tile && local.count == (g.weather < 2 ? 2 : 1));
                BindFramebuffer(GL_FRAMEBUFFER, local.frame);
                std::vector<float> depthMap(size_t(local.tile) * local.tile);
                for (int layer = 0; layer < local.count; ++layer)
                {
                    glReadPixels(layer * local.tile, 0, local.tile, local.tile, GL_DEPTH_COMPONENT,
                                 GL_FLOAT, depthMap.data());
                    assert(glGetError() == GL_NO_ERROR);
                    size_t filled = 0;
                    for (auto d : depthMap)
                    {
                        assert(d >= 0 && d <= 1);
                        filled += d < 1;
                    }
                    assert(filled > depthMap.size() / 100 && filled < depthMap.size());
                }
                const auto& aperture = r.aperture;
                assert(aperture.ready && aperture.film[0] && aperture.film[1]);
                std::vector<float> coverage(size_t(aperture.width) * aperture.height);
                for (auto [target, width, height, layer] :
                     {std::tuple{r.frame, r.w, r.h, 0},
                      std::tuple{aperture.frame, aperture.width, aperture.height, 0},
                      std::tuple{aperture.frame, aperture.width, aperture.height, 1}})
                {
                    assert(target && width && height);
                    BindFramebuffer(GL_FRAMEBUFFER, target);
                    std::vector<float> light(size_t(width) * height * 4);
                    glReadBuffer(GL_COLOR_ATTACHMENT0 + layer);
                    glReadPixels(0, 0, width, height, GL_RGBA, GL_FLOAT, light.data());
                    glReadBuffer(GL_COLOR_ATTACHMENT0);
                    assert(glGetError() == GL_NO_ERROR);
                    for (auto value : light)
                        assert(std::isfinite(value));
                    if (target == r.frame)
                    {
                        // Skin and enamel have independent diffusion kernels. Neither
                        // may bleed into the scene or into the other's alpha interval.
                        size_t skin = 0, enamel = 0;
                        for (size_t k = 3; k < light.size(); k += 4)
                        {
                            if (light[k] > 2.001f)
                            {
                                assert(light[k] >= 2.249f && light[k] <= 3.001f);
                                ++enamel;
                            }
                            else
                                skin += light[k] > 1.01f;
                        }
                        assert(enamel > 0 && enamel * 12 < skin);
                        assert(skin > light.size() / 4000 && skin < light.size() / 12);
                    }
                    else
                    {
                        // Each depth sample can contribute to both blur layers,
                        // but their combined coverage cannot exceed a full pixel.
                        for (size_t k = 0; k < coverage.size(); ++k)
                        {
                            float weight = light[4 * k + 3];
                            coverage[k] += weight;
                            assert(weight >= 0 && coverage[k] <= 1.001f);
                        }
                    }
                }
                const auto& edges = r.edges;
                assert(edges.active && edges.target && edges.width > 0 && edges.height > 0);
                int ex = std::min(edges.width, r.w - edges.x);
                int ey = std::min(edges.height, r.h - edges.y);
                assert(ex > 0 && ey > 0);
                std::vector<float> behind(size_t(ex) * ey);
                std::vector<float> tips(behind.size() * 4);
                BindFramebuffer(GL_FRAMEBUFFER, r.frame);
                glReadPixels(edges.x, edges.y, ex, ey, GL_DEPTH_COMPONENT, GL_FLOAT, behind.data());
                BindFramebuffer(GL_FRAMEBUFFER, edges.target);
                glReadPixels(0, 0, ex, ey, GL_RGBA, GL_FLOAT, tips.data());
                assert(glGetError() == GL_NO_ERROR);
                size_t wisps = 0, overBackground = 0;
                for (size_t i = 0; i < behind.size(); ++i)
                {
                    auto alpha = tips[i * 4 + 3];
                    assert(alpha >= 0 && alpha <= 1.001f);
                    for (int c = 0; c < 3; ++c)
                    {
                        float channel = tips[i * 4 + c];
                        assert(std::isfinite(channel));
                        if (alpha == 0.f)
                            assert(channel == 0.f);
                    }
                    if (alpha > .018f && alpha < .96f)
                    {
                        ++wisps;
                        const double depth = .18 * 4400. / (4400. - behind[i] * 4399.82);
                        overBackground += depth > 3.25;
                    }
                }
                assert(wisps > 200 && overBackground > 10);
                // Simulate a completely obstructed view *after* the people
                // have been drawn. No tip may survive the solid depth or a
                // previous crop. Restore the clear value for subsequent shots.
                BindFramebuffer(GL_FRAMEBUFFER, r.frame);
                glClearDepth(0.);
                glClear(GL_DEPTH_BUFFER_BIT);
                glClearDepth(1.);
                r.resolvePortrait(g.camera, r.streetSun.atlas != 0);
                glReadPixels(0, 0, ex, ey, GL_RGBA, GL_FLOAT, tips.data());
                r.edges.restore();
                assert(glGetError() == GL_NO_ERROR);
                assert(std::all_of(tips.begin(), tips.end(), [](float v) { return v == 0.f; }));
                std::cout << "Lens coverage " << wisps << " transparent samples, " << overBackground
                          << " over background, none through an occluder\n";
                BindFramebuffer(GL_FRAMEBUFFER, 0);
                // Rain has its own resolve, but must retain the opaque
                // depth and keep falling while conversation pauses the city.
                auto previousWeather = g.weather;
                g.weather = 2;
                auto readRain = [&]() {
                    assert(r.showers.target && r.showers.signal && r.showers.count > 0);
                    BindFramebuffer(GL_FRAMEBUFFER, r.showers.target);
                    std::vector<uint8_t> drops(size_t(r.w) * r.h);
                    glReadPixels(0, 0, r.w, r.h, GL_RED, GL_UNSIGNED_BYTE, drops.data());
                    BindFramebuffer(GL_FRAMEBUFFER, 0);
                    assert(glGetError() == GL_NO_ERROR);
                    auto lit = std::count_if(drops.begin(), drops.end(), [](uint8_t q) { return q > 2; });
                    assert(lit > 90 && lit < int(drops.size() / 4));
                    return drops;
                };
                snap("under-cover");
                auto start = readRain();
                const auto clock = g.expressionTime;
                g.tick({}, 0, .05);
                assert(g.visits.choosing() && g.expressionTime > clock);
                snap("falling");
                assert(readRain() != start);
                g.weather = previousWeather;
            }
            if (id % 2)
                press(SDLK_1);
            else
                button(SDL_CONTROLLER_BUTTON_X);
            assert(!g.visits.choosing() && g.visits.open() && g.journal.owns(id));
            auto reply = Performance::line(g);
            assert(g.interviewAge == 0. && reply[0] == Encounters::story(id).response[g.visits.answer(id) - 1]);
            assert(reply[1].empty() && reply[2].empty());
            if (id == 16)
                snap("reflection");
            assert(g.visits.answer(id) == (id % 2 ? 1 : 2));
            press(SDLK_RETURN);
            assert(!g.paused && g.visits.count() == id - DistrictStart + 1);
            press(SDLK_e);
            assert(g.visits.open() && !g.visits.choosing());
            press(SDLK_2);
            assert(g.visits.answer(id) == (id % 2 ? 1 : 2));
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.visits.open());
            if (id == 16)
            {
                press(SDLK_ESCAPE);
                snap("interviewNotes");
                press(SDLK_ESCAPE);
            }
        }
        restored.read();
        assert(restored.visits.count() == 25 && restored.visits.second == g.visits.second);
        assert(restored.shelter.reported && restored.echo.state == 3 && restored.journal.total() == 25);
        assert(restored.dispatch.balance == oldBalance + 100000);
        std::cout << "Verified 25 witness interviews, both codas, 25 approaches, resident choices, revisits "
                     "and shared rewards\n";
        // Alpha 13 stops after the interview bits. Preserve its selected photo.
        std::ifstream saved13(g.save);
        std::string alpha13((std::istreambuf_iterator<char>(saved13)), {});
        saved13.close();
        auto alpha22 = alpha13.substr(0, alpha13.rfind(' '));
        auto alpha21 = alpha22.substr(0, alpha22.rfind(' '));
        auto alpha20 = alpha21.substr(0, alpha21.rfind(' '));
        alpha20.resize(alpha20.rfind(' '));
        auto alpha19 = alpha20.substr(0, alpha20.rfind(' '));
        alpha19.resize(alpha19.rfind(' '));
        auto alpha16 = alpha19.substr(0, alpha19.rfind(' '));
        auto alpha15 = alpha16.substr(0, alpha16.rfind(' '));
        auto alpha14 = alpha15.substr(0, alpha15.rfind(' '));
        alpha13 = alpha14.substr(0, alpha14.rfind(' '));
        auto walkStudio = [&](Pos point) {
            for (int step = 0; step < 650; ++step)
            {
                Pos d = point - g.sim.walker;
                if (d.length() < .10)
                    return;
                g.look = std::atan2(d.x, d.y);
                g.tick({1., 0., g.look, true}, 0, 1. / 60);
            }
            std::cerr << "Studio path blocked at " << g.sim.walker.x << " " << g.sim.walker.y << "\n";
            assert(false);
        };
        constexpr int district = Studio::district;
        const auto photographer = Encounters::spot(district).resident;
        for (int photo : {2, 1})
            for (int option : {1, 2})
            {
                std::ofstream(g.save) << alpha13 << "\n";
                g.read();
                assert(!g.studio.stage && g.visits.answer(district) == 2 && g.shelter.reported);
                if (photo == 1)
                    g.visits.second &= ~DistrictJournal::bit(district);
                auto balance = g.dispatch.balance;
                g.fastTravel(district);
                approach(district);
                press(SDLK_RETURN);
                auto carBefore = g.sim.car;
                walkStudio(Studio::door + Pos{6.5, 0});
                g.look = -1.57079632679;
                if (photo == 1 && option == 1)
                    snap("studio");
                walkStudio(Studio::door);
                walkStudio(Studio::door + Pos{-2.95, 0});
                assert(g.atTable());
                press(SDLK_e);
                assert(g.studio.page == Studio::Align && g.paused);
                press(SDLK_RETURN);
                assert(g.studio.hint && !g.studio.stage);
                press(SDLK_ESCAPE);
                assert(!g.paused && !g.studio.stage);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                if (option == 1)
                    snap(photo == 1 ? "restoration" : "film");
                for (int col = 1; col <= 3; ++col)
                {
                    assert(g.studio.selected == col);
                    int steps = g.studio.offset[col];
                    for (int n = 0; n < std::abs(steps); ++n)
                    {
                        if (photo == 1)
                            press(steps > 0 ? SDLK_UP : SDLK_DOWN);
                        else
                            button(steps > 0 ? SDL_CONTROLLER_BUTTON_DPAD_UP : SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                    }
                    if (photo == 1)
                        press(SDLK_RIGHT);
                    else
                        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                }
                assert(g.studio.matches() == 3);
                if (photo == 1)
                    press(SDLK_RETURN);
                else
                    button(SDL_CONTROLLER_BUTTON_A);
                assert(!g.paused && !g.studio.open() && !g.atTable());
                restored.read();
                assert(restored.studio.stage == 1 && restored.visits.answer(district) == photo &&
                       restored.dispatch.balance == balance);
                assert(!g.sim.driving && (g.sim.car - carBefore).length() < .01);
                walkStudio(Studio::door);
                walkStudio(photographer + Pos{-2.35, 0});
                press(SDLK_e);
                assert(g.studio.page == Studio::Offer);
                if (photo == 2 && option == 1)
                    snap("offer");
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!g.paused && g.studio.stage == 1);
                press(SDLK_e);
                if (option == 1)
                    press(SDLK_1);
                else
                    button(SDL_CONTROLLER_BUTTON_X);
                const auto fee = option == 1 ? 18000 : 12000;
                assert(g.studio.page == Studio::Result && g.dispatch.balance == balance + fee);
                if (photo == 1 && option == 1)
                    snap("fee");
                press(SDLK_RETURN);
                assert(!g.paused);
                if (photo == 1)
                    snap(option == 1 ? "publicPrint" : "privatePrint");
                g.fastTravel(district);
                g.read();
                assert(g.studio.stage == option + 1 && g.visits.answer(district) == photo);
                walkStudio(photographer + Pos{0, 2.4});
                press(SDLK_e);
                assert(g.studio.page == Studio::Result);
                press(SDLK_1);
                press(SDLK_RETURN);
                assert(!g.paused && g.dispatch.balance == balance + fee && g.studio.stage == option + 1);
            }
        std::cout << "Verified photo shop access, strip alignment, deferred decision, all four outcomes and "
                     "Alpha 13 restore\n";
        g.onFoot();
        std::ofstream(g.save) << alpha14 << "\n";
        g.workshop.owned = 15;
        g.read();
        auto& w = g.workshop;
        assert(w.save() == 1 && g.visits.count() == 25);
        g.visits = {};
        w.restore(63, g.visits);
        assert(w.save() == 1); // Recordings alone do not unlock clothes.
        g.journal = {};
        g.studio = {};
        g.dispatch.balance = 0;
        press(SDLK_i);
        assert(w.open && g.paused);
        press(SDLK_DOWN);
        snap("locked");
        press(SDLK_RETURN);
        assert(!w.confirm && !w.quick());
        press(SDLK_m);
        assert(g.map && !w.open && g.hover == Workshop::hiker);
        press(SDLK_SPACE);
        approach(Workshop::hiker);
        press(SDLK_1);
        press(SDLK_RETURN);
        button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        button(SDL_CONTROLLER_BUTTON_A);
        assert(w.confirm && !w.quick() && g.dispatch.balance == 3000);
        button(SDL_CONTROLLER_BUTTON_B);
        assert(w.open && !w.confirm && g.dispatch.balance == 3000);
        button(SDL_CONTROLLER_BUTTON_A);
        button(SDL_CONTROLLER_BUTTON_A);
        button(SDL_CONTROLLER_BUTTON_B);
        restored.read();
        assert(!w.open && !g.paused && restored.workshop.quick() && restored.dispatch.balance == 0);
        g.onFoot();
        g.tick({1., 0., g.look, true}, 0, 1. / 60);
        assert(std::abs(g.sim.walkSpeed - 7.92) < .001);
        press(SDLK_i);
        press(SDLK_UP);
        press(SDLK_RETURN);
        press(SDLK_ESCAPE);
        g.tick({1., 0., g.look, true}, 0, 1. / 60);
        assert(std::abs(g.sim.walkSpeed - 6.6) < .001 && !g.guideList()[0]);
        press(SDLK_i);
        press(SDLK_DOWN);
        press(SDLK_RETURN);
        assert(w.quick() && g.dispatch.balance == 0);
        press(SDLK_DOWN);
        button(SDL_CONTROLLER_BUTTON_Y);
        assert(g.map && g.hover == Workshop::porter);
        button(SDL_CONTROLLER_BUTTON_A);
        approach(Workshop::porter);
        press(SDLK_2);
        press(SDLK_RETURN);
        press(SDLK_i);
        press(SDLK_DOWN);
        g.dispatch.balance = 2999;
        press(SDLK_RETURN);
        assert(!w.confirm && !w.guide());
        g.dispatch.balance = 3000;
        press(SDLK_RETURN);
        press(SDLK_RETURN);
        press(SDLK_ESCAPE);
        assert(g.dispatch.balance == 0 && w.guide() && !w.quick());
        g.onFoot();
        auto contacts = g.guideList();
        assert(contacts[0]);
        for (size_t i = 0; i < contacts.size() && contacts[i]; ++i)
        {
            assert((contacts[i]->point - g.sim.walker).length() < 45.);
            for (size_t j = 0; j < i; ++j)
                assert(Request::identity(contacts[j]->seed) != Request::identity(contacts[i]->seed));
        }
        snap("guide");
        g.hover = Workshop::porter - 1;
        press(SDLK_m);
        button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        assert(g.map && g.hover == Workshop::porter + 1);
        press(SDLK_TAB);
        assert(g.hover == Workshop::porter + 2);
        press(SDLK_ESCAPE);
        for (int id : {Workshop::cutter, Workshop::mender, DistrictStart})
        {
            press(SDLK_i);
            press(SDLK_DOWN);
            assert(w.nextContact(g.visits) == id);
            press(SDLK_m);
            press(SDLK_SPACE);
            approach(id);
            press(SDLK_2);
            press(SDLK_RETURN);
        }
        press(SDLK_i);
        press(SDLK_DOWN);
        assert(g.visits.count() == 5 && w.nextContact(g.visits) < 0);
        snap("quilt");
        press(SDLK_RIGHT);
        snap("turn");
        press(SDLK_RETURN);
        press(SDLK_RETURN);
        press(SDLK_RETURN);
        press(SDLK_ESCAPE);
        restored.read();
        assert(restored.workshop.owned == 15 && restored.workshop.quick() && restored.workshop.guide() &&
               restored.dispatch.balance == 3000 && restored.visits.answer(Workshop::mender) == 2);
        g.travel(3);
        press(SDLK_i);
        assert(!w.open && g.sim.driving && !g.guideList()[0]);
        std::cout << "Verified workshop unlocks, fitting, payment, on-foot perks and Alpha 14 restore\n";
        // Import the previous profile with all interviews, before any shows.
        auto& gig = g.gig;
        auto musicLevel = [&] {
            Audio mix;
            std::vector<float> samples(4800);
            mix.music(g, samples.data(), 2400, 0);
            double power = 0;
            for (float v : samples)
            {
                assert(std::isfinite(v) && std::abs(v) < .97);
                power += v * v;
            }
            return power;
        };
        for (int song : {1, 2})
            for (int licence : {1, 2})
            {
                std::ofstream(g.save) << alpha15 << "\n";
                g.read();
                assert(gig.save() == 0 && g.visits.count() == 25);
                gig.restore(32 + 9, song);
                assert(!gig.licence);
                g.mute = false;
                // For the second tune, start with only the district recording.
                if (song == 2)
                    g.visits.met &= ~DistrictJournal::bit(Busking::club);
                g.onFoot();
                g.fastTravel(Busking::club);
                approach(Busking::club);
                if (song == 2)
                    press(SDLK_2);
                assert(g.song() == song);
                auto balance = g.dispatch.balance;
                press(SDLK_SPACE);
                assert(gig.page == Busking::Ready && g.paused);
                button(SDL_CONTROLLER_BUTTON_A);
                g.tick({}, 0, .2);
                button(SDL_CONTROLLER_BUTTON_B);
                g.tick({}, 0, .3);
                assert(gig.page == Busking::Break && gig.time == .2 && musicLevel() == 0);
                press(SDLK_RETURN);
                g.tick({}, 0, Busking::target(0) - gig.time);
                bool firstRight = Busking::pattern[song - 1][0] == 'R';
                press(firstRight ? SDLK_LEFT : SDLK_RIGHT);
                press(firstRight ? SDLK_RIGHT : SDLK_LEFT);
                assert(!gig.score && gig.hit[0] == -1);
                g.tick({}, 0, 12.);
                assert(gig.page == Busking::Retry && g.dispatch.balance == balance);
                press(SDLK_RETURN);
                for (int i = 0; i < 10; ++i)
                {
                    g.tick({}, 0, Busking::target(i) - gig.time);
                    bool rightKey = Busking::pattern[song - 1][i] == 'R';
                    if (song == 1)
                        press(rightKey ? SDLK_RIGHT : SDLK_LEFT);
                    else
                        button(rightKey ? SDL_CONTROLLER_BUTTON_DPAD_RIGHT : SDL_CONTROLLER_BUTTON_DPAD_LEFT);
                    press(rightKey ? SDLK_RIGHT : SDLK_LEFT);
                    assert(gig.score == i + 1 && gig.streak == i + 1);
                    if (i == 5 && licence == 1)
                        snap(song == 1 ? "firstSong" : "secondSong");
                }
                assert(musicLevel() > 1.);
                g.mute = true;
                assert(musicLevel() == 0);
                g.mute = false;
                g.tick({}, 0, 6.);
                assert(gig.page == Busking::Offer && gig.best == 10 && gig.high == 10 && !gig.streak);
                press(SDLK_ESCAPE);
                g.read();
                assert(!g.paused && gig.pending() && g.dispatch.balance == balance && g.song() == song);
                press(SDLK_e);
                button(SDL_CONTROLLER_BUTTON_Y);
                assert(gig.page == Busking::Offer);
                if (song == 2 && licence == 1)
                    snap("rights");
                button(licence == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                auto fee = licence == 1 ? 16000 : 10000;
                assert(gig.page == Busking::Result && gig.licence == licence &&
                       g.dispatch.balance == balance + fee);
                press(SDLK_2);
                button(SDL_CONTROLLER_BUTTON_Y);
                assert(gig.page == Busking::Live);
                for (int i = 0; i < 16; ++i)
                {
                    g.tick({}, 0, Busking::target(i) - gig.time);
                    press(Busking::pattern[song - 1][i] == 'R' ? SDLK_RIGHT : SDLK_LEFT);
                }
                g.tick({}, 0, 1.);
                assert(gig.page == Busking::Result && gig.best == 16);
                if (song == 1)
                    press(SDLK_m);
                else
                    button(SDL_CONTROLLER_BUTTON_X);
                assert(g.map && g.hover == Busking::radio && !gig.open());
                press(SDLK_ESCAPE);
                restored.read();
                assert(!g.paused && restored.gig.licence == licence && restored.gig.best == 16 &&
                       restored.dispatch.balance == balance + fee);
                assert((musicLevel() > 0.) == (licence == 2));
                g.fastTravel(Busking::radio);
                assert((musicLevel() > 0.) == (licence == 1));
                approach(Busking::radio);
                if (song == 2)
                    snap(licence == 1 ? "broadcast" : "streetOnly");
                press(SDLK_ESCAPE);
            }
        std::cout
            << "Verified two live songs, timing, retries, licence choices, radio, sound and Alpha 15 restore\n";
        std::ofstream(g.save) << alpha16 << "\n";
        g.read();
        auto& album = g.album;
        assert(album.save() == 0 && !album.total() && g.visits.count() == 25);
        g.onFoot();
        auto beforeAlbum = g.dispatch.balance;
        press(SDLK_m);
        button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        assert(album.page == Album::Book && !g.map && g.paused);
        press(SDLK_RETURN);
        assert(album.page == Album::Book);
        button(SDL_CONTROLLER_BUTTON_B);
        assert(!g.paused);
        for (int id = DistrictStart; id < SiteCount; ++id)
        {
            auto other = g.visits;
            other.second ^= DistrictJournal::bit(id);
            assert(std::string(Album::inscription(id, g.visits)) != Album::inscription(id, other));
            g.fastTravel(id);
            approach(id);
            if (id % 2)
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            else
                press(SDLK_l);
            assert(album.page == Album::Lens && !g.visits.open() && album.district() == id && g.canPose());
            if (id == Busking::club)
            {
                snap("lens");
                press(SDLK_RETURN);
                snap("proof");
                assert(album.page == Album::Review && album.shots[album.selected].empty());
                auto natural = album.shots[Album::count];
                button(SDL_CONTROLLER_BUTTON_B);
                button(SDL_CONTROLLER_BUTTON_DPAD_UP);
                button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                button(SDL_CONTROLLER_BUTTON_X);
                assert(album.zoom == 2 && album.pan == 1 && album.film == 1);
                button(SDL_CONTROLLER_BUTTON_A);
                app.display();
                assert(natural != album.shots[Album::count]);
            }
            else
            {
                press(SDLK_RETURN);
                app.display();
            }
            assert(album.page == Album::Review && glGetError() == GL_NO_ERROR);
            if (id == DistrictStart)
            {
                assert(!album.keep({}, false) && album.error && !album.total());
                assert(!album.keep(g.save / "bad", false) && album.error && !album.total());
            }
            button(SDL_CONTROLLER_BUTTON_A);
            int n = id - DistrictStart + 1;
            assert(album.page == Album::Book && album.total() == n && !album.error);
            assert(g.dispatch.balance == beforeAlbum + (n >= 5 ? 15000 : 0) + (n == 25 ? 50000 : 0));
            press(SDLK_ESCAPE);
        }
        press(SDLK_l);
        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        assert(album.selected == 0);
        press(SDLK_DOWN);
        for (int i = 0; i < 3; ++i)
            press(SDLK_RIGHT);
        assert(album.district() == Busking::club);
        snap("album");
        press(SDLK_SPACE);
        snap("caption");
        button(SDL_CONTROLLER_BUTTON_A);
        restored.read();
        assert(restored.album.automatic && restored.album.featured == 8 && restored.album.total() == 25);
        assert(restored.album.shots[8] == album.shots[8]);
        button(SDL_CONTROLLER_BUTTON_X);
        button(SDL_CONTROLLER_BUTTON_Y);
        assert(album.featured == -1);
        press(SDLK_SPACE);
        press(SDLK_2);
        assert(album.featured == 8 && !album.automatic);
        button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        assert(g.map && g.hover == Studio::district);
        press(SDLK_ESCAPE);
        press(SDLK_l);
        album.selected = 8;
        press(SDLK_LEFT);
        button(SDL_CONTROLLER_BUTTON_Y);
        assert(g.map && g.hover == Studio::district);
        press(SDLK_SPACE);
        g.startWalk(Studio::door + Pos{6.4, -2.4}, -1.57079632679);
        g.view = 2;
        g.pitch = .12;
        snap("window");
        g.fastTravel(Busking::club);
        approach(Busking::club);
        press(SDLK_RETURN);
        press(SDLK_l);
        press(SDLK_RETURN);
        press(SDLK_t);
        press(SDLK_t);
        press(SDLK_RETURN);
        app.display();
        assert(album.page == Album::Review && album.film == 2);
        press(SDLK_RETURN);
        assert(album.featured == -1 && album.total() == 25 && album.award == 0);
        press(SDLK_SPACE);
        press(SDLK_2);
        press(SDLK_ESCAPE);
        restored.read();
        assert(restored.album.featured == 8 && !restored.album.automatic);
        assert(restored.dispatch.balance == beforeAlbum + 65000);
        // A missing or damaged portrait must not erase career history or reissue grants.
        std::ofstream(Album::file(g.save, 8), std::ios::binary) << "BM";
        g.read();
        assert(album.total() == 24 && album.featured < 0 && album.rewards == 3);
        press(SDLK_l);
        press(SDLK_RETURN);
        press(SDLK_RETURN);
        app.display();
        press(SDLK_RETURN);
        assert(album.total() == 25 && g.dispatch.balance == beforeAlbum + 65000);
        press(SDLK_ESCAPE);
        g.travel(3);
        press(SDLK_l);
        assert(!g.paused && album.page == Album::Closed);
        std::cout
            << "Verified 25 portrait sessions, local BMPs, exhibition, damaged file and Alpha 16 restore\n";
        // Keep lighting and camera fixed. Only the saved decision may
        // change the public display, even when we arrive after a reload.
        g.onFoot();
        for (double sign : {-1., 1.})
        {
            assert(!g.city.world.clear(Shelter::door + Pos{sign * 3.5, -.65}, .25, true));
            assert(g.city.world.clear(Shelter::door + Pos{sign * 1., -.65}, .25, true));
        }
        auto* plaza = g.city.world.find(tileOf(Shelter::door));
        assert(plaza);
        {
            // GPU upload consumes the CPU mesh. Inspect a fresh decode before upload.
            auto source = Block::decode(tileOf(Shelter::door));
            assert(source);
            const auto& signs = source->signs;
            int corners = 0;
            for (auto& v : signs.vertices)
                if (v.u >= float(Civic::Station) && v.u < float(Civic::Station + 1))
                {
                    assert(v.v > 3584.f / 4096 && v.v < 3712.f / 4096);
                    ++corners;
                }
            assert(corners == 4);
            assert(!g.city.world.clear(Shelter::door + Pos{-4.38, -.96}, .22, true));
            // The trellises must point outwards for either polygon winding.
            Tile block;
            Parcel shop{};
            shop.h = 36;
            shop.id = 1;
            shop.ring = {{0, 0, 36}, {22, 0, 36}, {22, 6, 36}, {0, 6, 36}};
            block.buildings.push_back(shop);
            for (int order : {0, 1})
            {
                Mesh frames, leaves;
                if (order)
                    std::reverse(block.buildings[0].ring.begin(), block.buildings[0].ring.end());
                Civic::terraces(block, frames, leaves, {});
                assert(!frames.vertices.empty() && !leaves.vertices.empty());
                for (auto& v : leaves.vertices)
                {
                    assert(v.p.h > 10 && v.p.h < shop.h);
                    assert(v.p.z < 0 || v.p.z > 6);
                    assert(v.u >= 0 && v.u < 1 && v.v >= 0 && v.v < 1);
                }
            }
            g.aim(16. / 9);
            auto horizontal = [&](Pos point) {
                V d = at(point, g.city.world.elevation(point) + 1.6) - g.camera.eye;
                assert(d.dot(g.camera.front) > 0.);
                return d.dot(g.camera.across) / d.dot(g.camera.front);
            };
            assert(std::abs(horizontal(g.sim.walker) - horizontal(g.shelter.point(Shelter::Host))) > .12);
        }
        Mesh panels, framing;
        Civic::gallery(*plaza, framing, panels);
        assert(panels.vertices.size() == 4 && panels.indices.size() == 6);
        g.startWalk(Shelter::door + Pos{3.25, -3.25}, 0);
        g.view = 2;
        g.pitch = .04;
        g.hide = true;
        g.weather = 1;
        for (int option = 0; option <= 3; ++option)
        {
            Shelter assignment;
            assignment.accepted = true;
            assignment.clues = (1 << Shelter::Robot) | (1 << Shelter::Guest) | (1 << Shelter::Book);
            assignment.speaker = Shelter::Host;
            if (option)
                assignment.respond(option);
            g.shelter.restore(assignment.save());
            assert(g.shelter.ending == option);
            snap("notice" + std::to_string(option));
        }
        for (int hour = 0; hour < 4; ++hour)
        {
            g.weather = hour;
            snap("weather" + std::to_string(hour));
            assert(app.renderer.lamps.empty() == (hour == 0 || hour == 2));
            auto& cascade = app.renderer.streetSun;
            assert(cascade.atlas && cascade.size == 1536);
            assert(GLint(cascade.atlas) != atlas);
            if (hour < 2)
                assert(cascade.includes(g.camera.eye, 0.));
        }
        std::cout << "Verified Gangnam gallery, entrance access and four shelter notices\n";
        // A legacy profile has no receipts. Walk in, invite a neighbour,
        // cook on both input devices, then check the bill survives travel.
        {
            std::ifstream file(g.save);
            std::string prior((std::istreambuf_iterator<char>(file)), {});
            for (int n = 0; n < 6; ++n)
                prior.resize(prior.rfind(' '));
            std::ofstream(g.save) << prior << "\n";
            g.read();
            assert(!g.supper.total() && g.visits.count() == 25 && g.album.total() == 25);
            Supper locked;
            Encounters stranger;
            locked.restore(~0u, ~0u, stranger);
            locked.show(stranger, 9);
            locked.invite(stranger);
            assert(locked.page == Supper::Guests && !locked.meals && !locked.passes);
            assert(!locked.preview(stranger) && !locked.atTable(stranger));
            auto& q = g.supper;
            g.onFoot();
            auto balance = g.dispatch.balance;
            assert(balance >= Supper::price);
            walkTo(15, -6);
            walkTo(15, .45);
            assert(g.atDiner() && !g.sim.driving);
            g.hover = DistrictStart;
            press(SDLK_e);
            assert(q.page == Supper::Guests && g.paused);
            // Changing rows on the guest list must not start speech or
            // charge the player. Keep every face clear of the 5 x 5 list
            // and in focus at the narrow and wide monitor limits.
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                q.show(g.visits, id);
                assert(q.preview(g.visits) && !q.seated() && q.atTable(g.visits));
                assert(q.guest == id && !q.portions() && !q.conversation());
                const auto clock = q.clock;
                q.tick(4.);
                assert(q.clock == clock && !q.pay(true, g.dispatch.balance));
                assert(!q.meals && !q.passes && g.dispatch.balance == balance);
                assert(Performance::line(g)[0].empty());
                auto pose = SeoulCast::Expression::sample(.27, Encounters::seed(id), false, true, -1.);
                const auto open = pose.weight[SeoulCast::Expression::Open];
                Performance::remember(pose, g, id, .27);
                assert(pose.weight[SeoulCast::Expression::Open] == open &&
                       pose.weight[SeoulCast::Expression::Smile] < .59f);
                for (double ratio : {4. / 3., 16. / 9., 21. / 9., 32. / 9.})
                {
                    g.aim(ratio);
                    const auto& c = g.camera;
                    const double size = Encounters::scale(Encounters::seed(id));
                    const auto floor = g.city.world.elevation(Supper::door);
                    const auto focus = app.renderer.focusPlane(g);
                    for (double h : {1.47, 1.61, 1.84})
                    {
                        auto p = at(Supper::seat, floor + .565 + (h - .946) * size) - c.eye;
                        const double d = p.dot(c.front);
                        const double x = p.dot(c.across) * c.scale / (ratio * d), y = p.dot(c.up) * c.scale / d;
                        assert(x > .30 && x < .63 && y > -.29 && y < .97);
                        assert(std::abs(focus - d) < .17);
                    }
                }
            }
            q.show(g.visits, DistrictStart);
            snap("invite");
            button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            assert(q.guest == DistrictStart + 1 && q.preview(g.visits));
            button(SDL_CONTROLLER_BUTTON_A);
            assert(q.page == Supper::Welcome && !q.preview(g.visits));
            snap("supper");
            // A meal pauses the street. Its own sounds should remain audible
            // in the real mixer until the player explicitly mutes them.
            {
                Audio tableMix;
                const bool wasMuted = g.mute;
                for (bool quiet : {false, true})
                {
                    g.mute = quiet;
                    std::ostringstream output(std::ios::binary);
                    tableMix.mix(g, 2400, &output);
                    auto samples = output.str();
                    assert(samples.size() == 4800 * sizeof(float));
                    assert((samples.find_first_not_of('\0') == std::string::npos) == quiet);
                }
                g.mute = wasMuted;
            }
            press(SDLK_RETURN);
            press(SDLK_RETURN);
            assert(q.page == Supper::Cooking && q.missed && !q.step);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(q.page == Supper::Guests && !q.meals && g.dispatch.balance == balance);
            auto serve = [&]() {
                press(SDLK_RETURN);
                assert(q.page == Supper::Welcome);
                button(SDL_CONTROLLER_BUTTON_A);
                for (int stage = 0; stage < 3; ++stage)
                {
                    assert(q.page == Supper::Cooking && q.step == stage);
                    const double beforeServe = g.expressionTime;
                    for (int f = 0; f < 120 && q.cursor() < q.center(); ++f)
                        g.tick({}, 0, 1. / 60);
                    assert(g.expressionTime > beforeServe);
                    if (!q.total())
                        snap(stage == 0 ? "emptyBowls" : stage == 1 ? "cook" : "noodles");
                    const double animation = g.expressionTime;
                    if (stage % 2)
                        press(SDLK_RETURN);
                    else
                        button(SDL_CONTROLLER_BUTTON_A);
                    assert(g.expressionTime >= animation && q.clock == 0.);
                    assert(q.portions() == stage + 1 && q.age[stage] == 0.);
                    if (stage)
                        assert(q.age[stage - 1] > 0.);
                }
                assert(q.page == Supper::Plating && !q.conversation());
                auto meals = q.meals;
                auto before = g.dispatch.balance;
                button(SDL_CONTROLLER_BUTTON_A);
                press(SDLK_2);
                for (int f = 0; f < 23; ++f)
                    g.tick({}, 0, 1. / 60);
                button(SDL_CONTROLLER_BUTTON_X);
                assert(q.page == Supper::Plating && q.meals == meals && g.dispatch.balance == before);
                for (int f = 0; f < 4; ++f)
                    g.tick({}, 0, 1. / 60);
                assert(q.page == Supper::Bill && q.conversation() && q.clock < .05);
            };
            serve();
            snap("bill");
            g.dispatch.balance = 0;
            button(SDL_CONTROLLER_BUTTON_X);
            assert(q.page == Supper::Bill && !q.total());
            g.dispatch.balance = balance;
            button(SDL_CONTROLLER_BUTTON_X);
            assert(q.page == Supper::Memory && !q.passes && q.total() == 1);
            press(SDLK_2);
            assert(g.dispatch.balance == balance - Supper::price);
            restored.read();
            assert(restored.supper.meals == q.meals && restored.dispatch.balance == g.dispatch.balance);
            button(SDL_CONTROLLER_BUTTON_Y);
            int friendId = q.guest;
            assert(g.map && !g.paused && g.hover == friendId);
            press(SDLK_SPACE);
            approach(friendId);
            snap("afterSupper");
            press(SDLK_ESCAPE);
            press(SDLK_m);
            button(SDL_CONTROLLER_BUTTON_RIGHTSTICK);
            assert(!g.map && !g.sim.driving && (g.sim.walker - Supper::door).length() < 6);
            walkTo(15, 0);
            button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            assert(q.guest == DistrictStart);
            serve();
            press(SDLK_1);
            assert(q.page == Supper::Memory && q.total() == 2 && q.passes == 1);
            press(SDLK_RETURN);
            press(SDLK_RETURN);
            assert(q.page == Supper::Memory && g.dispatch.balance == balance - Supper::price);
            press(SDLK_ESCAPE);
            press(SDLK_ESCAPE);
            assert(!g.paused && !q.open());
            restored.read();
            assert(restored.supper.passes == 1 && restored.supper.meals == 3);
            // All three close shots follow a seated speaker. Test the head from
            // jaw to hair in every outfit size, before and after the camera settles.
            const auto lastSeat = q;
            const auto lastCamera = g.camera;
            auto checkGuest = [&](const Supper& meal) {
                q = meal;
                const int id = q.guest;
                const auto seed = Encounters::seed(id);
                const auto line = Performance::line(g);
                assert(line[0] == q.line(g.visits) && line[1].empty() && line[2].empty());
                assert(SeoulCast::Speech::sample(line, .3, seed).duration > 1.);
                const double size = Encounters::scale(seed);
                const double floorZ = g.city.world.elevation(Supper::door);
                for (const double ratio : {4. / 3., 16. / 9., 21. / 9.})
                    for (const double age : {0., 1., 18.})
                    {
                        q.clock = age;
                        g.aim(ratio);
                        const auto& c = g.camera;
                        const auto focus = app.renderer.focusPlane(g);
                        for (double h : {1.47, 1.61, 1.84})
                        {
                            const auto p = at(Supper::seat, floorZ + .565 + (h - .946) * size) - c.eye;
                            const double depth = p.dot(c.front);
                            const double y = p.dot(c.up) * c.scale / depth;
                            assert(std::abs(p.dot(c.across) * c.scale / (depth * ratio)) < .39);
                            assert(depth > 1.65 && depth < 2.33 && std::abs(focus - depth) < .168);
                            assert(y > -.29 && y < .986);
                        }
                    }
            };
            // Every guest has a reachable timing window and two distinct outcomes.
            for (int id = DistrictStart; id < SiteCount; id++)
            {
                for (bool pass : {true, false})
                {
                    Supper meal;
                    int64_t cash = 2000;
                    meal.show(g.visits, id);
                    meal.invite(g.visits);
                    assert(meal.line(g.visits) ==
                           Supper::stories[id - DistrictStart].news[g.visits.answer(id) - 1]);
                    checkGuest(meal);
                    meal.cook();
                    q = meal;
                    assert(Performance::line(g)[0].empty());
                    for (int i = 0; i < 3; ++i)
                    {
                        for (int f = 0; f < 40 && meal.cursor() < meal.center(); ++f)
                            meal.tick(.125);
                        meal.cook();
                    }
                    assert(meal.page == Supper::Plating && !meal.pay(pass, cash));
                    meal.tick(Supper::platingTime);
                    assert(meal.page == Supper::Bill && meal.clock == 0.);
                    checkGuest(meal);
                    meal.tick(1.42);
                    assert(meal.age[2] == Supper::platingTime + 1.42);
                    assert(meal.pay(pass, cash) && cash == (pass ? 2000 : 0));
                    assert(meal.clock == 0. && meal.line(g.visits) == meal.later(id));
                    assert(meal.age[2] == Supper::platingTime + 1.42 && meal.portions() == 3);
                    checkGuest(meal);
                    assert(!meal.pay(!pass, cash));
                    assert(meal.later(id) == Supper::stories[id - DistrictStart].later[pass ? 0 : 1]);
                }
            }
            q = lastSeat;
            g.camera = lastCamera;
            std::cout << "Verified preview and supper for 25 residents, cooking, payment, revisit and Alpha 19 "
                         "restore\n";
        }
        // Alpha 20 ends at the two supper masks. All trials are transient.
        {
            std::ifstream file(g.save);
            std::string prior((std::istreambuf_iterator<char>(file)), {});
            for (int n = 0; n < 4; ++n)
                prior.resize(prior.rfind(' '));
            std::ofstream(g.save) << prior << "\n";
            auto& w = g.home;
            w.finished = w.adaptive = ~0u;
            g.read();
            assert(g.supper.meals == 3 && g.supper.passes == 1 && !w.finished && !w.adaptive);
            w.restore(1, ~0u, g.supper);
            assert(w.finished == 1 && w.adaptive == 1);
            w.restore(0, 0, g.supper);
            assert(!g.beginHome(DistrictStart + 2));
            g.hide = false;
            g.weather = 3;
            auto funds = g.dispatch.balance;
            g.visitDiner();
            walkTo(15, .25);
            press(SDLK_e);
            assert(g.supper.page == Supper::Guests);
            for (int n = 0; n < 25 && g.supper.guest != DistrictStart; ++n)
                press(SDLK_RIGHT);
            press(SDLK_RETURN);
            assert(g.supper.page == Supper::Memory);
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            assert(w.active() && !g.supper.open() && !g.paused);
            auto friendId = w.id;
            for (int i = 0; i < 120; i++)
                g.tick({}, 0, 1. / 60.);
            assert(!w.waiting() && w.distance < 3);
            press(SDLK_e);
            assert(!g.paused);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!w.active() && !w.finished);
            approach(friendId);
            press(SDLK_TAB);
            assert(w.id == friendId);
            press(SDLK_4);
            assert(!w.active() && !w.finished);
            g.supper.restore(DistrictJournal::mask, 1, g.visits);
            auto walkLeg = [&]() {
                for (int frame = 0; frame < 360 && !g.besideFriend(); ++frame)
                {
                    auto p = w.point();
                    auto floor = g.city.world.floorAt(p);
                    assert(!floor.water && !floor.road && g.city.world.clear(p, .24, true));
                    g.tick({1., 0., g.look, false}, 0, 1. / 60.);
                    assert((w.point() - p).length() < .07);
                }
                if (!g.besideFriend())
                    std::cerr << "Blocked walk " << w.id << " at " << w.distance << std::endl;
                assert(g.besideFriend());
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(g.paused && w.open());
            };
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                if (!g.beginHome(id))
                {
                    std::cerr << "No clear side for " << id << std::endl;
                    assert(false);
                }
                if (id == 24)
                    snap("together");
                walkLeg();
                assert(w.page == HomeWalk::Trial);
                if (id == 24)
                    snap("trial");
                press(SDLK_ESCAPE);
                assert(!g.paused && w.active());
                press(SDLK_e);
                if (id % 2)
                    press(SDLK_2);
                else
                    button(SDL_CONTROLLER_BUTTON_A);
                assert(w.preview == (id % 2 ? 2 : 1) && !g.paused && !w.policy(id));
                auto first = w.preview;
                if (id == 24)
                    snap("movingLight");
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(w.preview == 3 - first);
                if (id == 24)
                    snap("constantLight");
                press(SDLK_e);
                assert(w.preview == first);
                walkLeg();
                assert(w.page == HomeWalk::Vote);
                if (id == 24)
                    snap("vote");
                if (id % 2)
                    press(SDLK_1);
                else
                    button(SDL_CONTROLLER_BUTTON_X);
                funds += HomeWalk::reward;
                assert(w.page == HomeWalk::Result && w.policy(id) == (id % 2 ? 1 : 2));
                assert(g.dispatch.balance == funds && !g.beginHome(id));
                if (id == 24)
                    snap("lights");
                press(SDLK_1);
                assert(g.dispatch.balance == funds);
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!w.active() && !g.paused);
                restored.read();
                assert(restored.home.policy(id) == w.policy(id) && restored.dispatch.balance == funds);
            }
            assert(w.finished == DistrictJournal::mask);
            g.fastTravel(24);
            approach(24);
            assert(w.policy(24) == 2);
            snap("revisitWalk");
            press(SDLK_TAB);
            assert(!w.active() && g.visits.open());
            std::cout
                << "Verified all 25 walks, both trials, changed votes, reward, return and Alpha 20 migration"
                << std::endl;
        }
        {
            press(SDLK_ESCAPE);
            std::ifstream in(g.save);
            std::string old((std::istreambuf_iterator<char>(in)), {});
            old.resize(old.rfind(' '));
            old.resize(old.rfind(' '));
            std::ofstream(g.save) << old << "\n";
            g.read();
            auto& p = g.post;
            assert(!p.total() && !p.bag && p.page == Post::Closed);
            assert(g.home.finished == DistrictJournal::mask && g.supper.total() == 25 && g.album.total() == 25);
            // Each decision is irrevocable and paid only when the reply reaches its writer.
            for (int route = 0; route < Post::count; ++route)
            {
                for (int option : {1, 2, 3})
                {
                    Post flow;
                    flow.selected = route;
                    for (int stage = 0; stage < 3; stage++)
                    {
                        assert(flow.target() == flow.letter().stops[stage]);
                        flow.page = Post::Scene;
                        if (stage == 2)
                        {
                            assert(!flow.advance(0, g.supper) && flow.stage() == 2);
                            assert(!flow.advance(3, Supper{}) && flow.stage() == 2);
                        }
                        assert(!flow.advance(stage == 2 ? option : 0, g.supper));
                    }
                    assert(flow.choice() == option && flow.target() == flow.letter().stops[0]);
                    Post invalid;
                    invalid.restore(flow.save(), Encounters{}, Supper{});
                    assert(!invalid.stage());
                    flow.page = Post::Scene;
                    assert(flow.advance(0, g.supper) == Post::pay && flow.bag && flow.total() == 1);
                    flow.page = Post::Scene;
                    assert(!flow.advance(0, g.supper));
                    invalid.restore(flow.save(), g.visits, g.supper);
                    assert(invalid.save() == flow.save());
                }
            }
            // Start in the plaza. A driver and a reader with only a car recording
            // must still meet the resident on foot.
            g.travel(3);
            press(SDLK_u);
            assert(p.page == Post::Closed);
            g.onFoot();
            g.workshop.equipped = Workshop::Everyday;
            g.visits = {};
            g.home = {};
            g.supper = {};
            auto funds = g.dispatch.balance;
            button(SDL_CONTROLLER_BUTTON_B);
            assert(p.page == Post::Book && g.paused && !p.stage());
            snap("post");
            button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            assert(p.selected == 1);
            press(SDLK_UP);
            for (int route = 0; route < Post::count; route++)
            {
                assert(p.selected == route);
                for (int leg = 0; leg < 4; leg++)
                {
                    int site = p.target();
                    assert(p.page == Post::Book);
                    button(SDL_CONTROLLER_BUTTON_A);
                    assert(!g.paused && g.walkingFree() && p.page == Post::Closed);
                    approach(site);
                    if (!leg)
                        press(SDLK_u);
                    assert(p.page == Post::Closed);
                    if (leg < 3)
                    {
                        assert(g.visits.choosing());
                        press(leg % 2 ? SDLK_2 : SDLK_1);
                    }
                    assert(!g.visits.choosing());
                    button(SDL_CONTROLLER_BUTTON_X);
                    assert(p.page == Post::Scene && g.paused);
                    if (!leg)
                    {
                        button(SDL_CONTROLLER_BUTTON_B);
                        assert(g.visits.open() && p.page == Post::Closed && !p.stage());
                        press(SDLK_u);
                    }
                    if (leg == 2)
                    {
                        if (!route)
                            snap("postVote");
                        press(SDLK_RETURN);
                        assert(p.stage() == 2);
                        button(SDL_CONTROLLER_BUTTON_Y);
                        assert(p.stage() == 2 && p.page == Post::Scene);
                        if (route == 2)
                        {
                            g.supper.restore(DistrictJournal::bit(p.letter().stops[1]), 0, g.visits);
                            button(SDL_CONTROLLER_BUTTON_Y);
                            assert(p.choice() == 3);
                        }
                        else if (route % 2)
                            button(SDL_CONTROLLER_BUTTON_A);
                        else
                            button(SDL_CONTROLLER_BUTTON_X);
                    }
                    else
                        press(SDLK_RETURN);
                    if (leg == 3)
                    {
                        funds += Post::pay;
                        assert(p.page == Post::Receipt && p.total() == route + 1);
                        if (!route)
                            snap("postReceipt");
                        for (int contact : p.letter().stops)
                            assert(p.followUp(contact));
                        button(SDL_CONTROLLER_BUTTON_A);
                    }
                    assert(p.page == Post::Book && !g.visits.open() && g.dispatch.balance == funds);
                    restored.read();
                    assert(restored.post.save() == p.save() && restored.dispatch.balance == funds);
                }
                if (route + 1 < Post::count)
                    press(SDLK_DOWN);
            }
            assert(p.total() == 3 && p.bag);
            press(SDLK_ESCAPE);
            assert(!g.paused);
            g.onFoot();
            snap("satchel");
            press(SDLK_u);
            button(SDL_CONTROLLER_BUTTON_X);
            restored.read();
            assert(!restored.post.bag && restored.post.total() == 3);
            press(SDLK_ESCAPE);
            snap("noBag");
            std::cout
                << "Verified three cross-district letters, nine outcomes, pins, payouts and Alpha 21 migration"
                << std::endl;
        }
        {
            auto& r = g.room;
            std::ifstream in(g.save);
            std::string legacy((std::istreambuf_iterator<char>(in)), {});
            std::ofstream(g.save) << legacy.substr(0, legacy.rfind(' ')) << "\n";
            // The post scenario reset interviews. Only its nine residents have valid prints.
            auto mail = g.post.save();
            g.read();
            assert(g.post.save() == mail && g.room.photo == -1 && g.album.total() == 9);
            g.album.featured = 13 - DistrictStart;
            auto funds = g.dispatch.balance;
            int shared = g.album.featured;
            g.travel(3);
            press(SDLK_m);
            press(SDLK_h);
            assert(!r.inside() && g.sim.driving);
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.onFoot();
                g.fastTravel(id);
                auto original = g.sim.walker;
                double angle = g.look;
                press(SDLK_m);
                button(SDL_CONTROLLER_BUTTON_LEFTSTICK);
                assert(r.page == Room::Floor && !g.map && !g.paused);
                press(SDLK_f);
                press(SDLK_F2);
                for (int step = 0; step < 100; step++)
                    g.tick({1, 0, 0}, 0, .025);
                assert(r.feet.y > 2.5 && Room::clear(r.feet));
                assert(!g.race.active && !g.sim.driving);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!r.inside() && (g.sim.walker - original).length() == 0 && g.look == angle);
            }
            g.onFoot();
            press(SDLK_m);
            press(SDLK_h);
            snap("room");
            auto walk = [&](double forward, double side, int steps)
            {
                for (int i = 0; i < steps; i++)
                {
                    g.tick({forward, side, 0}, 0, .02);
                    assert(Room::clear(r.feet));
                }
            };
            walk(1, 0, 46);
            walk(0, 1, 49);
            assert(r.nearby() == Room::Frame && r.feet.x < 2.14);
            press(SDLK_e);
            assert(g.paused && r.cursor == 13 - DistrictStart + 1);
            snap("roomPhoto");
            press(SDLK_LEFT);
            snap("roomDefault");
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && r.photo == -1);
            button(SDL_CONTROLLER_BUTTON_A);
            button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            button(SDL_CONTROLLER_BUTTON_A);
            restored.read();
            assert(restored.room.photo == 18 - DistrictStart && restored.album.featured == shared);
            Room missing;
            missing.restore(2, Album{});
            assert(missing.photo == -1);
            walk(1, 0, 50);
            assert(r.nearby() == Room::Desk && r.feet.y < 1.65);
            press(SDLK_e);
            snap("roomDesk");
            press(SDLK_LEFT);
            assert(r.cursor == 2);
            button(SDL_CONTROLLER_BUTTON_X);
            assert(r.playing);
            auto letter = g.post.progress[2];
            std::array<std::vector<float>, 3> clips;
            for (int j = 0; j < 3; j++)
            {
                g.post.progress[2] = Post::settled + j;
                clips[j].resize(4096);
                app.sound.receiverTime = 0;
                app.sound.receiver(g, clips[j].data(), 2048);
                assert(*std::max_element(clips[j].begin(), clips[j].end()) > .01f);
                for (int i = 0; i < j; i++)
                    assert(clips[i] != clips[j]);
            }
            g.post.progress[2] = letter;
            press(SDLK_SPACE);
            assert(!r.playing);
            press(SDLK_ESCAPE);
            walk(0, -1, 80);
            assert(r.nearby() == Room::Bed && r.feet.x > -.85);
            int before = g.weather;
            press(SDLK_e);
            press(SDLK_RIGHT);
            press(SDLK_ESCAPE);
            assert(g.weather == before);
            press(SDLK_e);
            button(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
            press(SDLK_RETURN);
            restored.read();
            assert(restored.weather == (before + 3) % 4 && restored.dispatch.balance == funds);
            assert(restored.room.photo == 18 - DistrictStart && !restored.room.inside() &&
                   restored.post.save() == g.post.save());
            press(SDLK_ESCAPE);
            assert(!r.inside() && !g.paused);
            std::cout
                << "Verified 25 room entries, collision, bed, private print, receiver and Alpha 22 restore"
                << std::endl;
        }
        {
            // Use an existing profile. The approach is ephemeral; previous decisions
            // set the radius and never generate a second collection payment.
            auto& w = g.welcome;
            auto funds = g.dispatch.balance;
            auto trigger = [&](int value)
            {
                SDL_Event event{};
                event.type = SDL_CONTROLLERAXISMOTION;
                event.caxis.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
                event.caxis.axis = SDL_CONTROLLER_AXIS_TRIGGERLEFT;
                event.caxis.value = value;
                assert(SDL_PushEvent(&event) == 1);
                app.events();
            };
            g.travel(3);
            trigger(30000);
            assert(w.id < 0 && g.sim.driving);
            trigger(0);
            g.onFoot();
            g.studio = {};
            g.home = {};
            g.supper = {};
            g.visits = {};
            g.fastTravel(24);
            auto start = Encounters::spot(24);
            auto dir = Welcome::axis(24);
            g.startWalk(start.resident + dir * 10., g.look);
            press(SDLK_q);
            assert(w.id < 0);
            g.visits.restore(DistrictJournal::mask, 0x555555, DistrictJournal::mask);
            assert(g.canWave(24) && g.greetingRange(24) == 12);
            g.startWalk(start.resident + dir * 16., g.look);
            assert(!g.canWave(24));
            g.supper.restore(DistrictJournal::mask, 0, g.visits);
            assert(g.canWave(24) && g.greetingRange(24) == 18);
            g.fastTravel(24);
            assert(!g.canWave(24));
            g.home.restore(DistrictJournal::mask, 0, g.supper);
            assert(g.canWave(24) && g.greetingRange(24) == 24);
            press(SDLK_m);
            press(SDLK_q);
            assert(w.id < 0);
            press(SDLK_ESCAPE);
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.fastTravel(id);
                assert(w.id < 0 && g.canWave(id));
                if (id % 2)
                    press(SDLK_q);
                else
                    trigger(29000);
                assert(w.state == Welcome::Waving && w.id == id);
                trigger(0);
                auto before = w.point(id);
                for (int step = 0; step < 280 && w.state != Welcome::Waiting; ++step)
                {
                    g.tick({0, 0, g.look}, 0, .05);
                    auto next = w.point(id);
                    auto floor = g.city.world.floorAt(next);
                    assert(!floor.road && !floor.water && g.city.world.clear(next, .26, true));
                    assert((next - before).length() < .114);
                    before = next;
                    if (id == 24 && step == 12)
                        snap("wave");
                    if (id == 28 && step == 165)
                        snap("approaching");
                }
                assert(w.state == Welcome::Waiting && g.canSpeak(id));
                assert((Encounters::spot(id).resident - g.sim.walker).length() > 22.);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(g.visits.speaker == id && !g.visits.choosing());
                g.tick({}, 0, .1);
                assert((before - w.point(id)).length() < .001);
                if (id == 18)
                    snap("welcomed");
                if (id == 24)
                {
                    press(SDLK_l);
                    assert(g.album.page == Album::Lens && g.canPose());
                    snap("greetingLens");
                    press(SDLK_ESCAPE);
                    press(SDLK_ESCAPE);
                }
                else
                    press(SDLK_ESCAPE);
                assert(!g.paused && g.dispatch.balance == funds);
                if (id == 17)
                {
                    for (int i = 0; i < 330; i++)
                        g.tick({}, 0, .1);
                    assert(w.id < 0 && !g.canSpeak(id));
                }
            }
            g.fastTravel(26);
            press(SDLK_q);
            for (int i = 0; i < 40; i++)
                g.tick({}, 0, .1);
            assert(w.distance > 4.);
            auto a = Welcome::axis(26);
            w.advance(g.sim.walker + Pos{a.y, -a.x} * 2., .05);
            assert(w.state == Welcome::Returning);
            g.onFoot();
            assert(w.id < 0 && g.dispatch.balance == funds);
            std::cout << "Verified greetings on 25 paths, three distances, controller trigger, portraits, "
                         "return and no repeat fees"
                      << std::endl;
        }
        {
            auto& f = g.freq;
            g.onFoot();
            g.studio = {};
            g.journal.collected = DistrictJournal::mask;
            g.visits.restore(DistrictJournal::mask, 0x555555, g.journal.collected);
            g.hide = g.mute = false;
            g.write();
            restored.read();
            assert(!restored.freq.done && restored.visits.met == DistrictJournal::mask);
            auto funds = g.dispatch.balance;
            g.fastTravel(18);
            approach(18);
            press(SDLK_o);
            assert(f.page == Frequency::Brief);
            snap("frequencyBrief");
            button(SDL_CONTROLLER_BUTTON_B);
            assert(g.visits.speaker == 18 && f.page == Frequency::Closed);
            button(SDL_CONTROLLER_BUTTON_DPAD_UP);
            button(SDL_CONTROLLER_BUTTON_A);
            button(SDL_CONTROLLER_BUTTON_START);
            assert(g.paused && f.page == Frequency::Field);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && f.page == Frequency::Field);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && !f.done && f.page == Frequency::Closed && g.dispatch.balance == funds);
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.fastTravel(id);
                auto car = g.sim.car;
                approach(id);
                if (id % 2)
                    press(SDLK_o);
                else
                    button(SDL_CONTROLLER_BUTTON_DPAD_UP);
                assert(f.page == Frequency::Brief && f.site == id);
                press(SDLK_RETURN);
                assert(f.page == Frequency::Field && !g.paused);
                press(SDLK_e);
                press(SDLK_f);
                assert(!g.paused && !g.sim.driving && f.page == Frequency::Field);
                if (id == 18)
                {
                    std::vector<float> audio(2048);
                    g.look -= 1.57079633;
                    app.sound.beacon(g, audio.data(), 1024);
                    double l = 0, r = 0;
                    for (int i = 0; i < 1024; ++i)
                    {
                        l += std::abs(audio[i * 2]);
                        r += std::abs(audio[i * 2 + 1]);
                    }
                    assert(r > l * 4 && l > 0);
                    g.mute = true;
                    app.sound.beacon(g, audio.data(), 1024);
                    assert(!app.sound.chirpHz);
                    g.mute = false;
                }
                for (int frame = 0; frame < 2250 && !g.atRobot(); ++frame)
                {
                    auto delta = f.goal() - g.sim.walker;
                    g.look = std::atan2(delta.x, delta.y);
                    if (id == 18 && frame == 95)
                        snap("frequencyField");
                    g.tick({1, 0, g.look, true}, 0, 1. / 60);
                    auto floor = g.city.world.floorAt(g.sim.walker);
                    if (floor.road || floor.water)
                        std::cerr << "bad pavement " << id << " / " << frame << std::endl;
                    assert(!floor.road && !floor.water);
                }
                if (!g.atRobot())
                    std::cerr << "missed beacon " << id << " leg " << f.leg << std::endl;
                assert(g.atRobot() && !g.sim.driving && (car - g.sim.car).length() < .01);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(f.page == Frequency::Choice && g.paused);
                if (id == 18)
                    snap("frequencyChoice");
                press(SDLK_ESCAPE);
                assert(g.atRobot());
                press(SDLK_e);
                int policy = id % 2 + 1;
                if (id % 4 < 2)
                    button(policy == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                else
                    press(policy == 1 ? SDLK_1 : SDLK_2);
                funds += Frequency::reward;
                assert(f.page == Frequency::Result && f.policy(id) == policy && g.dispatch.balance == funds);
                assert(f.touchdown() == 0.);
                double phase = f.rotor(g.expressionTime), previous = f.touchdown();
                for (int n = 0; n < 135; ++n)
                {
                    g.tick({}, 0, 1. / 60.);
                    assert(f.touchdown() >= previous && f.touchdown() <= 1.);
                    assert(f.rotor(g.expressionTime) >= phase - .00001);
                    previous = f.touchdown();
                    phase = f.rotor(g.expressionTime);
                }
                assert(f.touchdown() == (policy == 2 ? 1. : 0.));
                g.tick({}, 0, .05);
                assert((std::abs(f.rotor(g.expressionTime) - phase) < 1.e-6) == (policy == 2));
                if (id == 18 || id == 19)
                    snap(id == 18 ? "frequencyResult" : "frequencyLanded");
                press(SDLK_1);
                assert(!f.decide(1) && g.dispatch.balance == funds && f.policy(id) == policy);
                press(SDLK_RETURN);
                assert(!g.paused && f.page == Frequency::Closed);
            }
            restored.read();
            assert(restored.freq.done == DistrictJournal::mask && restored.freq.shared == f.shared);
            assert(restored.dispatch.balance == funds && restored.visits.second == g.visits.second);
            restored.freq.restore(~0u, ~0u, Encounters{1});
            assert(restored.freq.shared == 1 && restored.freq.done == 1);
            for (int id : {18, 19})
            {
                g.fastTravel(id);
                auto axis = Welcome::axis(id);
                g.startWalk(Encounters::spot(id).resident + axis * 4., std::atan2(-axis.x, -axis.y));
                snap(id == 18 ? "moaHover" : "moaPark");
            }
            g.fastTravel(18);
            approach(18);
            press(SDLK_o);
            assert(f.page == Frequency::Memory);
            press(SDLK_2);
            press(SDLK_RETURN);
            assert(f.policy(18) == 1 && g.dispatch.balance == funds && g.visits.open());
            press(SDLK_ESCAPE);
            std::cout << "Verified 25 on-foot sound surveys, stereo, choices, persistence and replay"
                      << std::endl;
        }
        {
            // A right turn and then a second right around a wall. A follower
            // aiming at the player's current position cuts the corner and sticks.
            AfterRain::Run player;
            player.walker = {0, 0};
            player.walkerZ = 0;
            player.map.blocks.push_back({.48, -1., 2.22, 3.6});
            player.car = {15., 5.};
            Companion follower;
            follower.begin({0, -1}, 0, 0);
            for (Pos goal : {Pos{0, 4.2}, Pos{3, 4.2}, Pos{3, 0}})
            {
                for (int frame = 0; frame < 150; ++frame)
                {
                    auto dir = goal - player.walker;
                    if (dir.length() < .05)
                        break;
                    player.heading = std::atan2(dir.x, dir.y);
                    player.walkSpeed = 4.;
                    player.walker = player.walker + forward(player.heading) * (4. / 60.);
                    follower.follow(player, 1. / 60.);
                    assert(player.map.clear(follower.point, .24));
                }
            }
            player.walkSpeed = 0;
            for (int i = 0; i < 120; ++i)
                follower.follow(player, 1. / 60.);
            assert((player.walker - follower.point).length() < 1.5);
        }
        {
            auto& f = g.friendWalk;
            g.onFoot();
            g.home = {};
            g.supper = {};
            g.studio = {};
            g.visits.restore(DistrictJournal::mask, 0x555555, DistrictJournal::mask);
            g.journal.collected = DistrictJournal::mask;
            g.freq.restore(DistrictJournal::mask, 0x55555, g.visits);
            g.write();
            restored.read();
            assert(!restored.friendWalk.done && restored.freq.shared == 0x55555);
            auto funds = g.dispatch.balance;
            g.fastTravel(18);
            approach(18);
            press(SDLK_y);
            assert(f.page == Companion::Invite);
            snap("friendInvite");
            press(SDLK_ESCAPE);
            assert(g.visits.open() && !f.active());
            press(SDLK_y);
            press(SDLK_RETURN);
            assert(f.page == Companion::Walk && !g.paused);
            button(SDL_CONTROLLER_BUTTON_BACK);
            assert(g.map && g.hover == 27);
            press(SDLK_LEFT);
            press(SDLK_SPACE);
            assert(!g.map && f.guest == 18 && g.site == 26);
            press(SDLK_f);
            press(SDLK_q);
            assert(!g.sim.driving && g.welcome.id < 0);
            button(SDL_CONTROLLER_BUTTON_START);
            assert(g.paused);
            button(SDL_CONTROLLER_BUTTON_B);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && !f.active() && g.dispatch.balance == funds);
            // Pass the invitation from host to guest and close one circuit.
            int id = 18;
            g.fastTravel(id);
            approach(id);
            for (int n = 0; n < DistrictJournal::count; ++n)
            {
                assert(g.visits.speaker == id && !f.policy(id));
                if (n % 2)
                    press(SDLK_y);
                else
                    button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                assert(f.guest == id && f.page == Companion::Invite);
                int host = f.host();
                button(SDL_CONTROLLER_BUTTON_A);
                assert(f.page == Companion::Walk && !g.paused && !g.visits.open());
                press(SDLK_m);
                assert(g.hover == host && g.map);
                if (n == 0)
                    snap("friendMap");
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!g.map && f.guest == id && g.site == host && !g.sim.driving);
                auto parked = g.sim.car;
                for (int step = 0; step < 660 && !g.canIntroduce(); ++step)
                {
                    auto prev = f.point;
                    g.tick({g.canSpeak(host) ? 0. : 1., 0, g.look, n % 2 != 0}, 0, 1. / 60);
                    assert((f.point - prev).length() <= .151);
                    assert(g.city.world.clear(f.point, .22, true));
                    assert(!g.city.world.floorAt(f.point, f.height).water);
                    if (step == 130 && n == 0)
                        snap("friendWalk");
                }
                if (!g.canIntroduce())
                    std::cerr << "Host unreachable " << id << " -> " << host << " gap "
                              << (f.point - g.sim.walker).length() << std::endl;
                assert(g.canIntroduce() && (g.sim.car - parked).length() < .001);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(f.page == Companion::Meet && g.paused);
                if (n == 0)
                {
                    g.tick({}, 0, .12);
                    snap("friendMeet");
                    button(SDL_CONTROLLER_BUTTON_B);
                    assert(!g.paused && g.canIntroduce());
                    press(SDLK_e);
                }
                int option = n % 2 + 1;
                if (n % 4 < 2)
                    button(option == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                else
                    press(option == 1 ? SDLK_1 : SDLK_2);
                funds += option == 1 ? 4000 : 6000;
                assert(f.page == Companion::Report && f.policy(id) == option && g.dispatch.balance == funds);
                assert(g.greetingRange(id) == (option == 1 ? 24 : 12));
                if (n == 0)
                    snap("friendReport");
                press(SDLK_1);
                assert(!f.decide(1) && f.policy(id) == option && g.dispatch.balance == funds);
                press(SDLK_RETURN);
                assert(!f.active() && g.paused && g.visits.open());
                id = host;
            }
            assert(id == 18 && f.done == DistrictJournal::mask);
            restored.read();
            assert(restored.friendWalk.done == f.done && restored.friendWalk.automatic == f.automatic);
            assert(restored.dispatch.balance == funds && restored.freq.shared == g.freq.shared);
            assert(!restored.friendWalk.active() && restored.visits.second == g.visits.second);
            press(SDLK_y);
            press(SDLK_RETURN);
            g.fastTravel(f.host());
            for (int i = 0; i < 210; ++i)
                g.tick({1, 0, g.look, true}, 0, 1. / 60);
            press(SDLK_e);
            assert(f.page == Companion::Walk && g.dispatch.balance == funds);
            press(SDLK_BACKSPACE);
            assert(!f.active());
            std::cout
                << "Verified all 25 introductions, walk continuity, manual and AI outcomes, replay and Alpha 25 restore"
                << std::endl;
        }
        {
            g.onFoot();
            auto& plot = g.garden;
            g.supper = {};
            g.journal.collected = DistrictJournal::mask;
            g.visits.restore(DistrictJournal::mask, 0x55555, g.journal.collected);
            g.friendWalk.restore(DistrictJournal::mask, 0x11111, g.visits);
            g.write();
            restored.read();
            assert(!restored.garden.finished && restored.friendWalk.automatic == 0x11111);
            auto funds = g.dispatch.balance;
            std::set<std::array<int, 3>> recipes;
            auto walk = [&](double forward, double side, int count) {
                for (int i = 0; i < count; ++i)
                {
                    g.tick({forward, side, 0}, 0, .02);
                    assert(plot.clear(plot.feet));
                }
            };
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.fastTravel(id);
                assert(!g.atLift(id));
                if (id == 18)
                    snap("gardenLift");
                for (int i = 0; i < 200; ++i)
                    g.tick({1, 0, g.look}, 0, 1. / 60);
                assert(g.atLift(id));
                auto street = g.sim.walker, car = g.sim.car;
                auto yaw = g.look;
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                if (!plot.inside())
                    std::cerr << "Lift unreachable " << id << std::endl;
                assert(plot.page == Greenhouse::Aisle && plot.id == id && !plot.ready() && !g.paused);
                assert(recipes.insert(plot.goal).second);
                if (id == 18)
                    snap("garden");
                press(SDLK_F1);
                press(SDLK_f);
                press(SDLK_m);
                assert(!g.race.active && !g.map && !g.sim.driving);
                walk(1, 0, 80);
                assert(plot.bed() == 1 && plot.feet.y < -.99);
                press(SDLK_e);
                assert(g.paused && plot.page == Greenhouse::Valves);
                if (id == 18)
                    snap("valves");
                auto initial = plot.water;
                while (plot.water[plot.cursor] > plot.goal[plot.cursor])
                    button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                button(SDL_CONTROLLER_BUTTON_A);
                button(SDL_CONTROLLER_BUTTON_X);
                assert(plot.water == initial);
                press(SDLK_ESCAPE);
                assert(!g.paused && !plot.ready());
                button(SDL_CONTROLLER_BUTTON_A);
                for (int i = 0; i < 32 && !plot.ready(); ++i)
                {
                    if (plot.water[plot.cursor] > plot.goal[plot.cursor])
                    {
                        if (id % 2)
                            press(SDLK_RETURN);
                        else
                            button(SDL_CONTROLLER_BUTTON_A);
                    }
                    else
                        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                    auto& w = plot.water;
                    assert(w[0] + w[1] + w[2] == 9 && *std::min_element(w.begin(), w.end()) >= 0);
                }
                assert(plot.ready() && !g.paused && !plot.deliver(1));
                // Follow the same arrow shown to the player from either side.
                if (id % 2)
                    walk(0, -1, 8);
                for (int i = 0; i < 160 && !plot.atDesk(); ++i)
                {
                    Pos d = plot.waypoint() - plot.feet;
                    walk(d.y / d.length(), d.x / d.length(), 1);
                }
                assert(plot.atDesk());
                button(SDL_CONTROLLER_BUTTON_A);
                assert(plot.page == Greenhouse::Dispatch);
                if (id == 18)
                    snap("crates");
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!plot.policy(id) && g.dispatch.balance == funds);
                press(SDLK_e);
                int policy = id % 2 + 1;
                if (id % 4 < 2)
                    press(policy == 1 ? SDLK_1 : SDLK_2);
                else
                    button(policy == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                funds += policy == 1 ? 6000 : 4000;
                assert(plot.page == Greenhouse::Receipt && plot.policy(id) == policy);
                press(SDLK_2);
                assert(!plot.deliver(2) && g.dispatch.balance == funds);
                if (id == 18)
                    snap("gardenReceipt");
                press(SDLK_RETURN);
                press(SDLK_ESCAPE);
                assert(!g.paused && !plot.inside() && g.look == yaw);
                assert((g.sim.walker - street).length() == 0 && (g.sim.car - car).length() == 0);
                press(SDLK_e);
                assert(plot.ready() && plot.policy(id) == policy);
                button(SDL_CONTROLLER_BUTTON_B);
            }
            restored.read();
            assert(restored.garden.finished == DistrictJournal::mask &&
                   restored.garden.distributed == plot.distributed);
            assert(!restored.garden.inside() && restored.dispatch.balance == funds);
            assert(restored.friendWalk.automatic == 0x11111);
            g.visitDiner();
            g.supper.guest = 9;
            g.supper.page = Supper::Bill;
            g.paused = true;
            press(SDLK_2);
            assert(g.supper.shared(9) && !g.supper.passes && g.dispatch.balance == funds);
            g.supper.guest = 10;
            g.supper.page = Supper::Bill;
            press(SDLK_2);
            assert(g.supper.shared(10) && g.dispatch.balance == funds - Supper::price);
            std::cout
                << "Verified 25 greenhouse lifts, water puzzles, crop allocation, meal costs and Alpha 26 restore"
                << std::endl;
        }
        {
            g.onFoot();
            auto& book = g.bonds;
            auto all = DistrictJournal::mask;
            auto triggerBook = [&] {
                SDL_Event e{};
                e.type = SDL_CONTROLLERAXISMOTION;
                e.caxis.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
                e.caxis.axis = SDL_CONTROLLER_AXIS_TRIGGERLEFT;
                for (int v : {0, 30000, 0})
                {
                    e.caxis.value = v;
                    assert(SDL_PushEvent(&e) == 1);
                    app.events();
                }
            };
            g.journal.collected = all;
            g.visits.restore(all, 0x555555, all);
            g.home = {};
            g.friendWalk = {};
            g.freq = {};
            g.supper = {};
            g.garden.restore(all, 0x11111);
            g.album.shots[0].clear();
            g.hover = DistrictStart;
            button(SDL_CONTROLLER_BUTTON_BACK);
            triggerBook();
            assert(book.page == Bonds::Book && g.paused && !g.map);
            assert(!g.canInvite(DistrictStart));
            button(SDL_CONTROLLER_BUTTON_A);
            assert(book.page == Bonds::Book);
            button(SDL_CONTROLLER_BUTTON_DPAD_UP);
            assert(book.id == DistrictStart + 20);
            button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(g.map && !g.paused && g.hover == DistrictStart);
            press(SDLK_k);
            button(SDL_CONTROLLER_BUTTON_X);
            assert(g.site == DistrictStart && !g.paused && !g.map && book.page == Bonds::Closed);
            g.supper.restore(all, 0, g.visits);
            g.write();
            restored.read();
            assert(!restored.bonds.finished && restored.canInvite(DistrictStart) &&
                   restored.garden.finished == all);
            auto balance = g.dispatch.balance;
            auto open = [&](int who) {
                g.hover = who;
                press(SDLK_m);
                if (who % 2)
                    triggerBook();
                else
                    press(SDLK_k);
                assert(book.id == who && book.page == Bonds::Book && g.canInvite(who));
            };
            auto together = [&] {
                for (int i = 0; i < 280 && book.walked < Bonds::stretch; i++)
                    g.tick({1, 0, g.look}, 0, 1. / 60);
                assert(book.walked == Bonds::stretch && g.sideBySide());
            };
            for (int id = DistrictStart; id < SiteCount; id++)
            {
                open(id);
                if (id == 24)
                    snap("bondBook");
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!g.paused && book.page == Bonds::Walk && g.friendWalk.guest == id && g.site == id);
                if (id == DistrictStart)
                {
                    auto p = g.friendWalk.point;
                    g.friendWalk.point = g.sim.walker + forward(g.look) * 6;
                    g.tick({1, 0, g.look}, 0, .02);
                    assert(!book.walked);
                    g.friendWalk.point = p;
                    press(SDLK_F1);
                    press(SDLK_f);
                    press(SDLK_m);
                    assert(!g.race.active && !g.sim.driving && !g.map);
                    button(SDL_CONTROLLER_BUTTON_START);
                    g.tick({1, 0, g.look}, 0, .1);
                    assert(g.paused && !book.walked);
                    button(SDL_CONTROLLER_BUTTON_START);
                    button(SDL_CONTROLLER_BUTTON_B);
                    assert(!book.finished && !g.friendWalk.active() && !g.paused);
                    open(id);
                    press(SDLK_RETURN);
                }
                press(SDLK_e);
                assert(book.page == Bonds::Walk && !g.paused);
                together();
                if (id == 18)
                    snap("bondWalk");
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(g.paused && book.page == Bonds::Question);
                if (id == 18)
                    snap("bondStory");
                button(SDL_CONTROLLER_BUTTON_A);
                assert(book.leg == 1 && !book.walked && !g.paused);
                together();
                press(SDLK_e);
                assert(book.page == Bonds::Choice);
                if (id == 24)
                    snap("bondChoice");
                press(SDLK_ESCAPE);
                assert(!book.policy(id) && !g.paused);
                press(SDLK_e);
                int option = id % 2 + 1;
                if (id % 4 < 2)
                    press(option == 1 ? SDLK_1 : SDLK_2);
                else
                    button(option == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                assert(book.policy(id) == option && book.page == Bonds::Reply && !book.commit(3 - option));
                if (id == 24)
                    snap("bondReply");
                press(SDLK_RETURN);
                assert(!g.paused && !g.friendWalk.active() && book.page == Bonds::Closed);
                open(id);
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!g.paused && book.page == Bonds::Closed);
                if (option == 2)
                {
                    assert(g.greetingRange(id) == 24 && g.welcome.id == id);
                    for (int i = 0; i < 850; i++)
                        g.tick({}, 0, 1. / 60);
                }
                assert(g.canSpeak(id) && g.dispatch.balance == balance);
            }
            restored.read();
            assert(restored.bonds.finished == all && restored.bonds.scheduled == book.scheduled);
            assert(restored.garden.distributed == 0x11111 && restored.bonds.page == Bonds::Closed);
            open(24);
            button(SDL_CONTROLLER_BUTTON_Y);
            together();
            press(SDLK_e);
            press(SDLK_RETURN);
            together();
            press(SDLK_e);
            assert(book.page == Bonds::Choice);
            press(SDLK_2);
            press(SDLK_RETURN);
            assert(book.page == Bonds::Reply && book.policy(24) == 1 && g.dispatch.balance == balance);
            press(SDLK_RETURN);
            // An appointment made with no greenhouse, survey or introduction history
            // still leaves the three older save fields at their original offsets.
            g.garden = {};
            g.write();
            restored.read();
            assert(!restored.garden.finished && !restored.freq.done && !restored.friendWalk.done);
            assert(restored.bonds.finished == all && restored.bonds.scheduled == book.scheduled);
            std::cout
                << "Verified 25 friendships, both promises, walking distance, replay and Alpha 27 restore"
                << std::endl;
        }
        {
            g.onFoot();
            auto& mirror = g.mirror;
            auto& outfit = g.workshop;
            outfit = {};
            g.post = {};
            g.garden = {};
            g.freq = {};
            g.bonds = {};
            g.friendWalk = {};
            auto funds = g.dispatch.balance;
            g.write();
            restored.mirror.worn.fill(1);
            restored.read();
            assert(restored.mirror.save() == 0);
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            assert(outfit.open && g.paused);
            button(SDL_CONTROLLER_BUTTON_X);
            assert(mirror.open && !mirror.save());
            button(SDL_CONTROLLER_BUTTON_DPAD_UP);
            assert(mirror.field == Mirror::Charm && mirror.frame == Mirror::Bag);
            for (int n = 1; n <= 4; ++n)
            {
                button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                assert(mirror.draft[Mirror::Charm] == n && !g.ownsCharm(n));
                button(SDL_CONTROLLER_BUTTON_A);
                assert(mirror.open && !mirror.save());
                snap("charm" + std::to_string(n));
                assert(app.renderer.subjectLight.count == 1 && app.renderer.subjectLight.radius < 1.);
            }
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!mirror.open && outfit.open && g.paused);
            press(SDLK_TAB);
            assert(mirror.open && mirror.draft == mirror.worn);
            snap("mirrorBase");
            assert(app.renderer.subjectLight.count == 1 && app.renderer.subjectLight.center.z > 1.5);
            for (int n = 0; n < Mirror::Count; n++)
            {
                assert(mirror.field == n);
                for (int j = 1; j <= Mirror::sizes[n]; ++j)
                {
                    press(SDLK_RIGHT);
                    assert(mirror.draft[n] == j % Mirror::sizes[n]);
                    if (n == Mirror::Cut)
                        snap("cut" + std::to_string(j));
                }
                press(SDLK_LEFT);
                assert(mirror.draft[n] == Mirror::sizes[n] - 1);
                press(SDLK_DOWN);
            }
            press(SDLK_ESCAPE);
            assert(!mirror.open && !mirror.save());
            press(SDLK_TAB);
            auto oldAngle = mirror.angle;
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            assert(mirror.angle != oldAngle);
            button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            assert(std::abs(mirror.angle - oldAngle) < .00001);
            button(SDL_CONTROLLER_BUTTON_Y);
            assert(mirror.frame == Mirror::Full);
            press(SDLK_SPACE);
            assert(mirror.frame == Mirror::Face);
            Mirror::Look look = {3, 2, 2, 2, 1, 1, 0};
            for (int field = 0; field < Mirror::Count; ++field)
            {
                for (int j = 0; j < look[field]; ++j)
                    button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            }
            assert(mirror.draft == look && mirror.save() == 0);
            g.write();
            restored.read();
            assert(!restored.mirror.save());
            snap("mirrorPreview");
            button(SDL_CONTROLLER_BUTTON_A);
            assert(mirror.worn == look && !mirror.open && outfit.open && outfit.save() == 1);
            restored.read();
            assert(restored.mirror.worn == look && !restored.bonds.finished && !restored.garden.finished);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && !outfit.open);
            g.fastTravel(18);
            snap("customWalk");
            auto all = DistrictJournal::mask;
            g.journal.collected = all;
            g.visits.restore(all, 0, all);
            g.garden.restore(1, 0);
            assert(g.ownsCharm(1) && !g.ownsCharm(2));
            g.freq.restore(1, 1, g.visits);
            assert(g.ownsCharm(2) && !g.ownsCharm(3));
            g.freq.restore(3, 1, g.visits);
            assert(g.ownsCharm(3) && !g.ownsCharm(4));
            g.bonds.restore(1, 0, g.visits);
            assert(g.ownsCharm(4));
            for (int i = 0; i < 4; i++)
            {
                outfit.owned = 15;
                outfit.equipped = i;
                press(SDLK_i);
                press(SDLK_TAB);
                press(SDLK_UP);
                press(SDLK_RIGHT);
                assert(mirror.draft[Mirror::Charm] == i + 1);
                snap("equipped" + std::to_string(i));
                press(SDLK_RETURN);
                press(SDLK_ESCAPE);
                restored.read();
                look[Mirror::Charm] = i + 1;
                assert(restored.mirror.worn == look && restored.workshop.equipped == i);
                assert(restored.bonds.finished == 1 && restored.freq.shared == 1 &&
                       restored.garden.finished == 1);
                assert(restored.dispatch.balance == funds);
            }
            // A damaged or hand-edited profile must never index a missing mesh.
            mirror.restore(~0u);
            assert(!mirror.save());
            mirror.worn = look;
            g.bonds = {};
            g.write();
            restored.read();
            assert(!restored.mirror.worn[Mirror::Charm] &&
                   restored.mirror.worn[Mirror::Cut] == look[Mirror::Cut]);
            std::cout
                << "Verified seven appearance controls, four keepsakes, preview, cancel, equipment and legacy saves"
                << std::endl;
        }
        {
            g.onFoot();
            auto& kitten = g.cat;
            g.mirror.worn = {2, 1, 0, 0, 0, 0, 0};
            g.write();
            restored.read();
            assert(!restored.cat.friends && restored.mirror.worn == g.mirror.worn);
            auto walk = [&](int frames, double speed = 1.) {
                for (int i = 0; i < frames; i++)
                    g.tick({speed, 0, g.look}, 0, 1. / 60);
            };
            int pads[] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y};
            unsigned patterns = 0;
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.fastTravel(id);
                assert(kitten.id == id && !g.nearCat());
                for (int i = 8; i <= 80; ++i)
                {
                    auto p = AlleyCat::location(id, i * .25, kitten.lateral);
                    auto floor = g.city.world.floorAt(p);
                    assert(!floor.water && !floor.road && g.city.world.clear(p, .18, true));
                }
                walk(350);
                assert(g.nearCat());
                auto pos = g.sim.walker;
                auto yaw = g.look;
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(g.paused && kitten.page == AlleyCat::Observe);
                press(SDLK_f);
                press(SDLK_m);
                assert(!g.sim.driving && !g.map && g.paused);
                if (id == DistrictStart)
                    snap("catObserve");
                press(SDLK_1 + kitten.signal() - 1);
                assert(kitten.progress == 1);
                press(SDLK_1 + kitten.signal() % 3);
                assert(!kitten.progress && kitten.recoil > 0);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!g.paused && !kitten.open() && !kitten.policy(id));
                press(SDLK_e);
                assert(kitten.page == AlleyCat::Observe && !kitten.progress && !kitten.recoil);
                int pattern = 0;
                for (int j = 0; j < 3; ++j)
                {
                    int cue = kitten.signal() - 1;
                    pattern = pattern * 3 + cue;
                    if ((id + j) % 2)
                        button(pads[cue]);
                    else
                        press(SDLK_1 + cue);
                }
                assert(!(patterns & (1u << pattern)));
                patterns |= 1u << pattern;
                assert(kitten.page == AlleyCat::Care);
                press(SDLK_3);
                assert(!kitten.policy(id));
                if (id == DistrictStart)
                    snap("catCare");
                bool ai = id % 2;
                if (ai)
                    button(SDL_CONTROLLER_BUTTON_A);
                else
                    press(SDLK_2);
                assert(kitten.page == AlleyCat::Journal && kitten.policy(id) == (ai ? 1 : 2));
                if (id == DistrictStart)
                    snap("catTagged");
                if (id == DistrictStart + 1)
                    snap("catLocal");
                press(ai ? SDLK_2 : SDLK_1);
                assert(kitten.policy(id) == (ai ? 1 : 2));
                walk(145, 0);
                assert(kitten.purr == 0);
                button(SDL_CONTROLLER_BUTTON_A);
                assert(kitten.purr > 0);
                float samples[2048] = {};
                g.mute = true;
                app.sound.purr(g, samples, 1024);
                auto audible = [&]() {
                    return std::any_of(std::begin(samples), std::end(samples),
                                       [](float v) { return v != 0; });
                };
                assert(!audible());
                g.mute = false;
                app.sound.purr(g, samples, 1024);
                assert(audible());
                press(SDLK_ESCAPE);
                assert(!g.paused && !kitten.open() && g.look == yaw && (g.sim.walker - pos).length() < .001);
                restored.read();
                assert(restored.cat.friends == kitten.friends && restored.cat.tracked == kitten.tracked &&
                       restored.mirror.worn == g.mirror.worn);
                g.fastTravel(id);
                walk(200);
                walk(180, 0);
                assert(ai ? g.nearCat() : kitten.distance == 15.);
                walk(110);
                walk(180, 0);
                assert(g.nearCat());
                press(SDLK_e);
                assert(kitten.page == AlleyCat::Journal);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!g.paused && !kitten.open());
            }
            assert(kitten.friends == DistrictJournal::mask);
            g.mirror = {};
            g.write();
            restored.read();
            assert(!restored.mirror.save() && restored.cat.friends == kitten.friends &&
                   restored.cat.tracked == kitten.tracked);
            restored.cat.restore(1, ~0u);
            assert(restored.cat.tracked == 1);
            std::cout
                << "Verified 25 cat approaches, gesture sequences, care choices, purring, return visits and saves"
                << std::endl;
        }
        {
            g.onFoot();
            auto& train = g.rail;
            auto board = [&](int id, bool controller) {
                press(SDLK_m);
                assert(g.notebookAvailable());
                g.selectDistrict(id);
                if (controller)
                {
                    SDL_Event edge{};
                    edge.type = SDL_CONTROLLERAXISMOTION;
                    edge.caxis.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
                    edge.caxis.axis = SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
                    for (int value : {0, 30000, 0})
                    {
                        edge.caxis.value = value;
                        assert(SDL_PushEvent(&edge) == 1);
                        app.events();
                    }
                }
                else
                    press(SDLK_j);
                assert(train.id == id && train.page == Rail::Aisle && !g.paused && !g.walkingFree() &&
                       !g.map);
            };
            auto steps = [&](int frames, double gas = 1., double steer = 0.) {
                for (int i = 0; i < frames; ++i)
                    g.tick({gas, steer, 0}, 0, 1. / 60);
            };
            g.cat.restore(7, 3);
            g.mirror.worn = {1, 2, 1, 1, 0, 0, 0};
            g.write();
            restored.read();
            assert(restored.cat.friends == 7 && !restored.rail.done && restored.mirror.worn == g.mirror.worn);
            auto start = g.sim.walker;
            double heading = g.look, tilt = g.pitch;
            press(SDLK_m);
            app.hud.screen(1280, 720);
            SDL_Event click{};
            click.type = SDL_MOUSEBUTTONDOWN;
            click.button.button = SDL_BUTTON_LEFT;
            click.button.x = int(((app.hud.width + app.hud.mapSize()) * .5 + 129) * 1280 / app.hud.width);
            click.button.y = int((app.hud.height * .5 - 370 + 683) * 720 / app.hud.height);
            assert(SDL_PushEvent(&click) == 1);
            app.events();
            assert(train.page == Rail::Aisle && !g.map);
            press(SDLK_ESCAPE);
            board(DistrictStart, true);
            snap("railCar");
            steps(57, 0);
            snap("railMoving");
            steps(180, 0, 1);
            assert(train.feet.x < .5 && train.feet.x > .4);
            steps(300);
            assert(Rail::clear(train.feet) && train.feet.y < 0);
            press(SDLK_f);
            press(SDLK_F1);
            press(SDLK_m);
            assert(train.inside() && !g.sim.driving && !g.race.active && !g.map);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && !train.inside() && (start - g.sim.walker).length() < .001 &&
                   heading == g.look && tilt == g.pitch);
            auto balance = g.dispatch.balance;
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                bool ai = id % 2;
                board(id, ai);
                if (id == DistrictStart)
                {
                    steps(350);
                    assert(train.atPanel() && train.feet.y < 5.11);
                    press(SDLK_e);
                    assert(train.page == Rail::Aisle && !train.heard);
                    steps(164, -1.);
                    float samples[2048] = {};
                    g.mute = true;
                    app.sound.carriage(g, samples, 1024);
                    auto quiet = [&]() {
                        return std::all_of(std::begin(samples), std::end(samples),
                                           [](float v) { return v == 0; });
                    };
                    assert(quiet());
                    g.mute = false;
                    app.sound.carriage(g, samples, 1024);
                    assert(!quiet());
                }
                else
                    steps(111);
                assert(train.atRider());
                button(SDL_CONTROLLER_BUTTON_A);
                assert(train.page == Rail::Listen && train.heard && g.paused);
                auto here = train.feet;
                steps(60);
                assert((here - train.feet).length() < .001 && train.speech > .9);
                if (id == DistrictStart)
                    snap("railPassenger");
                press(SDLK_RETURN);
                steps(157);
                press(SDLK_e);
                assert(g.paused && train.page == Rail::Ballot);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(train.page == Rail::Aisle && !train.policy(id));
                button(SDL_CONTROLLER_BUTTON_A);
                if (id == DistrictStart)
                    snap("railChoice");
                if (ai)
                    press(SDLK_1);
                else
                    button(SDL_CONTROLLER_BUTTON_X);
                balance += Rail::stipend;
                assert(train.first && train.page == Rail::Receipt && train.policy(id) == (ai ? 1 : 2));
                if (id == DistrictStart)
                    snap("railReceipt");
                press(ai ? SDLK_2 : SDLK_1);
                assert(g.dispatch.balance == balance && train.policy(id) == (ai ? 1 : 2));
                restored.read();
                assert(restored.dispatch.balance == balance && restored.rail.done == train.done &&
                       restored.rail.direct == train.direct && restored.cat.tracked == 3 &&
                       restored.mirror.worn == g.mirror.worn && restored.memories(id)[7]);
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!g.paused && !train.inside() && g.site == id && g.walkingFree());
                assert(ai ? g.canSpeak(id) : g.atLift(id));
                press(SDLK_e);
                assert(ai ? g.visits.open() : g.garden.inside());
                press(SDLK_ESCAPE);
                assert(!g.paused && g.walkingFree());
                board(id, !ai);
                steps(270);
                press(SDLK_e);
                assert(train.page == Rail::Receipt && !train.first && !train.heard);
                press(SDLK_RETURN);
                assert(g.site == id && !g.paused && !train.inside() && g.dispatch.balance == balance);
            }
            assert(train.done == DistrictJournal::mask);
            g.visits.restore(1, 0, 1);
            g.friendWalk = {};
            g.home = {};
            g.freq = {};
            g.supper = {};
            g.bonds = {};
            g.album.shots[0].clear();
            g.garden.restore(1, 0);
            assert(g.canInvite(DistrictStart));
            g.cat = {};
            g.mirror = {};
            g.write();
            restored.read();
            assert(!restored.mirror.save() && !restored.cat.friends && restored.rail.direct == train.direct);
            restored.rail.restore(3, ~0u);
            assert(restored.rail.direct == 3);
            std::cout
                << "Verified 25 Sait Line rides, aisle collision, conversations, both exits, relationships and Alpha 30 saves"
                << std::endl;
        }
        {
            g.onFoot();
            auto& lens = g.lens;
            g.visits.restore(DistrictJournal::mask, 0, DistrictJournal::mask);
            g.journal.collected = DistrictJournal::mask;
            g.write();
            restored.lens.done = ~0u;
            restored.read();
            assert(!restored.lens.done && !restored.lens.mapped);
            assert(!StreetLens::store(g.save / "missing", 1279, 720));
            assert(!StreetLens::store({}, 1280, 720));
            auto triggerCamera = [&](Uint8 axis = SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
                SDL_Event e{};
                e.type = SDL_CONTROLLERAXISMOTION;
                e.caxis.which = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(app.pad.pad));
                e.caxis.axis = axis;
                for (int value : {0, 30000, 30000, 0})
                {
                    e.caxis.value = value;
                    assert(SDL_PushEvent(&e) == 1);
                }
                app.events();
            };
            // A shared view can be printed and exhibited, but it is never
            // evidence for a portrait assignment, even when entered beside Bora.
            {
                auto original = g.save;
                auto exhibition = g.show;
                g.save = root / "Vista" / "records.txt";
                fs::create_directories(g.save.parent_path());
                g.fastTravel(19);
                g.startWalk(Encounters::spot(19).resident + Welcome::axis(19) * 5., g.look);
                const auto street = g.sim.player();
                const auto balance = g.dispatch.balance;
                const auto time = g.time;
                triggerCamera();
                press(SDLK_UP);
                press(SDLK_f);
                press(SDLK_LEFT);
                lens.turn(.047, -.115);
                const auto local = lens;
                assert(local.id == 19 && g.paused && local.page == StreetLens::Finder);
                auto& p = g.panorama;
                button(SDL_CONTROLLER_BUTTON_LEFTSTICK);
                assert(p.index == 0 && g.flying && lens.id == -1 && !p.still);
                const auto start = g.drone;
                g.tick({}, 0, .2);
                assert((g.drone - start).length() > .02);
                button(SDL_CONTROLLER_BUTTON_RIGHTSTICK);
                const auto held = g.drone;
                g.tick({}, 0, .2);
                assert(p.still && (g.drone - held).length() < .001);
                snap("boraStandard");
                const auto answers = g.visits.second;
                g.visits.second |= DistrictJournal::bit(19);
                snap("boraVoice");
                g.visits.second = answers;
                triggerCamera();
                assert(p.index == 1);
                triggerCamera(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
                assert(p.index == 0);
                press(SDLK_q);
                assert(p.index == Panorama::count - 1);
                // A title introduced after the last atlas bake used to
                // terminate the game only when the guide was visible.
                auto& ui = app.hud;
                assert(ui.glyphs.count(U'돛'));
                auto sail = ui.glyphs.extract(U'돛');
                auto pending = ui.vertices.size();
                ui.text("돛", 0, 0, 16);
                assert(ui.vertices.size() == pending + 6);
                ui.vertices.resize(pending);
                ui.glyphs.insert(std::move(sail));
                for (int i = 0; i < Panorama::count; ++i)
                {
                    press(SDLK_e);
                    g.tick({1.}, 0, .1);
                    g.aim(16. / 9);
                    assert(p.index == i && p.still && g.flying && g.paused);
                    assert(g.city.resident.count(tileOf({p.view().east, -p.view().south})));
                    assert(g.city.center == tileOf(g.drone));
                    const auto [anchor, span] = Renderer::shadowArea(g);
                    assert(anchor.x == p.view().east && anchor.y == p.view().south);
                    assert((span < 200.) == (i == 1 || i == 2 || i == 3 || i == 5 || i == 9));
                    const auto error = g.camera.eye - at(g.drone, g.altitude);
                    assert(error.dot(error) < .0001);
                    Pos uv;
                    double z;
                    assert(!g.framed(uv, z));
                    assert(g.visits.answer(p.view().resident) == 1);
                    assert(std::string(p.view().note[1]) != p.view().note[2]);
                    if (i == 8)
                        snap("jamsilSailGuide");
                }
                press(SDLK_e);
                press(SDLK_r);
                assert(!p.still && p.index == 0);
                button(SDL_CONTROLLER_BUTTON_X);
                button(SDL_CONTROLLER_BUTTON_DPAD_UP);
                button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                assert(lens.film == 1 && lens.zoom == 2 && lens.ev == 0);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(!lens.guides);
                button(SDL_CONTROLLER_BUTTON_A);
                double phase = p.phase;
                press(SDLK_e);
                press(SDLK_ESCAPE);
                g.tick({}, 0, .2);
                assert(lens.pending && p.index == 0 && p.phase == phase);
                snap("scenic");
                assert(lens.page == StreetLens::Finder && !lens.pending && !lens.failed && !lens.done);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!p.active() && !g.flying && g.paused && g.city.center == tileOf(street));
                assert(lens.id == local.id && lens.zoom == local.zoom && lens.film == local.film &&
                       lens.guides == local.guides && lens.focus == local.focus && lens.ev == local.ev &&
                       lens.yaw == local.yaw && lens.pitch == local.pitch);
                press(SDLK_v);
                button(SDL_CONTROLLER_BUTTON_BACK);
                assert(!p.active() && !g.flying && !lens.open() && g.show.page == Exhibition::Floor);
                assert(g.show.files.size() == 1);
                g.show.feet = {0, 1.};
                press(SDLK_e);
                assert(g.show.page == Exhibition::Pick && g.show.preview.present());
                button(SDL_CONTROLLER_BUTTON_B);
                button(SDL_CONTROLLER_BUTTON_B);
                press(SDLK_F6);
                press(SDLK_v);
                assert(p.active());
                press(SDLK_F6);
                assert(!p.active() && !g.flying && !g.paused && !lens.open());
                assert(g.time == time && g.dispatch.balance == balance && !lens.done && !lens.mapped);
                assert((g.sim.player() - street).length() < .001 && !fs::exists(g.save));
                g.show = exhibition;
                g.save = original;
                std::cout << "Verified eleven live viewpoints, paused shutter, controller, exhibition and "
                             "street return"
                          << std::endl;
            }
            g.travel(3);
            triggerCamera();
            press(SDLK_F6);
            assert(g.sim.driving && !lens.open());
            g.onFoot();
            press(SDLK_F6);
            assert(lens.page == StreetLens::Finder && lens.id < 0);
            press(SDLK_F1);
            press(SDLK_m);
            press(SDLK_l);
            assert(!g.map && !g.race.active && g.album.page == Album::Closed);
            double now = g.time;
            g.tick({1.}, 0, .12);
            assert(g.time == now);
            for (int i = 0; i < 9; i++)
            {
                press(SDLK_UP);
                press(SDLK_LEFT);
            }
            assert(lens.ev == -4 && lens.zoom == 6);
            button(SDL_CONTROLLER_BUTTON_Y);
            button(SDL_CONTROLLER_BUTTON_X);
            assert(lens.focus == 1 && lens.film == 1);
            button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            assert(!lens.guides);
            press(SDLK_RETURN);
            snap("freeShotNative");
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            assert(app.renderer.highQuality && app.qualitySaved);
            app.renderer.highQuality = false;
            app.loadGraphics();
            assert(app.renderer.highQuality);
            press(SDLK_RETURN);
            snap("freeShot");
            assert(app.renderer.supersampled && app.renderer.w == 2560 && app.renderer.h == 1440);
            press(SDLK_F7);
            assert(!app.renderer.highQuality);
            assert(!lens.failed && !lens.done && !lens.pending);
            press(SDLK_ESCAPE);
            assert(!g.paused && !lens.open());
            auto initial = g.dispatch.balance;
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                auto p = Encounters::spot(id).resident;
                g.fastTravel(id);
                g.startWalk(p + Welcome::axis(id) * 5., g.look);
                auto originalYaw = g.look;
                if (id == DistrictStart)
                    snap("beforePath");
                triggerCamera();
                assert(lens.page == StreetLens::Finder && lens.id == id);
                button(SDL_CONTROLLER_BUTTON_DPAD_UP);
                assert(lens.zoom == 2);
                Pos uv;
                double z;
                lens.turn(4., 0);
                g.aim(16. / 9);
                assert(!g.framed(uv, z));
                lens.yaw = originalYaw;
                g.aim(16. / 9);
                assert(g.framed(uv, z));
                if (id == DistrictStart)
                {
                    snap("streetLens");
                    auto good = g.save;
                    g.save /= "missing";
                    press(SDLK_RETURN);
                    app.display();
                    assert(lens.failed && lens.page == StreetLens::Finder && !lens.done);
                    g.save = good;
                    press(SDLK_RETURN);
                    snap("streetCredit");
                    assert(lens.page == StreetLens::Credit);
                    button(SDL_CONTROLLER_BUTTON_B);
                    assert(lens.page == StreetLens::Finder && !lens.done);
                }
                button(SDL_CONTROLLER_BUTTON_A);
                app.display();
                if (lens.page != StreetLens::Credit)
                    std::cerr << "Photo " << id << " depth rejected " << lens.obstructed << std::endl;
                assert(!lens.failed && lens.page == StreetLens::Credit);
                bool mapped = id % 2;
                button(mapped ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                assert(lens.page == StreetLens::Receipt && lens.policy(id) == (mapped ? 1 : 2));
                if (mapped)
                    assert(g.greetingRange(id) == 24);
                press(SDLK_1);
                assert(g.dispatch.balance == initial + (id - DistrictStart + 1) * StreetLens::fee);
                press(SDLK_RETURN);
                if (id == DistrictStart + 1)
                {
                    press(SDLK_t);
                    press(SDLK_t);
                    press(SDLK_t);
                    assert(lens.film == 3);
                    snap("silver");
                    press(SDLK_RETURN);
                    app.display();
                    assert(lens.page == StreetLens::Finder);
                }
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!lens.open() && !g.paused && g.look == originalYaw);
                if (id == DistrictStart)
                    snap("afterPath");
            }
            restored.read();
            assert(lens.done == DistrictJournal::mask && restored.lens.done == lens.done &&
                   restored.lens.mapped == lens.mapped && restored.rail.direct == g.rail.direct &&
                   restored.dispatch.balance == initial + 25 * StreetLens::fee);
            restored.lens.restore(1, ~0u, g.visits);
            assert(restored.lens.mapped == 1);
            std::cout
                << "Verified 25 street compositions, controller, photo export, both credits, one payment and legacy saves"
                << std::endl;
        }
        {
            g.onFoot();
            auto& gallery = g.show;
            // Read an Alpha 32 save and use the actual street shots exported above.
            g.write();
            restored.show.policy = 2;
            restored.read();
            assert(!restored.show.policy && !restored.show.total());
            const auto initial = g.dispatch.balance;
            auto street = g.sim.player();
            double look = g.look, pitch = g.pitch;
            press(SDLK_F6);
            button(SDL_CONTROLLER_BUTTON_BACK);
            assert(gallery.page == Exhibition::Floor && !g.paused && !g.canPhotograph());
            assert(gallery.files.size() >= 3 && !gallery.total() && !gallery.clear(Exhibition::host));
            snap("galleryEmpty");
            gallery.feet = {3.42, -3.68};
            press(SDLK_e);
            press(SDLK_2);
            assert(!gallery.policy && gallery.page == Exhibition::Opening);
            button(SDL_CONTROLLER_BUTTON_B);
            gallery.feet = {0, -4.42};
            for (int i = 0; i < 120; ++i)
                g.tick({1., 0., 0.}, 0, 1. / 60);
            assert(gallery.nearby() == 1);
            press(SDLK_e);
            assert(gallery.page == Exhibition::Pick && gallery.preview.present());
            snap("galleryPick");
            button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            assert(gallery.selection == 2);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!gallery.wall[1] && gallery.page == Exhibition::Floor);
            for (int i = 0; i < 3; ++i)
            {
                gallery.feet = {Exhibition::center(i), 1.};
                button(SDL_CONTROLLER_BUTTON_A);
                assert(gallery.slot == i && gallery.selection == i + 1);
                if (i == 1)
                {
                    press(SDLK_LEFT);
                    press(SDLK_RETURN);
                    assert(gallery.duplicate() && gallery.page == Exhibition::Pick);
                    press(SDLK_RIGHT);
                }
                button(SDL_CONTROLLER_BUTTON_A);
                restored.read();
                assert(gallery.page == Exhibition::Floor && restored.show.wall == gallery.wall &&
                       gallery.wall[i] == gallery.files[i]);
            }
            gallery.feet = {0, -4.42};
            snap("galleryHung");
            const auto triptych = gallery.wall;
            for (int choice : {1, 2})
            {
                gallery.feet = {3.42, -3.68};
                press(SDLK_e);
                assert(gallery.page == Exhibition::Opening);
                button(choice == 1 ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                assert(gallery.page == Exhibition::Review && gallery.policy == choice);
                restored.read();
                assert(restored.show.policy == choice && restored.show.wall == triptych);
                assert(restored.dispatch.balance == initial + Exhibition::fee &&
                       restored.lens.done == g.lens.done);
                press(SDLK_RETURN);
                press(SDLK_e);
                press(SDLK_1);
                assert(gallery.page == Exhibition::Review && g.dispatch.balance == initial + Exhibition::fee);
                press(SDLK_RETURN);
                gallery.feet = {3.43, .21};
                assert(gallery.nearby() == 5);
                gallery.feet = {3.43, .92};
                assert(gallery.nearby() == 5);
                gallery.feet = {3.43, 2.17};
                assert(gallery.nearby() == 2);
                for (int i = 0; i < 3; ++i)
                {
                    gallery.feet = Exhibition::guests[i] + forward(Exhibition::facing[i]);
                    assert(gallery.clear(gallery.feet) && !gallery.clear(Exhibition::guests[i]));
                    press(SDLK_e);
                    assert(gallery.page == Exhibition::Conversation && gallery.speaker == i);
                    assert(std::string(gallery.memory(1)) != gallery.memory(2));
                    if (i == 1)
                        snap(choice == 1 ? "galleryAuto" : "galleryMemory");
                    press(SDLK_ESCAPE);
                }
                gallery.feet = {0, -4.42};
                snap(choice == 1 ? "galleryBlue" : "galleryWarm");
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!gallery.inside() && !g.paused && g.look == look && g.pitch == pitch &&
                       (g.sim.player() - street).length() < .001);
                press(SDLK_F6);
                for (int i = 0; i < 6 && g.lens.film != 3 + choice; ++i)
                    button(SDL_CONTROLLER_BUTTON_X);
                assert(g.lens.film == 3 + choice);
                snap(choice == 1 ? "celadon" : "apricot");
                press(SDLK_t);
                assert(!g.lens.film);
                press(SDLK_g);
                assert(gallery.mounted[1].present() && gallery.total() == 3);
                if (choice == 1)
                {
                    // Branch from the identical pre-opening state.
                    gallery.restore(0, triptych);
                    g.dispatch.balance = initial;
                }
            }
            // Step past Gaeul to reach the print before taking it down.
            gallery.feet = {Exhibition::center(0), 1.};
            assert(gallery.nearby() == 4);
            for (int i = 0; i < 25; ++i)
                g.tick({1., 0., 0.}, 0, 1. / 60);
            assert(gallery.nearby() == 0);
            press(SDLK_e);
            assert(gallery.page == Exhibition::Pick && gallery.slot == 0);
            press(SDLK_LEFT);
            press(SDLK_RETURN);
            assert(gallery.total() == 2 && fs::exists(Exhibition::file(gallery.root, triptych[0])));
            press(SDLK_ESCAPE);
            restored.read();
            assert(restored.show.total() == 2 && restored.show.policy == 2);
            // A moved profile with a single padded 3x2 BMP and a truncated one.
            auto profile = root / "small" / "records.txt";
            auto dir = profile.parent_path() / "StreetPhotos";
            for (auto id : {11, 22})
            {
                auto file = Exhibition::file(dir, id);
                fs::create_directories(file.parent_path());
                std::ofstream out(file, std::ios::binary);
                auto header = Album::header(3, 2);
                out.write(reinterpret_cast<const char*>(header.data()), header.size());
                unsigned char pixels[24] = {64, 72, 201, 64,  72, 201, 64,  72, 201, 0,  0,
                                            0,  16, 32,  196, 16, 32,  196, 16, 32,  196};
                out.write(reinterpret_cast<const char*>(pixels), id == 11 ? 24 : 23);
            }
            Exhibition tiny;
            tiny.restore(2, {11, 11, -1});
            assert(tiny.total() == 1);
            tiny.enter(profile, 0, 0);
            assert(tiny.files.size() == 1 && tiny.mounted[0].tone == 1);
            auto& rgb = tiny.mounted[0].bgr;
            assert(rgb.front() == 16 && rgb[3 * 512] == 64 &&
                   rgb[3 * (Exhibition::width * 575 + 512) + 1] == 32);
            tiny.feet = {0, 1};
            tiny.inspect();
            tiny.select(-5);
            assert(tiny.duplicate() && !tiny.hang());
            tiny.enter(root / "absent" / "records.txt", 0, 0);
            assert(tiny.policy == 2 && !tiny.total() && tiny.files.empty());
            std::cout
                << "Verified walkable exhibition, rehang, guests, both films, keyboard, controller and missing photos"
                << std::endl;
        }
        {
            g.onFoot();
            auto& relay = g.relay;
            g.write();
            restored.relay.restore(255, 255);
            restored.read();
            assert(!restored.relay.done && !restored.relay.paper);
            const auto photos = g.show.wall;
            const auto cash = g.dispatch.balance;
            int count = g.helped;
            // Walk the offered path using normal collision and fixed-step controls.
            auto approach = [&]() {
                auto d = relay.travelAxis();
                for (int i = 0; i < 450 && !g.atRelay(); ++i)
                    g.tick({1., 0, std::atan2(d.x, d.y), true}, 0, 1. / 60);
                assert(g.atRelay() && !g.sim.driving);
            };
            auto offer = [&](int kind) {
                g.onFoot();
                g.street = {};
                g.updateStreet(0);
                for (const auto& person : g.street.people)
                {
                    if (Request::identity(person.seed) != kind)
                        continue;
                    auto stand = person.point + person.axis * 1.9;
                    if (!g.city.world.clear(stand, .48))
                        continue;
                    g.sim.walker = stand;
                    g.sim.walkerZ = g.city.world.elevation(stand);
                    if (g.contact() != &person || g.neighbour() != -1 || g.atDiner())
                        continue;
                    button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                    if (g.request.phase == Request::Offer && (relay.length >= 8 || relay.known(kind)))
                        return;
                    if (g.paused)
                        press(SDLK_ESCAPE);
                }
                assert(false && "Missing pavement client");
            };
            offer(2);
            assert(g.request.preview.live());
            button(SDL_CONTROLLER_BUTTON_Y);
            assert(relay.ledger);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!relay.ledger && g.request.phase == Request::Offer);
            snap("relayOffer");
            press(SDLK_SPACE);
            assert(!g.paused && relay.page == Relay::Outbound && !g.dispatch.directions.live());
            press(SDLK_f);
            press(SDLK_e);
            assert(!g.sim.driving && relay.page == Relay::Outbound);
            button(SDL_CONTROLLER_BUTTON_START);
            assert(g.paused);
            button(SDL_CONTROLLER_BUTTON_START);
            button(SDL_CONTROLLER_BUTTON_B);
            assert(!g.paused && !relay.active() && !relay.done);
            // Both outcomes for each of the eight clients. Only completed
            // receipts persist, even if the player cancels the trip halfway.
            for (bool manual : {false, true})
            {
                relay.restore(0, 0);
                g.dispatch.balance = cash;
                g.helped = count;
                for (int kind = 0; kind < 8; ++kind)
                {
                    offer(kind);
                    assert(g.request.kind == kind);
                    assert(Performance::line(g)[0] == g.request.note().line);
                    for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
                    {
                        g.aim(ratio);
                        auto delta = at(relay.giver.point, relay.giver.h + 1.615 * Encounters::scale(relay.giver.seed))
                                     - g.camera.eye;
                        auto depth = delta.dot(g.camera.front);
                        assert(depth > .7 && depth < 2.15);
                        auto x = delta.dot(g.camera.across) * g.camera.scale / (depth * ratio);
                        auto y = delta.dot(g.camera.up) * g.camera.scale / depth;
                        assert(std::abs(x) < .39 && y > -.1 && y < .57);
                    }
                    button(SDL_CONTROLLER_BUTTON_X);
                    assert(relay.page == Relay::Outbound && !g.paused);
                    if (kind == 2)
                        snap("relayWalk");
                    approach();
                    button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                    assert(relay.page == Relay::Decide && g.paused);
                    if (kind == 2)
                    {
                        snap("relayLocker");
                        button(SDL_CONTROLLER_BUTTON_B);
                        assert(relay.page == Relay::Outbound && !g.paused);
                        press(SDLK_e);
                    }
                    button(manual ? SDL_CONTROLLER_BUTTON_X : SDL_CONTROLLER_BUTTON_A);
                    if (manual)
                    {
                        assert(relay.page == Relay::Returning && !relay.known(kind));
                        if (kind == 2)
                            snap("relayReturn");
                        approach();
                        press(SDLK_e);
                    }
                    assert(relay.page == Relay::Result && relay.known(kind) && relay.returning() == manual);
                    auto delivered = Performance::line(g);
                    assert(manual ? delivered[0] == relay.reply() : delivered[0].empty());
                    if (kind == 2)
                        snap(manual ? "relayPaper" : "relayAI");
                    const auto expected = cash + (kind + 1) * Relay::fee(manual);
                    g.finishRelay();
                    assert(g.dispatch.balance == expected && g.helped == count + kind + 1);
                    button(SDL_CONTROLLER_BUTTON_A);
                    assert(!relay.active() && !g.paused);
                    restored.read();
                    assert(restored.relay.done == relay.done && restored.relay.paper == relay.paper &&
                           restored.dispatch.balance == expected && restored.show.wall == photos &&
                           restored.rail.done == g.rail.done && restored.lens.done == g.lens.done);
                }
                assert(relay.done == 255 && relay.paper == (manual ? 255u : 0u));
                offer(2);
                press(SDLK_TAB);
                assert(relay.ledger);
                if (manual)
                    snap("relayLedger");
                button(SDL_CONTROLLER_BUTTON_A);
                assert(!relay.ledger && g.request.phase == Request::Offer);
                assert(!relay.length);
                press(SDLK_SPACE);
                assert(!relay.active() && g.request.phase == Request::Offer);
                press(SDLK_RETURN);
                assert(g.request.active() && g.dispatch.directions.live());
            }
            relay.restore(0x101, ~0u);
            assert(relay.done == 1 && relay.paper == 1);
            relay.restore(0, 0);
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.onFoot();
                g.fastTravel(id);
                // Find a local resident with a dry route and walk both ways.
                for (auto& person : g.street.people)
                {
                    Pos stand = person.point + person.axis * 1.9;
                    if (!g.city.world.clear(stand, .48))
                        continue;
                    g.sim.walker = stand;
                    g.sim.walkerZ = g.city.world.elevation(stand);
                    if (!g.inReach(person.point, 3.6))
                        continue;
                    relay.plan(g.city.world, g.sim, person);
                    if (relay.length >= 10.)
                        break;
                }
                assert(relay.start());
                approach();
                relay.page = Relay::Returning;
                approach();
                relay.stop();
            }
            std::cout
                << "Verified 25 reversible pavement routes, 8 clients, 16 outcomes, repeat prevention, gamepad, driving and Alpha 33 migration"
                << std::endl;
            // Start from an Alpha 34 profile. Unlock one side of each interview
            // in each pass and make a different arrangement for every guest.
            auto& fm = g.fm;
            g.onFoot();
            assert(!fm.enter(relay, 2, 0., 0.));
            auto walkTo = [&](Pos point) {
                for (int i = 0; i < 200 && (point - fm.feet).length() > .05; ++i)
                {
                    auto d = point - fm.feet;
                    g.tick({1., 0, std::atan2(d.x, d.y)}, 0., 1. / 60.);
                    assert(Airwave::clear(fm.feet));
                }
                assert((point - fm.feet).length() < .06);
            };
            for (bool local : {false, true})
            {
                fm = {};
                relay.restore(255, local ? 255 : 0);
                g.write();
                restored.read();
                assert(restored.relay.done == 255 && restored.fm.total() == 0);
                auto before = g.dispatch.balance;
                for (int k = 0; k < 8; k++)
                {
                    offer(k);
                    auto street = g.sim.walker;
                    press(SDLK_TAB);
                    assert(relay.ledger && fm.id == k);
                    button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                    assert(fm.id == (k + 1) % 8);
                    press(SDLK_UP);
                    button(SDL_CONTROLLER_BUTTON_X);
                    assert(fm.page == Airwave::Floor && fm.id == k && !g.walkingFree() && !g.paused);
                    assert(Request::identity(fm.seed) == k);
                    if (k == 2)
                        snap("radioFloor");
                    walkTo({-1.64, -.52});
                    button(SDL_CONTROLLER_BUTTON_A);
                    assert(fm.page == Airwave::Interview && g.paused);
                    if (k == 2)
                        snap(local ? "paperGuest" : "autoGuest");
                    press(SDLK_RETURN);
                    assert(fm.briefed);
                    walkTo({1.38, -.52});
                    press(SDLK_e);
                    assert(fm.page == Airwave::Edit);
                    press(SDLK_RETURN);
                    assert(!fm.ready() && fm.page == Airwave::Edit);
                    unsigned mask = Airwave::required(k) | (1u << ((k + 4) % 8));
                    for (int i = 0; i < 3; i++)
                    {
                        for (int j = 0; j < 8; j++)
                        {
                            if (mask & (1u << (8 * i + j)))
                                button(SDL_CONTROLLER_BUTTON_X);
                            button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                        }
                        button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
                    }
                    assert(fm.ready() && fm.draft == mask);
                    if (!k)
                        snap("radioEdit");
                    press(SDLK_RETURN);
                    assert(fm.page == Airwave::Consent);
                    button(SDL_CONTROLLER_BUTTON_B);
                    assert(fm.page == Airwave::Edit && !fm.recorded());
                    button(SDL_CONTROLLER_BUTTON_A);
                    button(local ? SDL_CONTROLLER_BUTTON_X : SDL_CONTROLLER_BUTTON_A);
                    assert(fm.page == Airwave::Encore && !fm.publish(local) && fm.total() == k + 1);
                    assert(fm.records[k] == (mask | (local ? Airwave::local : 0)));
                    restored.read();
                    assert(restored.fm.records == fm.records && restored.relay.paper == relay.paper &&
                           restored.show.wall == photos);
                    assert(restored.dispatch.balance == before + Airwave::fee * (k + 1));
                    button(SDL_CONTROLLER_BUTTON_A);
                    press(SDLK_ESCAPE);
                    assert(!fm.inside() && !g.paused && (g.sim.walker - street).length() < .001);
                }
                offer(2);
                press(SDLK_TAB);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(fm.listening == 2 && bool(fm.transcript(relay)) == !local);
                press(SDLK_SPACE);
                walkTo({-1.64, -.52});
                press(SDLK_e);
                assert(fm.page == Airwave::Encore && g.dispatch.balance == before + 8 * Airwave::fee);
                press(SDLK_ESCAPE);
                press(SDLK_ESCAPE);
                assert(!fm.inside() && g.walkingFree());
                Audio audio;
                float mix[4800]{};
                g.mute = true;
                audio.playAirwave(g, mix, 2400);
                for (float s : mix)
                    assert(s == 0.);
                g.mute = false;
                audio.playAirwave(g, mix, 2400);
                double peak = 0, stereo = 0;
                for (int i = 0; i < 4800; i += 2)
                {
                    peak = std::max(peak, std::abs(double(mix[i])));
                    stereo += std::abs(mix[i] - mix[i + 1]);
                }
                assert(peak > .001 && peak < 1. && stereo > .01);
                offer(2);
                press(SDLK_TAB);
                press(SDLK_r);
                assert(fm.listening == -1);
                press(SDLK_ESCAPE);
                press(SDLK_ESCAPE);
            }
            auto malformed = fm.records;
            malformed[0] = ~0u;
            malformed[1] = Airwave::local;
            relay.restore(3, 0);
            fm.restore(relay, malformed);
            assert(!fm.total());
            std::cout
                << "Verified eight studio guests, 16 broadcasts, beat grid, stereo replay, collisions, ledger, fee and Alpha 34 saves"
                << std::endl;
        }
        {
            g.onFoot();
            auto& stove = g.stall;
            g.relay.restore(4, 4);
            g.fm.records[2] = Airwave::required(2) | Airwave::local;
            g.write();
            restored.stall.restore(~0u, ~0u, ~0u);
            restored.read();
            assert(!restored.stall.done && restored.fm.records[2] == g.fm.records[2]);
            auto approachCart = [&](int id) {
                g.fastTravel(id);
                auto p = Hotteok::point(id), f = Hotteok::front(id);
                if (id == 12)
                {
                    auto heading = g.look;
                    auto delta = p - g.sim.walker;
                    g.look = std::atan2(delta.x, delta.y);
                    snap("cartApproach");
                    auto& hud = app.hud;
                    hud.tags.prepare(g, hud.width, hud.height);
                    const auto marker = hud.meetingGuide(g, id);
                    assert(marker.x > 0);
                    const auto rect = StreetLabels::extent(marker);
                    // The mission is in the upper right, food and services
                    // are now next to the balance in the lower right.
                    assert(rect.right <= hud.width - 342 || rect.top >= 170.);
                    assert(rect.right <= hud.width - 318 || rect.bottom <= hud.height - 216.);
                    app.hud.flush();
                    g.look = heading;
                }
                for (double d : {-.94, 0., .94})
                    for (double side : {-.42, 0., .42})
                    {
                        auto q = p + Welcome::axis(id) * d + f * side;
                        auto floor = g.city.world.floorAt(q);
                        assert(!floor.road && !floor.water && g.city.world.freeAt(q, .22, floor.h));
                    }
                for (int i = 0; i < 125 && !g.atCart(id); i++)
                    g.tick({1., 0, g.look}, 0, 1. / 60.);
                assert(g.atCart(id) && !g.sim.driving);
                button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
                assert(stove.page == Hotteok::Offer && stove.id == id);
            };
            auto finishBatch = [&]() {
                for (int step = 0; step < 800 && stove.page == Hotteok::Grill; step++)
                {
                    g.tick({}, 0, .05);
                    if (stove.ready(stove.slot))
                    {
                        if (stove.id % 2)
                            button(SDL_CONTROLLER_BUTTON_A);
                        else
                            press(SDLK_1 + stove.slot);
                    }
                }
                assert(stove.page == Hotteok::Share);
            };
            for (bool ai : {false, true})
            {
                stove = {};
                for (int id = DistrictStart; id < SiteCount; id++)
                {
                    auto cash = g.dispatch.balance;
                    approachCart(id);
                    auto old = g.sim.walker;
                    int fee = 6000 + stove.tip();
                    bool burn = id == DistrictStart;
                    if (burn)
                    {
                        press(SDLK_RETURN);
                        press(SDLK_ESCAPE);
                        assert(stove.page == Hotteok::Break);
                        g.tick({}, 0, 3.);
                        assert(!stove.age);
                        button(SDL_CONTROLLER_BUTTON_X);
                        assert(!stove.open() && !g.paused && g.dispatch.balance == cash);
                        press(SDLK_e);
                        button(SDL_CONTROLLER_BUTTON_Y);
                        assert(stove.slow);
                    }
                    button(SDL_CONTROLLER_BUTTON_A);
                    assert(stove.page == Hotteok::Grill && g.paused);
                    if (burn)
                    {
                        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                        assert(stove.slot == 1);
                        press(SDLK_LEFT);
                        g.tick({}, 0, .1);
                        assert(stove.age == .05 && !stove.turn(0));
                        for (int i = 0; i < 110; i++)
                            g.tick({}, 0, .1);
                        assert(stove.burnt(0));
                        press(SDLK_1);
                        assert(stove.misses == 1 && !stove.cakes[0].heat);
                    }
                    if (id == 10)
                    {
                        g.tick({}, 0, 2.76);
                        assert(stove.ready(stove.slot));
                        snap("pans");
                        float mix[2400]{};
                        Audio audio;
                        g.mute = false;
                        audio.panSound(g, mix, 1200);
                        double power = 0, separation = 0;
                        for (int i = 0; i < 2400; i += 2)
                        {
                            power += std::abs(mix[i]);
                            separation += std::abs(mix[i] - mix[i + 1]);
                        }
                        assert(power > 1 && separation > .1);
                    }
                    finishBatch();
                    button(ai ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_X);
                    assert(stove.policy(id) == (ai ? 1 : 2) && stove.page == Hotteok::Receipt &&
                           g.memories(id)[8]);
                    assert(stove.earned == fee + (burn ? 0 : 2000) &&
                           g.dispatch.balance == cash + stove.earned);
                    assert(!stove.settle(2));
                    if (id == 10)
                        snap(ai ? "ordered" : "walkup");
                    press(SDLK_RETURN);
                    assert(!stove.open() && !g.paused && (old - g.sim.walker).length() < .001);
                    restored.read();
                    assert(restored.stall.done == stove.done && restored.stall.clean == stove.clean &&
                           restored.stall.reserved == stove.reserved);
                    assert(restored.dispatch.balance == g.dispatch.balance &&
                           restored.fm.records == g.fm.records && restored.relay.paper == 4);
                }
                assert(std::popcount(stove.done) == 25 && std::popcount(stove.clean) == 24);
                assert(stove.tip() == (ai ? 0 : 1500) && std::abs(stove.margin() - (ai ? 2.7 : 1.8)) < .001);
                auto cash = g.dispatch.balance;
                for (int i = 0; i < 2; i++)
                {
                    approachCart(DistrictStart);
                    press(SDLK_RETURN);
                    finishBatch();
                    assert(!stove.settle(ai ? 2 : 1));
                    press(SDLK_RETURN);
                    assert(stove.earned == (i ? 0 : 2000) && g.dispatch.balance == cash + 2000);
                    press(SDLK_RETURN);
                }
                auto f = Hotteok::front(DistrictStart);
                for (int i = 0; i < 60; i++)
                    g.tick({1., 0, std::atan2(-f.x, -f.y)}, 0, 1. / 60.);
                assert(!Hotteok::contains(DistrictStart, g.sim.walker));
            }
            stove.restore(0x80000001, ~0u, ~0u);
            assert(stove.done == 1 && stove.clean == 1 && stove.reserved == 1);
            g.relay = {};
            g.fm = {};
            g.write();
            restored.read();
            assert(restored.stall.done == 1 && !restored.fm.total() && !restored.relay.done);
            press(SDLK_f);
            assert(!stove.open());
            std::cout
                << "Verified 25 hotteok approaches, 50 choices, grill timing, stereo, reheating, controls, fees and Alpha 35 saves"
                << std::endl;
        }
        {
            // A friend's keepsake survives without touching the exhibition, solo
            // portrait or the legacy Alpha 36 save format.
            g.onFoot();
            g.journal.collected = DistrictJournal::mask;
            g.visits.restore(g.journal.collected, 4, g.journal.collected);
            g.garden = {};
            g.bonds = {};
            g.friendWalk = {};
            g.home = {};
            g.supper = {};
            g.rail = {};
            g.freq = {};
            g.stall.restore(DistrictJournal::mask, 4, 1);
            g.write();
            auto oldRecords = bytes(g.save.string());
            auto solo = Album::file(g.save, 0);
            auto soloBefore = fs::exists(solo) ? bytes(solo.string()) : std::vector<uint8_t>{};
            auto cash = g.dispatch.balance;
            auto& t = g.together;
            auto& a = t.photos;
            assert(!a.total());
            for (int id = DistrictStart; id < SiteCount; ++id)
            {
                g.fastTravel(id);
                g.bringFriend(id);
                if (id == DistrictStart)
                {
                    auto p = g.friendWalk.point;
                    g.friendWalk.point = g.sim.walker + Pos{4., 0};
                    press(SDLK_l);
                    assert(!t.open());
                    g.friendWalk.point = p;
                }
                g.weather = id % 4;
                g.view = id % 3;
                auto feet = g.sim.walker, friendFeet = g.friendWalk.point;
                button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
                assert(g.paused && t.live() && a.district() == id);
                if (id % 3 == 0)
                    button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                if (id % 3 == 1)
                    press(SDLK_LEFT);
                assert(t.pose == (id + 2) % 3);
                button(SDL_CONTROLLER_BUTTON_DPAD_UP);
                button(SDL_CONTROLLER_BUTTON_X);
                assert(a.film == 1 && a.zoom == 2);
                double yaw = t.yaw;
                button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
                assert(t.yaw > yaw);
                press(SDLK_a);
                g.tick({1., 1., 0}, 0, .25);
                assert(std::abs(t.yaw - yaw) < 1e-6 && t.age > .2);
                if (id == DistrictStart)
                {
                    snap("fivePose");
                    press(SDLK_LEFT);
                    snap("peacePose");
                    press(SDLK_RIGHT);
                    // Put an actual vehicle between both faces and the lens.
                    Flow::Car car{};
                    car.path.len = 1.;
                    car.p = g.sim.walker + forward(t.yaw) * 1.01;
                    car.h = g.sim.walkerZ + .87;
                    car.yaw = t.yaw + 1.57079633;
                    g.flow.cars.push_back(car);
                    press(SDLK_RETURN);
                    app.display();
                    assert(t.blocked && t.live() && !a.exposing && !a.total());
                    g.flow.cars.pop_back();
                }
                button(SDL_CONTROLLER_BUTTON_A);
                app.display();
                assert(glGetError() == GL_NO_ERROR);
                if (a.page != Album::Review)
                    std::cerr << "Photo blocked at " << id << "\n";
                assert(a.page == Album::Review && a.shots[Album::count].size() == Together::Prints::bytes);
                Encounters opposite;
                opposite.restore(g.visits.met, g.visits.second ^ DistrictJournal::bit(id), g.visits.met);
                assert(std::string(t.note(g.visits)) != t.note(opposite));
                if (id == DistrictStart)
                {
                    assert(app.sound.shutter == 0.);
                    std::vector<float> output(4800);
                    g.mute = false;
                    app.sound.release(g, output.data(), 2400);
                    assert(*std::max_element(output.begin(), output.end()) > .05f);
                    std::fill(output.begin(), output.end(), 0.f);
                    g.mute = true;
                    app.sound.release(g, output.data(), 2400);
                    assert(*std::max_element(output.begin(), output.end()) == 0.f);
                    g.mute = false;
                    button(SDL_CONTROLLER_BUTTON_B);
                    assert(t.live() && !a.total());
                    press(SDLK_RETURN);
                    app.display();
                    auto saved = g.save;
                    g.save.clear();
                    press(SDLK_RETURN);
                    assert(a.error && a.page == Album::Review && !a.total());
                    g.save = saved;
                }
                press(SDLK_RETURN);
                assert(a.page == Album::Book && t.has(id) && g.memories(id)[9] && g.canInvite(id));
                assert(a.total() == id - DistrictStart + 1 && g.dispatch.balance == cash);
                button(SDL_CONTROLLER_BUTTON_B);
                assert(!g.paused && !t.open() && g.friendWalk.page == Companion::Walk);
                assert((feet - g.sim.walker).length() == 0 &&
                       (friendFeet - g.friendWalk.point).length() == 0);
                press(SDLK_BACKSPACE);
            }
            assert(bytes(g.save.string()) == oldRecords);
            if (!soloBefore.empty())
                assert(bytes(solo.string()) == soloBefore);
            restored.read();
            assert(restored.together.photos.total() == 25 && restored.stall.reserved == 4);
            for (int j = 0; j < 25; j++)
                assert(a.shots[j] == restored.together.photos.shots[j]);
            g.hover = DistrictStart;
            press(SDLK_m);
            press(SDLK_k);
            assert(g.bonds.page == Bonds::Book);
            g.bonds.id = DistrictStart;
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            assert(a.page == Album::Book && a.selected == 0);
            snap("pairMemory");
            press(SDLK_ESCAPE);
            assert(!t.open() && g.paused && g.bonds.page == Bonds::Book);
            snap("pairBook");
            press(SDLK_RETURN);
            assert(g.bonds.page == Bonds::Walk);
            g.bonds.walked = 3.;
            press(SDLK_l);
            assert(t.live());
            g.tick({1., 0, 0}, 0, .5);
            press(SDLK_ESCAPE);
            assert(!g.paused && !t.open() && g.bonds.walked == 3.);
            press(SDLK_l);
            press(SDLK_RETURN);
            app.display();
            assert(a.page == Album::Review);
            press(SDLK_RETURN);
            assert(a.total() == 25 && g.dispatch.balance == cash &&
                   a.shots[0] != restored.together.photos.shots[0]);
            press(SDLK_RETURN);
            press(SDLK_BACKSPACE);
            // Damaged prints do not free or corrupt unrelated slots.
            auto first = Together::Prints::file(g.save, 0);
            std::ofstream(first, std::ios::binary) << "short";
            restored.read();
            assert(!restored.together.has(DistrictStart) && restored.together.photos.total() == 24);
            assert(restored.stall.reserved == 4 && restored.visits.met == g.visits.met);
            std::cout
                << "Verified 25 pair prints, three poses, depth rejection, retakes, invitation, replay and Alpha 36 saves"
                << std::endl;
        }

        {
            // Ticket zero. Walk the entire investigation using the same shortcuts as a new player.
            g.onFoot();
            g.visits = {};
            g.journal = {};
            g.shelter = {};
            g.appeal = {};
            g.supper = {};
            g.stall = {};
            g.garden = {};
            g.home = {};
            g.lens = {};
            g.freq = {};
            g.friendWalk = {};
            g.rail = {};
            g.bonds = {};
            g.together = {};
            g.album = {};
            g.write();
            auto& a = g.appeal;
            restored.appeal.started = true;
            restored.read();
            assert(!restored.appeal.started);
            button(SDL_CONTROLLER_BUTTON_B);
            button(SDL_CONTROLLER_BUTTON_BACK);
            assert(a.page == Appeal::File && !a.started);
            press(SDLK_DOWN);
            press(SDLK_RETURN);
            assert(a.open() && !a.started);
            press(SDLK_ESCAPE);
            press(SDLK_e);
            press(SDLK_g);
            assert(a.page == Appeal::Statement && !a.started);
            auto quote = Performance::line(g);
            assert(quote[0] == a.lines(g.visits).first && quote[1] == a.lines(g.visits).second);
            g.interviewAge = 4.25;
            snap("inquiry");
            button(SDL_CONTROLLER_BUTTON_B);
            assert(g.interviewAge == 0 && Performance::line(g)[0] == g.shelter.lines().first);
            assert(!a.open() && g.paused && g.shelter.open());
            button(SDL_CONTROLLER_BUTTON_BACK);
            button(SDL_CONTROLLER_BUTTON_A);
            assert(a.active() && a.cursor == Appeal::Suan && !g.shelter.accepted);
            restored.read();
            assert(restored.appeal.save() == 1);
            // Interview in reverse order. The first local conversation still belongs to the resident.
            button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            for (int stop : {Appeal::Gwangsu, Appeal::Suan})
            {
                assert(a.page == Appeal::File && a.cursor == stop);
                button(SDL_CONTROLLER_BUTTON_A);
                approach(Appeal::sites[stop]);
                press(SDLK_g);
                assert(!a.open() && g.visits.choosing());
                press(stop == Appeal::Gwangsu ? SDLK_2 : SDLK_1);
                button(SDL_CONTROLLER_BUTTON_BACK);
                assert(a.page == Appeal::Statement && a.speaker == stop);
                press(SDLK_RETURN);
                assert(a.knows(stop) && !g.visits.open());
                restored.read();
                assert(a.save() == restored.appeal.save());
            }
            assert(a.cursor == Appeal::Desk && a.ready());
            press(SDLK_RETURN);
            walkTo(0, 3.8);
            press(SDLK_e);
            press(SDLK_g);
            assert(a.page == Appeal::Ledger);
            press(SDLK_RETURN);
            assert(a.wrong && !a.checked);
            button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            button(SDL_CONTROLLER_BUTTON_A);
            assert(a.wrong && !a.checked);
            snap("receiptBook");
            button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            press(SDLK_RETURN);
            assert(a.checked && a.cursor == Appeal::Sora);
            restored.read();
            assert(restored.appeal.checked);
            press(SDLK_RETURN);
            press(SDLK_e);
            press(SDLK_g);
            auto cash = g.dispatch.balance;
            button(SDL_CONTROLLER_BUTTON_Y);
            assert(a.page == Appeal::Verdict && !a.ending && cash == g.dispatch.balance);
            press(SDLK_ESCAPE);
            press(SDLK_ESCAPE);
            press(SDLK_u);
            press(SDLK_g);
            press(SDLK_UP);
            press(SDLK_UP);
            assert(a.cursor == Appeal::Maru);
            press(SDLK_RETURN);
            walkTo(-21, 10);
            press(SDLK_e);
            press(SDLK_g);
            press(SDLK_RETURN);
            assert(a.knows(Appeal::Maru) && a.page == Appeal::File);
            const auto before = a;
            for (int choice : {1, 2, 3})
            {
                a = before;
                g.paused = true;
                g.dispatch.balance = cash;
                press(SDLK_RETURN);
                press(SDLK_e);
                press(SDLK_g);
                assert(a.page == Appeal::Verdict);
                button(choice == 1   ? SDL_CONTROLLER_BUTTON_A
                       : choice == 2 ? SDL_CONTROLLER_BUTTON_X
                                     : SDL_CONTROLLER_BUTTON_Y);
                assert(a.ending == choice && a.page == Appeal::Receipt);
                press(SDLK_1);
                press(SDLK_RETURN);
                assert(!a.open() && !g.paused && g.dispatch.balance == cash + Appeal::fee);
                restored.read();
                assert(restored.appeal.save() == a.save() && !restored.shelter.accepted &&
                       !restored.appeal.open());
                assert(restored.dispatch.balance == cash + Appeal::fee && !a.benefit(25, choice));
                press(SDLK_e);
                press(SDLK_g);
                assert(a.page == Appeal::Statement &&
                       std::string_view(a.lines(g.visits).first) == Appeal::later[0][choice - 1]);
                press(SDLK_2);
                press(SDLK_RETURN);
                press(SDLK_ESCAPE);
                assert(a.ending == choice && g.dispatch.balance == cash + Appeal::fee);
                if (choice == 1)
                    assert(g.greetingRange(24) == 24 && g.greetingRange(26) == 24);
                if (choice == 2)
                {
                    g.supper.guest = 24;
                    g.supper.page = Supper::Bill;
                    g.paused = true;
                    press(SDLK_2);
                    assert(g.supper.shared(24) && !g.supper.passes &&
                           g.dispatch.balance == cash + Appeal::fee);
                    g.supper.page = Supper::Closed;
                    g.paused = false;
                }
                if (choice == 3)
                    assert(g.canInvite(24) && !g.canInvite(26));
            }
            Appeal invalid;
            invalid.restore(119, g.visits);
            assert(invalid.checked && !invalid.ending);
            invalid.restore(127, {});
            assert(!invalid.checked && !invalid.ending);
            invalid.restore(255, g.visits);
            assert(!invalid.started);
            std::cout
                << "Verified ticket zero, both witnesses, ledger, Maru, all three policies and old saves"
                << std::endl;
        }

        assert(SDL_JoystickDetachVirtual(virtualId) == 0);
        app.events();
        std::cout << "Rewind verified on all five courses, including assisted finish and ghost protection"
                  << std::endl;
        std::cout << "passed keyboard, garage, mouse, career, replay, street jobs and audio\n";
    }
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
