// UE mesh conversion, street placement and facial/cloth pose reference.
#include "CastStreet.h"
#include "road_plan.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace SeoulCast;
using namespace SeoulCast::Scene;
std::vector<uint8_t> readFile(std::string path)
{
    std::ifstream input("Content/Seoul/" + path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}
static void checkPopulation()
{
    Street street;
    AfterRain::Run run;
    run.car = {10000, 10000};
    size_t actors = 0, couriers = 0, extras = 0, visits = 0, routes = 0;
    std::set<unsigned> commuters;
    for (unsigned i = 0; i <= std::size(Locations::spots); ++i)
    {
        Metro::Surface world;
        bool shelter = i == std::size(Locations::spots);
        auto spot = Locations::spots[shelter ? 0 : i];
        if (shelter)
        {
            spot.arrival = {4391., -7553.};
            spot.resident = {4389., -7552.};
        }
        run.walker = spot.arrival;
        auto key = Metro::tileOf(run.walker);
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
            {
                Metro::Key k = {key.first + x, key.second + y};
                auto raw = readFile("Metro/" + Metro::filename(k));
                auto tile = std::make_shared<Metro::Tile>();
                if (!raw.empty() && tile->read(k, raw.data(), raw.size(), roadPlan()))
                    world.tiles[k] = tile;
            }
        assert(world.find(key));
        run.walkerZ = world.elevation(run.walker);
        for (int j = 0; j < 8; ++j)
        {
            const bool raining = j % 4 >= 2;
            street.tick(world, run, 1. / 30., j % 2 == 0, raining);
            if (j == 0)
            {
                // Survey 25 districts and the Gangnam shelter. Check geometry
                // between height keys too. A refresh must preserve the walkers.
                auto& ambient = street.traffic;
                routes += ambient.paths.size();
                visits += !ambient.paths.empty();
                std::set<unsigned> seeds;
                assert(ambient.paths.size() <= FootTraffic::limit);
                for (const auto& path : ambient.paths)
                {
                    const auto& a = path.walker;
                    assert(seeds.insert(a.seed).second && a.steps >= 6 && a.steps <= 16);
                    assert(path.person >= Commuter && path.person <= Last);
                    commuters.insert(path.person);
                    for (int i = 0; i <= a.steps * 2; ++i)
                    {
                        auto pos = a.start + a.axis * (i * .5);
                        auto ground = world.floorAt(pos);
                        assert(!ground.road && !ground.water && world.clear(pos, .49, true));
                        if (!(i % 2))
                            assert(std::abs(ground.h - a.height[i / 2]) < .001);
                        for (auto& r : street.foot.people)
                            assert(FootTraffic::gap(r, pos) > 1.12);
                        for (auto& other : ambient.paths)
                            if (other.owner != path.owner)
                            {
                                assert(FootTraffic::gap(other.walker, pos) > 1.12);
                                if ((a.center() - other.walker.center()).length() < 67.)
                                    assert(path.person != other.person);
                            }
                    }
                }
                auto before = ambient.paths;
                ambient.survey(street.foot, world);
                assert(before.size() == ambient.paths.size());
                for (size_t k = 0; k < before.size(); ++k)
                {
                    assert(before[k].owner == ambient.paths[k].owner);
                    assert(before[k].person == ambient.paths[k].person);
                    assert(before[k].walker.clock == ambient.paths[k].walker.clock);
                }
            }
            bool contact = false, field = false, player = false;
            std::set<uint64_t> seen;
            for (const auto& v : street.visible)
            {
                assert(seen.insert(v.token).second);
                assert(v.look.person >= 9 && v.look.person <= Last);
                assert(std::isfinite(v.base) && std::isfinite(v.yaw));
                assert(v.distance <= 55.);
                assert(v.look.canopy == (raining && v.token != Hero && v.look.person != Robot
                                             ? Rainwear::dye(v.seed)
                                             : 0));
                if (v.token == Hero)
                    player = true;
                if (v.token >= SidewalkKey)
                {
                    assert(v.distance >= .65);
                    ++actors;
                    if (v.token >= CommuterKey)
                    {
                        ++extras;
                        assert(v.look.person >= Commuter && v.look.color == streetColor(v.seed));
                    }
                    if (v.look.person == Robot)
                    {
                        assert(v.look.kit == Kit::Pack && v.look.color == 0xdc652d);
                        ++couriers;
                    }
                }
                if (!shelter && v.token == FieldKey + i + 9)
                {
                    const auto& actor = FieldContact::at(i + 9);
                    assert((v.point - FieldContact::mark(i + 9)).length() < .001);
                    assert(actor.person == v.look.person && actor.dye == v.look.color);
                    assert(v.look.alloy == (i + 9 == 18));
                    assert((i + 9 == 31) == (v.look.person == Robot));
                    assert(v.look.kit == (actor.person == Robot ? Kit::Pack : serviceFor(actor.person)));
                    for (int step = 0; step <= 20; ++step)
                    {
                        auto p = spot.arrival + (v.point - spot.arrival) * (step / 20.);
                        auto floor = world.floorAt(p);
                        assert(!floor.water && !floor.road && world.clear(p, .4, true));
                    }
                    field = true;
                }
                if (v.token == (shelter ? Robot : i + 9))
                {
                    if (shelter)
                        assert(v.look.person == Robot && v.look.kit == Kit::None && v.look.color == 0x289095);
                    assert((v.point - spot.resident).length() < .001);
                    contact = true;
                }
            }
            assert(player == (j % 2 == 0) && contact && (shelter || field) &&
                   street.visible.size() <= MaxPeople);
        }
        run.driving = true;
        street.tick(world, run, 1. / 60., true);
        for (const auto& v : street.visible)
            assert(v.token != Hero);
        run.driving = false;
    }
    std::cout << visits << " locations, " << routes << " additional paths, " << commuters.size()
              << " distinct commuters, " << extras << " visible frame samples." << std::endl;
    assert(actors > 100 && couriers > 0 && extras > 40 && visits >= 20 && commuters.size() == CommuterCount);
    std::cout << "All 25 district placements, streamed cast, car entry, first-person suppression passed.\n";
}

// A hand passing through one spoke of a bag handle isn't a grasp. Check
// all five digits against the shaft in the posed mesh at both LODs.
void checkHandContacts(const Library& lib)
{
    for (bool close : {false, true})
        for (unsigned fit = 0; fit < 2; ++fit)
        {
            auto look = costume(51, 3);
            look.outfit = fit;
            look.canopy = Rainwear::dye(51);
            Mesh person;
            person.build(lib, look, close);
            auto& solid = person.panels[unsigned(Layer::Solid)];
            assert(solid.carrying && solid.holding);
            for (int frame = 0; frame < 8; ++frame)
            {
                const double phase = frame * .7853981634;
                auto walk = Motion::sample(phase, 1., 1.44, 5.14, 1., phase, fit);
                walk.commute(51, phase, phase, true);
                auto bones = pose(walk, true);
                std::array<float, 10> clearance;
                clearance.fill(10.f);
                solid.animate(Layer::Solid, lib.heads.head, bones, {}, .17f, [&](size_t i, const Sample& v) {
                    const auto* c = solid.vertices[i].cloth;
                    if (!c || c->type != 2)
                        return;
                    const unsigned side = c->p[1] > 0;
                    const unsigned joint = c->joints[0];
                    if (joint <= wrist(side))
                        return;
                    const auto handle = side ? Rainwear::grip(fit) : Market::grip(fit);
                    const unsigned slot = 6 + 5 * side;
                    const auto& forearm = bones[slot];
                    auto center = pivots[slot];
                    center += handle.offset;
                    const Point axis = forearm.dir(side ? handle.axisZ : handle.axisX);
                    const Point d = v.p - forearm.apply(center);
                    auto radial = d - axis * dot(d, axis);
                    const unsigned digit = 5 * side + (joint - wrist(side) - 1) / 3;
                    clearance.at(digit) = std::min(clearance[digit], std::sqrt(dot(radial, radial)));
                });
                for (size_t k = 0; k < clearance.size(); ++k)
                {
                    const float radius = k < 5 ? .0115f : .0163f;
                    assert(std::abs(clearance[k] - radius) < (close ? .00055f : .0021f));
                }
            }
        }
}

// Measure the real skinned pads and display in the frame of the handset.
// The glass faces -X. The four curled fingers belong behind the handset.
static float shellDistance(Point p)
{
    const float y = std::abs(p.y) - .026f, z = std::abs(p.z) - .065f;
    auto edge = [](float a, float b) {
        return std::hypot(std::max(0.f, a), std::max(0.f, b)) + std::min(std::max(a, b), 0.f);
    };
    return edge(std::abs(p.x) - .00355f, edge(y, z) - .0079f) - .0011f;
}

void checkHandset(const Library& lib)
{
    unsigned readers = 0;
    std::set<unsigned> routes;
    for (unsigned id = 0; id < FieldCast; ++id)
        if (Handset::carries(id))
        {
            assert(id >= Commuter && !Market::carrying(id));
            routes.insert(Handset::route(id));
            ++readers;
        }
    assert(readers == 10 && routes == std::set<unsigned>({0, 1, 2, 3}));
    for (unsigned id : {49u, 50u})
        for (bool close : {false, true})
        {
            Appearance r;
            r.look = costume(id, id);
            r.speed = 1.44;
            r.scale = r.amount = 1.;
            r.look.canopy = Rainwear::dye(id);
            r.token = SidewalkKey;
            assert(!r.phone().active);
            r.token = CommuterKey;
            Mesh mesh;
            mesh.build(lib, r.look, close);
            auto& solid = mesh.panels[unsigned(Layer::Solid)];
            assert(solid.reading && !solid.carrying && solid.holding);
            const bool slim = r.look.outfit % 2;
            const auto pivot = lib.clothes.hands[slim].pivot[0][0];
            for (double t : {.1, .67, 1.66, 2.09, 2.24, 2.44, 2.55, 3.06, 3.72, 3.9, 4.18, 4.7, 5.9, 7.})
            {
                r.clock = t / (.88 + .03 * (id % 9));
                r.stride = r.clock * 7.11;
                auto gesture = r.phone();
                assert(gesture.active && gesture.touch >= 0. && gesture.touch <= 1.);
                if (t > 2.04 && t < 2.47)
                    assert(gesture.touch == 1. && gesture.scroll == gesture.swipe);
                if (t > 3.62 && t < 4.21)
                    assert(gesture.touch == 1. && gesture.scroll == 1. + gesture.swipe);
                if (t > 6.9)
                    assert(!gesture.lift && !gesture.attention && !gesture.touch && !gesture.scroll);
                auto m = r.motion();
                const auto bones = pose(m, true);
                const auto mount = compose(gesture.wristPose(pivot), Handset::device(slim));
                const auto device = compose(bones[6], mount);
                auto error = device.offset - bones[1].apply(Handset::arm(m).apply(mount.offset));
                assert(dot(error, error) < 1.e-10f);
                if (t > 1.5 && t <= 4.7)
                {
                    auto head =
                        compose(bones[1], turn(headPivot, m.headPitch, r.neckYaw(m, gesture), m.counterRoll));
                    auto toward = (device.offset - head.apply(headPivot + Point{.075, 0, .035})).unit();
                    assert(gesture.attention == 1.);
                    assert(dot(head.axisX, toward) > .91f && dot(device.axisX, toward) > .97f);
                }
                unsigned screen = 0;
                std::array<float, 5> pads;
                pads.fill(1.f);
                auto measure = [&](size_t i, const Sample& v) {
                    const auto& node = solid.vertices[i];
                    auto d = v.p - device.offset;
                    Point p{dot(device.axisX, d), dot(device.axisY, d), dot(device.axisZ, d)};
                    if (node.base.kind == 60.f)
                    {
                        assert(node.joint == wrist(0) && p.x < -.004f);
                        assert(std::abs(v.u - (.5f + p.y * 10.f)) < 1.e-5f);
                        assert(std::abs(v.v - (.5f + p.z * 4.f)) < 1.e-5f);
                        ++screen;
                    }
                    auto* c = node.cloth;
                    if (!c || c->type != 2)
                        return;
                    float gap = shellDistance(p);
                    assert(gap >= -.0001f);
                    if (c->p[1] > 0)
                        assert(gap > .1f);
                    else if (c->joints[0] > wrist(0))
                    {
                        auto digit = (c->joints[0] - wrist(0) - 1) / 3;
                        if (gap < .001f)
                            assert(digit ? p.x > 0 : p.x < 0);
                        pads.at(digit) = std::min(pads.at(digit), gap);
                    }
                };
                solid.animate(Layer::Solid, lib.heads.head, bones, {}, .17f, measure, gesture);
                assert(screen > 0);
                for (unsigned i = 1; i < 5; ++i)
                    assert(pads[i] < .001f);
                if (gesture.touch == 1.)
                    assert(pads[0] < .00065f);
                else if (!gesture.touch)
                    assert(pads[0] > .003f);
            }
        }
}

void checkUmbrella(const Library& lib)
{
    auto wet = costume(12, 3);
    wet.canopy = Rainwear::dye(54682);
    Mesh mesh;
    mesh.build(lib, wet, true);
    auto& solid = mesh.panels[unsigned(Layer::Solid)];
    assert(solid.holding);
    const auto& prop = lib.gear.items[unsigned(Prop::Canopy)];
    assert(prop.indices.size() > 10000);
    for (int frame = 0; frame < 18; ++frame)
    {
        double phase = frame * 6.28318530718 / 18.;
        auto walk = Motion::sample(phase, 1., 1.44, 5.14, 1., phase, wet.outfit);
        auto arm = pose(walk, true);
        const auto& hand = arm[11];
        auto root = arm[1].apply(headPivot);
        auto mount = Rainwear::grip(wet.outfit & 1u);
        auto local = pivots[11];
        local += mount.offset;
        float top = 0.f;
        unsigned painted = 0;
        solid.animate(Layer::Solid, lib.heads.head, arm, {}, .26f, [&](size_t i, const Sample& s) {
            auto& node = solid.vertices[i];
            if (node.cloth || node.joint != 11)
                return;
            auto& piece = prop.vertices.at(node.source);
            if (piece.finish == 32)
            {
                // Every gore clears the wearer's crown near the head.
                auto d = s.p - root;
                if (d.x * d.x + d.y * d.y < .135f * .135f)
                    assert(d.z > .17f);
                ++painted;
            }
            if (piece.p.z > 28000)
                top = std::max(top, s.p.z);
            auto p = Point{float(piece.p.x), float(piece.p.y), float(piece.p.z)} * (1.f / 32000.f);
            auto expected = hand.apply(local);
            expected += hand.dir(mount.dir(p));
            assert(dot(expected - s.p, expected - s.p) < 1.e-10f);
        });
        assert(painted > 500 && top > 2.f && top < 2.34f);
    }
    wet.canopy = 0;
    mesh.build(lib, wet, true);
    assert(!mesh.panels[unsigned(Layer::Solid)].holding);
}

static void checkFooting()
{
    Metro::Surface world;
    auto flat = std::make_shared<Metro::Tile>();
    auto adjacent = std::make_shared<Metro::Tile>();
    world.tiles[{0, 0}] = flat;
    world.tiles[{1, 0}] = adjacent;
    adjacent->east = 500.f;
    // A pedestrian-only wedge that crosses a tile edge, with a deck above.
    // Yaw zero faces north (negative terrain Z). Check both legs independently.
    flat->paving.add({499, 1, .1f}, {501, 1, .2f}, {501, 3, .1f}, {499, 3, 0.f});
    flat->paving.add({499, 1, 4.f}, {501, 1, 4.f}, {501, 3, 4.f}, {499, 3, 4.f});
    assert(std::abs(world.foothold({500.5, -2.5}, 0.) - .10) < 1.e-5);
    assert(std::abs(world.foothold({500.5, -2.5}, 4.) - 4.) < 1.e-5);
    assert(world.foothold({499., -.8}, 0.) == 0.);
    assert(world.foothold({500.5, -2.5}, 2.) == 2.);
    // The survey and vehicle physics retain the original floor elevation.
    assert(world.elevation({500., -2.}) == 0.);
    for (int i = 0; i < 40; ++i)
    {
        double scale = i % 2 ? .93 : 1.05;
        auto walk = Motion::sample(.16 * i, 1., 1.44, 5.14, scale, .16 * i, 3);
        auto panels = footing(world, walk, {500., -2.}, 0., 0., scale, 1.);
        walk.plant(panels);
        auto rig = pose(walk);
        for (int side = 0; side < 2; ++side)
        {
            int boot = 4 + 5 * side;
            auto strike = rig[boot].apply(pivots[boot]);
            auto& l = walk.leg[side];
            double rise = .1 / scale + .05 * (l.reach + pivots[boot].y);
            assert(std::abs(l.ground - rise) < .00002);
            assert(std::abs(l.grade - std::atan(.05)) < .00004);
            assert(std::abs(l.bank - std::atan(.05)) < .00006);
            assert(std::abs(strike.x - l.reach) < .000002 && std::abs(strike.z - l.ankle) < .000002);
        }
    }
}

void checkCarry(const Library& lib)
{
    for (unsigned key = Commuter; key <= Last; ++key)
    {
        if (!Market::carrying(key))
            continue;
        auto look = costume(key, 3);
        look.canopy = Rainwear::dye(key);
        Mesh person;
        person.build(lib, look, true);
        auto& solid = person.panels[unsigned(Layer::Solid)];
        assert(solid.carrying && solid.holding);
        auto& cloth = person.panels[unsigned(Layer::Cloth)];
        for (int frame = 0; frame < 22; ++frame)
        {
            double phase = frame * 6.28318530718 / 22.;
            auto walk = Motion::sample(phase, 1., 1.44, 5.14, 1., phase, look.outfit);
            auto plain = pose(walk, true);
            walk.commute(key, phase, phase, true);
            auto bones = pose(walk, true);
            assert(bones[4].offset.z == plain[4].offset.z && bones[9].offset.x == plain[9].offset.x);
            auto mount = Market::grip(look.outfit & 1u);
            Point at = pivots[6];
            at += mount.offset;
            Point pos = bones[6].apply(at);
            float bagEdge = -10, legEdge = 10;
            size_t fingers = 0;
            solid.animate(Layer::Solid, lib.heads.head, bones, {}, .17f, [&](size_t i, const Sample& v) {
                const auto& p = solid.vertices[i];
                if (!p.cloth && p.joint == 6)
                {
                    if (v.p.z < .69f)
                        bagEdge = std::max(bagEdge, v.p.y);
                    assert(v.p.z > .18f);
                }
                if (p.cloth && p.cloth->type == 2)
                {
                    auto d = v.p - pos;
                    // Resolve radial distance to the cylindrical handle,
                    // which extends across all four fingers.
                    auto axis = bones[6].dir(mount.axisX);
                    d = d - axis * std::clamp(dot(d, axis), -.046f, .046f);
                    if (dot(d, d) < .015f * .015f)
                        ++fingers;
                }
            });
            cloth.animate(Layer::Cloth, lib.heads.head, bones, {}, .17f, [&](size_t, const Sample& v) {
                if (v.p.z < .70f)
                    legEdge = std::min(legEdge, v.p.y);
            });
            if (fingers < 3 || bagEdge + .006f >= legEdge)
                std::cerr << key << " frame " << frame << " fingers " << fingers << " gap "
                          << legEdge - bagEdge << std::endl;
            assert(bagEdge > -.50f && bagEdge + .006f < legEdge && fingers >= 3);
        }
    }
}

// Project the front binding onto the moving forehead, independently for
// the two helmet fits. Check the binding itself, not the overhanging brim.
static void checkHelmet(const Library& lib, unsigned id)
{
    const auto& actor = lib.heads.cast[id];
    const auto& part = lib.gear.items[unsigned(headgear(id))];
    const auto& surface = lib.heads.head;
    auto rest = surface.vertices(actor);
    for (int pose : {-1, int(Expression::Brows), int(Expression::Smile), int(Expression::Blink)})
    {
        auto face = rest;
        Expression expr;
        if (pose >= 0)
            expr.weight[pose] = 1;
        for (size_t i = 0; i < face.size(); ++i)
            face[i] = expr.apply(rest[i], surface.poses[i], &actor.blink[i]);
        std::vector<std::array<Point, 3>> forehead;
        for (size_t i = 0; i < surface.detail.size(); i += 3)
        {
            auto a = face[surface.detail[i]], b = face[surface.detail[i + 1]], c = face[surface.detail[i + 2]];
            if (a.kind == float(Skin) && std::max({a.p.x, b.p.x, c.p.x}) > .056f &&
                std::min({a.p.z, b.p.z, c.p.z}) < .065f && std::max({a.p.z, b.p.z, c.p.z}) > .050f)
                forehead.push_back({a.p, b.p - a.p, c.p - a.p});
        }
        unsigned tested = 0;
        for (const auto& vertex : part.vertices)
        {
            Point p = Point{float(vertex.p.x), float(vertex.p.y), float(vertex.p.z)} * (1.f / 32000.f);
            if (vertex.finish != 24 || p.x <= .064f || p.z <= .051f || std::abs(p.y) >= .06f)
                continue;
            bool hit = false;
            for (auto [a, u, v] : forehead)
            {
                auto ray = p - a;
                float det = u.y * v.z - u.z * v.y;
                if (std::abs(det) < 1.e-12f)
                    continue;
                float j = (ray.y * v.z - ray.z * v.y) / det, k = (ray.z * u.y - ray.y * u.z) / det;
                if (j < 0 || k < 0 || j + k > 1.f)
                    continue;
                assert(ray.x - j * u.x - k * v.x > .0003f);
                hit = true;
            }
            tested += hit;
        }
        assert(tested >= 155);
    }
}

// Ray-cast the exported cushions and lenses against the actual face.
// A single point at the centre of a nose pad misses its lower inner edge.
static void checkHeadgear(const Library& lib, unsigned id, Prop item)
{
    const auto& actor = lib.heads.cast[id];
    const auto& part = lib.gear.items[unsigned(item)];
    const auto& surface = lib.heads.head;
    const auto fit = HeadgearFit::measure(surface, actor, item);
    const bool band = item == Prop::Phones;
    auto face = surface.vertices(actor);
    for (int side : {-1, 1})
    {
        auto project = [&](Point p) { return band ? Point{side * p.y, p.x, p.z} : p; };
        std::vector<std::array<Point, 3>> profile;
        for (size_t i = 0; i < surface.detail.size(); i += 3)
        {
            if (surface.corners[surface.detail[i]].kind != Skin)
                continue;
            auto a = project(face[surface.detail[i]].p);
            auto b = project(face[surface.detail[i + 1]].p);
            auto c = project(face[surface.detail[i + 2]].p);
            if (std::max({a.x, b.x, c.x}) < .053f || std::max({a.z, b.z, c.z}) < .010f ||
                std::min({a.z, b.z, c.z}) > .042f || (band && std::max({a.y, b.y, c.y}) < .024f) ||
                (!band && std::min({std::abs(a.y), std::abs(b.y), std::abs(c.y)}) > .015f))
                continue;
            profile.push_back({a, b - a, c - a});
        }
        float gap = 1.f;
        unsigned hits = 0;
        for (const auto& v : part.vertices)
        {
            Point raw = Point{float(v.p.x), float(v.p.y), float(v.p.z)} * (1.f / 32000.f);
            if (side * raw.y <= 0)
                continue;
            auto p = project(fit.place(raw));
            if (band ? (v.finish != 58 || p.y < .025f || p.x > .09f || p.z < .012f || p.z > .035f)
                     : (p.x < .085f || p.z > .040f || std::abs(p.y) > .013f))
                continue;
            float distance = 1.f;
            for (auto [a, u, w] : profile)
            {
                const auto q = p - a;
                const auto det = u.y * w.z - w.y * u.z;
                if (std::abs(det) < 1.e-12f)
                    continue;
                const float j = (q.y * w.z - q.z * w.y) / det, k = (u.y * q.z - u.z * q.y) / det;
                if (j >= 0 && k >= 0 && j + k <= 1)
                    distance = std::min(distance, q.x - j * u.x - k * w.x);
            }
            if (band || v.finish == 23)
            {
                gap = std::min(gap, distance);
                hits += distance < .010f;
            }
            else
                assert(distance > .00095f);
        }
        // The silicone rests lightly on the bridge. The foam compresses
        // further, without reaching the hard rim of the ear cup.
        assert(hits >= (band ? 10u : 55u));
        assert(gap < 0 && gap > (band ? -.006f : -.001f));
        if (band)
            continue;
        Point pupil{};
        unsigned count = 0;
        for (const auto& v : face)
        {
            if (v.kind != float(Eye) || v.p.y * side < 0)
                continue;
            float u = (v.u * 4096.f - 4.f) / 760.f - (side > 0 ? .295f : .704f);
            float t = (v.v * 4096.f - 2788.f) / 760.f - (side > 0 ? .704f : .296f);
            if (u * u + t * t < .035f * .035f)
            {
                pupil += v.p;
                ++count;
            }
        }
        assert(count);
        auto lens = fit.place({.112f, side * .0335f, .0345f});
        auto offset = lens - pupil * (1.f / count);
        auto depth = dot(offset, fit.axis);
        assert(depth > .014f && depth < .026f);
        assert(std::hypot(offset.y, dot(offset, fit.up)) < .0057f);
    }
}

void checkFocus()
{
    Expression nearView, farView;
    nearView.focus(.84, .08);
    farView.focus(7., .08);
    for (float side : {-1.f, 1.f})
    {
        const auto a = nearView.eyeShift(side), b = farView.eyeShift(side);
        assert(side * (a[0] - b[0]) > .0011f);
        // Back-project both mirrored UV islands. The vertical offset
        // stays fixed when changing the convergence distance.
        assert(std::abs(a[1] - b[1] + side * .13f * (a[0] - b[0])) < 1.e-7f);
        auto ray = std::asin(nearView.convergence / .197f);
        assert(std::abs(.84 * std::tan(ray) - .0315 * std::cos(.08)) < 1.e-6);
    }
    nearView.focus(0., 0.);
    assert(std::isfinite(nearView.convergence) && nearView.convergence < .011f);
}

static void checkWhiskers(const Art& art, unsigned key)
{
    if (key == Robot)
        return;
    const auto& actor = art.cast[key];
    const auto cut = Whiskers::cut(key);
    const auto unshaded = art.head.vertices(actor);
    auto skin = unshaded;
    Whiskers::shade(skin, actor.look);
    size_t shaded = 0;
    for (size_t i = 0; i < skin.size(); ++i)
    {
        const auto old = unshaded[i].ambient;
        assert(skin[i].ambient > 0.f && skin[i].ambient <= old + 1.e-6f);
        if (skin[i].ambient < old - 1.e-4f)
        {
            ++shaded;
            assert(skin[i].kind == float(Skin));
        }
    }
    unsigned side[2]{}, upper = 0, chin = 0, moving = 0;
    Whiskers::grow(art.head, skin, actor.look, [&](const Whiskers::Strand& strand, const Whiskers::Rig& rig) {
        ++side[strand.root.y > 0];
        assert(strand.root.x > 0.f && strand.root.z < .045f && strand.root.z > -.108f);
        assert(dot(strand.tip, strand.normal) > 0.f);
        assert(dot(strand.tip, strand.tip) < .017f * .017f);
        assert(strand.width(0) > strand.width(1) && strand.width(1) > 0.f);
        assert(strand.grey >= 0.f && strand.grey <= 1.f && strand.ambient > 0.f);
        for (float t : {0.f, .5f, 1.f})
        {
            auto direction = strand.tangent(t);
            assert(std::abs(dot(direction, direction) - 1.f) < 1.e-4f);
        }
        if (std::abs(strand.root.y) < .025f)
        {
            if (strand.root.z > -.04f)
                ++upper;
            if (strand.root.z < -.068f)
            {
                ++chin;
                moving += rig.speech[Expression::Open].move[2] < -18;
            }
        }
    });
    if (cut.density > 0)
    {
        assert(shaded > 200);
        assert(side[0] > 500 && side[1] > 500 && upper > 20 && chin > 65 && 4 * moving > 3 * chin);
        assert(side[0] + side[1] < Whiskers::Limit);
    }
    else
        assert(!side[0] && !side[1] && !shaded);
}

static void checkGroom(const Art& art, unsigned key)
{
    if (key == Robot)
        return;
    const auto& actor = art.cast[key];
    const auto& cut = art.styles[actor.look.cut];
    const auto fitted = cut.vertices(actor);
    const auto grey = Fibres::Greying::pattern(key);
    const bool ash = actor.look.pigment == 0xaaa699u;
    auto tint = grey.fit(fitted, key);
    assert(tint.size() == (ash ? fitted.size() : 0));
    assert(tint == grey.fit(fitted, key));
    if (ash)
    {
        const float side = grey.density({.03f, .078f, .052f});
        assert(side > grey.density({.0f, .0f, .145f}));
        auto limits = std::minmax_element(tint.begin(), tint.end());
        assert(*limits.first >= 0 && *limits.second <= 1 && *limits.second - *limits.first > .18f);
        for (size_t i = 0; i < fitted.size(); ++i)
            if (Fibres::guide(fitted, i))
            {
                for (int e = 0; e <= Fibres::Spans; ++e)
                    assert(tint[i + 2 * e] == tint[i + 2 * e + 1]);
                i += Fibres::Spans * 2 + 1;
            }
    }
    unsigned darkHair = 0, paleHair = 0;
    const auto hem = Fibres::Boundary(cut, fitted, actor.look);
    const bool cap = key == 26 || key == 33;
    // A swept cut can expose either temple in profile. Each side has
    // separate, surface-fitted guides. Count one root per UV strip.
    std::array<unsigned, 2> frontRoots{};
    for (size_t i = 0; i < fitted.size(); ++i)
    {
        if (!Fibres::guide(fitted, i))
            continue;
        if (fitted[i].u > .542f)
        {
            const auto p = (fitted[i].p + fitted[i + 1].p) * .5f;
            if (std::abs(p.y) > .037f)
                ++frontRoots[p.y > 0];
        }
        i += 2 * Fibres::Spans + 1;
    }
    if (actor.look.cut == 1 || actor.look.cut == 2 || actor.look.cut == 4)
        assert(std::min(frontRoots[0], frontRoots[1]) > 37u);
    if (actor.look.cut == 4)
        assert(!hem.diagonal.empty());
    size_t strips = 0, sides = 0;
    std::vector<Point> centers;
    auto evaluate = [&](std::span<const Fibres::Sample> strand) {
        assert(strand.size() >= 8 && strand.size() <= Fibres::MaxSamples);
        assert(strand.front().age == 0.f && strand.back().age == 1.f);
        float dark = grey.filament(strand.front(), key);
        assert(dark == grey.filament(strand.front(), key));
        assert(dark >= 0 && dark <= 1);
        darkHair += dark >= .86f;
        paleHair += dark <= .22f;
        ++strips;
        sides += 2 * strand.size();
        for (size_t i = 0; i < strand.size(); ++i)
        {
            const auto& p = strand[i];
            assert(p.source < cut.corners.size() && cut.corners[p.source].kind == Hair);
            assert(Fibres::length(p.center) < .5f);
            assert(std::abs(Fibres::length(p.tangent) - 1.f) < .0001f);
            assert(std::abs(Fibres::length(p.radial) - 1.f) < .0001f);
            assert(std::abs(dot(p.radial, p.tangent)) < .0001f);
            assert(p.radius > 0.f && p.radius < .0003f && p.shade > .3f && p.shade < 1.7f);
            assert(p.ambient >= 0.f && p.ambient <= 1.f);
            if (i)
            {
                auto distance = Fibres::length(p.center - strand[i - 1].center);
                assert(distance > .0000001f && distance < .04f && p.age > strand[i - 1].age);
            }
            centers.push_back(p.center);
        }
    };
    Fibres::trace(cut, fitted, actor.look, evaluate, &hem);
    assert(cap ? strips == 0 : strips > 900);
    assert(sides < 100000);
    assert(darkHair + paleHair == strips);
    assert(ash ? darkHair && paleHair : !darkHair);
    // Unloading and reloading a resident must not rearrange their hair.
    size_t offset = 0;
    Fibres::trace(cut, fitted, actor.look, [&](std::span<const Fibres::Sample> strand) {
        for (const auto& p : strand)
        {
            assert(offset < centers.size());
            assert(Fibres::length(centers[offset++] - p.center) == 0.f);
        }
    });
    assert(offset == centers.size());
}

// Sweep the actual long layers over the garment hull. A test at just the
// endpoints misses the chord a reduced ribbon can cut through a hood.
// Back-mounted instruments and satchels use the torso socket in the
// vehicle mesh bank and in the Unreal prop stream. Check each mesh
// level actually carries the hardware when the corresponding kit is worn.
static void checkBags(const Library& lib, const Look& look, const Mesh& mesh)
{
    if (look.kit != Kit::Sling && look.kit != Kit::Guide)
        return;
    const Prop item = look.kit == Kit::Sling ? Prop::Satchel : Prop::Survey;
    auto& bank = lib.gear.items[unsigned(item)];
    const auto& panel = mesh.panels[unsigned(Layer::Solid)];
    size_t found = 0, hide = 0, reflectors = 0;
    for (const auto& node : panel.vertices)
    {
        if (node.joint != 1 || node.cloth)
            continue;
        assert(node.source < bank.vertices.size());
        auto& v = bank.vertices[node.source];
        Point p = Point{float(v.p.x), float(v.p.y), float(v.p.z)} * (1.f / 32000.f) + pivots[1];
        Point gap = p - node.base.p;
        assert(dot(gap, gap) < 1.e-12f);
        if (v.finish == 58)
        {
            ++hide;
            assert(node.color.value == 133);
        }
        reflectors += v.finish == 26;
        ++found;
    }
    assert(found > 1000);
    assert((hide > 0) == (item == Prop::Satchel));
    assert((reflectors > 0) == (item == Prop::Survey));
}

static void checkDrape(const Library& lib, const Look& look)
{
    const auto& actor = lib.heads.cast[look.person];
    const auto cut = actor.look.cut;
    if (!Drape::needed(cut))
        return;
    Drape collar;
    collar.fit(lib.clothes, look.outfit, look.kit, Cut::forPerson(look.person));
    for (float h : collar.planes)
        assert(std::isfinite(h) && h > -.45f && h < .38f);
    auto clearance = [&](Point p) {
        float lane = std::min(float(Drape::Lanes - 1), std::abs(p.y) / Drape::Step);
        auto i = std::min(unsigned(lane), Drape::Lanes - 2);
        float gap = -1.f;
        for (unsigned j = 0; j < Drape::Rays; ++j)
        {
            auto k = i * Drape::Rays + j;
            float support = std::lerp(collar.planes[k], collar.planes[k + Drape::Rays], lane - i);
            gap = std::max(gap, dot(p, Drape::Axis[j]) - support);
        }
        return gap;
    };
    std::vector<Point> positions(actor.hair.size());
    const auto& style = lib.heads.styles[cut];
    for (int frame = 0; frame <= 10; ++frame)
    {
        Expression face;
        if (frame)
        {
            bindCollar(face, .125 * std::cos(frame * 3.), .51 * std::sin(frame), .154 * std::sin(frame * .87));
            face.hair = HairMotion::sample(.15 * frame, look.person, 2.91 * frame, 1., 2.2, 4.1);
        }
        for (size_t i = 0; i < positions.size(); ++i)
        {
            auto rest = actor.hair[i].point();
            auto moving = face.hair.apply(rest, cut);
            auto fit = collar.slide(face, rest, moving);
            if (rest.z >= -.016f)
                assert(dot(fit - moving, fit - moving) == 0.f);
            const auto& c = face.collar;
            auto p = c[0] * fit.x + c[1] * fit.y + c[2] * fit.z;
            assert(dot(p, p) < .36f);
            if (p.z < -.01f)
                assert(clearance(p) > .001f);
            positions[i] = p;
        }
        for (auto list : {std::span(style.detail), std::span(style.street)})
        {
            for (size_t i = 0; i < list.size(); i += 3)
            {
                auto a = positions[list[i]], b = positions[list[i + 1]], c = positions[list[i + 2]];
                if (std::min({a.z, b.z, c.z}) < -.015f)
                    assert(clearance((a + b + c) * (1.f / 3.f)) > 0.f);
            }
        }
    }
}

int main()
{
    checkFocus();
    Library lib;
    assert(lib.heads.load(readFile("Cast/Heads.bin"), readFile("Cast/Hair.bin")));
    assert(lib.heads.head.muscles.load(readFile("Cast/Expressions.bin")));
    assert(lib.heads.head.muscles.matches(lib.heads.head.corners));
    assert(lib.clothes.load(readFile("Cast/Wardrobe.bin")));
    auto gear = readFile("Cast/Equipment.bin");
    assert(lib.gear.load(gear));
    checkHelmet(lib, 26);
    checkHelmet(lib, 33);
    for (auto& item : lib.gear.items)
    {
        for (size_t i = 0; i < item.indices.size(); i += 3)
        {
            const auto& a = item.vertices[item.indices[i]];
            for (int j = 0; j < 3; ++j)
            {
                const auto& corner = item.vertices[item.indices[i + j]];
                // The section index comes from the first corner. A mixed
                // triangle would turn a piece of the frame translucent.
                assert(corner.finish == a.finish);
                Point n{float(corner.n.x), float(corner.n.y), float(corner.n.z)};
                assert(std::abs(dot(n, n) / (32767.f * 32767.f) - 1.f) < .001f);
            }
        }
    }
    for (size_t size : {size_t(0), size_t(7), gear.size() / 2, gear.size() - 1})
        assert(!lib.gear.load(std::span(gear).first(size)));
    for (int i : {0, 4, 8, 12})
    {
        gear[i] ^= 255;
        assert(!lib.gear.load(gear));
        gear[i] ^= 255;
    }
    size_t total[2]{};
    unsigned silks = 0;
    std::array<unsigned, Count> layers{};
    for (unsigned key = 9; key <= Last; ++key)
    {
        checkGroom(lib.heads, key);
        checkWhiskers(lib.heads, key);
        if (headgear(key) <= Prop::Phones)
            checkHeadgear(lib, key, headgear(key));
        if (key >= Player && key < Client)
            for (Prop item : {Prop::Lens, Prop::Round, Prop::Phones})
                checkHeadgear(lib, key, item);
        auto look = costume(key, key);
        if (key >= Player && key < Client)
        {
            for (int fit = 0; fit <= 4; ++fit)
            {
                auto alternate = look;
                alternate.outfit = outfitFor(key, fit % 4);
                alternate.kit = std::array{Kit::Pack, Kit::Pack, Kit::Guide, Kit::Sling, Kit::Sling}[fit];
                checkDrape(lib, alternate);
            }
        }
        else if (key != Robot)
            checkDrape(lib, look);
        for (int detail : {0, 1})
        {
            Mesh mesh;
            mesh.build(lib, look, detail != 0);
            if (key == Robot)
            {
                assert(mesh.panels[unsigned(Layer::Skin)].vertices.empty());
                assert(!mesh.panels[unsigned(Layer::Signal)].vertices.empty());
                auto& rigid = mesh.panels[unsigned(Layer::Solid)].vertices;
                std::set<unsigned> joints;
                for (const auto& node : rigid)
                    joints.insert(node.joint);
                assert(joints.size() == JointCount - 1 && !joints.count(0));
                // Cargo latch is the furthest point behind the torso.
                auto cargo = [](const Node& n) { return n.base.p.x < -.385f; };
                assert(std::any_of(rigid.begin(), rigid.end(), cargo));
                Mesh attendant;
                attendant.build(lib, {Robot, outfitFor(Robot), 0x289095, Kit::None, false}, detail != 0);
                const auto& lighter = attendant.panels[unsigned(Layer::Solid)].vertices;
                assert(std::none_of(lighter.begin(), lighter.end(), cargo));
            }
            else
            {
                const auto& actor = lib.heads.cast[key].look;
                checkBags(lib, look, mesh);
                size_t silk = 0;
                for (const auto& node : mesh.panels[unsigned(Layer::Cloth)].vertices)
                {
                    const auto& v = node.base;
                    if (v.u > .875f && v.v > .125f && v.v < .25f)
                    {
                        assert(look.outfit / 2 == 3 && node.cloth && v.kind == 0);
                        auto swatch = tieSilk(key);
                        assert(unsigned(v.u * 32.f) == 28 + swatch);
                        assert(v.u == node.cloth->u / 65535.f + swatch / 32.f);
                        assert(node.color.value == 24);
                        silks |= 1u << swatch;
                        ++silk;
                    }
                }
                if (look.outfit / 2 == 3)
                    assert(silk >= (detail ? 2000 : 600));
                const auto profile = Complexion::from(actor);
                assert(int(profile.chart.x) + 3 * int(profile.chart.y) == actor.skin);
                assert(profile.chart.z == float(key));
                const auto traits = features(key);
                assert(profile.traits.x == traits.scatter && profile.traits.y == traits.growth &&
                       profile.traits.z == traits.lip);
                assert(profile.mole.x == traits.u && profile.mole.y == traits.v &&
                       profile.mole.z == traits.radius);
                Expression accent;
                auto rest = Complexion::folds(accent);
                assert(dot(rest, rest) == 0.f);
                accent.accents[Knit] = 1.f;
                accent.accents[Cheek] = 1.f;
                accent.accents[Dimple] = 1.f;
                const auto active = Complexion::folds(accent);
                assert(active.x > .8f && active.y > .8f && active.z > .8f);
                accent.weight[Expression::Blink] = 1.f;
                assert(Complexion::folds(accent).y < active.y);
                for (const auto& node : mesh.panels[unsigned(Layer::Skin)].vertices)
                    assert(node.color.value >= 72 && node.color.value <= 140);
            }
            const bool fitted = headgear(key) <= Prop::Lens;
            const auto& lenses = mesh.panels[unsigned(Layer::Glass)];
            assert(!lenses.faces.empty() == fitted);
            const auto fit = fitted ? HeadgearFit::measure(lib.heads.head, lib.heads.cast[key], headgear(key))
                                    : HeadgearFit{};
            for (const auto& node : lenses.vertices)
            {
                const auto relative = node.base.p - fit.origin;
                Point p{dot(relative, fit.axis), relative.y / fit.width, dot(relative, fit.up)};
                assert(p.x > .108f && p.x < .113f && std::abs(p.y) < .061f);
                assert(p.z > .010f && p.z < .059f && node.color.value < 20);
            }
            auto bones = pose(Motion::sample(.85, 1., 6.6, 2.85, 1., 1., look.outfit));
            Expression face = Expression::sample(1.42, key, false, true, .41);
            Acting::idleFace(face, key, 1.42, true, .43);
            face.weight[Expression::Blink] = .9f;
            face.hair = HairMotion::sample(1.42, key, .85, 1., 6.6, 2.85);
            for (unsigned j = 0; j < Count; ++j)
            {
                auto& panel = mesh.panels[j];
                if (panel.vertices.empty())
                    continue;
                ++layers[j];
                assert(!panel.faces.empty() && panel.faces.size() % 3 == 0);
                for (int32_t index : panel.faces)
                    assert(index >= 0 && size_t(index) < panel.vertices.size());
                if (j == unsigned(Layer::Fringe))
                {
                    assert(!panel.roots.empty() == (detail && Whiskers::cut(key).density > 0));
                    if (!panel.roots.empty())
                    {
                        const auto samples = panel.vertices.size() - panel.firstWhisker;
                        assert(panel.roots.size() <= Whiskers::Limit / 2);
                        assert(samples >= 4 * panel.roots.size() && samples <= 6 * panel.roots.size());
                    }
                }
                total[detail] += panel.vertices.size();
                size_t moved = 0;
                size_t refracted[2]{};
                panel.animate(Layer(j), lib.heads.head, bones, face, .7f, [&](size_t id, const Sample& v) {
                    auto& vertex = panel.vertices[id];
                    if (id >= panel.firstWhisker)
                    {
                        assert(detail && j == unsigned(Layer::Fringe));
                        const auto& root = panel.roots.at(vertex.source);
                        auto expected = face.apply(vertex.base, root.speech, nullptr, &root.expression);
                        assert(dot(expected.p - v.p, expected.p - v.p) < 1.e-14f);
                        assert(vertex.base.kind == float(Bristle));
                    }
                    else if (j <= unsigned(Layer::Fringe))
                    {
                        if (vertex.base.kind == float(Bristle))
                        {
                            assert(detail && j == unsigned(Layer::Fringe));
                            const auto& corner = lib.heads.head.corners.at(vertex.source);
                            float shade = browSample(corner, lib.heads.cast[key].look);
                            assert(std::abs(vertex.color.value / 255.f - (.49f + .106f * shade)) <= .002f);
                        }
                        const auto& lids = lib.heads.cast[key].blink;
                        assert(!lids.empty() && lids.data() == panel.blink.data());
                        auto expected =
                            face.apply(vertex.base, lib.heads.head.poses[vertex.source], &lids[vertex.source],
                                       &lib.heads.head.muscles.poses[vertex.source]);
                        auto error = expected.p - v.p;
                        assert(dot(error, error) < 1.e-14f);
                    }
                    if (j == unsigned(Layer::Eyes))
                    {
                        bool ocular = vertex.base.kind == float(Eye);
                        assert(ocular == (vertex.color.value < 38));
                        // The eye material shades gum and enamel together.
                        const float rough = vertex.color.value / 255.f;
                        assert((rough > .24f && rough < .32f) == (vertex.base.kind == float(Teeth)));
                        if (ocular)
                        {
                            const auto pivot = vertex.base;
                            // Geometry and texture follow separate frames. Decode
                            // the lid coordinates carried by the immutable
                            // colour stream, including eyes turned to the side.
                            bool right = pivot.p.y > 0.f;
                            assert(right == (vertex.color.blue >= 126));
                            float coverage = (vertex.color.blue / 255.f - (right ? .5f : 0.f)) / .48f;
                            assert(std::abs(coverage - pivot.ambient) < .0042f);
                            float u = (pivot.u * 4096.f - 4.f) / 760.f - (right ? .295f : .704f);
                            float w = (pivot.v * 4096.f - 2788.f) / 760.f - (right ? .704f : .296f);
                            if (std::abs(u) < .28f && std::abs(w) < .18f)
                            {
                                assert(std::abs(u - (vertex.color.red / 255.f - .5f)) < .002f);
                                assert(std::abs(w - (vertex.color.green / 255.f - .5f)) < .002f);
                            }
                            assert(dot(pivot.p - v.p, pivot.p - v.p) < 1.e-10f);
                            auto normal = opticalNormal(pivot, pivot);
                            if (dot(normal - v.normal, normal - v.normal) > 1.e-6f)
                                ++refracted[pivot.p.y > 0];
                        }
                    }
                    assert(std::abs(dot(v.normal, v.normal) - 1.f) < .002f);
                    assert(std::abs(dot(v.tangent, v.tangent) - 1.f) < .002f);
                    assert(std::abs(dot(v.normal, v.tangent)) < .002f);
                    assert(dot(v.p, v.p) < 4.1f);
                    assert(v.u >= 0 && v.v >= 0 && v.u <= 1 && v.v <= 1);
                    if (dot(vertex.base.p - v.p, vertex.base.p - v.p) > 1.e-10f)
                        ++moved;
                });
                if (j == unsigned(Layer::Eyes))
                    assert(refracted[0] > 12 && refracted[1] > 12);
                if (j == unsigned(Layer::Skin) || j == unsigned(Layer::Cloth) ||
                    (key == Robot && j == unsigned(Layer::Solid)))
                    assert(moved > 100);
                if (j == unsigned(Layer::Cloth) && look.outfit >= Tailored)
                {
                    unsigned responses[4]{};
                    for (const auto& v : panel.vertices)
                    {
                        float encoded = v.color.value * (4.f / 255.f);
                        unsigned response = unsigned(encoded);
                        float roughness = encoded - response;
                        assert(response < 4 && roughness > .30f && roughness < .85f);
                        ++responses[response];
                    }
                    assert(responses[0] > 50 && responses[1] > 300);
                    const bool twill = look.outfit / 2 == 6;
                    assert(responses[twill ? 3 : 2] > 100 && responses[twill ? 2 : 3] == 0);
                }
                if (j == unsigned(Layer::Hair))
                {
                    assert(panel.cut == lib.heads.cast[key].look.cut);
                    if (Drape::needed(panel.cut))
                    {
                        Drape fitted;
                        fitted.fit(lib.clothes, look.outfit, look.kit, Cut::forPerson(look.person));
                        assert(fitted.planes == panel.collar.planes);
                    }
                    const auto& cut = lib.heads.styles[panel.cut];
                    size_t fine = 0, edges = 0;
                    for (const auto& vertex : panel.vertices)
                    {
                        const auto value = vertex.color.value / 255.f;
                        if (value < .4f)
                        {
                            assert(vertex.base.u == 0.f || vertex.base.u == 1.f);
                            assert(vertex.base.v >= 0.f && vertex.base.v <= 1.f);
                            ++fine;
                            continue;
                        }
                        if (value > .6f)
                        {
                            assert(value > .647f && value < .995f);
                            ++edges;
                            continue;
                        }
                        float root = 1.f - cut.corners[vertex.source].ao / 255.f;
                        float rough = .425f + .095f * root + .058f * (1.f - vertex.base.ambient);
                        assert(vertex.color.value == uint8_t(rough * 255.f + .5f));
                    }
                    const bool detailed = detail && key != 26 && key != 33;
                    assert((fine > 0) == detailed && fine <= 22000 && fine % 2 == 0);
                    assert((edges > 0) == (detailed && (panel.cut == 1 || panel.cut == 2 || panel.cut == 4)));
                    assert(HairMotion::loose(panel.cut) ? moved > 15 : moved == 0);
                }
            }
        }
    }
    for (auto n : layers)
        assert(n > 0);
    assert(total[0] * 2 < total[1]);
    assert(silks == 15);
    std::cout << Faces << " people and two service robots. Vertices before/after street compaction " << total[1]
              << "/" << total[0] << "\n";
    checkHandContacts(lib);
    checkHandset(lib);
    checkUmbrella(lib);
    checkCarry(lib);
    checkFooting();
    checkPopulation();
}
