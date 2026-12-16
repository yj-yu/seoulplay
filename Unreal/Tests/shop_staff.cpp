#include "counter_view.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

namespace Staff = SeoulCast::Retail;

static void projection()
{
    unsigned checks = 0;
    for (double shift : {0., 23661.2, -19728.33})
        for (double yaw : {0., .425, 1.37, 2.58, 4.77})
        {
            V n{std::sin(yaw), std::cos(yaw), 0.}, side = n.cross(Up);
            Block::Display store{{shift, .66 * shift, 14.512}, n, 4.21f, 1, 199};
            constexpr double width = Staff::HalfWidth, height = Staff::HalfHeight;
            double x = Staff::counters[store.room].x;
            V center = store.center + side * x - n * Staff::Depth + Up * (Staff::FrameCenter - 1.59);
            for (double distance : {.097, .352, 1.595, 7.8, 14.3})
                for (double angle : {-1.57, .0, 2.013})
                {
                    V eye = store.center + n * distance + side * angle;
                    Camera lens;
                    lens.view(eye, center - eye, 1.73, 1.22);
                    CounterView workers;
                    workers.consider(lens, store, distance, true);
                    assert(workers.count == 1);
                    const auto& station = workers.active[0];
                    assert(station.weight > 0. && station.weight <= 1.);
                    Mat projection = station.projection(eye);
                    for (double along : {-.645, .042, .457})
                        for (double up : {-.96, .0, .78})
                            for (double out : {-.61, .0, .48})
                            {
                                V q = center + side * along + Up * up + n * out - eye;
                                double z = distance + Staff::Depth;
                                V hit = eye + q * (z / (z - out)) - center;
                                auto dot = [&](int row) {
                                    auto a = projection.v + row * 4;
                                    return q.x * a[0] + q.y * a[1] + q.z * a[2] + a[3];
                                };
                                assert(std::abs(dot(0) / dot(3) - side.dot(hit) / width) < .00001);
                                assert(std::abs(dot(1) / dot(3) - hit.z / height) < .00001);
                                assert(dot(2) > -dot(3) && dot(2) < dot(3));
                                ++checks;
                            }
                    auto back = store;
                    back.normal = n * (-1.);
                    workers.consider(lens, back, distance, false);
                    workers.consider(lens, store, 18., false);
                    auto closed = store;
                    closed.room = 6;
                    workers.consider(lens, closed, distance, true);
                    assert(workers.count == 1);
                    for (unsigned i = 0; i < 7; ++i)
                        workers.consider(lens, store, distance, true);
                    assert(workers.count == CounterView::Limit);
                }
        }
    std::cout << checks << " oblique retail projections and visibility limits passed\n";
}

static void roster()
{
    using namespace Staff;
    std::set<unsigned> faces;
    double sweep = 0.;
    unsigned samples = 0;
    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned place = 0; place < 256; ++place)
        {
            auto still = Shift::sample(row, place, 0., .0, 5.);
            faces.insert(still.person);
            assert(still.style < SeoulCast::Outfits);
            assert(still.person >= SeoulCast::Commuter && still.person < SeoulCast::FieldCast);
            assert((still.style & 1) == (SeoulCast::outfitFor(still.person) & 1));
            for (unsigned t = 0; t < 16; ++t)
            {
                auto a = Shift::sample(row, place, .68 * t, .754, 5.);
                auto b = Shift::sample(row, place, .68 * t + 1. / 60., .754, 5.);
                assert(a.person == still.person && a.style == still.style);
                assert(std::abs(a.neck - b.neck) < .049);
                assert(a.item.width == still.item.width);
                if (a.item.width)
                {
                    auto hand = [](const Shift& s) {
                        return SeoulCast::pose(s.motion)[1].apply(s.item.frame.apply({0, .05f, .075f}));
                    };
                    auto delta = hand(a) - hand(b);
                    sweep = std::max(sweep, 60. * std::sqrt(Folio::dot(delta, delta)));
                }
                ++samples;
            }
        }
    }
    assert(faces.size() == SeoulCast::CommuterCount);
    std::cout << samples << " deterministic shifts, " << faces.size() << " workers, peak page speed " << sweep
              << " m/s\n";
    assert(sweep > .12 && sweep < 1.4);
}

static void contact()
{
    using namespace SeoulCast;
    using namespace Staff;
    std::ifstream file("Content/Seoul/Cast/Wardrobe.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(file), {});
    Wardrobe clothing;
    assert(clothing.load(bytes));
    double closest = 1., furthest = 0.;
    unsigned samples = 0;
    for (unsigned slim = 0; slim < 2; ++slim)
        for (unsigned shop = 0; shop < 16; ++shop)
            for (unsigned tick = 0; tick <= 40; ++tick)
            {
                auto item = Folio::select(shop);
                if (!item.width)
                    continue;
                Motion m;
                Acting::Hands hands;
                item.hold(m, hands, slim, tick / 40.);
                auto bones = pose(m);
                for (unsigned side = 0; side < 2; ++side)
                {
                    auto hand = Acting::articulate(clothing.hands[slim], side, hands.palm[side], bool(slim));
                    for (unsigned k = 0; k < hand.size(); ++k)
                        bones[wrist(side) + k] = compose(bones[6 + side * 5], hand[k]);
                }
                std::array<double, 10> gap;
                gap.fill(1.);
                unsigned style = counters[shop].uniform + slim;
                for (const auto& v : clothing.sets.at(style).vertices)
                {
                    if (v.type != 2)
                        continue;
                    unsigned side = v.p[1] > 0;
                    auto pos = v.skin(bones).p;
                    auto q = Folio::invert(item.frame, pos - item.frame.offset);
                    double edge = std::max({std::abs(q.x) - .00465, std::abs(q.y) - item.width * .5,
                                            std::abs(q.z) - item.height * .5});
                    assert(edge > 0.);
                    closest = std::min(closest, edge);
                    if (v.joints[0] > wrist(side))
                    {
                        auto digit = (v.joints[0] - wrist(side) - 1) / 3;
                        if (edge < .001)
                            assert(digit ? q.x > 0. : q.x < 0.);
                        auto& pad = gap.at(digit + side * 5);
                        pad = std::min(pad, edge);
                    }
                }
                furthest = std::max(furthest, *std::max_element(gap.begin(), gap.end()));
                ++samples;
            }
    std::cout << samples << " grips, all ten pads " << closest * 1000 << ".." << furthest * 1000
              << " mm from the covers\n";
    assert(closest > .00010 && furthest < .00056);
}

int main()
{
    projection();
    roster();
    contact();
}
