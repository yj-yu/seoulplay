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
    city.set("servings", meal.page == Supper::Cooking                                  ? meal.step
                         : meal.page == Supper::Welcome || meal.page == Supper::Guests ? 0
                                                                                       : 3);
    city.set("shelterEnding", g.shelter.ending);
    city.set("appealPoster", g.appeal.ending);
    city.set("streetPhoto", g.studio.stage == 2 ? g.visits.answer(Studio::district) : 0);
    city.set("trees", 10);
    city.set("normalMap", 13);
    city.set("chassis", at(g.sim.car, g.sim.map.height(g.sim.car, g.sim.carZ)));
    city.set("axis", at(forward(g.sim.yaw)));
    city.set("braking", g.brake ? 1. : 0.);
}
void reflectCity(const Game& g)
{
    if (g.flying)
        return;
    V p = g.sim.driving ? at(g.sim.car, g.sim.carZ + 1.42) : at(g.sim.walker, g.sim.walkerZ + 1.58);
    if ((p - lastCapture).dot(p - lastCapture) < .00001 && lastWeather == g.weather && face % 6 == 0 &&
        g.paused)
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
        city.set("vp", projection * Mat::rows(rightAxes[side], upAxes[side], dirs[side] * (-1)));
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
                m->batches[layer].draw();
            }
        }
    }
    city.set("captureEnv", 0);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    ActiveTexture(GL_TEXTURE0 + 12);
    glBindTexture(GL_TEXTURE_CUBE_MAP, probe);
    GenerateMipmap(GL_TEXTURE_CUBE_MAP);
}
