#pragma once
#include "ghost.h"
#include "tread.h"
#include "shop.h"
#include "workshop.h"
#include "mirror.h"
#include "busking.h"
#include "together.h"
#include "panorama.h"
#include "exhibition.h"
#include "pavilion.h"
#include "noodles.h"
#include "soundings.h"
#include "resonance.h"
#include "wave_hall.h"
#include "homewalk.h"
#include "room.h"
#include "greenhouse.h"
#include "welcome.h"
#include "rail.h"
#include "alleycat.h"
#include "frequency.h"
#include "companion.h"
#include "bonds.h"
#include "RaceRewind.h"
#include "Signs.h"
#include "ListeningArcade.h"
#include "Podium.h"
#include "Haeon.h"
#include "HanStage.h"
#include "StreetCrown.h"
#include "night_view.h"
#include "night_crew.h"
#include "hand_story.h"
#include "flight_story.h"
#include "PalaceGate.h"
#include "Spire.h"
#include "Hannam.h"
#include "boulevard.h"
#include "FootTraffic.h"
#include "airwave.h"
#include "hotteok.h"
#include "testimony.h"
#include "walk_camera.h"
#include "appeal.h"
#include "echo.h"
#include "PhoneHud.h"
#include <future>
#include <set>
#include <chrono>
inline Pos place(int i)
{
    return position(sites[i].lat, sites[i].lon);
}
struct Block
{
    std::shared_ptr<Tile> tile;
    Mesh signs, trees, rooms;
    struct Display
    {
        V center, normal;
        float half;
        unsigned room, finish = 0;
    };
    std::vector<Display> displays;
    void rememberWindows()
    {
        // The GPU upload releases both quads. Keep one small record per
        // real opening for light spill, reflection planes and QA cameras.
        displays.reserve(rooms.vertices.size() / 8);
        for (size_t i = 0; i + 7 < rooms.vertices.size(); i += 8)
        {
            const Vertex& v = rooms.vertices[i];
            Point a = v.p, b = rooms.vertices[i + 1].p;
            V mid{tile->east + .5 * (a.x + b.x), tile->south + .5 * (a.z + b.z), a.h + 1.59};
            V side{b.x - a.x, b.z - a.z, 0.};
            displays.push_back({mid, Up.cross(side).norm(), .5f * std::hypot(b.x - a.x, b.z - a.z),
                                unsigned((v.rgb >> 8) & 255), unsigned(v.rgb & 255)});
        }
    }
    Geometry shopfronts;
    Geometry batches[Count + 2];
    V center;
    struct Grove
    {
        Geometry wood, leaves;
        // Only the innermost ring has individual leaf geometry. Hold
        // across a short turn so the glass, sun and eye see one crown.
        struct Individual
        {
            Geometry mesh;
            V center;
            double radius;
        };
        std::map<size_t, Individual> crowns;
        Pos last{};
        bool seen = false;
    };
    std::unique_ptr<Grove> detail;
    std::vector<Arbor::Tree> saplings, planted;
    static void tagSprays(Mesh& cards, size_t first = 0)
    {
        // A separate UV range identifies only the replaceable sprays.
        // Never fade independent roof gardens or a distant skyline.
        for (size_t i = first; i < cards.vertices.size(); ++i)
            cards.vertices[i].u += 8.f;
    }
    void focusCanopy(Pos eye)
    {
        auto& nearField = *detail;
        if (nearField.seen && (nearField.last - eye).length() < 1.4)
            return;
        nearField.last = eye;
        nearField.seen = true;
        for (size_t i = 0; i < saplings.size() + planted.size(); ++i)
        {
            const auto& tree = i < saplings.size() ? saplings[i] : planted[i - saplings.size()];
            const auto pos = tree.foot;
            const Pos foot{pos.x + tile->east, -pos.z - tile->south};
            const double distance = (foot - eye).length();
            if (distance > 61. + .52 * tree.height)
            {
                nearField.crowns.erase(i);
                continue;
            }
            if (distance > 52. + .52 * tree.height)
                continue;
            const auto [it, added] = nearField.crowns.try_emplace(i);
            if (!added)
                continue;
            Mesh canopy;
            Arbor::Crown(tree, canopy).grow();
            auto& crown = it->second;
            crown.center = {foot.x, -foot.y, pos.h + .70 * tree.height};
            crown.radius = .59 * tree.height;
            crown.mesh.load(canopy, tile->east, tile->south);
        }
    }

    // Promote whole tiles well before the closest bark is resolved.
    // Keep the last choice through a buffer so a U-turn at the
    // boundary cannot churn geometry on the render thread.
    void treeRange(Pos eye)
    {
        if (saplings.empty() && planted.empty())
            return;
        double dx = std::max(0., std::abs(eye.x - center.x) - Size * .5);
        double dz = std::max(0., std::abs(eye.y + center.y) - Size * .5);
        double distance2 = dx * dx + dz * dz;
        if (detail)
        {
            if (distance2 > 418. * 418.)
                detail.reset();
            else if (distance2 < 75. * 75.)
                focusCanopy(eye);
            else
            {
                detail->crowns.clear();
                detail->seen = false;
            }
            return;
        }
        if (distance2 > 335. * 335.)
            return;
        Mesh bark, leaves;
        bark.vertices.reserve(saplings.size() * 108);
        bark.indices.reserve(saplings.size() * 406);
        leaves.vertices.reserve(saplings.size() * 32);
        leaves.indices.reserve(saplings.size() * 48);
        for (const auto& tree : saplings)
            tile->grow(tree, bark, leaves);
        detail = std::make_unique<Grove>();
        detail->wood.load(bark, tile->east, tile->south, true);
        tagSprays(leaves);
        detail->leaves.load(leaves, tile->east, tile->south);
        if (distance2 < 75. * 75.)
            focusCanopy(eye);
    }
    void draw(int layer, bool depthOnly = false, const Camera* view = nullptr) const
    {
        if (detail && layer == Count + 1)
        {
            // The far cards are a contiguous prefix. Roof gardens and
            // the shelter's trees follow them and stay at full detail.
            batches[layer].draw(depthOnly, int(saplings.size()) * Arbor::Tree::SkylineIndices);
            detail->leaves.draw(depthOnly);
            for (const auto& [index, crown] : detail->crowns)
                if (!view || view->visible(crown.center, crown.radius))
                    crown.mesh.draw(depthOnly);
        }
        else
        {
            batches[layer].draw(depthOnly);
            if (detail && layer == Solid)
                detail->wood.draw(depthOnly);
        }
    }
    static std::shared_ptr<Block> decode(Key k)
    {
        if (k == Neon::key)
        {
            auto block = std::make_shared<Block>();
            block->tile = std::make_shared<Tile>();
            Neon::district(*block->tile, block->signs);
            block->center = {Neon::origin + 250, Neon::origin + 250, 90};
            return block;
        }
        const std::string base = "Content/Seoul/Metro/";
        static const auto plan = []() {
            auto buf = bytes("Content/Seoul/Metro/roadwork.bin");
            RoadPlan result;
            if (!result.read(buf.data(), buf.size()))
                throw std::runtime_error("Invalid road data");
            return result;
        }();
        auto data = bytes(base + filename(k), false);
        auto t = std::make_shared<Tile>();
        if (data.empty() || !t->read(k, data.data(), data.size(), plan))
            return {};
        static const auto trees = bytes(base + "trees.grid");
        auto block = std::make_shared<Block>();
        t->greenery(trees.data(), trees.size(), &block->trees, &block->saplings);
        auto hero =
            bytes(base + "h_" + std::to_string(k.first) + "_" + std::to_string(k.second) + ".bin", false);
        if (!hero.empty() && !Architecture::install(*t, hero.data(), hero.size()))
            throw std::runtime_error("Invalid landmark");
        Hannam::finish(*t);
        block->tile = t;
        block->center = {t->east + 250., t->south + 250., 120.};
        StreetType::Collection street;
        streetLevel(t.get(), block->signs, &block->rooms, &t->meshes[Solid], &street);
        ListeningArcade::install(*t, block->rooms, street);
        Podium::install(*t, block->rooms, street);
        RiverStops::install(*t, street);
        Haeon::install(*t, street);
        HanStage::install(*t, street);
        block->rememberWindows();
        street.merge(block->rooms);
        boulevard(*t, block->signs);
        WaveHall::bezel(*t);
        const auto posters = Civic::hoardings(street.paint);
        Civic::gallery(*t, t->meshes[Solid], block->signs, posters);
        Civic::terraces(*t, t->meshes[Solid], block->trees, block->signs, posters);
        // The local light field already includes the lamps under the canopy.
        size_t firstSpray = block->trees.vertices.size();
        pavilion(*t, block->signs, block->trees, false, &block->planted);
        tagSprays(block->trees, firstSpray);
        noodles(*t, block->signs);
        TidalBench::install(*t);
        photoShop(*t, block->signs);
        if (!hero.empty())
            Gates::finish(*t);
        return block;
    }
    // Crossed foliage cards project to lines from above. Use a rounded
    // crown for diffuse skylight only. Keep the alpha-tested cards for
    // reflections and the directional sun.
    Geometry crowns;
    void uploadCrowns()
    {
        Mesh plan;
        for (size_t i = 0; i + 3 < trees.vertices.size(); i += 4)
        {
            auto a = trees.vertices[i].p, b = trees.vertices[i + 1].p, c = trees.vertices[i + 2].p;
            float x = (a.x + b.x) * .5f, y = (a.z + b.z) * .5f;
            float r = std::hypot(a.x - b.x, a.z - b.z) * .385f;
            float top = c.h - .097f * (c.h - a.h);
            if (r > .15f)
                plan.quad({x - r, y - r, top}, {x + r, y - r, top}, {x + r, y + r, top}, {x - r, y + r, top},
                          0xffffff);
        }
        crowns.load(plan, tile->east, tile->south);
    }
    void upload()
    {
        uploadCrowns();
        for (int layer = 0; layer < Count; layer++)
            batches[layer].load(tile->meshes[layer], tile->east, tile->south, layer == Solid);
        batches[Count].load(signs, tile->east, tile->south);
        batches[Count + 1].load(trees, tile->east, tile->south);
        shopfronts.load(rooms, tile->east, tile->south);
    }
};
struct CityStream
{
    using Entry = std::shared_ptr<Block>;
    Surface world;
    std::map<Key, Entry> resident;
    std::map<Key, std::future<Entry>> jobs;
    std::set<Key> missing;
    Key center{};
    int radius = 4;
    Pos observer{};
    int range(Key p) const
    {
        return std::max(std::abs(center.first - p.first), std::abs(center.second - p.second));
    }
    void install(Key k, Entry block)
    {
        if (!block)
        {
            missing.insert(k);
            return;
        }
        if (resident.count(k) || range(k) > radius)
            return;
        block->upload();
        block->treeRange(observer);
        resident[k] = block;
        world.tiles[k] = block->tile;
    }
    void moveTo(Pos p)
    {
        center = tileOf(p);
        observer = p;
        for (auto it = resident.begin(); it != resident.end();)
        {
            if (range(it->first) > radius)
            {
                world.tiles.erase(it->first);
                it = resident.erase(it);
            }
            else
            {
                it->second->treeRange(observer);
                ++it;
            }
        }
    }
    void prime(Pos p, int r = 1)
    {
        moveTo(p);
        for (int i = -r; i <= r; i++)
            for (int j = -r; j <= r; j++)
            {
                Key k{center.first + i, center.second + j};
                if (!resident.count(k) && !missing.count(k))
                    install(k, Block::decode(k));
            }
    }
    void pump(Pos p)
    {
        moveTo(p);
        for (auto it = jobs.begin(); it != jobs.end(); ++it)
            if (it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            {
                install(it->first, it->second.get());
                jobs.erase(it);
                break;
            }
        for (int d = 0; d <= radius && jobs.size() < 3; d++)
            for (int i = -d; i <= d && jobs.size() < 3; i++)
                for (int j = -d; j <= d && jobs.size() < 3; j++)
                {
                    Key k{center.first + i, center.second + j};
                    if (range(k) == d && !resident.count(k) && !missing.count(k) && !jobs.count(k))
                        jobs.emplace(k, std::async(std::launch::async, Block::decode, k));
                }
    }
};
struct Game
{
    CityStream city;
    AfterRain::Run sim;
    Sprint race;
    Rival rival;
    RaceRewind replay;
    Tread tread, opponentTread;
    Phone::Pad touch;
    Phone::Hud overlay;
    Phone::Garage garage;

