#pragma once
#include "city.h"
#include "palm_rest.h"
#include "night_crew.h"
#include "lens_edges.h"
#include "bloom.h"
#include "cloud_deck.h"
#include "horizon.h"
#include "shop_mirror.h"
#include "counter_view.h"
#include "performance.h"
#include "outfits.h"
#include "CastAccessories.h"
#include "CastFooting.h"
#include "subject_light.h"
#include "street_sun.h"
#include "rainfield.h"
#include "street_sky.h"
#include "street_bounce.h"
#include "concourse.h"
#include "hand_model.h"
#include "flight_display.h"
#include "theatre_crew.h"
#include "recital_renderer.h"
struct Renderer
{
    Program folio{"folio", false};
    Program interior{"room"}, city{"city"}, scene{"actor"}, shop{"shop"}, sky{"sky"}, depth{"shadow", false};
    RainField showers;
    Bloom bloom;
    TideDisplay tide;
    FlightDisplay flight;
    RiverCranes birds;
    std::unique_ptr<RecitalRenderer> musicRoom;
    CloudDeck clouds;
    Horizon horizon;
    struct Model
    {
        Geometry geo;
        V pivot;
    };
    SubjectLight subjectLight;
    StreetSun streetSun;
    StreetSky streetSky;
    StreetBounce bounce;
    ConcourseLight concourse;
    std::unique_ptr<HandModel> handModel;
    Portraits cast;
    LensEdges edges;
    Outfits clothes;
    std::map<std::string, Model> models;
    GLuint sunmap = 0, frame = 0, color = 0, z = 0, blank = 0;
    GLuint shopRooms = 0, asphalt = 0, lanterns = 0, streetSigns = 0;
    GLuint nightStops = 0, riverDisplay = 0, roadNormal = 0;
    GLuint granite = 0, plate = 0, fleet = 0, transferCards = 0;
    GLuint lensFrame = 0, farColor = 0;
    int farWidth = 0, farHeight = 0;
    // Four geometry samples per output pixel. Keep post and the interface
    // at display resolution. Bound the two HDR targets to 192 MiB together.
    bool highQuality = false, supersampled = false;
    int maxTexture = 0;
    int64_t sampleLimit = 4194304;
    bool supportsHigh(int width, int height) const
    {
        return width > 0 && height > 0 && width <= maxTexture / 2 && height <= maxTexture / 2 &&
               int64_t(width) * height <= sampleLimit;
    }
    int w = 0, h = 0, res;
    V sun;
    Mat light;
    static constexpr V paints[] = {{.017, .098, .49},  {.91, .135, .016}, {.81, .818, .735},
                                   {.021, .024, .036}, {.42, .012, .02},  {.012, .26, .215}};
#include "reflection.inl"
#include "effects.inl"
    Renderer(int size) : res(size)
    {
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexture);
        GenVertexArrays(1, &blank);
        auto distant = std::async(std::launch::async, Horizon::survey);
        asset(0, "SeoulWall");
        asset(1, "SeoulOffice");
        granite = asset(5, "Granite");
        fleet = asset(5, "CoachAtlas");
        plate = asset(5, "Plate");
        shopRooms = displayAtlas(6);
        asphalt = asset(6, "asphalt");
        lanterns = asset(7, "QuarterSigns");
        streetSigns = asset(7, "signs");
        asset(15, "prints");
        asset(8, "font", true);
        asset(9, "SeoulMap");
        asset(10, "trees");
        transferCards = asset(13, "Transit");
        nightStops = asset(13, "NightStops");
        riverDisplay = asset(13, "RiverDisplay");
        roadNormal = asset(13, "roadNormal");
        asset(14, "phone", true);
        asset(12, "rail"); // 2D on the same unit as the cube probe, in a separate program.
        horizon.upload(distant.get());
        createProbe();
        GenFramebuffers(1, &frame);
        GenFramebuffers(1, &sunmap);
        BindFramebuffer(GL_FRAMEBUFFER, sunmap);
        auto map = texture(2, res, res, GL_DEPTH_COMPONENT32F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, map, 0);
        glReadBuffer(GL_NONE);
        glDrawBuffer(GL_NONE);
        validate();
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        auto data = bytes("Desktop/data/vehicles.bin");
        size_t i = 0;
        while (i < data.size())
        {
            if (i + 40 > data.size())
                throw std::runtime_error("Asset header");
            std::string name((const char*)data.data() + i, 24);
            name.resize(name.find('\0'));
            Model& m = models[name];
            float pivot[3];
            std::memcpy(pivot, &data[i + 24], 12);
            m.pivot = {pivot[0], pivot[1], pivot[2]};
            auto& g = m.geo;
            std::memcpy(&g.count, &data[i + 36], 4);
            i += 40;
            if (g.count <= 0 || g.count > 1000000 || i + g.count * 36 > data.size())
                throw std::runtime_error("Mesh size");
            g.start();
            BufferData(GL_ARRAY_BUFFER, g.count * 36, data.data() + i, GL_STATIC_DRAW);
            g.attrib(0, 3, 0, 36);
            g.attrib(1, 3, 12, 36);
            g.attrib(2, 2, 24, 36);
            g.attrib(3, 4, 32, 36, GL_UNSIGNED_BYTE);
            i += g.count * 36;
        }
    }
    void validate()
    {
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("OpenGL framebuffer incomplete");
    }
    bool resize(int width, int height)
    {
        if (w == width && h == height)
            return true;
        w = width;
        h = height;
        showers.release();
        edges.release();
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        if (color)
        {
            glDeleteTextures(1, &color);
            glDeleteTextures(1, &z);
        }
        color = texture(3, w, h, GL_RGBA16F);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        z = texture(4, w, h, GL_DEPTH_COMPONENT32F);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
            return true;
        w = h = 0;
        return false;
    }
    void sizeScene(int width, int height)
    {
        supersampled = highQuality && supportsHigh(width, height);
        if (supersampled)
        {
            if (resize(width * 2, height * 2))
                return;
            // GL_MAX_TEXTURE_SIZE does not guarantee enough memory for an HDR color/depth pair.
            // Retry at native size, and do not request this allocation again on every frame.
            sampleLimit = int64_t(width) * height - 1;
            supersampled = false;
        }
        if (!resize(width, height))
            throw std::runtime_error("OpenGL scene framebuffer incomplete");
    }
    // A half-resolution premultiplied background and its mip chain are
    // only needed while using a focused lens. Unit 9 normally holds the map.
    GLint defocus(int width, int height, GLuint output)
    {
        const int fw = (width + 1) / 2, fh = (height + 1) / 2;
        ActiveTexture(GL_TEXTURE0 + 9);
        GLint previous = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!lensFrame)
            GenFramebuffers(1, &lensFrame);
        BindFramebuffer(GL_FRAMEBUFFER, lensFrame);
        if (fw != farWidth || fh != farHeight)
        {
            if (farColor)
                glDeleteTextures(1, &farColor);
            farColor = texture(9, fw, fh, GL_RGBA16F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, farColor, 0);
            validate();
            farWidth = fw;
            farHeight = fh;
            bind(9, GLuint(previous));
        }
        glViewport(0, 0, fw, fh);
        sky.set("filterStage", 1);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        sky.set("filterStage", 0);
        BindFramebuffer(GL_FRAMEBUFFER, output);
        glViewport(0, 0, width, height);
        bind(9, farColor);
        GenerateMipmap(GL_TEXTURE_2D);
        return previous;
    }
    void prepare(Program& shader, const Game& g)
    {
        shader.use();
        shader.set("vp", g.camera.vp);
        shader.set("eye", g.camera.eye);
        shader.set("sun", sun);
        shader.set("light", light);
        shader.set("weather", g.weather);
        shader.set("time", g.time);
        shader.set("listening", V{g.time + g.soundings.spent, double(g.soundings.wall()),
                                  g.soundings.pulse()});
        shader.set("shadow", 2);
        clouds.apply(shader);
        if (&shader == &city)
        {
            shader.set("grove", at(g.city.observer, 1.));
            auto& q = g.soundings;
            shader.set("notes", V{double(Soundings::greeting), double(q.notes()), q.seated() ? q.age : g.time});
            shader.set("districtMap", Horizon::Unit);
            shader.set("hasDistricts", int(horizon.map != 0));
        }
        if (&shader == &cast.program || &shader == &clothes.cloth)
        {
            const auto& bus = g.night.vehicle;
            shader.set("coachCentre", g.night.active() ? at(bus.p, bus.h) - g.camera.eye : V{});
            shader.set("coachForward", g.night.active() ? at(forward(bus.yaw), 1.) : V{});
        }
        streetSun.apply(shader);
        streetSky.apply(shader);
        concourse.apply(shader, &shader == &cast.program);
    }
    void actorShadows(const Game& g)
    {
        subjectLight.plan(g, sun);
        if (!subjectLight.count)
            return;
        subjectLight.create(maxTexture);
        BindFramebuffer(GL_FRAMEBUFFER, subjectLight.frame);
        validate();
        glClear(GL_DEPTH_BUFFER_BIT);
        depth.use();
        depth.set("origin", g.camera.eye);
        int size = subjectLight.tile;
        for (int i = 0; i < subjectLight.count; ++i)
        {
            glViewport(size * i, 0, size, size);
            depth.set("light", subjectLight.map[i]);
            actors(g, true, i);
        }
        depth.set("origin", V{});
    }
    // Anchor the sun map to the subject of a tracking shot. Its texels stay
    // on the same stones as the camera moves across the face of a gate.
    static std::pair<V, double> shadowArea(const Game& g)
    {
        Pos focus = g.positionNow();
        if (g.panorama.active())
        {
            const auto& stop = g.panorama.view();
            focus = {stop.east, -stop.south};
        }
        const bool wide = g.flying && !g.panorama.streetLevel();
        return {at(focus, g.city.world.elevation(focus)), wide ? 1024. : 153.};
    }
    void sunlight(const Game& g, bool local)
    {
        if (local)
        {
            streetSun.plan(g.camera, sun, std::min(res, maxTexture));
            streetSun.begin();
            validate();
        }
        else
        {
            BindFramebuffer(GL_FRAMEBUFFER, sunmap);
            glViewport(0, 0, res, res);
            glClear(GL_DEPTH_BUFFER_BIT);
        }
        depth.use();
        depth.set("origin", local ? g.camera.eye : V{});
        depth.set("light", local ? streetSun.map : light);
        depth.set("model", Mat::axes());
        const auto [center, span] = shadowArea(g);
        auto visible = [&](V p, double radius) {
            if (local)
                return streetSun.includes(p, radius);
            auto d = p - center;
            return d.dot(d) <= (span + radius) * (span + radius);
        };
        for (auto& [k, m] : g.city.resident)
        {
            if (!visible(m->center, 570))
                continue;
            for (int i : {Wall, Office, Solid, Asphalt})
                m->draw(i, true);
        }
        depth.set("trees", 10);
        depth.set("grove", at(g.city.observer, 1.));
        depth.set("time", g.time);
        depth.set("weather", g.weather);
        depth.set("cutout", 2);
        for (auto& [k, m] : g.city.resident)
            if (visible(m->center, 490))
                m->draw(Count + 1);
        depth.set("cutout", 0);
        actors(g, true, -1, local);
        depth.set("origin", V{});
    }
    void actors(const Game& g, bool shadow, int tile = -1, bool localSun = false)
    {
        bool portraitDepth = tile >= 0;
        auto& s = g.sim;
        Program& shader = shadow ? depth : scene;
        if (!shadow)
        {
            prepare(scene, g);
            lightStreet(scene);
            bind(5, plate);
            scene.set("plate", 5);
            scene.set("passMap", 13);
            scene.set("environment", 12);
        }
        auto draw = [&](const std::string& key, const Mat& model) {
            shader.set("model", model);
            auto& geo = models.at(key).geo;
            BindVertexArray(geo.vao);
            glDrawArrays(GL_TRIANGLES, 0, geo.count);
        };
        auto locals = [&]() {
            // Borrow city samplers for the duration of the batch only.
            constexpr int slots[] = {0, 1, 3, 6, 9, 13, SubjectLight::Unit, StreetBounce::Unit};
            GLint previous[std::size(slots)]{};
            for (size_t i = 0; i < std::size(slots); ++i)
            {
                ActiveTexture(GL_TEXTURE0 + slots[i]);
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous[i]);
            }
            bind(0, cast.atlas);
            bind(1, clothes.fabric);
            bind(3, cast.epidermis);
            bind(6, clothes.relief);
            bind(9, cast.pores);
            if (!shadow)
                bind(13, transferCards);
            int studio = g.workshop.open                      ? 1
                         : g.fm.inside()                      ? 2
                         : g.rail.inside() || g.show.inside() ? 3
                         : g.supper.atTable(g.visits)         ? 4
                                                              : 0;
            if (!shadow)
            {
                if (subjectLight.count)
                    bind(SubjectLight::Unit, subjectLight.atlas);
                subjectLight.apply(scene, false);
                auto& portrait = cast.program;
                prepare(portrait, g);
                lightStreet(portrait);
                portrait.set("atlas", 0);
                portrait.set("pores", 9);
                portrait.set("epidermis", 3);
                portrait.set("studio", studio);
                subjectLight.apply(portrait, false);
                if (bounce.active)
                    bind(StreetBounce::Unit, bounce.coefficients);
                bounce.apply(portrait);
            }
            auto& cloth = clothes.cloth;
            prepare(cloth, g);
            lightStreet(cloth);
            cloth.set("fabric", 1);
            cloth.set("relief", 6);
            cloth.set("studio", studio);
            cloth.set("casting", portraitDepth || localSun ? 2 : int(shadow));
            if (localSun)
                cloth.set("light", streetSun.map);
            if (portraitDepth)
                cloth.set("light", subjectLight.map[tile]);
            subjectLight.apply(cloth, shadow);
            bounce.apply(cloth);
            shader.use();
            // Submit both eyes after all wearers. They read the same
            // environment probe as the frames but never write depth.
            std::vector<std::pair<std::string, Mat>> lenses;
            auto glasses = [&](const std::string& key, const Mat& head) {
                draw(key, head);
                if (!shadow)
                    lenses.emplace_back(key + "Glass", head);
            };
#include "locals.inl"
            if (!lenses.empty())
            {
                scene.use();
                glEnable(GL_BLEND);
                glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
                for (const auto& [name, transform] : lenses)
                    draw(name, transform);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
            if (!shadow)
                scene.set("contactCount", 0);
            for (size_t i = 0; i < std::size(slots); ++i)
                bind(slots[i], GLuint(previous[i]));
        };
        if (portraitDepth)
        {
            locals();
            return;
        }
        if (g.fm.inside() || g.rail.inside() || g.show.inside())
        {
            if (!shadow)
            {
                scene.set("witness", g.fm.inside() ? 3 : 2);
                locals();
                scene.set("witness", 0);
            }
            return;
        }
        if (g.workshop.open)
        {
            locals();
            return;
        }
        // Cache asset availability per pass. Pre-GT data packs can still
        // launch, and the existing fleet remains on the lighter meshes.
        const bool touring = models.count("CoupeGT") && models.count("WheelGT");
        auto car = [&](Mat base, int paint, double roll, double steer, bool brake, bool hero = false,
                       double speed = 0.) {
            V center{base.v[3], base.v[7], base.v[11]};
            V d = center - g.camera.eye;
            const bool detail = hero && touring && d.dot(d) < 58. * 58.;
            if (!shadow)
            {
                scene.set("paint", paints[paint]);
                scene.set("braking", brake ? 1. : 0.);
            }
            if (!shadow && detail)
            {
                scene.set("coachwork", 1);
                scene.set("roadSpeed", std::abs(speed));
            }
            draw(detail ? "CoupeGT" : "Coupe", base);
            if (!shadow && detail)
                scene.set("coachwork", 2);
            for (int i = 0; i < 4; i++)
            {
                double angle = i < 2 ? steer * .41 : 0, si = std::sin(angle), co = std::cos(angle);
                Mat local = Mat::axes({co, si, 0}, {-si, co, 0}, Up,
                                      {i < 2 ? 1.425 : -1.425, (i % 2 ? -1 : 1) * (i < 2 ? .88 : .902), .355});
                draw(detail ? "WheelGT" : "Wheel", base * local * Mat::rotate(-roll));
            }
            if (!shadow && detail)
                scene.set("coachwork", 0);
        };
        const bool riverline = models.count("Cityliner") && models.count("CoachWheel") && models.count("CoachGlass");
        struct Pane
        {
            double range;
            Mat model;
            V movement;
            bool cabin;
        };
        std::vector<Pane> panes;
        for (auto& c : g.vehicles())
        {
            V p = at(c.p, c.h);
            if (localSun ? !streetSun.includes(p, 8.) : !g.camera.visible(p, shadow ? 32 : 6))
                continue;
            if (shadow && (c.p - g.positionNow()).length() > 130)
                continue;
            Mat m = Mat::model(c.p, c.h + .018, c.yaw, std::atan2(c.path.h1 - c.path.h0, c.path.len));
            auto offset = p - g.camera.eye;
            double distance2 = offset.dot(offset);
            if (c.bus && riverline && distance2 < 133. * 133.)
            {
                bool service = g.night.isService(c);
                double lean = service ? g.night.sway : .017 * std::sin(g.time * 3.3 + c.paint);
                double blade = g.weather == 2 ? 1.226 * RiverStops::ease(.5 - .58 * std::cos(g.time * 3.96 + c.paint)) : 0.;
                V movement{1. + (service ? g.night.door() : 0.), blade, lean};
                shader.set("linkage", movement);
                if (!shadow)
                {
                    if (service)
                    {
                        bind(13, riverDisplay);
                        scene.set("serviceBoard", g.night.displayStop() + 1);
                        scene.set("noticeBoard", g.night.monitor());
                    }
                    bind(5, fleet);
                    scene.set("coachwork", 3);
                    scene.set("busLine", c.paint % 4);
                    scene.set("braking", c.speed < c.cruise - 1 ? 1. : 0.);
                    scene.set("roadSpeed", c.speed);
                }
                draw("Cityliner", m);
                shader.set("linkage", V{});
                for (double axle : {-2.83, 2.83})
                    for (double side : {-1.054, 1.054})
                        draw("CoachWheel", m * Mat::rotate(-c.roll * (.355 / .45), {axle, side, .45}));
                if (!shadow)
                {
                    bool cabin = service && g.night.inCabin() && !glazing.drawing;
                    panes.push_back({distance2, m, movement, cabin});
                    if (service)
                    {
                        bind(13, roadNormal);
                        scene.set("serviceBoard", 0);
                    }
                    scene.set("coachwork", 0);
                    bind(5, plate);
                }
            }
            else if (c.bus)
                draw("Bus", m);
            else
                car(m, c.paint, c.roll, 0, c.speed < c.cruise - 1);
        }
        auto nose = forward(s.yaw) * 1.425;
        if ((s.car - g.positionNow()).length() < 550)
        {
            double slope =
                std::atan2(s.map.height(s.car + nose, s.carZ) - s.map.height(s.car - nose, s.carZ), 2.85);
            if (shadow || glazing.drawing || g.view != 2 || !s.driving || g.flying)
                car(Mat::model(s.car, s.map.height(s.car, s.carZ) + .018, s.yaw, std::clamp(slope, -.3, .3)),
                    g.paint, s.roll, s.steer, g.brake, true, s.velocity);
        }
        if (g.race.active && g.rival.clock.active)
        {
            auto& target = g.rival.car;
            auto d = (s.car - target.car).length();
            if (d < 520. && g.rival.clearOf(s))
            {
                auto front = forward(target.yaw) * 1.42;
                double bank = std::atan2(s.map.height(target.car + front, target.carZ) -
                                             s.map.height(target.car - front, target.carZ),
                                         2.84);
                if (!shadow)
                    scene.set("rival", 1);
                car(Mat::model(target.car, target.carZ + .025, target.yaw, bank), 1, target.roll, target.steer,
                    false, true, target.velocity);
                if (!shadow)
                    scene.set("rival", 0);
            }
        }
        if (!shadow && g.ghost.current)
        {
            auto& replay = *g.ghost.current;
            double range = (s.car - replay.p).length();
            if (range > 2.8 && range < 245 && g.city.world.find(tileOf(replay.p)))
            {
                scene.set("ghost", 1);
                car(Mat::model(replay.p, s.map.height(replay.p) + .03, replay.yaw), 0, 0, 0, false);
                scene.set("ghost", 0);
            }
        }
        auto& cart = g.stall;
        int booth = cart.open() ? cart.id : g.nearbyResident();
        if (s.driving && !g.flying && !g.race.active && !g.map)
            booth = Encounters::nearby(s.car);
        if (booth >= DistrictStart &&
            (cart.open() || (!g.home.active() && !g.freq.outside() && !g.friendWalk.active() && !g.paused)))
        {
            auto p = Hotteok::point(booth), f = Hotteok::front(booth);
            double z = g.city.world.elevation(p);
            auto base = Mat::model(p, z + .008, std::atan2(f.x, f.y));
            if (!shadow)
                scene.set("griddle", 1);
            draw("LocalGriddle", base);
            if (cart.policy(booth))
                draw(cart.policy(booth) == 1 ? "LocalOrders" : "LocalCounterBags", base);
            bool live = cart.page == Hotteok::Grill || cart.page == Hotteok::Break;
            if (live || !cart.open() || cart.page == Hotteok::Offer)
            {
                for (int i = 0; i < 3; i++)
                {
                    auto& cake = cart.cakes[i];
                    if (live && cake.side == 2)
                        continue;
                    double angle = live ? cake.flip / .42 * 3.14159265 : 0.;
                    int browning = !live ? 1 : cart.burnt(i) ? 3 : cart.ready(i) ? 2 : cake.side ? 1 : 0;
                    double y = (1 - i) * .421;
                    draw("LocalCake" + std::to_string(browning),
                         base * Mat::rotate(angle, {0, y, 1.043 + .24 * std::sin(angle)}));
                    if (live && cart.slot == i)
                        draw("LocalTurner", base * Mat::rotate(-.13, {.134, y, 1.025}));
                }
            }
            if (!shadow)
            {
                scene.set("griddle", 0);
                for (double d : {-.68, 0., .68})
                    contacts.push_back({at(p + Welcome::axis(booth) * d, z), at(f), 1.8});
            }
        }
        if (!g.freq.closeup() && !g.cat.open() && !g.stall.open())
            locals();
        if (g.relay.active())
        {
            auto& r = g.relay;
            auto p = r.robot();
            auto facing = r.axis * (-1.);
            double yaw = std::atan2(facing.x, facing.y);
            double z = g.city.world.elevation(p) + .015;
            auto body = Mat::model(p, z, yaw);
            draw("LocalRelay", body);
            if (!shadow)
            {
                scene.set("serviceMode", r.page == Relay::Decide ? 1 : r.page == Relay::Result ? 2
                                                                : r.page == Relay::Returning ? 3 : 0);
                scene.set("serviceClock", r.age);
            }
            auto head = body * Mat::rotate(.079 + .046 * std::sin(r.age * 2.1), {0, 0, 1.052});
            draw("LocalRelayHead", head);
            if (r.page == Relay::Decide)
            {
                double feed = std::clamp(r.age * 2., 0., 1.);
                draw("LocalRelaySlip",
                     body * Mat::axes({1, 0, 0}, {0, 1, 0}, Up, {-.068 + .068 * feed, 0, .556}));
            }
            if (!shadow)
            {
                contacts.push_back({at(p, z), at(facing), 2.});
                if (!r.modal())
                {
                    for (double d = 1.6; d < r.length - .8; d += 2.55)
                    {
                        Pos spot = r.origin + r.axis * d;
                        double ground = g.city.world.elevation(spot);
                        Pos axis = r.travelAxis();
                        double incline = std::atan2(g.city.world.elevation(spot + axis * .21) -
                                                        g.city.world.elevation(spot - axis * .21),
                                                    .42);
                        draw("LocalRelayArrow",
                             Mat::model(spot, ground + .034, std::atan2(axis.x, axis.y), incline));
                    }
                }
            }
        }
#include "cat.inl"
        // Returned recorders still live in the district. A local wipe grounds the unit.
        int district = g.nearbyResident();
        if (district >= DistrictStart && !g.paused && !g.home.active() && !g.friendWalk.active() &&
            !g.freq.outside())
        {
            Pos pos = Greenhouse::entrance(district);
            Pos d = Welcome::axis(district);
            draw("GardenLift", Mat::model(pos, g.city.world.elevation(pos) + .026, std::atan2(-d.x, -d.y)));
        }
        int policy = g.freq.policy(district);
        bool survey = g.freq.outside();
        if (survey || (policy && !g.paused && !g.home.active() && !g.map))
        {
            auto p =
                survey ? g.freq.robot() : Encounters::spot(district).resident + Welcome::axis(district) * .85;
            bool parked = !survey && policy == 2;
            Pos facing = survey ? g.freq.approach() : Welcome::axis(district);
            double t = g.expressionTime;
            double down = parked ? 1. : g.freq.touchdown();
            double ground = g.city.world.elevation(p);
            double z = ground + .207 + (1. - down) * (1.023 + .038 * std::sin(t * 3.));
            if ((p - s.walker).length() < 170)
            {
                double yaw = std::atan2(facing.x, facing.y);
                Mat root = Mat::model(p, z, yaw + (1. - down) * .11 * std::sin(1.78 * t),
                                      (1. - down) * .035 * std::cos(t * 3.));
                if (!shadow)
                {
                    contacts.push_back({at(p, ground + .019), at(facing) * (2.16 - .61 * down),
                                        .29 + 1.27 * down});
                    scene.set("serviceMode", survey ? g.freq.policy(g.freq.site) : policy);
                    scene.set("serviceClock", t);
                }
                draw("LocalMoa", root);
                for (int sign : {-1, 1})
                {
                    double theta = parked ? 0 : g.freq.rotor(t) * sign;
                    double a = std::cos(theta), b = std::sin(theta);
                    draw("LocalMoaFan",
                         root * Mat::axes({a, b, 0}, {-b, a, 0}, Up, {-.036, sign * .354, -.063}));
                }
            }
        }
        // Only composite the visible face of each window, after the occupants
        // and street have written depth. Alpha belongs to the reflection pass.
        if (!panes.empty())
        {
            std::sort(panes.begin(), panes.end(), [](const auto& a, const auto& b) { return a.range > b.range; });
            scene.set("coachwork", 3);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
            for (const auto& pane : panes)
            {
                scene.set("linkage", pane.movement);
                scene.set("cabin", int(pane.cabin));
                draw("CoachGlass", pane.model);
            }
            scene.set("linkage", V{});
            scene.set("cabin", 0);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
            scene.set("coachwork", 0);
        }
    }
    void preview(Game& g, int width, int height)
    {
        const int panel = int(width * .51);
        int margin = g.mirror.open ? int(54. * std::min(height / 810., width / 1200.) + .5) : 0;
        glEnable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);
        double ratio = double(panel) / (height - 2 * margin);
        if (g.mirror.open && g.mirror.frame != Mirror::Full)
        {
            bool bag = g.mirror.frame == Mirror::Bag;
            g.camera.view({-1.7, 0, bag ? 1.23 : 1.59}, {1., 0., -.043}, ratio,
                          std::min(bag ? 3.27 : 4.55, ratio * 5.5));
        }
        else
            g.camera.view({-3., 0., .95}, {1., 0., -.016}, ratio, 2.36);
        actorShadows(g);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, margin, panel, height - 2 * margin);
        scene.use();
        scene.set("fitting", 1);
        actors(g, false);
        scene.set("fitting", 0);
        glDisable(GL_DEPTH_TEST);
        glViewport(0, 0, width, height);
    }
    // Unit 11 was only used to allocate the probe's depth attachment. That
    // attachment stays on its FBO when the texture unit is rebound.
    GLuint portraits = 0;
    void uploadAlbum(Album& a)
    {
        if (!a.dirty)
            return;
        if (!portraits)
        {
            portraits = texture(11, Album::w * 5, Album::h * 6, GL_RGB8);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        bind(11, portraits);
        for (int i = 0; i <= Album::count; ++i)
            if ((a.dirty & (1u << i)) && !a.shots[i].empty())
                glTexSubImage2D(GL_TEXTURE_2D, 0, i % 5 * Album::w, i / 5 * Album::h, Album::w, Album::h,
                                GL_BGR, GL_UNSIGNED_BYTE, a.shots[i].data());
        a.dirty = 0;
    }
    template <class A> void expose(A& a, int width, int height)
    {
        int k = A::crop(width, height);
        if (k < 1)
            return;
        int sw = k * 3, sh = k * 2;
        typename A::Print pixels(size_t(sw) * sh * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels((width - sw) / 2, (height - sh) / 2, sw, sh, GL_BGR, GL_UNSIGNED_BYTE, pixels.data());
        auto& shot = a.shots[A::count];
        shot.resize(A::bytes);
        for (int y = 0; y < A::h; ++y)
            for (int x = 0; x < A::w; ++x)
            {
                int sx = (2 * x + 1) * sw / (2 * A::w), sy = (2 * y + 1) * sh / (2 * A::h);
                std::memcpy(&shot[3 * (y * A::w + x)], &pixels[3 * (sy * sw + sx)], 3);
            }
        a.dirty |= 1u << A::count;
        a.exposing = false;
        a.page = A::Review;
        if constexpr (!A::together)
            uploadAlbum(a);
    }
    // Keep one full-size print on the GPU. The atlas for the original
    // portraits is shared with the city shaders and must stay untouched.
    GLuint pairPrint = 0;
    int pairSlot = -1;
    void bindTogether(Together::Prints& a)
    {
        int slot = a.page == Album::Review ? Album::count : a.selected;
        if (!pairPrint)
        {
            pairPrint = texture(11, a.w, a.h, GL_RGB8);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        bind(11, pairPrint);
        if (slot != pairSlot || (a.dirty & (1u << slot)))
        {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, a.w, a.h, GL_BGR, GL_UNSIGNED_BYTE, a.shots[slot].data());
            a.dirty &= ~(1u << slot);
            pairSlot = slot;
        }
    }
    GLuint galleryAtlas = 0, airSign = 0;
    void exhibition(Exhibition& s)
    {
        // The train and exhibition are mutually exclusive. Borrow its 2D
        // unit for this draw only, leaving the cube probe on that unit intact.
        ActiveTexture(GL_TEXTURE0 + 12);
        GLint previous;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        constexpr int w = Exhibition::width, h = Exhibition::height;
        if (!galleryAtlas)
        {
            auto data = bytes("Desktop/data/gallery.raw");
            if (data.size() != 8 + w * 320 * 4)
                throw std::runtime_error("Invalid gallery lettering");
            galleryAtlas = texture(12, w, 2048, GL_RGB8);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, h * 3, w, 320, GL_RGBA, GL_UNSIGNED_BYTE, data.data() + 8);
            s.dirty = 7;
        }
        else
            bind(12, galleryAtlas);
        int mask = 0;
        for (int i = 0; i < 3; i++)
        {
            auto& photo = s.shown(i);
            if (!photo.present())
                continue;
            mask |= 1 << i;
            if (s.dirty & (1u << i))
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, h * i, w, h, GL_BGR, GL_UNSIGNED_BYTE, photo.bgr.data());
        }
        s.dirty = 0;
        interior.set("hung", mask);
        interior.set("policy", s.policy);
        auto& geo = models.at("Mulgyeol").geo;
        BindVertexArray(geo.vao);
        glDrawArrays(GL_TRIANGLES, 0, geo.count);
        bind(12, GLuint(previous));
    }
    // Develop at a fixed resolution even in a small window. The 3:2
    // crop gets one sample per output pixel, four with supersampling.
    GLuint negative = 0, paper = 0;
    void takePair(Game& g)
    {
        constexpr int width = Together::Prints::w * 5 / 4, height = Together::Prints::h * 5 / 4;
        if (!negative)
        {
            GenFramebuffers(1, &negative);
            BindFramebuffer(GL_FRAMEBUFFER, negative);
            paper = texture(11, width, height, GL_RGBA8);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, paper, 0);
            validate();
            bind(11, portraits);
        }
        render(g, width, height, negative);
        auto& a = g.together.photos;
        if (a.exposing)
            expose(a, width, height);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    // Restore the same samplers as the opaque characters, after every
    // occluder has been recorded. Uniforms belong to cast.program and
    // retain the light transforms from actors().
    void resolvePortrait(const Camera& cam, bool nearSun)
    {
        if (cast.queue.empty())
        {
            edges.active = false;
            return;
        }
        constexpr int slots[] = {0, 3, 9, SubjectLight::Unit, StreetSun::Unit, StreetBounce::Unit};
        GLint previous[std::size(slots)]{};
        for (size_t i = 0; i < std::size(slots); ++i)
        {
            ActiveTexture(GL_TEXTURE0 + slots[i]);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous[i]);
        }
        bind(0, cast.atlas);
        bind(3, cast.epidermis);
        bind(9, cast.pores);
        if (subjectLight.count)
            bind(SubjectLight::Unit, subjectLight.atlas);
        if (nearSun)
            bind(StreetSun::Unit, streetSun.atlas);
        if (bounce.active)
            bind(StreetBounce::Unit, bounce.coefficients);
        edges.draw(cam, cast, w, h);
        for (size_t i = 0; i < std::size(slots); ++i)
            bind(slots[i], GLuint(previous[i]));
    }
    double focusPlane(Game& g)
    {
        auto& cam = g.camera;
        auto& lens = g.lens;
        if (g.theatre.speaking())
            return 1.32 - .12 * HanStage::ease((g.theatre.age + 3.22 * g.theatre.chapter) / 6.);
        if (g.hands.open())
            return g.clinicFocus();
        if (g.night.speaking())
            return g.night.passenger ? 1.51 : .919;
        double focus =
            g.stall.open() && g.stall.page != Hotteok::Grill && g.stall.page != Hotteok::Break ? 2.68 : 0.;
        if (g.request.phase == Request::Offer)
            for (const auto& person : g.street.people)
                if (person.seed == g.request.speaker)
                    focus = (at(person.point, person.h + 1.55) - cam.eye).dot(cam.front);
        if (g.soundings.seated())
            focus = 2.34;
        if (g.soundings.face() && !g.source.open())
        {
            auto p = Soundings::artist;
            auto& actor = SeoulCast::FieldContact::at(Soundings::writer);
            double h = g.city.world.elevation(p) + 1.55 * Encounters::scale(actor.seed());
            focus = (at(p, h) - cam.eye).dot(cam.front) - .08;
        }
        if (g.source.open())
        {
            Pos p = Testimony::point(g.source.site, g.dispatch);
            double size = Encounters::scale(SeoulCast::FieldContact::at(g.source.site).seed());
            focus = (at(p, g.city.world.elevation(p) + 1.55 * size) - cam.eye).dot(cam.front) - .08;
        }
        if (g.shelter.open() || g.visits.open() || g.studioConversation())
        {
            Pos q = !g.shelter.open() ? g.welcome.point(g.portraitSite()) : g.shelter.point(g.shelter.speaker);
            focus = (at(q, g.city.world.elevation(q) + 1.5) - cam.eye).dot(cam.front);
        }
        if (g.relay.modal())
        {
            auto q = g.relay.goal();
            focus = (at(q, g.city.world.elevation(q) + (g.relay.returning() ? 1.5 : 1.05)) - cam.eye)
                        .dot(cam.front) -
                    .18;
        }
        if (g.fm.inside() && g.fm.page != Airwave::Floor && g.fm.page != Airwave::Edit)
            focus = 1.74;
        if (g.supper.conversation() || g.supper.preview(g.visits))
            focus =
                (at(Supper::seat, g.city.world.elevation(Supper::door) + 1.23) - cam.eye).dot(cam.front) - .065;
        if (g.rail.page == Rail::Listen)
            focus = 1.26;
        if (g.bonds.scene())
            focus = (at(g.friendWalk.point, g.friendWalk.height + 1.55) - cam.eye).dot(cam.front);
        if (g.cat.open())
            focus =
                (at(g.cat.point(), g.city.world.elevation(g.cat.point()) + .35) - cam.eye).dot(cam.front) - .23;
        if (g.friendWalk.pair())
            focus = 2.7;
        if (g.album.page == Album::Lens)
            focus = std::clamp(
                (Encounters::spot(g.album.district()).arrival - g.welcome.point(g.album.district())).length(),
                1.25, 3.16);
        if (lens.open())
            focus = StreetLens::planes[lens.focus];
        if (g.posing())
            focus = Together::radius - .16;
        if (g.freq.closeup())
            focus = 1.92;
        return focus;
    }
    void skyAt(const Game& g, int width)
    {
        sun = (g.weather == 1 ? V{-.84, -.34, .31} : V{-.61, -.57, .91}).norm();
        clouds.update(blank, g.camera.eye, sun, g.weather, g.time, width, maxTexture);
    }
    void render(Game& g, int width, int height, GLuint output = 0)
    {
        sizeScene(width, height);
        contacts.clear();
        footprints.clear();
        paving.plane = {};
        g.aim(double(w) / h);
        flight.ripples = false;
        auto& cam = g.camera;
        auto& blocks = g.city.resident;
        const auto [center, span] = shadowArea(g);
        skyAt(g, width);
        V r = sun.cross(Up).norm();
        light = Mat::rows(r * (1 / span), r.cross(sun) * (1 / span), sun * (-1. / 1300), center);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        if (g.recital.inside())
        {
            if (!musicRoom)
                musicRoom = std::make_unique<RecitalRenderer>();
            edges.active = false;
            showers.puddles.begin(g.expressionTime, false);
            musicRoom->draw(cam, g.recital, tide.installation, blank, lanterns, frame, w, h,
                            int(g.soundings.wall()));
            present(g, width, height, output, 0., true, false);
            return;
        }
        const bool exterior = !g.fm.inside() && !g.rail.inside() && !g.show.inside();
        concourse.locate(g.city.world, exterior && !g.workshop.open && !g.room.inside() && !g.garden.inside());
        bounce.active = false;
        spill.clear();
        tide.update(blank, cam, exterior && blocks.count(WaveHall::tile), highQuality,
                    g.time + g.soundings.spent, int(g.soundings.wall()), g.soundings.pulse());
        if (exterior)
        {
            sunlight(g, false);
            findLamps(g);
            displayLights(g);
            reflectCity(g);
            if (!g.sim.driving && !g.map && !g.flying && !g.workshop.open && !g.room.inside() &&
                !g.garden.inside())
                bounce.project(blank, sun, g.weather, g.time, clouds);
        }
        actorShadows(g);
        const bool nearSun = exterior && g.weather <= 1 && !g.flying && !g.map && !g.workshop.open &&
                             !g.room.inside() && !g.garden.inside();
        if (nearSun)
            sunlight(g, true);
        if (g.panorama.streetLevel())
            streetSky.read(g.city, center, blank, maxTexture);
        else if (exterior && !g.flying && !g.map && !g.workshop.open && !g.room.inside() && !g.garden.inside())
            streetSky.read(g.city, cam.eye, blank, maxTexture);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (nearSun)
            streetSun.read();
        reflectCrowd(g);
        if (supersampled && exterior && g.weather != 0 && !g.flying && !g.map && !g.workshop.open &&
            !g.room.inside() && !g.garden.inside())
            reflectRain(g);
        staffPass(g);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        glViewport(0, 0, w, h);
        if (exterior)
        {
            if (g.city.center != Neon::key)
            {
                prepare(horizon.shader, g);
                horizon.draw(cam, g.city, g.weather);
            }
            surfacePass(g);
            for (auto& [k, m] : blocks)
            {
                if (!cam.visible(m->center, 490))
                    continue;
                auto d = m->center - cam.eye;
                for (int i = 0; i <= Count + 1; i++)
                {
                    if (i == Count && d.dot(d) > 970 * 970)
                        continue;
                    city.set("layer", i);
                    m->draw(i, false, &cam);
                }
            }
            tide.draw(cam.vp, cam.eye, sun, g.weather);
            if (!g.room.inside() && !g.garden.inside() && !g.workshop.open)
            {
                auto t = g.theatre.clock(g.expressionTime);
                auto plan = Passage::Blackout::Plan(g.theatre.applied());
                flight.draw(cam, frame, w, h, t, g.weather, plan, g.theatre.taped());
                birds.draw(cam, t, g.weather, sun);
            }
            V delta = HandModel::base() - cam.eye;
            if (delta.dot(delta) < 32. * 32. && concourse.clinic.x && cam.visible(HandModel::base(), 1.))
            {
                if (!handModel)
                    handModel = std::make_unique<HandModel>();
                prepare(handModel->shader, g);
                handModel->draw(cam, g.hands.signal(g.expressionTime), g.expressionTime);
            }
            shopWindows(g, cam.vp, cam.eye, false, [&](V p) { return cam.visible(p, 490); });
        }
        showers.count = 0;
        showers.puddles.begin(g.expressionTime, g.weather == 2);
        const double focus = focusPlane(g);
        cast.beginLens(cam, focus);
        actors(g, false);
        auto order = cast.orderLens();
        streetSun.restore();
        if (g.room.inside() || g.garden.inside() || g.fm.inside() || g.rail.inside() || g.show.inside())
        {
            // Share the city lens and draw in local metres to retain sub-centimetre detail.
            prepare(interior, g);
            bool garden = g.garden.inside();
            V eye =
                (g.fm.inside() || g.rail.inside() || g.show.inside())
                    ? cam.eye
                    : cam.eye - at(g.sim.walker, g.sim.walkerZ + (garden ? Greenhouse::roof : Room::height));
            interior.set("booth", int(g.fm.inside()));
            interior.set("gallery", int(g.show.inside()));
            if (g.show.inside())
                interior.set("time", g.show.age);
            interior.set("train", int(g.rail.inside()));
            interior.set("railMap", 12);
            interior.set("station", g.rail.id - DistrictStart);
            if (g.rail.inside())
                interior.set("time", g.rail.age);
            interior.set("garden", int(garden));
            interior.set("vigor", 1.);
            interior.set("eye", V{eye.x, -eye.y, eye.z});
            interior.set("portraits", 11);
            interior.set("photo", g.room.page == Room::Frame ? g.room.cursor - 1 : g.room.photo);
            auto piece = [&](const char* name)
            {
                auto& geo = models.at(name).geo;
                BindVertexArray(geo.vao);
                glDrawArrays(GL_TRIANGLES, 0, geo.count);
            };
            interior.set("selected", g.room.page == Room::Desk ? g.room.cursor : -1);
            if (g.fm.inside())
            {
                ActiveTexture(GL_TEXTURE0 + 12);
                GLint previous;
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
                if (!airSign)
                {
                    auto data = bytes("Desktop/data/airwave.raw");
                    if (data.size() != 8 + 1024 * 256 * 4)
                        throw std::runtime_error("Invalid radio sign");
                    airSign = texture(12, 1024, 256, GL_RGB8, data.data() + 8);
                }
                else
                    bind(12, airSign);
                int on = 0;
                for (int i = 0; i < 8; i++)
                    if (g.fm.records[i])
                        on |= 1 << i;
                interior.set("hung", on);
                interior.set("selected", int(g.fm.draft));
                interior.set("time", g.fm.age);
                piece("Saebyeok");
                bind(12, GLuint(previous));
            }
            else if (g.show.inside())
                exhibition(g.show);
            else if (g.rail.inside())
                piece("SaitLine");
            else if (garden)
            {
                auto& plot = g.garden;
                piece("Atrium");
                for (int i = 0; i < 3; ++i)
                {
                    double strength =
                        plot.ready() ? (plot.policy(plot.id) ? 1. : .64 + .36 * std::min(1., plot.age * .8))
                                     : (plot.water[i] == plot.goal[i] ? .64 : .30);
                    interior.set("vigor", strength);
                    interior.set("policy", plot.water[i]);
                    piece(i == 0 ? "Garden0" : i == 1 ? "Garden1" : "Garden2");
                }
                interior.set("vigor", 1.);
                if (plot.ready())
                    piece("Baskets");
            }
            else
            {
                piece("Room");
                constexpr const char* keepsakes[] = {"NightBus", "Paperweight", "Receiver"};
                for (int i = 0; i < Post::count; ++i)
                    if (int variant = Room::variant(g.post, i); variant >= 0)
                    {
                        interior.set("policy", variant);
                        piece(keepsakes[i]);
                    }
            }
        }
        else
        {
            shadePavement(g);
            trails(g);
        }
        const bool inside = g.room.inside() || g.garden.inside() || g.fm.inside() || g.rail.inside() ||
                            g.show.inside() || g.supper.open();
        const bool precipitating = g.weather == 2 && !g.night.inCabin() && !g.fm.inside() && !g.rail.inside() && !g.show.inside();
        auto& lens = g.lens;
        if (g.posing() && g.together.photos.exposing)
        {
            // Only query depth on shutter press. A pillar, vehicle or wall
            // between either face and the camera must not consume a print.
            auto& t = g.together;
            t.blocked = false;
            for (bool player : {false, true})
            {
                auto p = t.mark(g.sim.walker, player);
                unsigned seed = player ? Encounters::walkerSeed : Encounters::seed(g.friendWalk.guest);
                V delta = at(p, g.sim.walkerZ + 1.61 * Encounters::scale(seed)) - cam.eye;
                double z = cam.front.dot(delta), k = cam.scale * .5 / z;
                int x = int(w * (.5 + k * cam.across.dot(delta) / cam.aspect));
                int y = int(h * (.5 + k * cam.up.dot(delta)));
                float value = 1;
                glReadPixels(x, y, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &value);
                double depth = .18 * 4400. / (4400. - value * 4399.82);
                t.blocked |= std::abs(z - depth) > .39;
            }
            if (t.blocked)
                t.photos.exposing = false;
        }
        if (lens.open() && lens.pending)
        {
            Pos uv;
            double z;
            lens.obstructed = false;
            if (g.framed(uv, z))
            {
                float depthValue = 1;
                glReadPixels(int(uv.x * w), int((1. - uv.y) * h), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT,
                             &depthValue);
                double actual = .18 * 4400. / (4400. - depthValue * 4399.82);
                lens.obstructed = std::abs(z - actual) > .37;
            }
        }
        if (order.valid())
            order.get();
        resolvePortrait(cam, nearSun);
        if (precipitating)
        {
            V travel{};
            if (!g.flying && !inside)
                travel = g.sim.driving ? at(forward(g.sim.yaw)) * g.sim.velocity
                                       : at(forward(g.sim.heading)) * g.sim.walkSpeed;
            showers.draw(cam, blank, z, w, h, g.expressionTime, focus, travel, inside, streetSky);
        }
        streetSky.restore();
        present(g, width, height, output, focus, inside, precipitating);
    }
    void present(Game& g, int width, int height, GLuint output, double focus, bool inside, bool precipitating)
    {
        const auto& cam = g.camera;
        const auto& lens = g.lens;
        glDisable(GL_DEPTH_TEST);
        const bool scattered = bloom.filter(color, blank, width, height, supersampled, g.weather);
        BindFramebuffer(GL_FRAMEBUFFER, output);
        glViewport(0, 0, width, height);
        prepare(sky, g);
        flight.sample(sky);
        sky.set("lightPass", int(scattered));
        sky.set("lightSpill", Bloom::Unit);
        sky.set("supersampled", int(supersampled));
        sky.set("indoors", int(inside));
        sky.set("precipitating", int(precipitating));
        sky.set("rainClock", g.expressionTime);
        const bool hot = g.supper.seated() && g.supper.step > 0;
        sky.set("brothOrigin", hot ? at(Supper::door, g.city.world.elevation(Supper::door)) : V{});
        showers.puddles.upload(sky);
        edges.upload(sky);
        sky.set("streaks", RainField::Unit);
        sky.set("frame", 3);
        sky.set("depth", 4);
        sky.set("wetPlane", paving.plane);
        sky.set("wetCity", 5);
        if (paving.plane.z > 0.)
            bind(5, paving.film);
        sky.set("velocity", g.flying ? 0. : std::abs(g.sim.velocity));
        sky.set("burst", g.fovKick);
        sky.set("exposure", lens.open() ? std::exp2(lens.ev * .5) : 1.);
        sky.set("film", g.posing()                    ? g.together.photos.film
                        : lens.open()                 ? lens.film
                        : g.album.page == Album::Lens ? g.album.film
                                                      : 0);
        sky.set("focus", focus);
        const bool walking = g.follow.active && !g.follow.close && focus <= 0.;
        sky.set("streetFocus", walking ? g.follow.focus : 0.);
        sky.set("background", 9);
        sky.set("front", cam.front);
        sky.set("across", cam.across * (cam.aspect / cam.scale));
        sky.set("up", cam.up * (1. / cam.scale));
        BindVertexArray(blank);
        GLint previous = focus > 0. ? defocus(width, height, output) : 0;
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if (focus > 0.)
            bind(9, GLuint(previous));
        if (precipitating)
            showers.restore();
        flight.restore();
        edges.restore();
        if (scattered)
            bloom.restore();
    }
};
