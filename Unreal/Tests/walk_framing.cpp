#include "WalkRig.h"
#include "FieldContact.h"
#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>

using AfterRain::Pos;
using namespace AfterRain::Walking;
using SeoulCast::FieldContact;
using SeoulCast::Locations;

static std::vector<uint8_t> load(std::string name)
{
    std::ifstream in("Content/Seoul/Metro/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

static Metro::Surface street(Pos location)
{
    static const auto grid = load("trees.grid");
    Metro::Surface area;
    auto center = Metro::tileOf(location);
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
        {
            Metro::Key key{center.first + x, center.second + y};
            auto raw = load(Metro::filename(key));
            if (raw.empty())
                continue;
            auto t = std::make_shared<Metro::Tile>();
            assert(t->read(key, raw.data(), raw.size(), roadPlan()));
            Metro::Mesh leaves;
            t->greenery(grid.data(), grid.size(), &leaves);
            size_t sprays = 0;
            for (const auto& tree : t->trunks)
                sprays += (tree.roadside ? Metro::Arbor::StreetArms : Metro::Arbor::ParkArms) + 2;
            assert(leaves.vertices.size() == sprays * 4 && leaves.indices.size() == sprays * 6);
            area.tiles[key] = t;
        }
    return area;
}

static double project(const Shot& shot, Pos p, double floor, double h, double ratio)
{
    auto f = AfterRain::forward(shot.yaw);
    auto delta = p - shot.eye;
    double along = delta.x * f.x + delta.y * f.y;
    double depth = along * std::cos(shot.down) + (shot.height - floor - h) * std::sin(shot.down);
    assert(depth > .1);
    return (delta.x * f.y - delta.y * f.x) * shot.lens / (depth * ratio);
}

static void movement()
{
    struct Alley final : AfterRain::Surface
    {
        double width = 24.;
        bool partition = false;
        bool clear(Pos p, double r, bool walls) const override
        {
            assert(walls);
            return std::abs(p.x) + r < width && std::abs(p.y) + r < width && (!partition || p.y < 1.);
        }
        double elevation(Pos p) const override { return p.y > 1. ? 6.5 : 6.; }
        bool offRoad(Pos) const override { return true; }
    } area;
    auto compose = [&](Rig& rig, double time, double heading, double tilt, double speed) {
        Subject target;
        target.consider(area, {}, 6., heading, {0., 3.});
        return rig.frame(area, {}, 6., heading, tilt, 16. / 9., 0., speed, time, target);
    };
    Rig rig;
    auto first = compose(rig, 0., 0., .14, 0.);
    assert(rig.engaged > .9 && first.lens > 2.5 && first.down < .14);
    auto repeat = compose(rig, 0., 0., .14, 0.);
    assert((repeat.eye - first.eye).length() == 0. && repeat.yaw == first.yaw);
    // Sweep the entire turn with live stick input. The control bearing
    // stays independent and a subject behind the camera releases the lens.
    double yaw = 0.;
    auto last = first;
    for (int i = 1; i <= 720; ++i)
    {
        yaw += .009;
        auto shot = compose(rig, i / 60., yaw, .14, 0.);
        assert(std::abs(shot.yaw - yaw) < .356);
        assert(std::abs(shot.yaw - last.yaw) < .048);
        assert((shot.eye - last.eye).length() < .145);
        if (i == 330)
            assert(rig.engaged < .001 && std::abs(shot.yaw - yaw) < .001);
        last = shot;
    }
    for (int i = 721; i <= 820; ++i)
        compose(rig, i / 60., 6.283185307, .14, 6.6);
    assert(rig.pace > .99 && rig.engaged < .001 && rig.reach > 3.39);
    area.partition = true;
    auto blocked = compose(rig, 20., 0., .14, 0.);
    assert(rig.engaged == 0. && blocked.yaw == 0.);
    area.partition = false;
    auto upward = compose(rig, 21., 0., .84, 0.);
    assert(rig.engaged == 0. && upward.yaw == 0.);
    area.width = .64;
    compose(rig, 22., 0., .14, 0.);
    assert(rig.close && rig.reach < .6);
    area.width = 24.;
    compose(rig, 23., 0., .14, 2.42);
    assert(!rig.close && rig.engaged > .9);
}

int main()
{
    movement();
    unsigned samples = 0, hits = 0, subjects = 0, crowded = 0;
    double minGap = 1., largest = 0., maxTurn = 0.;
    for (int id = Metro::DistrictStart; id < Metro::SiteCount; ++id)
    {
        const auto spot = Locations::spots[id - Metro::DistrictStart];
        auto world = street(spot.resident);
        for (int kind = 0; kind < 2; ++kind)
        {
            auto other = kind ? FieldContact::mark(id) : spot.resident;
            auto toward = kind ? FieldContact::facing(id) : spot.arrival - spot.resident;
            toward = toward * (1. / toward.length());
            const double angle = std::atan2(-toward.x, -toward.y);
            const double base = world.elevation(other);
            for (double ratio : {4. / 3., 16. / 9., 21. / 9.})
            {
                Rig rig;
                Shot last{};
                for (int i = 0; i <= 222; ++i)
                {
                    const double distance = 10.18 - i * .04;
                    auto p = other + toward * distance;
                    const double z = world.elevation(p);
                    Subject a;
                    a.consider(world, p, z, angle, spot.resident);
                    a.consider(world, p, z, angle, FieldContact::mark(id));
                    auto shot = rig.frame(world, p, z, angle, .14, ratio, 0., 2.42, i / 60., a);
                    ++samples;
                    if (i > 0 && world.clear(p, .27, true) && !rig.close)
                    {
                        auto movement = (shot.eye - last.eye).length();
                        largest = std::max(largest, movement);
                        maxTurn = std::max(maxTurn, std::abs(shot.yaw - last.yaw));
                    }
                    last = shot;
                    if (rig.close || a.weight < .12)
                        continue;
                    ++subjects;
                    auto x = project(shot, p, z, 1.6, ratio);
                    auto u = project(shot, other, base, 1.6, ratio);
                    assert(shot.height >= world.heightAt(shot.eye, z) + .428);
                    bool blocked = world.obstruction(shot.eye, other, z, .235) > .35;
                    hits += blocked;
                    if (distance < 3.75 && a.weight > .95)
                    {
                        const double gap = std::abs(x - u) * ratio / shot.lens;
                        if (gap < minGap)
                            minGap = gap;
                        if (gap < .15)
                            ++crowded;
                    }
                    assert(std::abs(x) < .89 && std::abs(u) < .55);
                }
            }
        }
    }
    // Count only samples where a subject is in range. The sweep also
    // covers the onset of the move before there is anyone to compose.
    assert(samples == 33450 && subjects >= 23000 && hits == 0 && crowded == 0);
    assert(minGap > .19 && largest < .16 && maxTurn < .02);
    std::cout << "samples=" << samples << " subjects=" << subjects << " blocks=" << hits << " tight=" << crowded
              << " min=" << minGap << " largest=" << largest << " yaw=" << maxTurn << "\n";
}
