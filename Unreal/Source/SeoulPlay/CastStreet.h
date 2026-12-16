#pragma once
#include "CastLocations.h"
#include "CastActing.h"
#include "CastEmotion.h"
#include "CastSections.h"
#include "CastFooting.h"
#include "FootTraffic.h"
#include "FieldContact.h"

namespace SeoulCast::Scene
{
using AfterRain::Pos;
constexpr unsigned MaxPeople = 18;
constexpr uint64_t Hero = 1;
constexpr uint64_t FieldKey = 1024;
constexpr uint64_t SidewalkKey = uint64_t(1) << 32;
constexpr uint64_t CommuterKey = SidewalkKey << 1;
struct Appearance
{
    uint64_t token{};
    Look look{};
    Pos point;
    double base{}, scale{}, yaw{}, glance{}, distance{}, clock{}, stride{}, amount{}, speed{};
    unsigned seed{};
    Motion::Support supports{};

    Handset::Gesture phone() const
    {
        return token >= CommuterKey ? Handset::Gesture::sample(look.person, seed, clock, stride, amount)
                                    : Handset::Gesture{};
    }
    double neckYaw(const Motion& m, const Handset::Gesture& gesture) const
    {
        return gesture.yaw(glance - .6 * m.twist);
    }
    Motion motion() const { return motion(phone()); }
    Motion motion(const Handset::Gesture& gesture) const
    {
        auto m = Motion::sample(stride, amount, speed, token == Hero ? 2.85 : 5.14, scale, clock, look.outfit);
        if (token >= SidewalkKey && look.person != Robot)
            m.commute(seed, clock, stride, Market::carrying(look.person));
        if (token > Hero && token < SidewalkKey && look.person != Robot)
            Acting::stand(m, look.person, clock, std::clamp((6. - distance) / 4., 0., 1.));
        gesture.pose(m);
        m.plant(supports);
        return m;
    }
    Expression mood() const
    {
        const auto gesture = phone();
        return mood(motion(gesture), gesture);
    }
    Expression mood(const Motion& upper, const Handset::Gesture& gesture) const
    {
        bool nearPlayer = token > Hero && token < SidewalkKey && distance < 5.5;
        auto face = Expression::sample(clock, seed, false, nearPlayer && distance < 3.7);
        face.hair = HairMotion::sample(clock, seed, stride, amount, speed, token == Hero ? 2.85 : 5.14,
                                       look.canopy != 0);
        if (token != Hero && look.person != Robot)
            Acting::idleFace(face, look.person, clock, look.canopy != 0,
                             nearPlayer ? std::clamp((5.5 - distance) / 3., 0., 1.) : 0.);
        bindCollar(face, upper.headPitch, neckYaw(upper, gesture), upper.counterRoll);
        if (nearPlayer || token >= SidewalkKey)
        {
            gesture.attend(face, glance, upper.headPitch, distance / std::max(.1, scale));
        }
        return face;
    }
    // Close cameras get the subdivided surface, ambient movement uses the
    // compact street mesh. Different entry and exit thresholds prevent churn.
    bool detailed(bool wasNear) const { return token == Hero || distance < (wasNear ? 8. : 6.); }
    double bodyRate() const
    {
        return token == Hero || distance < 5. ? 0.
               : distance < 12.               ? 1. / 30.
               : distance < 25.               ? 1. / 18.
                                              : 1. / 10.;
    }
};

inline Look costume(unsigned person, unsigned color)
{
    constexpr unsigned palette[] = {0x374351, 0xa75038, 0x1c2337, 0xbd9e76, 0x558a71, 0x35566e,
                                    0xc09445, 0xc6c5be, 0x675045, 0x684c63, 0x9b4f50, 0x243239};
    if (person == Robot)
        return {person, outfitFor(person), 0xdc652d, Kit::Pack, false};
    const bool player = person >= Player && person < Client;
    return {person, outfitFor(person), palette[color % std::size(palette)],
            player ? Kit::Pack : serviceFor(person), player || person == 18 || person == Client + 7};
}
struct Street
{
    Metro::Sidewalk foot;
    FootTraffic traffic;
    std::vector<Appearance> visible;
    double clock{};
    void tick(const Metro::Surface& world, const AfterRain::Run& run, double dt, bool showHero,
              bool raining = false)
    {
        static_assert(std::size(Locations::spots) == Metro::SiteCount - Metro::DistrictStart);
        clock += dt;
        // Streaming may still be filling the eight adjacent tiles at spawn.
        // Retry sparse streets, keeping the identities already discovered.
        if (foot.sampled && foot.people.size() < 5 && std::floor(clock) != std::floor(clock - dt))
            foot.sampled = false;
        const bool sample = !foot.sampled || (run.player() - foot.last).length() > 26.;
        foot.tick(world, run, dt);
        traffic.tick(foot, world, run, dt, sample);
        visible.clear();
        if (showHero && !run.driving)
        {
            visible.push_back({Hero, costume(Player, 5), run.walker, run.walkerZ, 1., run.heading, 0., 0.,
                               clock, run.stride, std::min(1., run.walkSpeed / 2.42), run.walkSpeed, 0x1050eu});
        }
        auto add = [&](unsigned person, unsigned seed, Pos position, double yaw, int site = 0) {
            Pos delta = run.player() - position;
            double dist = delta.length();
            if (dist < .38 || dist > 55. || !world.find(Metro::tileOf(position)))
                return;
            double z = world.elevation(position);
            if ((position - run.car).length() < 2.4 && std::abs(z - run.carZ) < 2.)
                return;
            const double dir = std::remainder(std::atan2(delta.x, delta.y) - yaw, 6.28318530718);
            double glance = std::clamp(dir, -.74, .74) * std::clamp((8. - dist) * .23, 0., 1.);
            auto look = costume(person, person == Shelter ? 4 : person);
            uint64_t token = person;
            if (site)
            {
                auto& actor = FieldContact::at(site);
                token = FieldKey + site;
                look.color = actor.dye;
                look.alloy = actor.alloy();
            }
            else if (person == Robot)
            {
                look.color = 0x289095;
                look.kit = Kit::None;
            }
            visible.push_back({token, look, position, z, Locations::scale(seed), yaw, glance, dist,
                               clock + person, 0., 0., 0., seed});
        };
        for (int i = Metro::DistrictStart; i < Metro::SiteCount; ++i)
        {
            const auto& spot = Locations::spots[i - Metro::DistrictStart];
            Pos dir = spot.arrival - spot.resident;
            add(i, Locations::seed(i), spot.resident, std::atan2(dir.x, dir.y));
            const auto& contact = FieldContact::at(i);
            auto facing = FieldContact::facing(i);
            add(contact.person, contact.seed(), FieldContact::mark(i), std::atan2(facing.x, facing.y), i);
        }
        add(Shelter, 0x32583u, {4411.3, -7567.2}, 3.14159265);
        add(Robot, 0x2170cu, {4389., -7552.}, 2.3);
        add(Shelter + 1, 0x11904u, {4425., -7551.}, -2.5);
        size_t fixed = visible.size();
        for (size_t idx = 0; idx < foot.people.size() + traffic.paths.size(); ++idx)
        {
            auto* route = idx >= foot.people.size() ? &traffic.paths[idx - foot.people.size()] : nullptr;
            const auto& r = route ? route->walker : foot.people[idx];
            double d = (r.point - run.player()).length();
            if (d < .65 || d > 51. || !world.find(Metro::tileOf(r.point)))
                continue;
            if ((run.car - r.point).length() < 2.4 && std::abs(run.carZ - r.h) < 2.)
                continue;
            bool blocked = false;
            for (size_t i = 0; i < fixed; ++i)
                if ((r.point - visible[i].point).length() < .81)
                    blocked = true;
            if (blocked)
                continue;
            unsigned key = route ? route->person : Client + (r.seed >> 1) % 8;
            auto look = costume(key, r.seed >> 7);
            if (route)
                look.color = streetColor(r.seed);
            uint64_t token = (route ? CommuterKey : SidewalkKey) + r.seed;
            visible.push_back({token, look, r.point, r.h, Locations::scale(r.seed), r.yaw,
                               r.glance, d, r.clock, r.stride, r.gait, 1.06 + .06 * (r.seed % 11), r.seed});
        }
        std::sort(visible.begin(), visible.end(), [](const Appearance& a, const Appearance& b) {
            if ((a.token < SidewalkKey) != (b.token < SidewalkKey))
                return a.token < SidewalkKey;
            if (a.distance != b.distance)
                return a.distance < b.distance;
            return a.token < b.token;
        });
        if (visible.size() > MaxPeople)
            visible.resize(MaxPeople);
        for (auto& person : visible)
        {
            if (person.look.person == Robot)
                continue;
            if (raining && person.token != Hero)
                person.look.canopy = Rainwear::dye(person.seed);
            if (person.distance < 24.)
                person.supports = footing(world, person.motion(), person.point, person.base, person.yaw,
                                          person.scale, person.distance);
        }
    }
};
} // namespace SeoulCast::Scene
