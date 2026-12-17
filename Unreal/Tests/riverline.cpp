#include "../Desktop/riverline.h"
#include <cassert>
#include <iostream>
#include <set>
int main()
{
    using namespace SeoulCast;
    // Every cabin seat must follow the moving chassis through turns and slopes.
    int transforms = 0, hands = 0;
    for (int id = 0; id < 6; ++id)
        for (double slope : {-.223, 0., .178})
            for (double heading : {-.81, .0, .302, 3.05})
            {
                Metro::Flow::Car bus{};
                bus.h = 7.41;
                bus.paint = id;
                bus.yaw = heading;
                bus.p = {4468., -7639.};
                bus.path.len = 37.;
                bus.path.h1 = std::tan(slope) * bus.path.len;
                std::set<unsigned> people;
                for (unsigned j = 0; j < std::size(Riverline::seats); ++j)
                {
                    const auto& seat = Riverline::seats[j];
                    auto ticket = Riverline::board(bus, j, 9.01);
                    const auto& r = ticket.rider;
                    assert(ticket.operating == (j == 0));
                    assert(people.insert(ticket.id % CommuterCount).second);
                    const auto size = Locations::scale(r.seed);
                    double down = (.946 * size - Riverline::bench);
                    auto foot = r.point - AfterRain::forward(r.yaw) * (down * std::sin(ticket.pitch));
                    auto d = foot - bus.p;
                    assert(std::abs(Metro::Flow::dot(d, AfterRain::right(heading)) - seat.right) < 1.e-8);
                    assert(std::abs(Metro::Flow::dot(d, AfterRain::forward(heading)) -
                                    (seat.x * std::cos(slope) - seat.floor * std::sin(slope))) < 1.e-8);
                    assert(std::abs((r.h + down * std::cos(ticket.pitch) - bus.h - .018) -
                                    (seat.floor * std::cos(slope) + seat.x * std::sin(slope))) < 1.e-8);
                    ++transforms;
                }
            }
    for (unsigned seed = 0; seed < 13; ++seed)
        for (bool slim : {false, true})
            for (int tick = 0; tick < 200; ++tick)
            {
                double size = Locations::scale(seed);
                Motion m = Motion::sample(0, 0, 0, 2.85, size, .057 * tick, slim, Riverline::bench);
                Riverline::steer(m, size, slim);
                auto bones = pose(m);
                for (int i : {0, 1})
                {
                    Point p = bones[6 + 5 * i].apply(grasp(i, slim).center);
                    double x = 3.749 + size * p.x, y = -.651 + size * p.y;
                    double z = .554 + Riverline::bench + (p.z - .946) * size;
                    double d = std::hypot(x - 4.132, y - (-.634 + (i ? .198 : -.198)), z - 1.364);
                    assert(d < .011);
                    ++hands;
                }
            }
    std::cout << transforms << " seat transforms and " << hands << " hands on the steering wheel\n";
}
