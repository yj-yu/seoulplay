// Local HDR environment, projected in OpenGL's cube-face coordinate system.
// Static geometry is redrawn one face per frame, or all six after a teleport.
GLuint probe = 0, probeFrame = 0;
int face = 0, lastWeather = -1;
V lastCapture;
static constexpr int cubeSize = 384;
void createProbe()
{
    GenFramebuffers(1, &probeFrame);
    BindFramebuffer(GL_FRAMEBUFFER, probeFrame);
    GLuint distanceMap = texture(11, cubeSize, cubeSize, GL_DEPTH_COMPONENT32F);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, distanceMap, 0);
    ActiveTexture(GL_TEXTURE0 + 12);
    glGenTextures(1, &probe);
    glBindTexture(GL_TEXTURE_CUBE_MAP, probe);
    for (int i = 0; i < 6; i++)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA16F, cubeSize, cubeSize, 0, GL_RGBA,
                     GL_FLOAT, nullptr);
    for (auto axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R})
        glTexParameteri(GL_TEXTURE_CUBE_MAP, axis, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X, probe, 0);
    validate();
    BindFramebuffer(GL_FRAMEBUFFER, 0);
}
// Project the colour of the actual art, rather than painting a row of
// identical orange lamps on every building. Composite a sparse normal
// view of the three depth slices, averaging in scene-linear space.
V displayRadiance[16];
GLuint displayAtlas(int slot)
{
    const std::string name = "Shoprooms";
    auto data = bytes("Desktop/data/" + name + ".raw");
    uint32_t size[2] = {};
    if (data.size() >= 8)
        std::memcpy(size, data.data(), 8);
    if (size[0] != 4096 || size[1] != 8192 || data.size() != 8 + 4096 * 8192 * 4)
        throw std::runtime_error("Invalid shop atlas");
    for (int id = 0; id < 16; ++id)
    {
        V total{};
        for (int y = 20; y < 372; y += 16)
            for (int x = 16; x < 1008; x += 16)
            {
                V light{};
                for (int layer = 0; layer < 3; ++layer)
                {
                    int row = y + layer * 384 + 2048 * (id / 4);
                    const auto* pixel = data.data() + 8 + 4 * (row * 4096 + x + 1024 * (id % 4));
                    double a = pixel[3] / 255.;
                    auto linear = [&](int c) { return c * c / (65025. * std::max(a, .026)); };
                    light = light * (1. - a) + V{linear(pixel[0]), linear(pixel[1]), linear(pixel[2])};
                }
                total = total + light;
            }
        displayRadiance[id] = total * (1. / (22 * 62));
    }
    return uploadAsset(slot, name, data);
}

// Keep lights on both sides of a tile seam, with a soft distance budget
// so the last slot cannot suddenly turn on or off while walking past.
struct Spill
{
    double distance;
    Block::Display pane;
};
std::vector<Spill> spill;
void displayLights(const Game& g)
{
    spill.clear();
    if (g.room.inside() || g.garden.inside() || g.map || g.flying || g.workshop.open)
        return;
    V focus = at(g.positionNow(), g.sim.driving ? g.sim.carZ + 1. : g.sim.walkerZ + 1.38);
    for (const auto& entry : g.city.resident)
    {
        const auto& block = *entry.second;
        if (std::abs(block.center.x - focus.x) > 279. || std::abs(block.center.y - focus.y) > 279.)
            continue;
        for (const auto& pane : block.displays)
        {
            V delta = focus - pane.center;
            if (std::abs(delta.x) > 23. || std::abs(delta.y) > 23. || std::abs(delta.z) > 8.)
                continue;
            double along =
                std::max(0., std::abs(pane.normal.y * delta.x - pane.normal.x * delta.y) - pane.half);
            double out = delta.dot(pane.normal);
            if (out < -1.5)
                continue;
            double distance =
                std::sqrt(out * out + along * along + delta.z * delta.z) + 3. * std::max(0., -out);
            if (distance < 18.)
                spill.push_back({distance, pane});
        }
    }
    std::sort(spill.begin(), spill.end(), [](const auto& a, const auto& b) { return a.distance < b.distance; });
}
void uploadDisplays(Program& p)
{
    int count = int(std::min<size_t>(6, spill.size()));
    p.set("displayCount", count);
    double boundary = spill.size() > 6 ? spill[6].distance : 18.;
    for (int j = 0; j < count; ++j)
    {
        auto& item = spill[j];
        const auto& pane = item.pane;
        std::string suffix = "[" + std::to_string(j) + "]";
        double weight = std::clamp((boundary - item.distance) / std::min(5., .5 + boundary * .35), 0., 1.);
        weight *= std::clamp((18. - item.distance) * .167, 0., 1.);
        p.set(("displayOrigin" + suffix).c_str(), pane.center);
        p.set(("displayFace" + suffix).c_str(), V{pane.normal.x, pane.normal.y, pane.half - .1});
        p.set(("displayLight" + suffix).c_str(), displayRadiance[pane.room] * weight);
    }
}

