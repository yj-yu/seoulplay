#pragma once
#include "flight_story.h"
#include "riverline.h"

// Use the street rigs and face library so the two crew members look
// the same from the plaza, in the water reflection and in dialogue.
namespace TheatreCrew
{
inline constexpr int size = 10;
inline void gather(std::vector<Riverline::Passenger>& people, const FlightStory& q, double clock,
                   Metro::Pos player)
{
    using F = FlightStory;
    using Metro::Pos;
    using Metro::HanStage::place;
    static constexpr unsigned faces[size] = {12, 21, 11, 7, 17, 9, 18, 5, 14, 23};
    static constexpr Pos seats[] = {{-5.488, 5.73},  {5.488, 6.11},    {-10.87, 15.17},
                                    {-11.64, 14.78}, {11.169, 13.721}, {12.294, 13.279}};
    double time = q.clock(clock);
    for (int i = 0; i < size; ++i)
    {
        Riverline::Passenger guest{};
        guest.id = faces[i];
        guest.sit = 0.;
        auto& r = guest.rider;
        r.seed = 13735u + 2317u * i;
        r.clock = clock + 1.438 * i;
        r.h = Metro::HanStage::level;
        r.glance = .042 * std::sin(r.clock * 1.18);
        Pos d{};
        if (i < 2)
        {
            auto role = i ? F::Dokyeong : F::Hani;
            r.seed = F::seed(role);
            r.point = F::actor(role);
            d = F::facing(role);
            if (q.inspecting() && role == F::Dokyeong)
                d = Metro::HanStage::out;
            if (!q.speaking())
            {
                auto to = player - r.point;
                double l = to.length();
                double notice = Metro::HanStage::ease((3.34 - l) / 1.75);
                if (l > .17)
                    d = d * (1. - notice) + to * (notice / l);
            }
        }
        else if (i < 8)
        {
            auto p = seats[i - 2];
            r.point = place(p);
            bool bench = i < 4;
            if (bench)
            {
                guest.sit = 1.;
                r.h += .485 - .946 * Encounters::scale(r.seed);
                d = Metro::HanStage::along * (p.x < 0. ? 1. : -1.);
            }
            else
            {
                Pos focus = place(14. + 17. * std::sin(time * .2014), 222.);
                d = focus - r.point;
            }
            double turn = bench ? (p.x < 0. ? -.44 : .44) : .02;
            r.glance = turn + .123 * std::sin(.783 * r.clock);
        }
        else
        {
            // Two opposite walks on the clear strip behind the seats.
            double t = clock * .081 + (i == 8 ? .0 : 2.33);
            double x = 17.43 * std::sin(t) - 1.39, y = i == 8 ? -.943 : 1.154;
            auto here = Metro::HanStage::local(player);
            double give = .743 * Metro::HanStage::ease((1.92 - std::abs(here.x - x)) / 1.32) *
                          Metro::HanStage::ease((1.11 - std::abs(here.y - y)) / .82);
            r.point = place(x, y + give * (here.y < y ? 1. : -1.));
            d = Metro::HanStage::along * std::cos(t) + Metro::HanStage::out * (.125 * std::sin(t));
            r.gait = std::min(1., 1.44 * std::abs(std::cos(t)));
            r.stride = 4.17 * 17.43 * std::asin(std::sin(t));
            if (std::cos(t) < 0.)
                r.stride = -r.stride;
        }
        r.yaw = std::atan2(d.x, d.y);
        people.push_back(guest);
    }
}
} // namespace TheatreCrew