    bool board = false;
    int prize = 0;
    double fovKick = 0, lean = 0;
    Flow flow;
    Sidewalk street;
    SeoulCast::FootTraffic footTraffic;
    std::vector<Sidewalk::Resident> crossing;
    Request request;
    Relay relay;
    Airwave fm;
    Soundings soundings;
    Resonance recital;
    NightRide night;
    HandStory hands;
    FlightStory theatre;
    bool atRecital() const
    {
        return !map && walkingFree() && !friendWalk.active() && !home.active() && !freq.outside() &&
               welcome.state == Welcome::Idle && inReach(ListeningArcade::threshold, 1.95);
    }
    bool atListeningSeat() const
    {
        return soundings.published != Soundings::None && !map && walkingFree() && !friendWalk.active() &&
               !home.active() && !freq.outside() && welcome.state == Welcome::Idle &&
               inReach(Soundings::place(), 1.08);
    }
    bool atListeningPost() const
    {
        return !map && walkingFree() && !friendWalk.active() && !home.active() && !freq.outside() &&
               welcome.state == Welcome::Idle && inReach(Soundings::artist, 2.65);
    }
    bool followUpAtMapo() const
    {
        return source.site == Soundings::writer && soundings.published != Soundings::None &&
               !Testimony::assigned(dispatch);
    }
    Hotteok stall;
    bool atCart(int id) const
    {
        return id >= DistrictStart && id < SiteCount && canPhotograph() && welcome.state == Welcome::Idle &&
               !canSpeak(id) && !atLift(id) && !nearCat() && inReach(Hotteok::point(id), 2.62);
    }
    Echo echo;
    Shelter shelter;
    Appeal appeal;
    int appealContact() const
    {
        if (!walkingFree() || map || home.active() || supper.open() || gig.open() || friendWalk.active() ||
            post.page != Post::Closed || album.page != Album::Closed || freq.page != Frequency::Closed ||
            lens.open())
            return -1;
        return appeal.contact(shelter, visits);
    }
    Encounters visits;
    Studio studio;
    Workshop workshop;
    Busking gig;
    Album album;
    Together together;
    bool posing() const
    {
        return together.live();
    }
    bool canPoseTogether() const
    {
        return !map && !paused && friendWalk.page == Companion::Walk && sideBySide() &&
               (bonds.page == Bonds::Closed || bonds.page == Bonds::Walk);
    }
    Exhibition show;
    StreetLens lens;
    Panorama panorama;
    void placeCamera()
    {
        const auto frame = panorama.frame();
        drone = frame.eye;
        altitude = frame.altitude;
    }
    void previewStop(int delta)
    {
        if (lens.page != StreetLens::Finder || lens.pending)
            return;
        panorama.select(lens, delta);
        flying = true;
        placeCamera();
        city.prime(drone);
        // Reach the subject's block as well as the nearby foreground.
        const auto& stop = panorama.view();
        auto target = tileOf({stop.east, -stop.south});
        if (!city.resident.count(target) && !city.missing.count(target))
            city.install(target, Block::decode(target));
    }
    void localCamera()
    {
        if (!panorama.active())
            return;
        panorama.leave(lens);
        flying = false;
        city.prime(sim.player());
    }
    bool canPhotograph() const
    {
        return !paused && !map && walkingFree() && !home.active() && !friendWalk.active() && !freq.outside();
    }
    // Project the interviewed resident's face. The depth pass also checks
    // for occlusion when the shutter fires. Free photography works anywhere.
    bool framed(Pos& uv, double& z) const
    {
        int id = lens.id;
        if (id < DistrictStart || id >= SiteCount || !visits.answer(id) || lens.policy(id))
            return false;
        auto p = welcome.point(id);
        V d = at(p, city.world.elevation(p) + 1.60 * Encounters::scale(Encounters::seed(id))) - camera.eye;
        z = camera.front.dot(d);
        if (z < 1.4 || z > 32)
            return false;
        double k = camera.scale * .5 / z;
        uv = {.5 + k * camera.across.dot(d) / camera.aspect, .5 - k * camera.up.dot(d)};
        return std::abs(uv.x - .5) < .41 && std::abs(uv.y - .5) < .39 && k * 1.7 > .10;
    }
    Supper supper;
    HomeWalk home;
    Post post;
    Rail rail;
    Room room;
    Greenhouse garden;
    bool atLift(int id) const
    {
        return id >= DistrictStart && id < SiteCount && walkingFree() && !friendWalk.active() &&
               !home.active() && !freq.outside() && welcome.state == Welcome::Idle &&
               inReach(Greenhouse::entrance(id), 1.85);
    }
    Welcome welcome;
    Frequency freq;
    Companion friendWalk;
    AlleyCat cat;
    bool onCatPath() const
    {
        return cat.id >= DistrictStart && walkingFree() && !home.active() && !friendWalk.active() &&
               !freq.outside() && welcome.state == Welcome::Idle && nearbyResident() == cat.id;
    }
    bool nearCat() const
    {
        return onCatPath() && inReach(cat.point(), 2.35);
    }
    void updateCat(double dt)
    {
        int id = nearbyResident();
        if (id < 0)
        {
            cat.id = -1;
            return;
        }
        if (cat.id != id)
        {
            // Pick a parallel strip on the pavement. Never send the cat into traffic.
            double side = 0.;
            for (double offset : {.72, -.72, .42, -.42})
            {
                bool good = true;
                for (int i = 8; i <= 80; ++i)
                {
                    auto p = AlleyCat::location(id, i * .25, offset);
                    auto floor = city.world.floorAt(p);
                    if (floor.water || floor.road || !city.world.clear(p, .18, true))
                    {
                        good = false;
                        break;
                    }
                }
                if (good)
                {
                    side = offset;
                    break;
                }
            }
            cat.settle(id, side);
        }
        if (onCatPath())
            cat.move(sim.walker, dt);
    }
    Mirror mirror;
    bool ownsCharm(int id) const
    {
        switch (id)
        {
        case 0:
            return true;
        case 1:
            return garden.finished != 0;
        case 2:
            return freq.shared != 0;
        case 3:
            return (freq.done & ~freq.shared) != 0;
        case 4:
            return bonds.finished != 0;
        default:
            return false;
        }
    }
    Bonds bonds;
    std::array<bool, 10> memories(int siteId) const
    {
        return {visits.answer(siteId) != 0,
                garden.policy(siteId) != 0,
                supper.shared(siteId),
                home.policy(siteId) != 0,
                !album.shots[siteId - DistrictStart].empty(),
                freq.policy(siteId) != 0,
                friendWalk.policy(siteId) != 0,
                rail.policy(siteId) != 0,
                stall.policy(siteId) != 0,
                together.has(siteId)};
    }
    bool canInvite(int who) const
    {
        auto events = memories(who);
        return bonds.policy(who) || (events[0] && std::count(events.begin(), events.end(), true) >=
                                                      (appeal.benefit(who, 3) ? 2 : 3));
    }
    bool notebookAvailable() const
    {
        return map && walkingFree() && !home.active() && !friendWalk.active() && !freq.outside();
    }
    bool sideBySide() const
    {
        return (sim.walker - friendWalk.point).length() <= 3.2 &&
               std::abs(sim.walkerZ - friendWalk.height) < 1.35;
    }
    void appointment(bool revisit)
    {
        int id = bonds.id;
        if (bonds.page != Bonds::Book || !canInvite(id))
            return;
        fastTravel(id);
        if (!revisit && bonds.policy(id))
        {
            // The approach segment is the same unobstructed pavement as a normal greeting.
            if (bonds.policy(id) == 1)
                startWalk(Encounters::spot(id).resident + Welcome::axis(id) * 2.45, look);
            else
                wave();
            return;
        }
        bringFriend(id);
        bonds.page = Bonds::Walk;
    }
    void startTogether()
    {
        auto& f = friendWalk;
        auto p = welcome.point(f.guest);
        auto d = sim.walker - p;
        f.begin(p, city.world.elevation(p), std::atan2(d.x, d.y));
        welcome = {};
        visits.speaker = -1;
        studio.page = Studio::Closed;
        paused = false;
    }
    bool canIntroduce() const
    {
        auto& f = friendWalk;
        return f.page == Companion::Walk && !f.policy(f.guest) && canSpeak(f.host()) &&
               (sim.walker - f.point).length() < 3.5 && std::abs(sim.walkerZ - f.height) < 1.35;
    }
    void introduce()
    {
        if (!canIntroduce())
            return;
        auto& f = friendWalk;
        auto origin = Encounters::spot(f.host()).resident, away = Welcome::axis(f.host());
        Pos side = {away.y, -away.x};
        // Keep the two-shot on the approach pavement, even on a narrow street.
        f.center = origin;
        for (int step = 0; step <= 16; ++step)
        {
            auto p = origin + away * (step * .25);
            if (city.world.clear(p + side * .48, .23, true) && city.world.clear(p - side * .48, .23, true))
            {
                f.center = p;
                break;
            }
        }
        paused = true;
        f.page = Companion::Meet;
        f.conversation = 0;
    }
    bool canSurvey() const
    {
        return !map && walkingFree() && !gig.open() && !home.active() && post.page == Post::Closed &&
               album.page == Album::Closed && ((visits.open() && !visits.choosing()) || studioConversation());
    }
    bool atRobot() const
    {
        return freq.page == Frequency::Field && freq.last() && inReach(freq.robot(), 2.85);
    }
    void startSurvey()
    {
        visits.speaker = -1;
        studio.page = Studio::Closed;
        welcome = {};
        freq.page = Frequency::Field;
        // A greeting can move the interview off the original line. Only send the
        // player back to the start when cutting the corner would leave the pavement.
        freq.toStart = false;
        freq.leg = 0;
        auto span = freq.goal() - sim.walker;
        int steps = int(std::ceil(span.length() * 4));
        for (int j = 1; j < steps; ++j)
        {
            auto p = sim.walker + span * (double(j) / steps);
            auto floor = city.world.floorAt(p);
            if (floor.water || floor.road || !city.world.clear(p, .42, true) || (sim.car - p).length() < 3.)
            {
                freq.toStart = true;
                break;
            }
        }
        auto d = freq.goal() - sim.walker;
        look = std::atan2(d.x, d.y);
        pitch = .14;
        paused = false;
    }
    double expressionTime = 0, interviewAge = 0;
    int greetingRange(int siteId) const
    {
        if (siteId < DistrictStart || siteId >= SiteCount || !visits.answer(siteId))
            return 0;
        return (lens.policy(siteId) == 1 || home.policy(siteId) || friendWalk.policy(siteId) == 1 ||
                bonds.policy(siteId) == 2 || appeal.benefit(siteId, 1))
                   ? 24
               : supper.shared(siteId) ? 18
                                       : 12;
    }
    bool canWave(int id) const
    {
        int range = greetingRange(id);
        return range && std::abs(city.world.elevation(sim.walker) - sim.walkerZ) < 1.35 && !home.active() &&
               !map && !paused && !friendWalk.active() && !freq.outside() && walkingFree() &&
               welcome.state == Welcome::Idle && Welcome::onPath(id, sim.walker, range);
    }
    void wave()
    {
        int id = nearbyResident();
        if (!canWave(id))
            return;
        welcome.begin(id);
        auto d = welcome.point(id) - sim.walker;
        if (d.length() > .1)
            sim.heading = look = std::atan2(d.x, d.y);
    }
    void boardRail()
    {
        if (!notebookAvailable() || hover < DistrictStart || hover >= SiteCount)
            return;
        rail.board(hover, look, pitch);
        map = paused = false;
        look = 0;
        pitch = .095;
    }
    void leaveRail(bool arrive)
    {
        if (!rail.inside())
            return;
        int destination = rail.id;
        int exit = rail.policy(destination);
        if (arrive && (!exit || rail.page != Rail::Receipt))
            return;
        rail.page = Rail::Outside;
        paused = false;
        look = rail.streetLook;
        pitch = rail.streetPitch;
        if (!arrive)
            return;
        fastTravel(destination);
        auto& spot = Encounters::spot(destination);
        auto target =
            exit == 1 ? spot.resident + Welcome::axis(destination) * 2.45 : Greenhouse::entrance(destination);
        startWalk(target, look);
    }
    void enterRoom()
    {
        if (!walkingFree() || home.active() || !map)
            return;
        map = paused = false;
        room.enter(look, pitch);
        look = 0;
        pitch = .137;
    }
    bool beginHome(int siteId)
    {
        if (!walkingFree() || !supper.shared(siteId) || home.policy(siteId))
            return false;
        fastTravel(siteId);
        auto& w = home;
        w.id = siteId;
        // Prefer the right shoulder. Test the entire corridor, including
        // the turn back onto the original resident's mark at the end.
        for (double lateral : {.86, -.86, .48, -.48, 0.})
        {
            w.side = lateral;
            bool clear = true;
            for (int i = 0; i <= 92; i++)
            {
                w.distance = w.span().length() * i / 92.;
                auto p = w.point();
                auto floor = city.world.floorAt(p);
                if (floor.water || floor.road || !city.world.clear(p, .28, true))
                {
                    clear = false;
                    break;
                }
            }
            if (clear)
            {
                w.distance = 1.8;
                pitch = .214;
                return true;
            }
        }
        w.stop();
        return false;
    }
    bool besideFriend() const
    {
        return home.active() && home.waiting() && inReach(home.point(), 3.2);
    }
    bool homeChoice(int option)
    {
        if (!home.open())
            return false;
        if (!option || home.page == HomeWalk::Result)
        {
            if (home.page == HomeWalk::Result)
                home.stop();
            else
                home.page = HomeWalk::Field;
            paused = false;
            return false;
        }
        auto reward = home.choose(option);
        dispatch.balance += reward;
        paused = home.open();
        return reward != 0;
    }
    bool atDiner() const
    {
        auto d = sim.walker - Supper::door;
        return walkingFree() && std::abs(d.x) < 1.54 && d.y > -.65 && d.y < 1.5 &&
               inReach(Supper::door + Pos{0, 1.35}, 2.45);
    }
    bool canVisitPier() const
    {
        // On foot with no route, Y is free. If the player is navigating,
        // the same button still cancels the route on the map.
        return notebookAvailable() && journal.target < 0 && !dispatch.directions.live();
    }
    void visitPier()
    {
        if (!canVisitPier())
            return;
        travel(2);
        auto start = HanStage::place(-23.4, .318);
        auto direction = HanStage::place(-5.02, 3.3) - start;
        city.prime(start);
        startWalk(start, std::atan2(direction.x, direction.y));
        pitch = .096;
    }
    void visitDiner()
    {
        travel(3);
        startWalk(Supper::door + Pos{0, -5.6}, 0);
    }
    bool canPose() const
    {
        int id = album.district();
        return walkingFree() && visits.answer(id) && canSpeak(id);
    }
    int song() const
    {
        return visits.answer(Busking::club);
    }
    void sign(int choice)
    {
        if (int payment = gig.decide(choice))
        {
            dispatch.balance += payment;
            write();
        }
    }
    bool atTable() const
    {
        return walkingFree() && visits.answer(Studio::district) && !studio.stage &&
               sim.walker.x < Studio::door.x && inReach(Studio::table, 2.55);
    }
    void studioReply(int option)
    {
        if (!studio.open())
            return;
        auto faceDoor = [&]() {
            auto d = Studio::door - sim.walker;
            sim.heading = look = std::atan2(d.x, d.y);
            pitch = .12;
        };
        if (!option)
        {
            if (studio.page == Studio::Result)
                faceDoor();
            studio.page = Studio::Closed;
        }
        else if (studio.page == Studio::Align)
        {
            if (studio.print())
            {
                faceDoor();
                write();
            }
        }
        else if (studio.page == Studio::Offer)
        {
            int fee = studio.decide(option);
            if (fee)
            {
                dispatch.balance += fee;
                echo.arrive();
                write();
            }
        }
        paused = studio.open();
    }
#include "hand_service.inl"
#include "flight_service.inl"
#include "night_service.inl"
    bool walkingFree() const
    {
        return !theatre.open() && !hands.open() && !night.open() && !recital.inside() && !soundings.open() && !stall.open() && !fm.inside() && !relay.active() && !show.inside() && !rail.inside() &&
               !garden.inside() && !room.inside() && !sim.driving && !flying && !race.active &&
               !dispatch.active && !dispatch.directions.live() && request.phase == Request::Idle;
    }
    int nearbyResident() const
    {
        return walkingFree() ? Encounters::nearby(sim.walker) : -1;
    }
    bool canSpeak(int id) const
    {
        if (id < DistrictStart || id >= SiteCount)
            return false;
        return inReach(welcome.point(id), 3.35);
    }
    bool inReach(Pos p, double range) const
    {
        auto d = p - sim.walker;
        if (d.length() > range || std::abs(city.world.elevation(p) - sim.walkerZ) > 1.35)
            return false;
        for (int i = 1; i < 10; ++i)
            if (!city.world.clear(sim.walker + d * (i * .1), .06, true))
                return false;
        return true;
    }
    void respondToResident(int option)
    {
        if (!visits.open())
            return;
        if (option == 0)
        {
            visits.speaker = -1;
            paused = false;
            return;
        }
        if (!visits.choosing() || (option != 1 && option != 2))
            return;
        int id = visits.speaker;
        interviewAge = 0;
        unsigned bit = DistrictJournal::bit(id);
        visits.met |= bit;
        if (option == 2)
            visits.second |= bit;
        dispatch.balance += journal.collect(id);
        echo.arrive();
        write();
    }
    double communityNotice = 0;
    bool localWalk() const
    {
        return walkingFree() && (sim.walker - Shelter::door).length() < 125;
    }
    int neighbour() const
    {
        if (!localWalk())
            return -1;
        int who = -1;
        double distance = 3.35;
        for (int i = 0; i < Shelter::Count; ++i)
        {
            Pos p = shelter.point(i);
            double gap = (p - sim.walker).length();
            if (gap >= distance || std::abs(city.world.elevation(p) - sim.walkerZ) > 1.35)
                continue;
            bool clear = true;
            for (int j = 1; j < 10; ++j)
                if (!city.world.clear(sim.walker + (p - sim.walker) * (j * .1), .06, true))
                    clear = false;
            if (clear)
            {
                who = i;
                distance = gap;
            }
        }
        return who;
    }
    void reply(int option)
    {
        if (!option)
            shelter.speaker = -1;
        else
        {
            int reward = shelter.respond(option);
            if (shelter.open())
                return;
            if (reward)
            {
                dispatch.balance += reward;
                communityNotice = 6;
                echo.arrive();
            }
            write();
        }
        paused = false;
    }
    int helped = 0;
    int receipts = 0;
    static int evidence(int kind)
    {
        return kind == Request::courier ? 1 : kind == Request::technician ? 2 : 0;
    }
    bool linked() const
    {
        return receipts == 3 && (garage.medals & 256);
    }
    std::array<const Sidewalk::Resident*, 3> guideList() const
    {
        std::array<const Sidewalk::Resident*, 3> result{};
        if (!workshop.guide() || !walkingFree())
            return result;
        for (size_t i = 0; i < result.size(); ++i)
        {
            auto& slot = result[i];
            double nearest = 45.;
            for (auto& person : street.people)
            {
                auto gap = (person.point - sim.walker).length();
                if (gap >= nearest || std::abs(person.h - sim.walkerZ) > 3.)
                    continue;
                bool duplicate = false;
                for (size_t j = 0; j < i; ++j)
                    if (Request::identity(result[j]->seed) == Request::identity(person.seed))
                        duplicate = true;
                if (duplicate)
                    continue;
                slot = &person;
                nearest = gap;
            }
            if (!slot)
                break;
        }
        return result;
    }
    const Sidewalk::Resident* contact() const
    {
        if (flying || sim.driving || race.active || dispatch.active || dispatch.directions.live() ||
            request.phase != Request::Idle)
            return nullptr;
        const Sidewalk::Resident* target = nullptr;
        double best = 3.6;
        for (const auto& r : street.people)
        {
            double d = (r.point - sim.walker).length();
            if (d < best && std::abs(r.h - sim.walkerZ) < 1.4)
            {
                target = &r;
                best = d;
            }
        }
        return target;
    }
    Testimony source;
    int fieldSite() const
    {
        if (Testimony::assigned(dispatch))
            return dispatch.site;
        return Encounters::nearby(sim.player());
    }
    int nearbySource() const
    {
        if (paused || map || flying || sim.driving || race.active || friendWalk.active() || home.active() ||
            freq.outside() || welcome.state != Welcome::Idle)
            return -1;
        if (Testimony::assigned(dispatch))
            return dispatch.ready(sim) && inReach(dispatch.job().door, 2.85) ? dispatch.site : -1;
        if (!walkingFree())
            return -1;
        int id = nearbyResident();
        if (id < DistrictStart || atLift(id) || atCart(id) || nearCat())
            return -1;
        return inReach(SeoulCast::FieldContact::mark(id), 2.36) ? id : -1;
    }
    void talk()
    {
        if (home.active())
        {
            if (besideFriend())
            {
                home.page = home.preview ? HomeWalk::Vote : HomeWalk::Trial;
                paused = true;
            }
            else if (home.preview && !home.waiting())
                home.preview = 3 - home.preview;
            return;
        }
        if (auto who = theatreUse(); who != FlightStory::None)
        {
            theatre.begin(who);
            sim.walkSpeed = 0;
            paused = theatre.open();
            return;
        }
        if (auto who = clinicUse(); who != HandStory::None)
        {
            hands.begin(who);
            sim.walkSpeed = 0;
            paused = hands.open();
            return;
        }
        if (int stop = nightStop(); stop >= 0)
        {
            night.openAt(stop, sim.walker, look, pitch, hands.service());
            sim.walkSpeed = 0;
            return;
        }
        if (atRecital())
        {
            recital.enter(look, pitch);
            look = 0;
            pitch = -.151;
            sim.walkSpeed = 0;
            hold = 1.45;
            paused = false;
            return;
        }
        if (atListeningSeat() || atListeningPost())
        {
            if (atListeningSeat())
                soundings.sit();
            else
                soundings.approach();
            interviewAge = 0;
            paused = true;
            return;
        }
        if (atDiner())
        {
            supper.show(visits, hover);
            paused = true;
            return;
        }
        if (atTable())
        {
            studio.begin(visits.answer(Studio::district));
            paused = true;
            return;
        }
        int id = nearbyResident();
        if (canSpeak(id))
        {
            if (id == Studio::district && studio.stage)
                studio.page = studio.done() ? Studio::Result : Studio::Offer;
            else
                visits.speaker = id;
            auto d = welcome.point(id) - sim.walker;
            look = std::atan2(d.x, d.y);
            pitch = .16;
            paused = true;
            return;
        }
        int who = neighbour();
        if (who >= 0)
        {
            shelter.speaker = who;
            auto delta = shelter.point(who) - sim.walker;
            look = std::atan2(delta.x, delta.y);
            pitch = .16;
            paused = true;
            return;
        }
        if (atLift(id))
        {
            garden.enter(id, look, pitch);
            look = 0;
            pitch = .08;
            return;
        }
        if (nearCat())
        {
            cat.meet();
            paused = true;
            return;
        }
        if (atCart(id))
        {
            stall.arrive(id);
            paused = true;
            return;
        }
        if (int sourceSite = nearbySource(); sourceSite >= DistrictStart)
        {
            source.site = sourceSite;
            interviewAge = 0;
            paused = true;
            return;
        }
        auto r = contact();
        if (!r)
            return;
        relay.stop();
        relay.kind = Request::identity(r->seed);
        relay.giver = *r;
        relay.origin = sim.walker;
        if (canPhotograph() && inReach(r->point, 3.6))
            relay.plan(city.world, sim, *r);
        if (!request.offer(roads, sim, r->seed))
        {
            if (!relay.length)
                return;
            request = {};
            request.phase = Request::Offer;
            request.speaker = r->seed;
            request.kind = relay.kind;
        }
        paused = true;
        auto dir = r->point - sim.walker;
        look = std::atan2(dir.x, dir.y);
        hold = 3;
        pitch = .21;
    }
    bool atRelay() const
    {
        return relay.active() && inReach(relay.goal(), relay.returning() ? 3.6 : 2.65);
    }
    void faceRelay()
    {
        auto delta = (relay.returning() ? relay.origin : relay.goal()) - sim.walker;
        sim.heading = look = std::atan2(delta.x, delta.y);
        pitch = .18;
        hold = 1.5;
    }
    void beginRelay()
    {
        if (request.phase != Request::Offer || !relay.start())
            return;
        request = {};
        welcome = {};
        paused = false;
        faceRelay();
    }
    void finishRelay()
    {
        int amount = relay.settle();
        if (!amount)
            return;
        dispatch.balance += amount;
        ++helped;
        receipts |= evidence(relay.kind);
        echo.arrive();
        paused = true;
        write();
    }
    void answer(bool accept)
    {
        paused = false;
        if (!accept)
        {
            request = {};
            return;
        }
        request.phase = Request::Collect;
        dispatch.cancel();
        replay.reset();
        race.cancel();
        arrived = 0;
        dispatch.directions = std::move(request.preview);
    }
    Ghost ghost;
    Dispatch dispatch;
    RoadAtlas roads;
    Directions preview;
    DistrictJournal journal;
    Directions districtRoute;
    int planned = -1;
    bool canRoute() const
    {
        return !friendWalk.active() && !dispatch.active && !race.active && !flying && !request.active();
    }
    bool nearStop() const
    {
        return (sim.car - DistrictJournal::stop(hover)).length() < 300.;
    }
    void selectDistrict(int district)
    {
        hover = district;
        if (planned == district)
            return;
        planned = district;
        districtRoute.clear();
        if (canRoute())
            districtRoute.plan(roads, sim, DistrictJournal::stop(hover));
    }
    void nextResident()
    {
        if (!workshop.guide() || !walkingFree())
            return;
        for (int step = 1; step <= DistrictJournal::count; ++step)
        {
            int id = DistrictStart + (hover - DistrictStart + step) % DistrictJournal::count;
            if (!visits.answer(id))
            {
                selectDistrict(id);
                return;
            }
        }
    }
    void openMap()
    {
        map = true;
        planned = -1;
        if (journal.target >= 0)
            hover = journal.target;
        if (dispatch.directions.live())
            districtRoute.clear();
        else
            selectDistrict(hover);
    }
    void clearRoute()
    {
        if (!canRoute())
            return;
        dispatch.directions.clear();
        journal.cancel();
        selectDistrict(hover);
    }
    void visit()
    {
        if (!canRoute())
            return;
        if (journal.target == hover)
        {
            map = false;
            return;
        }
        selectDistrict(hover);
        if (!districtRoute.live() || (nearStop() && !journal.owns(hover)))
            return;
        startRoute(std::move(districtRoute));
        journal.target = hover;
    }
    bool stopping() const
    {
        return request.active() || journal.target >= 0;
    }