// Feed both passes the same lamp positions, including lights just over a tile boundary.
std::vector<std::pair<double, V>> lamps;
void findLamps(const Game& g)
{
    lamps.clear();
    if (g.weather != 3 && g.weather != 1)
        return;
    auto p = g.positionNow();
    g.city.world.nearby(p, 120, [&](const Tile& t, float x, float z) {
        for (auto& b : t.bulbs)
        {
            double dx = b.x - x, dz = b.z - z;
            double d = dx * dx + dz * dz;
            if (d < 120 * 120)
                lamps.emplace_back(d, V{t.east + b.x, t.south + b.z, b.h});
        }
    });
    std::sort(lamps.begin(), lamps.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    if (lamps.size() > 16)
        lamps.resize(16);
}
void lightStreet(Program& p)
{
    uploadDisplays(p);
    p.set("lampCount", int(lamps.size()));
    int i = 0;
    for (const auto& [d, l] : lamps)
        p.set(("lamps[" + std::to_string(i++) + "]").c_str(), l);
}
void surfacePass(const Game& g)
{
    prepare(city, g);
    lightStreet(city);
    bind(5, granite);
    city.set("granite", 5);
    city.set("indoors", int(g.room.inside()));
    city.set("cycle", g.flow.elapsed);
    city.set("gridLights", g.race.gridLights());
    int block = Encounters::nearby(g.positionNow());
    int lights = g.home.policy(block);
    if (g.home.active() && block == g.home.id)
        lights = g.home.page == HomeWalk::Result ? lights : g.home.preview ? g.home.preview : 3;
    bool route =
        g.lens.policy(block) == 1 && !g.sim.driving && !g.flying && !g.home.active() && !g.lens.open();
    city.set("locationPath", int(route));
    city.set("walkLights", lights);
    if (lights || route)
    {
        const auto& spot = Encounters::spot(block);
        city.set("walkStart", at(spot.arrival));
        city.set("walkEnd", at(spot.resident));
        city.set("walkPair", V{g.sim.walker.x, -g.sim.walker.y, g.home.active() ? g.home.distance : -10.});
    }
    city.set("wall", 0);
    city.set("environment", 12);
    city.set("office", 1);
    city.set("asphalt", 6);
    city.set("signs", 7);
    city.set("prints", 15);
    city.set("portraits", 11);
    city.set("featured", g.album.featured);
    auto& meal = g.supper;
    city.set("servings", meal.portions());
    city.set("served", meal.seated() ? V{meal.age[0], meal.age[1], meal.age[2]} : V{4., 4., 4.});
    city.set("pot", meal.seated() ? at(Supper::door, g.city.world.elevation(Supper::door)) : V{});
    city.set("heat", g.expressionTime);
    city.set("shelterEnding", g.shelter.ending);
    city.set("appealPoster", g.appeal.ending);
    city.set("streetPhoto", g.studio.stage == 2 ? g.visits.answer(Studio::district) : 0);
    city.set("trees", 10);
    city.set("normalMap", 13);
    city.set("chassis", at(g.sim.car, g.sim.map.height(g.sim.car, g.sim.carZ)));
    city.set("axis", at(forward(g.sim.yaw)));
    city.set("braking", g.brake ? 1. : 0.);
}
CounterView workers;
void staffPass(const Game& g)
{
    workers.count = 0;
    for (const auto& item : spill)
        workers.consider(g.camera, item.pane, item.distance, g.weather == 3);
    if (!workers.count)
        return;

    // Use the character mesh, gesture and shading paths already used by
    // the pavement. Only the projection and lighting change indoors.
    constexpr int slots[] = {0, 1, 3, 6, 9};
    GLint previous[std::size(slots)]{};
    for (size_t i = 0; i < std::size(slots); ++i)
    {
        ActiveTexture(GL_TEXTURE0 + slots[i]);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous[i]);
    }
    workers.target();
    bind(0, cast.atlas);
    bind(1, clothes.fabric);
    bind(3, cast.epidermis);
    bind(6, clothes.relief);
    bind(9, cast.pores);
    Program& portrait = cast.program;
    Program& cloth = clothes.cloth;
    for (Program* part : {&portrait, &cloth})
    {
        prepare(*part, g);
        part->set("studio", 2);
        subjectLight.apply(*part, true);
        bounce.apply(*part);
        part->set("hasBounce", 0);
        // The street sky field measures the shadow cast by this building.
        // These characters are lit from within, behind the sampled wall.
        part->set("skyOrigin", V{});
        part->set("concourseDoor", V{});
        part->set("displayCount", 0);
        part->set("lampCount", 0);
    }
    cloth.set("fabric", 1);
    cloth.set("relief", 6);
    cloth.set("casting", 0);
    portrait.use();
    portrait.set("atlas", 0);
    portrait.set("pores", 9);
    portrait.set("epidermis", 3);
    cast.beginLens(g.camera, 0.);
    for (int j = 0; j < workers.count; ++j)
    {
        using namespace SeoulCast::Retail;
        const auto& v = workers.active[j];
        const auto& counter = counters[v.room];
        const auto pose = Shift::sample(v.room, v.seed, g.time, v.angle, v.distance);
        const auto projection = v.projection(g.camera.eye);
        glViewport((j % 2) * CounterView::Wide, (j / 2) * CounterView::Tall, CounterView::Wide,
                   CounterView::Tall);
        portrait.use();
        portrait.set("vp", projection);
        cloth.use();
        cloth.set("vp", projection);
        const auto& performer = cast.art.cast[pose.person];
        const V start = v.center + v.axis * v.x - v.normal * Depth - Up * 1.59;
        const V facing = v.normal * std::cos(pose.heading) - v.axis * std::sin(pose.heading);
        Mat base = Mat::axes(facing * pose.scale, Up.cross(facing) * pose.scale, Up * pose.scale, start);
        auto point = [](SeoulCast::Point a) { return V{a.x, a.y, a.z}; };
        auto affine = [&](const SeoulCast::Transform& t) {
            return Mat::axes(point(t.axisX), point(t.axisY), point(t.axisZ), point(t.offset));
        };
        const auto palette = SeoulCast::pose(pose.motion);
        Outfits::Matrices matrices;
        for (unsigned i = 0; i < matrices.size(); ++i)
            matrices[i] = base * affine(palette[i]);
        auto neck = SeoulCast::turn({}, pose.motion.headPitch, pose.neck, pose.motion.counterRoll);
        neck.offset = SeoulCast::headPivot;
        const auto head = matrices[1] * affine(neck);
        const bool high = v.distance < 7.;
        const auto tone = Portraits::linear(performer.look.complexion);
        const auto jacket = Portraits::linear(counter.fabric);
        clothes.draw(scene, pose.style, matrices, jacket, tone, 0, 0, high, counter.kit,
                     pose.hands.palm[0].curl, pose.hands.palm[1].curl, pose.person, pose.hands);
        if (pose.item.width)
        {
            folio.use();
            folio.set("eye", g.camera.eye);
            folio.set("vp", projection);
            folio.set("model", matrices[1] * affine(pose.item.frame));
            folio.set("extent", V{.00465, pose.item.width * .5, pose.item.height * .5});
            folio.set("design", int(v.room));
            folio.set("paper", 7);
            BindVertexArray(blank);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        cast.draw(scene, head, pose.person, pose.face, high, false, false, {}, {},
                  clothes.collar(performer.look.cut, pose.style, counter.kit, pose.person));
    }
    for (size_t i = 0; i < std::size(slots); ++i)
        bind(slots[i], previous[i]);
}

ShopMirror glazing, paving;
void reflectCrowd(Game& g)
{
    glazing.strength = 0.;
    if (spill.empty())
        return;
    const Camera saved = g.camera;
    double first = .0, second = .0;
    const Block::Display* best = nullptr;
    for (const auto& item : spill)
    {
        const auto& pane = item.pane;
        double score = ShopMirror::score(saved, pane);
        if (score > first)
        {
            second = first;
            first = score;
            best = &pane;
        }
        else
            second = std::max(second, score);
    }
    if (!best || first < .007)
        return;
    const V n = best->normal;
    const double distance = n.dot(saved.eye - best->center);
    const double range = (saved.eye - best->center).dot(saved.eye - best->center);
    glazing.strength = std::clamp((first - .007) * 26., 0., 1.) * std::clamp((156.25 - range) / 67., 0., 1.) *
                       std::clamp((distance - .115) * 5., 0., 1.) *
                       std::clamp(6. * (first - second) / first, 0., 1.);
    if (glazing.strength < .001)
    {
        glazing.strength = 0.;
        return;
    }
    glazing.plane = {n.x, n.y, distance};
    reflectedStreet(g, glazing, n, distance, best->center, false);
}

void reflectRain(Game& g)
{
    const double h = g.sim.driving ? g.sim.carZ : g.sim.walkerZ;
    paving.plane = ShopMirror::roadPlane(g.camera, h, [&](Pos p, double level) {
        return g.city.world.heightAt(p, level);
    });
    if (paving.plane.z <= 0.)
        return;
    const double distance = std::sqrt(paving.plane.dot(paving.plane));
    reflectedStreet(g, paving, paving.plane * (1. / distance), distance, g.camera.eye, true);
}

// Both planes share one reflection pipeline. Only the dominant glazing
// uses the material in the shop shader. Paving is applied after opaques.
void reflectedStreet(Game& g, ShopMirror& target, V n, double distance, V center, bool ground)
{
    const Camera saved = g.camera;
    glazing.observer = saved.eye;
    target.target(w, h, supersampled);
    g.camera = ShopMirror::reflected(saved, n, distance);
    glazing.drawing = true;
    // Both shadow atlases were built relative to the original lens.
    // Shift their origins, preserving the original world-space light.
    const Mat oldStreet = streetSun.map;
    const Mat oldContact[] = {subjectLight.map[0], subjectLight.map[1]};
    Mat translate = Mat::axes({1., 0., 0.}, {0., 1., 0.}, Up, g.camera.eye - saved.eye);
    if (streetSun.active)
        streetSun.map = oldStreet * translate;
    for (int i = 0; i < subjectLight.count; ++i)
        subjectLight.map[i] = oldContact[i] * translate;
    glFrontFace(GL_CW);
    auto nearby = [&](V point) {
        V delta = point - center;
        if (ground)
        {
            // Reflect the full neighbouring block if a seam lies in the foreground.
            double x = std::max(0., std::abs(delta.x) - 250.);
            double y = std::max(0., std::abs(delta.y) - 250.);
            return x * x + y * y < 215. * 215. && g.camera.visible(point, 490.);
        }
        return std::abs(delta.x) < 284. && std::abs(delta.y) < 284.;
    };
    if (highQuality)
    {
        // Near buildings, terraces, sidewalks, trees and the opposite
        // glazing need parallax too. Never reflect a second mirror.
        surfacePass(g);
        city.set("captureEnv", 1);
        for (const auto& item : g.city.resident)
        {
            const auto& b = *item.second;
            if (!nearby(b.center))
                continue;
            for (int layer = 0; layer <= Count + 1; ++layer)
            {
                if (ground && (layer == Asphalt || layer == Ground || layer == Water))
                    continue;
                city.set("layer", layer);
                b.draw(layer, false, &g.camera);
            }
        }
        city.set("captureEnv", 0);
        tide.draw(g.camera.vp, g.camera.eye, sun, g.weather);
        shopWindows(g, g.camera.vp, g.camera.eye, true, nearby);
    }
    else
    {
        // At the lighter setting preserve the cube behind the reflected
        // actors. Opaque walls still hide people around the corner.
        depth.use();
        depth.set("origin", g.camera.eye);
        depth.set("light", g.camera.vp);
        depth.set("model", Mat::axes());
        depth.set("posed", 0);
        depth.set("cutout", 0);
        for (const auto& item : g.city.resident)
        {
            const auto& b = *item.second;
            if (!nearby(b.center))
                continue;
            for (int layer : {Wall, Office, Solid})
                b.draw(layer, true);
        }
        depth.set("origin", V{});
    }
    cast.beginLens(g.camera, 0.);
    actors(g, false);
    glFrontFace(GL_CCW);
    g.camera = saved;
    streetSun.map = oldStreet;
    for (int i = 0; i < subjectLight.count; ++i)
        subjectLight.map[i] = oldContact[i];
    glazing.drawing = false;
    contacts.clear();
}

// Cull the same streamed blocks as the exterior pass. Keeping the
// projection shader on its own draw avoids its cost on every road pixel.
template <typename Visible> void shopWindows(const Game& g, const Mat& vp, V eye, bool capture, Visible visible)
{
    prepare(shop, g);
    shop.set("vp", vp);
    shop.set("eye", eye);
    shop.set("captureEnv", int(capture));
    GLint prior = 0;
    if (!capture && workers.count)
    {
        ActiveTexture(GL_TEXTURE0 + CounterView::Slot);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prior);
    }
    workers.upload(shop, eye, capture);
    shop.set("rooms", 6);
    shop.set("lanterns", 7);
    shop.set("stopMap", 13);
    shop.set("activeStop", V{double(g.night.platform()), g.night.door() > .7 ? 20. : 19., double(g.hands.method)});
    shop.set("environment", 12);
    shop.set("mirrorFilm", 5);
    shop.set("mirrorPlane", glazing.plane);
    shop.set("mirrorFrame", V{1. / w, 1. / h, capture ? 0. : glazing.strength});
    if (!capture && glazing.strength > 0.)
        bind(5, glazing.film);
    bind(6, shopRooms);
    bind(7, lanterns);
    bind(13, nightStops);
    for (const auto& [key, block] : g.city.resident)
    {
        V offset = block->center - eye;
        double limit = capture ? 730. : 970.;
        if (block->shopfronts.count && offset.dot(offset) < limit * limit && visible(block->center))
            block->shopfronts.draw();
    }
    bind(7, streetSigns);
    bind(13, roadNormal);
    bind(6, asphalt);
    if (!capture && workers.count)
        bind(CounterView::Slot, prior);
    if (!capture)
        bind(5, granite);
}
void reflectCity(const Game& g)
{
    // On the observation flight the player's body can be many kilometres
    // away. Anchor the cube at the lens instead of reusing that street.
    V p = g.flying        ? g.camera.eye
          : g.sim.driving ? at(g.sim.car, g.sim.carZ + 1.42)
                          : at(g.sim.walker, g.sim.walkerZ + 1.58);
    if ((p - lastCapture).dot(p - lastCapture) < .00001 && lastWeather == g.weather && face % 6 == 0 &&
        g.paused && !g.soundings.open())
        return;
    int count = lastWeather != g.weather || (p - lastCapture).dot(p - lastCapture) > 3600. ? 6 : 1;
    lastWeather = g.weather;
    lastCapture = p;
    static constexpr V dirs[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    static constexpr V rightAxes[] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}, {1, 0, 0}, {-1, 0, 0}};
    static constexpr V upAxes[] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};
    BindFramebuffer(GL_FRAMEBUFFER, probeFrame);
    glViewport(0, 0, cubeSize, cubeSize);
    glClearColor(0, 0, 0, 0);
    surfacePass(g);
    city.set("eye", p);
    // This pass writes the cube. Only the main pass may sample it.
    ActiveTexture(GL_TEXTURE0 + 12);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    city.set("captureEnv", 1);
    for (int i = 0; i < count; ++i)
    {
        int side = face;
        face = (face + 1) % 6;
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + side, probe,
                             0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Mat projection{};
        projection.v[0] = projection.v[5] = 1;
        projection.v[10] = -1.0008f;
        projection.v[11] = -.36014f;
        projection.v[14] = -1;
        Mat vp = projection * Mat::rows(rightAxes[side], upAxes[side], dirs[side] * (-1));
        city.set("vp", vp);
        Camera sector{p, dirs[side], rightAxes[side], upAxes[side], 1., 1., vp};
        for (const auto& [id, m] : g.city.resident)
        {
            V rel = m->center - p;
            if (rel.dot(rel) > 730. * 730. || rel.dot(dirs[side]) < -384.)
                continue;
            for (int layer = 0; layer <= Count + 1; layer++)
            {
                if (side == 4 && (layer == Ground || layer == Water || layer == Asphalt))
                    continue;
                city.set("layer", layer);
                m->draw(layer, false, &sector);
            }
        }
        if ((WaveHall::centre - p).dot(dirs[side]) >= -19.)
            tide.draw(vp, p, sun, g.weather);
        shopWindows(g, vp, p, true, [&](V center) { return (center - p).dot(dirs[side]) >= -384.; });
        city.use();
    }
    city.set("captureEnv", 0);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    ActiveTexture(GL_TEXTURE0 + 12);
    glBindTexture(GL_TEXTURE_CUBE_MAP, probe);
    GenerateMipmap(GL_TEXTURE_CUBE_MAP);
}
