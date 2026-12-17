#pragma once
#include "CityLife.h"
#include "Sidewalk.h"
#include "CastLocations.h"
#include "CastMotion.h"

// The same hard points as Tools/nightbus.py. Keep identities tied to the
// coach and its seats, not to the order in which vehicles are drawn.
struct Riverline
{
    struct Seat
    {
        double x, right, floor;
        bool rearward;
    };
    static constexpr Seat seats[] = {{3.749, -.651, .554, false}, {1.712, .957, .369, false},
                                     {-4.21, .457, .676, false},  {-.624, -.932, .369, false},
                                     {-2.575, .945, 1.052, true}, {-4.21, -.932, .676, false},
                                     {2.553, -.957, 1.052, true}, {-3.275, -.457, .676, false}};
    struct Passenger
    {
        Metro::Sidewalk::Resident rider;
        unsigned id;
        double pitch;
        bool operating;
        bool nurse = false, worker = false;
        double hail = 0., sit = 1.;
    };
    static constexpr double bench = .536;
    // Three fitted joint angles for hands at 9 and 3. Solve across the
    // full height range and both glove widths, in the cockpit's local frame.
    static void steer(SeoulCast::Motion& m, double height, bool slim)
    {
        const double d = height - 1.;
        m.armBias[0] = .124 + .210 - 1.69 * d + 1.92 * d * d - .002 * slim;
        m.armBias[1] = .124 + .195 - 1.73 * d + 2.1 * d * d - .005 * slim;
        m.bendBias[0] = -.215 + 1.719 + .96 * d - 2.47 * d * d + .002 * slim;
        m.bendBias[1] = -.215 + 1.714 + 1.03 * d - 2.51 * d * d + .005 * slim;
        m.inward[0] = .097 + .58 * d - .030 * slim;
        m.inward[1] = .030 - .67 * d + .028 * slim;
    }
    static Passenger board(const Metro::Flow::Car& c, unsigned i, double time, unsigned seed = 0)
    {
        Passenger passenger{};
        auto& r = passenger.rider;
        const auto& seat = seats[i];
        auto turn = seat.rearward ? -1. : 1.;
        auto slope = std::atan2(c.path.h1 - c.path.h0, c.path.len);
        r.seed = seed ? seed : unsigned(c.paint + 1) * 1579u + i * 733u;
        passenger.id = (unsigned(c.paint) * 5u + i * 7u + 4u);
        passenger.operating = i == 0;
        r.clock = time + (r.seed % 64) * .23;
        r.glance = i ? .28 * std::sin(r.clock * .67) : .045 * std::sin(r.clock * .93);
        r.yaw = c.yaw + (i && seat.rearward ? 3.141592653589793 : 0.);
        passenger.pitch = turn * slope;
        auto height = seat.floor + bench - .946 * SeoulCast::Locations::scale(r.seed);
        r.point = c.p + AfterRain::forward(c.yaw) * (seat.x * std::cos(slope) - height * std::sin(slope)) +
                  AfterRain::right(c.yaw) * seat.right;
        r.h = c.h + .018 + height * std::cos(slope) + seat.x * std::sin(slope);
        return passenger;
    }
};
