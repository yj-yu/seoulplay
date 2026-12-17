#pragma once
#include "riverline.h"
#include "night_ride.h"

// The clinic passenger is the same actor at the curb, on the step, walking
// through the saloon and in the reserved seat. Use the front door as a
// moving frame so the transfer also works on the sloped part of this road.
namespace NightCrew
{
using Metro::Flow;
using Metro::Pos;
using Metro::RiverStops::ease;
using Passenger = Riverline::Passenger;
static constexpr unsigned cleanerSeed = 0x2b173, cleanerID = 8;
static constexpr int windowSeat = 1, prioritySeat = 3;

inline Passenger cleaner(const NightRide& q, const Metro::Surface& world, double clock)
{
    const auto& coach = q.vehicle;
    Passenger p = Riverline::board(coach, prioritySeat, clock, cleanerSeed);
    p.id = cleanerID;
    p.worker = true;
    const auto& s = Metro::RiverStops::stops[1];
    auto& r = p.rider;
    if (q.pickedUp)
        return p;
    double age = q.page == NightRide::Collect ? q.age : 0.;
    Pos wait = NightRide::meeting();
    double ground = world.elevation(wait);
    double t = ease((age - .73) / 1.94);
    auto f = AfterRain::forward(coach.yaw), side = AfterRain::right(coach.yaw);
    auto pitch = std::atan2(coach.path.h1 - coach.path.h0, coach.path.len);
    double turn = ease((age - 2.04) / .72);
    // Enter through the centre of the opening. Clear the vertical pole
    // behind the reader before easing over to the aisle.
    double pace = std::clamp((age - 2.61) / 2.83, 0., 1.);
    double settle = ease((age - 5.18) / .93);
    double sit = ease((age - 5.73) / .58);
    double x = 3.972 - 4.12 * pace, y = .276 - .286 * ease(pace * 3.45);
    Pos aisle = coach.p + f * (x * std::cos(pitch)) + side * y;
    double height = coach.h + .018 + .369 + x * std::sin(pitch);
    auto feet = wait + (aisle - wait) * t;
    r.point = feet + (r.point - feet) * settle;
    double stand = ground + (height - ground) * ease((age - 1.541) / .456);
    r.h = stand + (r.h - stand) * sit;
    r.yaw = s.face() - .901 * (1. - ease((age - .375) / 1.234)) - 1.5707963 * turn +
            3.1415926 * ease((age - 5.176) / .829);
    r.glance = -.18 * (1. - turn) + .067 * std::sin(r.clock * 4.);
    r.gait = .896 * ease((age - .73) / .353) * (1. - ease((age - 5.413) / .417));
    r.stride = 5.94 * std::clamp(age - .73, 0., 5.017);
    p.pitch = pitch * (1. - 2. * turn + 2. * settle) * t;
    // Cha's private call is made with the hand down by the pocket.
    // Keep the public wave for the camera model and the original route.
    if (!q.pocketCall())
        p.hail = (1. - ease(age / .729)) * (.895 + .103 * std::sin(6.82 * r.clock));
    p.sit = sit;
    return p;
}
inline void riders(std::vector<Passenger>& people, const NightRide& q, const Metro::Surface& world, double time)
{
    // Six confirmed transfers, plus the driver. The low priority seat
    // beside the exit stays empty until the passenger is admitted.
    for (unsigned seat : {0u, 1u, 2u, 4u, 5u, 6u, 7u})
    {
        bool suan = seat == windowSeat;
        auto p =
            Riverline::board(q.vehicle, seat, time, suan ? SeoulCast::Locations::seed(NightRide::nurse) : 0);
        // A named worker and the anonymous rear-facing local used to
        // resolve to the same commuter portrait in a single shot.
        if (!suan && p.id % SeoulCast::CommuterCount == cleanerID)
            p.id = 17;
        p.nurse = suan;
        if (suan)
            p.rider.glance = q.speaking() ? -.38 : -.126 + .17 * std::cos(p.rider.clock * .97);
        people.push_back(p);
    }
    if (q.pickedUp || q.workerWaiting())
        people.push_back(cleaner(q, world, time));
}
} // namespace NightCrew