    double arrived = 0;
    Game()
    {
        auto file = bytes("Content/Seoul/Metro/navigation.bin");
        if (!roads.load(file.data(), file.size()))
            throw std::runtime_error("Invalid navigation data");
    }
    void openBoard()
    {
        if (tileOf(sim.car) == Neon::key)
            travel(3);
        echo.open = false;
        paused = board = true;
        preview.clear();
        const auto& b = dispatch.book;
        if (!b.decide() && !b.ended() && !(dispatch.story && dispatch.active))
            preview.plan(roads, sim, assignment(b.lead().site).guide.front());
    }
    void investigate()
    {
        if (tileOf(sim.car) == Neon::key)
            travel(3);
        if (flying)
            switchFlight();
        if (!dispatch.navigate(roads, sim))
            return;
        journal.cancel();
        request = {};
        replay.reset();
        race.cancel();
        ghost.start(save.parent_path(), race);
        board = paused = false;
        arrived = 0;
    }
    void pin(Pos goal)
    {
        if (!canRoute())
            return;
        Directions next;
        if (next.plan(roads, sim, roads.places[roads.nearest(goal)].p))
            startRoute(std::move(next));
    }
    void startRoute(Directions next)
    {
        journal.cancel();
        request = {};
        dispatch.cancel();
        replay.reset();
        race.cancel();
        arrived = 0;
        dispatch.directions = std::move(next);
        map = paused = false;
    }
    Camera camera;
    WalkCamera follow;
    Pos drone;
    double altitude = 0, look = 0, pitch = .19, hold = 0, time = 0, flash = 0;
    int weather = 0, view = 0, site = 3, paint = 0, hover = 16;
    bool flying = false, paused = false, map = false, hide = false, brake = false, mute = false;
    fs::path save;
    void tiltView(double delta)
    {
        // Give a pedestrian room to look up at a close tower. Keep the
        // existing ground-facing and vehicle/drone limits on either device.
        double skyline = sim.driving || flying ? -.45 : recital.inside() ? -1.55 : -1.14;
        pitch = std::clamp(pitch + delta, skyline, flying || recital.inside() ? 1.49 : .85);
    }
    Pos positionNow() const
    {
        return flying ? drone : sim.player();
    }
    void write() const
    {
        if (save.empty())
            return;
        std::ofstream out(save);
        out << std::setprecision(12);
        out << paint << " " << weather << " " << mute << "\n";
        for (int i = 0; i < Events; i++)
            out << race.best[i] << "\n";
        out << dispatch.balance << " " << dispatch.stamps << "\n";
        out << garage.owned << " " << garage.medals << "\n";
        auto& b = dispatch.book;
        out << b.done << " " << b.choices << " " << b.press << "\n";
        out << helped << " " << race.best[Neon::id] << " " << receipts << " " << echo.state << " "
            << journal.collected << " " << shelter.save() << "\n";
        out << visits.met << " " << visits.second << " " << studio.stage << " " << workshop.save() << " "
            << gig.save() << " " << album.save() << " " << supper.meals << " " << supper.passes << " "
            << home.finished << " " << home.adaptive << " " << post.save() << " " << room.photo + 1;
        unsigned style = mirror.save();
        // Later optional fields need placeholders for every preceding record.
        bool lateRide = night.save() || hands.save() || theatre.hasRecord();
        bool tail = stall.done || appeal.started || soundings.save() || recital.save() || lateRide;
        bool exhibition = show.policy || show.total() || relay.done || tail;
        bool extra = style || cat.friends || rail.done || lens.done || exhibition;
        if (freq.done || friendWalk.done || garden.finished || bonds.finished || extra)
            out << " " << freq.done << " " << freq.shared;
        if (friendWalk.done || garden.finished || bonds.finished || extra)
            out << " " << friendWalk.done << " " << friendWalk.automatic;
        if (garden.finished || bonds.finished || extra)
            out << " " << garden.finished << " " << garden.distributed;
        if (bonds.finished || extra)
            out << " " << bonds.finished << " " << bonds.scheduled;
        if (extra)
            out << " " << style;
        if (cat.friends || rail.done || lens.done || exhibition)
            out << " " << cat.friends << " " << cat.tracked;
        if (rail.done || lens.done || exhibition)
            out << " " << rail.done << " " << rail.direct;
        if (lens.done || exhibition)
            out << " " << lens.done << " " << lens.mapped;
        if (exhibition)
            out << " " << show.policy << " " << show.wall[0] << " " << show.wall[1] << " " << show.wall[2];
        if (relay.done || tail)
            out << " " << relay.done << " " << relay.paper;
        if (fm.total() || tail)
            for (auto mix : fm.records)
                out << " " << mix;
        if (tail)
            out << " " << stall.done << " " << stall.reserved << " " << stall.clean;
        if (appeal.started || soundings.save() || recital.save() || lateRide)
            out << " " << appeal.save();
        if (soundings.save() || recital.save() || lateRide)
            out << " " << soundings.save();
        if (soundings.pattern || recital.save() || lateRide)
            out << " " << soundings.pattern;
        if (recital.save() || lateRide)
            out << " " << recital.save();
        if (lateRide)
            out << " " << night.save();
        if (hands.save() || theatre.hasRecord())
            out << " " << hands.save();
        if (theatre.hasRecord())
            out << " " << theatre.save();
        if (theatre.scan.proof)
            out << " 1";
        out << "\n";
    }
    void read()
    {
        welcome = {};
        freq = {};
        friendWalk = {};
        relay = {};
        fm = {};
        stall = {};
        appeal = {};
        soundings = {};
        recital = {};
        night = {};
        hands = {};
        theatre = {};
        together = {};
        show = {};
        lens = {};
        rail = {};
        cat = {};
        mirror = {};
        bonds = {};
        garden = {};
        char* dir = SDL_GetPrefPath("SeoulPlay", "SeoulPlay");
        if (!dir)
            return;
        save = fs::path(reinterpret_cast<const char8_t*>(dir)) / "records.txt";
        SDL_free(dir);
        std::ifstream in(save);
        if (in >> paint >> weather >> mute)
        {
            paint = std::clamp(paint, 0, 5);
            weather = std::clamp(weather, 0, 3);
            for (int i = 0; i < Events; i++)
            {
                auto& t = race.best[i];
                if (!(in >> t) || !(t > 0 && t < 86400))
                    t = 0;
            }
            in >> dispatch.balance >> dispatch.stamps;
            in >> garage.owned >> garage.medals;
            garage.owned = (garage.owned & 63) | 1 | (1 << paint);
            garage.selected = paint;
            garage.medals &= 1023;
            int n, k, m;
            if (in >> n >> k >> m)
                dispatch.book.restore(n, k, m);
            int completed;
            if (in >> completed)
                helped = std::clamp(completed, 0, 1000000);
            double timeTrial;
            if (in >> timeTrial && timeTrial > 0 && timeTrial < 86400)
                race.best[Neon::id] = timeTrial;
            int recovered = 0;
            receipts = (in >> recovered) ? (recovered & 3) : 0;
            int stage = 0;
            echo.restore((in >> stage) ? stage : 0);
            unsigned unlocked = 0;
            journal.collected = (in >> unlocked) ? (unlocked & DistrictJournal::mask) : 0;
            int local = 0;
            shelter.restore((in >> local) ? local : 0);
            unsigned met = 0, second = 0;
            if (!(in >> met >> second))
                met = second = 0;
            visits.restore(met, second, journal.collected);
            int printStage = 0;
            studio.restore((in >> printStage) ? printStage : 0, visits.answer(Studio::district));
            int clothing = 0;
            workshop.restore((in >> clothing) ? clothing : 0, visits);
            int performance = 0;
            gig.restore((in >> performance) ? performance : 0, song());
            int display = 0;
            album.restore(save, (in >> display) ? display : 0, visits);
            together.photos.restore(save, 0, visits);
            unsigned meals = 0, passes = 0;
            if (!(in >> meals >> passes))
                meals = passes = 0;
            supper.restore(meals, passes, visits);
            unsigned finished = 0, adaptive = 0;
            if (!(in >> finished >> adaptive))
                finished = adaptive = 0;
            home.restore(finished, adaptive, supper);
            unsigned mail = 0;
            post.restore((in >> mail) ? mail : 0, visits, supper);
            int frame = 0;
            room.restore((in >> frame) ? frame : 0, album);
            unsigned surveys, sent;
            if (in >> surveys >> sent)
                freq.restore(surveys, sent, visits);
            unsigned connections, automatic;
            if (in >> connections >> automatic)
                friendWalk.restore(connections, automatic, visits);
            unsigned crops, delivery;
            if (in >> crops >> delivery)
                garden.restore(crops, delivery);
            unsigned promises, scheduled;
            if (in >> promises >> scheduled)
                bonds.restore(promises, scheduled, visits);
            unsigned style;
            if (in >> style)
            {
                mirror.restore(style);
                if (!ownsCharm(mirror.worn[Mirror::Charm]))
                    mirror.worn[Mirror::Charm] = 0;
            }
            unsigned knownCats, trackedCats;
            if (in >> knownCats >> trackedCats)
                cat.restore(knownCats, trackedCats);
            unsigned stops, express;
            if (in >> stops >> express)
                rail.restore(stops, express);
            unsigned pictures, locations;
            if (in >> pictures >> locations)
                lens.restore(pictures, locations, visits);
            int curation;
            std::array<Exhibition::Id, 3> prints;
            if (in >> curation >> prints[0] >> prints[1] >> prints[2])
                show.restore(curation, prints);
            unsigned served, byHand;
            if (in >> served >> byHand)
            {
                relay.restore(served, byHand);
                std::array<unsigned, 8> saved{};
                for (auto& mix : saved)
                    if (!(in >> mix))
                        break;
                fm.restore(relay, saved);
                unsigned shifts, booked, clean;
                if (in >> shifts >> booked >> clean)
                    stall.restore(shifts, booked, clean);
                int audit;
                if (in >> audit)
                    appeal.restore(audit, visits);
                int broadcast;
                if (in >> broadcast)
                    soundings.restore(broadcast);
                int notes;
                if (in >> notes)
                    soundings.restorePattern(notes);
                int record;
                if (in >> record)
                    recital.restore(record);
                unsigned journeys;
                if (in >> journeys)
                    night.restore(journeys);
                unsigned agreement;
                if (in >> agreement)
                {
                    hands.restore(agreement);
                    if (!night.policy)
                        hands.delivered = hands.replied = false;
                }
                unsigned sightings;
                if (in >> sightings)
                {
                    unsigned optical = 0;
                    in >> optical;
                    theatre.restore(sightings, optical);
                }
            }
            dispatch.balance = std::clamp<int64_t>(dispatch.balance, 0, 1000000000000LL);
        }
    }
    void updateStreet(double dt)
    {
        // Reserve the interview spot and its approaches when sidewalk paths are generated.
        bool sampling = !street.sampled || (sim.player() - street.last).length() > 26;
        street.tick(city.world, sim, dt);
        // Keep the client at the handoff point until the paper slip returns.
        if (relay.active())
        {
            for (auto& r : street.people)
                if (r.seed == relay.giver.seed)
                {
                    r = relay.giver;
                    // Keep the original phase so the client resumes without jumping.
                    r.gait = 0;
                    auto to = sim.walker - r.point;
                    r.yaw = std::atan2(to.x, to.y);
                    r.glance = 0;
                }
        }
        crossingCrowd(crossing, flow, city.world, sim.player());
        if (sampling)
        {
            auto reserve = [&](Pos point, double radius) {
                if ((point - sim.player()).length() > 145)
                    return;
                std::erase_if(street.people, [&](const auto& actor) {
                    auto delta = point - actor.start;
                    double along = std::clamp(Flow::dot(delta, actor.axis), 0., double(actor.steps));
                    return (delta - actor.axis * along).length() < radius;
                });
            };
            for (const auto& spot : Encounters::spots)
                reserve(spot.resident, 2.6);
            // A walking client and a bus ticket both use E / LB. Keep
            // the entire path beyond panel reach plus conversation space.
            for (const auto& stop : RiverStops::stops)
                reserve(stop.kiosk(), RiverStops::callRadius + .82);
            for (auto point : HandStory::route())
                reserve(point, 1.39);
            reserve(HandStory::benchPoint(), 3.67);
        }
        footTraffic.tick(street, city.world, sim, dt, sampling);
    }
    void onFoot()
    {
        travel(3);
        startWalk(Shelter::spawn, 0);
    }
    void fastTravel(int id)
    {
        bool walking = !sim.driving && !flying;
        int guest = friendWalk.page == Companion::Walk ? friendWalk.guest : -1;
        travel(id);
        if (!walking)
            return;
        hover = id;
        const auto& spot = Encounters::spot(id);
        auto d = spot.resident - spot.arrival;
        startWalk(spot.arrival, std::atan2(d.x, d.y));
        if (guest >= DistrictStart)
            bringFriend(guest);
    }
    void bringFriend(int guest)
    {
        auto& spot = Encounters::spot(site);
        friendWalk.guest = guest;
        Pos side = right(look);
        Pos p = spot.arrival + forward(look) * 1.4;
        for (double offset : {1.08, -1.08})
        {
            auto candidate = spot.arrival + side * offset + forward(look) * .38;
            auto floor = city.world.floorAt(candidate);
            if (!floor.road && !floor.water && city.world.freeAt(candidate, .28, sim.walkerZ) &&
                (sim.car - candidate).length() > 3.)
            {
                p = candidate;
                break;
            }
        }
        friendWalk.begin(p, city.world.elevation(p), look);
    }
    void startWalk(Pos pos, double heading)
    {
        sim.driving = false;
        sim.walker = pos;
        sim.walkerZ = city.world.elevation(sim.walker);
        sim.heading = look = heading;
        sim.walkSpeed = 0;
        pitch = .14;
        updateStreet(0);
        updateCat(0);
    }
    void travel(int i, int event = -1)
    {
        auto& world = city.world;
        source = {};
        relay.stop();
        stall.page = Hotteok::Closed;
        appeal.page = Appeal::Closed;
        soundings.turn(Soundings::Closed);
        recital.turn(Resonance::Outside);
        night.close();
        hands.close();
        theatre.close();
        together.photos.page = Album::Closed;
        fm.page = Airwave::Outside;
        show.page = Exhibition::Outside;
        lens.page = StreetLens::Closed;
        panorama = {};
        journal.cancel();
        replay.reset();
        race.cancel();
        dispatch.cancel();
        flow.reset(world);
        request = {};
        shelter.speaker = -1;
        visits.speaker = -1;
        studio.page = Studio::Closed;
        cat.id = -1;
        cat.page = AlleyCat::Away;
        mirror.open = false;
        workshop.open = false;
        gig.page = Busking::Closed;
        album.page = Album::Closed;
        supper.page = Supper::Closed;
        home.stop();
        post.page = Post::Closed;
        rail.page = Rail::Outside;
        room.page = Room::Outside;
        bonds.close();
        garden.page = Greenhouse::Outside;
        freq.page = Frequency::Closed;
        friendWalk.stop();
        welcome = {};
        communityNotice = 0;
        echo.open = false;
        board = flying = paused = map = false;
        touch.open(Phone::Page::Road);
        site = i;
        arrived = 0;
        prize = 0;
        fovKick = lean = 0;
        tread = opponentTread = {};
        flash = 0;
        brake = false;
        hold = 0;
        pitch = .19;
        view = 0;
        Pos spawn = event == Neon::id ? course(event).start : place(i);
        city.prime(spawn);
        if (!world.spawn(spawn, sim))
            throw std::runtime_error("Failed to load " + std::string(sites[i].name));
        if (event >= 0 && !race.begin(event, world, sim))
            throw std::runtime_error("Course unavailable");
        if (event >= 0 && !rival.begin(event, world))
            throw std::runtime_error("Rival unavailable");
        ghost.start(save.parent_path(), race);
        street = {};
        footTraffic = {};
        updateStreet(0);
        look = sim.yaw;
        if (!race.active)
            flow.tick(world, sim, 0);
    }
    void courier(bool story = false)
    {
        if (dispatch.active && !story)
        {
            dispatch.cancel();
            return;
        }
        int id = story ? dispatch.book.lead().site : site;
        travel(id);
        flow.reset(city.world);
        city.prime(assignment(id).guide.front());
        if (!dispatch.begin(id, sim, story))
            throw std::runtime_error("Dispatch start unavailable");
        look = sim.yaw;
        flow.tick(city.world, sim, 0);
    }
    void interact()
    {
        if (flying || race.active)
            return;
        if (dispatch.handOff(sim))
        {
            if (dispatch.story)
                openBoard();
            write();
        }
        else
            sim.interact();
    }
    void switchFlight()
    {
        if (race.active || dispatch.active || dispatch.directions.live())
            return;
        flying = !flying;
        if (flying)
        {
            drone = sim.player();
            altitude = city.world.elevation(drone) + 155;
            pitch = .5;
        }
        else
        {
            city.prime(sim.player());
            pitch = .19;
            look = sim.driving ? sim.yaw : sim.heading;
        }
    }
    void tick(AfterRain::Controls c, double up, double dt)
    {
        if (panorama.active() && !lens.pending)
        {
            panorama.advance(dt);
            placeCamera();
        }
        city.pump(positionNow());
        if (theatre.open())
        {
            unsigned previous = theatre.save();
            if (theatre.page == FlightStory::Focus)
                theatre.move(c.turn * dt * .543, c.gas * dt * .543);
            if (theatre.inspecting() && std::abs(c.turn) > .16)
                theatre.move(c.turn * dt * .55, 0.);
            theatre.tick(dt);
            expressionTime += dt;
            interviewAge = theatre.age;
            if (previous != theatre.save())
                write();
            return;
        }
        if (hands.open())
        {
            hands.tick(dt);
            expressionTime += dt;
            interviewAge = hands.age;
            return;
        }
        if (!paused)
        {
            hands.tick(dt);
            hands.follow(sim.walker, dt);
        }
        if (night.open())
            return tickNight(dt);
        if (recital.inside())
        {
            if (!paused || !recital.mobile())
                recital.advance(c, dt);
            return;
        }
        soundings.tick(dt);
        if (soundings.open())
        {
            expressionTime += dt;
            interviewAge = soundings.age;
            return;
        }
        if (together.open())
        {
            if (posing())
                together.age += dt;
            return;
        }
        if (stall.open())
        {
            stall.tick(dt);
            return;
        }
        if (lens.open())
        {
            lens.notice = std::max(0., lens.notice - dt);
            return;
        }
        touch.notice = std::max(0., touch.notice - dt);
        supper.tick(dt);
        if (mirror.open || !paused || source.open() || shelter.open() || visits.open() ||
            supper.atTable(visits) || studioConversation() || freq.closeup() || friendWalk.pair() ||
            bonds.scene())
            expressionTime += dt;
        if (freq.page == Frequency::Result)
            freq.resultAge += dt;
        if (source.open() || shelter.open() || visits.open() || studioConversation())
            interviewAge += dt;
        else
            interviewAge = 0;
        if (bonds.scene())
            bonds.speaking += dt;
        if (friendWalk.page == Companion::Meet)
            friendWalk.conversation += dt;
        if ((relay.active() && (!paused || relay.modal())) || request.phase == Request::Offer)
            relay.age += dt;
        if (fm.subtitle > 0 && canPhotograph())
            fm.subtitle = std::max(0., fm.subtitle - dt);
        if (fm.inside())
        {
            fm.age += dt;
            fm.speech += dt;
            if (!paused && fm.page == Airwave::Floor)
                fm.step(c, dt);
            return;
        }
        if (show.inside())
        {
            if (!paused || show.page != Exhibition::Floor)
            {
                show.age += dt;
                show.speech += dt;
                if (paused)
                    expressionTime += dt;
                else
                    show.step(c, dt);
            }
            return;
        }
        if (rail.inside())
        {
            if (!paused || rail.page != Rail::Aisle)
            {
                rail.age += dt;
                time += dt;
                if (rail.page == Rail::Listen)
                    rail.speech += dt;
                if (paused)
                    expressionTime += dt;
                if (rail.page == Rail::Aisle)
                    rail.step(c, dt);
            }
            return;
        }
        if (cat.open())
        {
            cat.age += dt;
            cat.recoil = std::max(0., cat.recoil - dt);
            cat.purr = std::max(0., cat.purr - dt);
        }
        if (gig.advance(dt))
            write();
        if (paused || map)
            return;
        if (garden.inside())
        {
            time += dt;
            garden.age += dt;
            garden.step(c, dt);
            return;
        }
        if (room.inside())
        {
            time += dt;
            room.step(c, dt);
            return;
        }
        communityNotice = std::max(0., communityNotice - dt);
        time += dt;
        hold -= dt;
        flash = std::max(0., flash - dt * 2);
        if (flying)
        {
            welcome = {};
            auto next = drone + (forward(look) * c.gas + right(look) * c.turn) * ((c.boost ? 240 : 48) * dt);
            if (city.world.find(tileOf(next)))
                drone = next;
            altitude = std::clamp(altitude + up * (c.boost ? 180. : 48.) * dt, city.world.elevation(drone) + 2.,
                                  1450.);
            return;
        }
        if (replay.tick(race, sim, rival, dt))
        {
            flash = hold = lean = fovKick = 0;
            pitch = .19;
            look = sim.yaw;
            brake = false;
            tread = opponentTread = {};
            ghost.step(race, sim);
            return;
        }
        brake = c.brake || c.gas * sim.velocity < 0;
        if (!race.active && tileOf(sim.car) != Neon::key)
            flow.tick(city.world, sim, dt);
        double old = sim.velocity;
        bool active = race.active;
        auto start = sim.car;
        double yaw = sim.yaw, z = sim.carZ;
        if (!sim.driving && workshop.quick())
            c.sprintScale = 1.2;
        auto oldFeet = sim.walker;
        double oldZ = sim.walkerZ;
        race.advance(sim, c, dt);
        // Never divert drivers or change the collision used by other missions.
        if (canPhotograph())
        {
            int block = nearbyResident();
            if (block >= DistrictStart && Hotteok::contains(block, sim.walker) &&
                !Hotteok::contains(block, oldFeet) &&
                std::abs(sim.walkerZ - city.world.elevation(Hotteok::point(block))) < 1.6)
            {
                sim.walker = oldFeet;
                sim.walkerZ = oldZ;
                sim.walkSpeed = 0;
            }
        }
        freq.advance(sim.walker);
        friendWalk.follow(sim, dt);
        if (bonds.page == Bonds::Walk && sideBySide())
            bonds.walked = std::min(Bonds::stretch, bonds.walked + (sim.walker - oldFeet).length());
        if (welcome.state != Welcome::Idle)
        {
            if (!walkingFree() || home.active())
                welcome = {};
            else
                welcome.advance(sim.walker, dt);
        }
        if (home.active())
        {
            if (!walkingFree() || (sim.walker - home.point()).length() > 38.)
                home.stop();
            else
                home.advance(sim.walker, dt);
        }
        if (relay.active() && (sim.walker - relay.origin).length() > 80.)
            relay.stop();
        updateCat(dt);
        updateStreet(dt);
        tread.step(sim, start, yaw, z, time, dt, brake, weather == 2);
        if (active)
        {
            const auto& other = rival.car;
            Pos from = other.car;
            double heading = other.yaw, level = other.carZ;
            rival.tick(race, dt);
            if (weather == 2 && rival.clock.active && rival.clearOf(sim))
                opponentTread.step(other, from, heading, level, time, dt, false, true);
            else if (!opponentTread.wakes.empty())
                opponentTread = {};
            replay.remember(race, sim, rival);
            ghost.step(race, sim);
        }
        fovKick += ((sim.boosting ? 1. : 0.) - fovKick) * (1 - std::exp(-dt * 5.));
        lean += (std::clamp(sim.slip * .004, -.038, .038) - lean) * (1 - std::exp(-dt * 7.));
        arrived = std::max(0., arrived - dt);
        bool enRoute = dispatch.directions.live();
        echo.notice = std::max(0., echo.notice - dt);
        bool onRequest = request.active();
        if (request.advance(roads, sim, dispatch, dt, std::abs(old - sim.velocity) > 6))
        {
            echo.arrive();
            ++helped;
            receipts |= evidence(request.kind);
            site = request.site;
            write();
        }
        journal.notice = std::max(0., journal.notice - dt);
        if (journal.target >= 0)
        {
            if (dispatch.directions.advance(roads, sim, dt, std::abs(sim.velocity) < 1.2))
            {
                int reward = journal.finish();
                if (reward)
                {
                    dispatch.balance += reward;
                    write();
                }
            }
        }
        else if (!onRequest)
            dispatch.update(sim, dt, &roads);
        if (!onRequest && enRoute && !dispatch.directions.live())
        {
            if (dispatch.story)
                site = dispatch.site;
            arrived = 2.4;
        }
        if (active && race.finished)
        {
            echo.arrive();
            prize = garage.award(race, dispatch);
            write();
        }
        if (std::abs(old - sim.velocity) > 6)
            flash = 1;
        if (hold <= 0 && sim.driving)
        {
            look += std::remainder(sim.yaw - look, 6.28318530718) * (1 - std::exp(-dt * 6.8));
            pitch += (.19 - pitch) * (1 - std::exp(-dt * 4));
        }
    }
    bool studioConversation() const
    {
        return studio.page == Studio::Offer || studio.page == Studio::Result;
    }
    int portraitSite() const
    {
        return studioConversation() ? Studio::district : visits.speaker;
    }
    bool atEyeLevel() const { return view == 2 || (follow.active && follow.close); }
    void aim(double aspect)
    {
        follow.active = false;
        if (theatre.open())
            return theatreCamera(aspect);
        if (hands.open())
            return clinicCamera(aspect);
        if (night.open())
            return NightView::frame(camera, night, city.world, aspect);
        if (posing())
        {
            together.aim(camera, sim.walker, sim.walkerZ, aspect);
            return;
        }
        if (stall.open())
        {
            auto p = Hotteok::point(stall.id), f = Hotteok::front(stall.id);
            double h = city.world.elevation(p);
            bool grill = stall.page == Hotteok::Grill || stall.page == Hotteok::Break;
            if (grill)
                camera.view(at(p + f * .68, h + 1.818), at(f * (-1.), -1.29), aspect, 2.27);
            else
                camera.view(at(p + f * 2.83, h + 1.54), at(f * (-1.), -.125), aspect, 1.82);
            return;
        }
        if (lens.open())
        {
            double yaw = lens.yaw, tilt = lens.pitch;
            V eye = at(sim.walker, sim.walkerZ + 1.58);
            if (panorama.active())
            {
                auto frame = panorama.frame();
                yaw += frame.yaw;
                tilt = std::clamp(tilt + frame.pitch, -1.52, 1.52);
                eye = at(frame.eye, frame.altitude);
            }
            V ray = at(forward(yaw)) * std::cos(tilt) - Up * std::sin(tilt);
            camera.view(eye, ray, aspect, StreetLens::focal[lens.zoom] / 12.);
            return;
        }
        V dir = at(forward(look)) * std::cos(pitch) - Up * std::sin(pitch);
        if (recital.inside())
        {
            double step = .017 * std::sin(8. * recital.stride);
            if (recital.page == Resonance::Audition)
            {
                auto head = Resonance::head[recital.source];
                auto toward = (head - recital.feet) * (1. / (head - recital.feet).length());
                camera.view(at(head - toward * 1.78, 1.53), at(toward, -.091), aspect, 1.69);
            }
            else if (recital.archive())
                camera.view(at({.07, -3.26}, 1.27), {0, -1, .296}, aspect, 1.58);
            else
                camera.view(at(recital.feet, 1.605 + step), dir, aspect, 1.414);
            return;
        }
        if (cat.open())
        {
            auto point = cat.point();
            auto d = Welcome::axis(cat.id);
            Pos away = d * 1.10 + Pos{d.y, -d.x} * (cat.lateral * .53);
            camera.view(at(point + away, city.world.elevation(point) + .49), at(away * -1., -.225), aspect,
                        2.78);
            return;
        }
        if (bonds.scene())
        {
            auto p = friendWalk.point;
            Pos away = sim.walker - p;
            double gap = away.length();
            away = gap > .01 ? away * (1. / gap) : forward(look) * -1.;
            double radius = std::clamp(gap, 1.1, 1.88);
            double size = Encounters::scale(Encounters::seed(bonds.id));
            camera.view(at(p + away * radius, friendWalk.height + 1.61 * size), at(away * -1., -.11), aspect,
                        1.59 * radius);
            return;
        }
        if (friendWalk.pair())
        {
            auto target = friendWalk.center, away = Welcome::axis(friendWalk.host());
            double z = city.world.elevation(target);
            camera.view(at(target + away * 2.7, z + 1.55), at(away * (-1.), -.092), aspect, 3.61);
            return;
        }
        if (freq.closeup())
        {
            Pos target = freq.robot(), away = freq.approach();
            double z = city.world.elevation(target);
            double down = freq.touchdown();
            camera.view(at(target + away * 1.96, z + 1.41 - .82 * down), at(away * (-1.), -.215 - .10 * down),
                        aspect, 3.05);
            return;
        }
        if (fm.inside())
        {
            if (fm.page == Airwave::Floor)
                camera.view(at(fm.feet, 1.59), dir, aspect, 1.43);
            else if (fm.page == Airwave::Edit)
                camera.view(at({1.38, -.82}, 1.91), {0, -1., -.55}, aspect, 1.6);
            else
                camera.view(at({-1.48, -.61}, 1.58), {-.08, -1., -.11}, aspect, 2.6);
            return;
        }
        if (show.inside())
        {
            if (show.page == Exhibition::Pick)
                camera.view(at({Exhibition::center(show.slot), .15}, 1.61), {0, -1., -.088}, aspect, 2.21);
            else if (show.page == Exhibition::Conversation)
            {
                Pos facing = forward(Exhibition::facing[show.speaker]);
                camera.view(at(Exhibition::guests[show.speaker] + facing * 1.79, 1.59),
                            at(facing * (-1.), -.11), aspect, 2.78);
            }
            else if (show.page == Exhibition::Opening || show.page == Exhibition::Review)
                camera.view(at({3.42, -3.61}, 1.58), {0, -1., -.11}, aspect, 2.78);
            else
                camera.view(at(show.feet, 1.58), dir, aspect, 1.54);
            return;
        }
        if (rail.inside())
        {
            Pos eye = rail.feet;
            double z = 1.57 + .006 * std::sin(rail.age * 4.1), zoomFactor = 1.49;
            eye.x += .014 * std::sin(rail.age * 1.74);
            if (rail.page == Rail::Listen)
            {
                eye = {-.44, -.57};
                dir = at(Rail::rider - eye, .015);
                z = 1.51;
                zoomFactor = 2.18;
            }
            else if (rail.page == Rail::Ballot || rail.page == Rail::Receipt)
            {
                eye = {0, 3.58};
                dir = {0, -1., -.077};
            }
            camera.view(at(eye, z), dir, aspect, zoomFactor);
            return;
        }
        if (garden.inside())
        {
            Pos eye = garden.feet;
            double z = 1.58, zoomFactor = 1.43;
            if (garden.page == Greenhouse::Valves)
            {
                eye = {0, -3.45};
                z = 3.22;
                zoomFactor = 1.59;
                dir = {0, -1, -.56};
            }
            else if (garden.page != Greenhouse::Aisle)
            {
                eye = {0, 1.83};
                z = 1.87;
                zoomFactor = 1.91;
                dir = {0, -1, -.44};
            }
            camera.view(at(sim.walker + eye, sim.walkerZ + Greenhouse::roof + z), dir, aspect, zoomFactor);
            return;
        }
        if (room.inside())
        {
            Pos eye = room.feet;
            double zoomFactor = 1.41;
            if (room.page == Room::Desk)
            {
                eye = {1.66, 1.07};
                dir = {0, -1, -.545};
                zoomFactor = 1.92;
            }
            else if (room.page == Room::Frame)
            {
                eye = {1.08, 0};
                dir = {1, 0, -.075};
                zoomFactor = 1.86;
            }
            else if (room.page == Room::Bed)
            {
                eye = {.48, -1.41};
                dir = {-.60, -1, -.26};
            }
            camera.view(at(sim.walker + eye, sim.walkerZ + Room::height + 1.57), dir, aspect, zoomFactor);
            return;
        }
        if (flying)
        {
            camera.view(at(drone, altitude), dir, aspect, 2.08);
            return;
        }
        Pos p = sim.player();
        double scale = 2.05 - .005 * std::abs(sim.velocity) - .16 * fovKick;
        double h = sim.ground(p);
        double dist = sim.driving ? (view == 1 ? 11. : 7.16 + .52 * fovKick) : 5.7;
        double focus = sim.driving ? 1.03 : 1.22;
        if (home.open())
        {
            Pos host = home.point();
            double floorZ = city.world.elevation(host);
            Pos facing = home.axis();
            camera.view(at(host - facing * 2.94, floorZ + 1.55), at(facing, -.23), aspect, 2.72);
            return;
        }
        if (supper.open())
        {
            V table = at(Supper::door, city.world.elevation(Supper::door));
            if (supper.page == Supper::Cooking || supper.page == Supper::Plating)
                camera.view(table + V{0, -1.63, 2.34}, {0, -.18, -1.4}, aspect, 2.08);
            else if (supper.page == Supper::Guests)
            {
                // The list stays on the left. Frame a live, silent portrait
                // or the same empty chair if we have never met.
                const auto size = Encounters::scale(Encounters::seed(supper.guest));
                const double eyes = 1.219 + .64 * (size - 1.);
                const double shift = .19 + .084 * std::clamp(aspect, 1.2, 3.);
                camera.view(table + V{-shift, -.912, eyes + .124}, {0., -1., -.112}, aspect, 4.92);
            }
            else if (supper.conversation())
            {
                // Look across the table from the player's place. A gentle
                // push in on the greeting, a wider two-bowl view at the till.
                const double size = Encounters::scale(Encounters::seed(supper.guest));
                const double eyes = 1.219 + .64 * (size - 1.);
                const double settle = std::exp(-supper.clock * 1.4);
                if (supper.page == Supper::Bill)
                    camera.view(table + V{-.235, -.814, eyes + .063}, {.038, -1., -.144}, aspect, 2.656);
                else
                    camera.view(table + V{.334 + .055 * settle, -.978 + .092 * settle, eyes + .134},
                                {-.114 - .019 * settle, -1., -.145}, aspect, 4.24);
            }
            else
                camera.view(table + V{.06, -.87, 1.32}, {-.03, -1., -.153}, aspect, 2.16);
            return;
        }
        if (album.page == Album::Lens)
        {
            // The tested pedestrian approach doubles as a clear portrait sightline.
            auto spot = Encounters::spot(album.district());
            Pos offset = spot.arrival - spot.resident;
            Pos away = offset * (1. / offset.length());
            Pos side = {-away.y, away.x};
            spot.resident = welcome.point(album.district());
            double z = city.world.elevation(spot.resident);
            double size = Encounters::scale(Encounters::seed(album.district()));
            // The resident may now be near the street end. Keep the camera on
            // tested pavement and adjust focal length to preserve framing.
            double radius = std::clamp((spot.arrival - spot.resident).length(), 1.25, 3.16);
            camera.view(at(spot.resident + away * radius, z + 1.59 * size),
                        at(away * -radius + side * (album.pan * .17), -.48 + .10 * album.zoom), aspect,
                        (2.72 + album.zoom * .72) * radius / 3.16);
            return;
        }
        // Stay on the pavement. Slide sideways only if the full eye line is
        // clear, pull the lens in proportion to the available space and
        // leave room in front of the speaker's gaze.
        auto conversation = [&](Pos target, Pos away, double size, double distance, int key,
                                double tilt, double framing, bool canopy) {
            Pos side{-away.y, away.x};
            double sign = key % 2 ? 1. : -1.;
            double orbit = std::min(.34, .25 + .018 * (key % 6));
            double drift = .018 * std::sin(expressionTime * .54 + .63 * key);
            double angle = (orbit + drift) * sign;
            auto back = [&](double a) { return away * std::cos(a) + side * std::sin(a); };
            auto clear = [&](double a) {
                auto ray = back(a);
                for (double t = .4; t < distance + .08; t += .16)
                    if (!city.world.clear(target + ray * t, .18, true))
                        return false;
                return true;
            };
            // A right-handed umbrella crosses the eyes from one shoulder.
            // Keep the canopy and hand pose intact. Frame from the free
            // shoulder, narrowing the arc only if a wall blocks the view.
            if (weather == 2 && canopy)
            {
                angle = 0.;
                for (double factor : {1., .67, .34})
                {
                    auto arc = factor * orbit;
                    if (clear(arc - .019) && clear(arc) && clear(arc + .019))
                    {
                        angle = arc + drift;
                        break;
                    }
                }
            }
            else if (!clear(orbit * sign) || !clear((orbit + .022) * sign))
                angle = 0.;
            Pos offset = back(angle) * distance;
            double height = 1.625 + .008 * std::sin(expressionTime * .87 + key);
            double space = -.13 * (angle / orbit) * std::min(1., distance / 1.65) * size;
            camera.view(at(target + offset, city.world.elevation(target) + height * size),
                        at(offset * -1. + side * space, (tilt - height) * size), aspect,
                        framing * std::max(.25, distance - .08) / size);
        };
        if (soundings.open() && soundings.page != Soundings::Mapo)
        {
            if (soundings.seated())
            {
                const auto p = Soundings::dais;
                double z = city.world.elevation(p);
                double swing = .055 * std::sin(.57 * soundings.age);
                double lens = std::min(2.9, 1.72 * aspect);
                auto eye = at(Soundings::bench(1.2 + swing, -2.24), z + 1.19);
                camera.view(eye, at(Soundings::bench(1.65, .11), z + .885) - eye, aspect, lens);
            }
            else if (soundings.face())
            {
                auto& actor = SeoulCast::FieldContact::at(Soundings::writer);
                conversation(Soundings::artist, Soundings::gaze, Encounters::scale(actor.seed()),
                             1.79, Soundings::writer, 1.51, 2.57, true);
            }
            else
            {
                const Pos seat{4391., -7575.4};
                V eye = at(seat, city.world.elevation(seat) + 1.64);
                double room = soundings.hidden ? 1.3 : soundings.page == Soundings::Tune ? 7.55 : 5.95;
                camera.view(eye, WaveHall::centre - eye - Up * room, aspect, std::min(2.68, 1.68 * aspect));
            }
            return;
        }
        if (source.open())
        {
            const auto& actor = SeoulCast::FieldContact::at(source.site);
            Pos p0 = Testimony::point(source.site, dispatch);
            Pos toward = sim.walker - p0;
            auto away = toward.length() > .1 ? toward * (1. / toward.length())
                                             : SeoulCast::FieldContact::facing(source.site);
            double distance = 1.82;
            for (double step = .55; step < distance + .12; step += .12)
                if (!city.world.clear(p0 + away * step, .18, true))
                {
                    distance = std::max(.64, step - .12);
                    break;
                }
            bool robot = actor.person == SeoulCast::Robot;
            conversation(p0, away, Encounters::scale(actor.seed()), distance, source.site,
                         robot ? 1.479 : 1.504, robot ? 2.25 : 2.62, !robot);
            return;
        }
        if (!gig.open() && (visits.open() || studioConversation()))
        {
            // Stable sightline along the same pavement used for the walk-up and portraits.
            int id = portraitSite();
            Pos target = welcome.point(id);
            Pos away = Welcome::axis(id);
            double size = Encounters::scale(Encounters::seed(id));
            bool letter = post.page == Post::Scene || post.page == Post::Receipt;
            conversation(target, away, size, 1.79, id, letter ? 1.45 : 1.518, supper.shared(id) ? 2.04 : 2.72, true);
            return;
        }
        if (relay.modal() || request.phase == Request::Offer)
        {
            bool reply = relay.returning() || request.phase == Request::Offer;
            auto target = reply ? relay.giver.point : relay.robot();
            auto away = reply ? relay.origin - target : relay.axis * (-1.);
            away = away * (1. / std::max(.01, away.length()));
            if (away.length() < .5)
                away = relay.giver.axis;
            double distance = reply ? 2.48 : 2.17;
            if (reply)
                for (double i = .5; i < distance; i += .2)
                    if (!city.world.clear(target + away * i, .19, true))
                    {
                        distance = i - .2;
                        break;
                    }
            if (reply)
            {
                bool robot = relay.kind == Request::courier;
                conversation(target, away, Encounters::scale(relay.giver.seed), std::min(1.79, distance),
                             relay.kind + 3, robot ? 1.488 : 1.496, robot ? 2.28 : 2.56, !robot);
            }
            else
                camera.view(at(target + away * distance, city.world.elevation(target) + 1.12),
                            at(away * (-1.), -.269), aspect, 2.36);
            return;
        }
        if (shelter.open() && shelter.speaker != Shelter::Book)
        {
            auto target = shelter.point(shelter.speaker);
            auto away = p - target;
            double gap = away.length();
            away = gap > .01 ? away * (1. / gap) : forward(look) * -1.;
            double distance = 2.04;
            for (double i = .4; i < distance; i += .2)
                if (!city.world.clear(target + away * i, .16, true))
                {
                    distance = i - .16;
                    break;
                }
            double size = Encounters::scale(Shelter::seeds[shelter.speaker]);
            bool robot = shelter.speaker == Shelter::Robot;
            conversation(target, away, size, std::min(1.80, distance), shelter.speaker + 3,
                         robot ? 1.479 : 1.495, robot ? 2.25 : 2.56,
                         !robot && !(shelter.speaker == Shelter::Guest && shelter.ending >= 2));
            return;
        }
        if (shelter.open() || visits.open() || studioConversation())
        {
            double back = 1.;
            if (shelter.open())
                back = std::clamp(3.25 - (shelter.point(shelter.speaker) - p).length(), 0., 2.55);
            if (visits.open() || studioConversation())
                back = std::clamp(3.25 - (welcome.point(portraitSite()) - p).length(), 0., 2.8);
            for (double i = .25; i < back; i += .25)
                if (!city.world.clear(p - forward(look) * i, .22, true))
                {
                    back = i - .25;
                    break;
                }
            if (gig.open())
            {
                camera.view(at(p - forward(look) * back, h + 1.53), at(forward(look)) - Up * .18, aspect, 3.22);
                return;
            }
            camera.view(at(p - forward(look) * back, h + 1.63),
                        at(forward(look - .16)) - Up * (shelter.speaker == Shelter::Book ? .16 : .05), aspect,
                        2.21);
            return;
        }
        if (view == 2)
        {
            p = p + forward(look) * (sim.driving ? 1.83 : 0.);
            camera.view(at(p, h + (sim.driving ? 1.22 : 1.69)),
                        at(forward(look)) * std::cos(pitch - .13) - Up * std::sin(pitch - .13), aspect, 1.73);
            return;
        }
        if (!sim.driving && view == 0)
        {
            const double lobby = (14. - (p - Shelter::door).length()) / 5.;
            AfterRain::Walking::Subject person;
            auto consider = [&](Pos other) { person.consider(city.world, p, h, look, other); };
            const auto district = Encounters::nearby(p);
            if (home.active())
                consider(home.point());
            else if (friendWalk.active())
                consider(friendWalk.point);
            else
            {
                if (district >= DistrictStart)
                    consider(welcome.point(district));
                const int contact = fieldSite();
                if (contact >= DistrictStart)
                    consider(Testimony::point(contact, dispatch));
                if ((Soundings::artist - p).length() < 7.)
                    consider(Soundings::artist);
                if (lobby > 0.)
                    for (int i = 0; i < Shelter::Book; ++i)
                        consider(shelter.point(i));
            }
            follow.frame(camera, city.world, p, h, look, pitch, aspect, lobby, sim.walkSpeed, time, person);
            return;
        }
        for (double i = .5; i < dist; i += .5)
            if (!city.world.clear(p - forward(look) * i, .24, true))
            {
                dist = std::max(.36, i - .4);
                break;
            }
        // Offset the pedestrian camera so the player does not cover the person ahead.
        if (!sim.driving)
        {
            // Ease to the other shoulder on the shelter approach so the
            // host is visible even before her conversation begins.
            double lobby = std::clamp((14. - (p - Shelter::door).length()) / 5., 0., 1.);
            double shoulder = .68 - 1.53 * lobby * lobby * (3. - 2. * lobby);
            Pos offset = right(look) * (shoulder * std::min(1., dist / 3.6));
            bool clear = true;
            for (double i = 0; i < dist + .25; i += .25)
                if (!city.world.clear(p + offset - forward(look) * i, .26, true))
                {
                    clear = false;
                    break;
                }
            if (clear)
                p = p + offset;
        }
        V target = at(p, h + focus);
        V eye = target - dir * dist;
        if (sim.driving)
            eye = eye + at(right(look)) * (lean * 14.);
        eye.z = std::max(eye.z, sim.ground({eye.x, -eye.y}) + .42);
        camera.view(eye, (target - eye).norm() + Up * (sim.driving ? .091 : .08), aspect, scale);
    }
};
