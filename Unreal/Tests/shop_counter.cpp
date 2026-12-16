#include "CastSections.h"
#include "ShopCounter.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>

namespace Staff = SeoulCast::Retail;
using AfterRain::Pos;

static double dot(Pos a, Pos b)
{
    return a.x * b.x + a.y * b.y;
}
static void optics()
{
    unsigned checks = 0;
    for (float east : {0.f, 22620.f, -17982.f})
        for (double yaw : {0., .61, 1.22, 2.44, 3.84, 5.12})
        {
            Metro::Tile tile;
            tile.east = east;
            tile.south = -.71f * east;
            auto n = AfterRain::forward(yaw);
            const Pos along{-n.y, n.x};
            const Pos center{124., -201.};
            auto pt = [&](double x) {
                auto p = center + along * x;
                return Metro::Point{float(p.x), float(-p.y), 43.18f};
            };
            Metro::Mesh windows, trim;
            Metro::Shopfront::append(windows, trim, pt(-4.24), pt(4.24), .92f, 1, 27);
            auto shops = Staff::remember(tile, windows);
            assert(shops.size() == 1);
            auto w = shops.front();
            assert(w.room == 1 && w.finish == ((27 * 67 + 83) & 255));
            assert(std::abs(w.height - 41.59) < .00001);
            assert((w.normal - n).length() < .00001 && (w.axis() - along).length() < .00001);
            assert((w.center - Pos{tile.east + center.x, center.y - tile.south}).length() < .0001);
            Staff::Blocks blocks;
            blocks[{0, 0}] = shops;
            for (double out : {.16, .91, 2.17, 7.62, 15.6})
                for (double offset : {-2.43, 0., 2.67})
                    for (double rise : {-.67, .057, 1.65})
                    {
                        auto eye = w.center + w.normal * out + w.axis() * offset;
                        double height = w.height + rise;
                        const auto face = Staff::choose(blocks, eye, height, w.normal * (-1.), 0., true);
                        assert(face.weight > 0. && face.weight <= 1.);
                        assert(std::abs(dot(face.floor - w.center, w.normal) + Staff::Depth) < 1.e-9);
                        assert(std::abs(dot(face.floor - w.center, w.axis()) - face.offset) < 1.e-9);
                        const auto film = face.film;
                        // Project a point in the employee volume onto the capture.
                        // Independently intersect the ray with the shop glass and
                        // compare to the pane shader in top-origin texture space.
                        for (double side : {-.31, .0, .275})
                            for (double z : {.063, 1.51, 1.93})
                                for (double deep : {-.29, .0, .17})
                                {
                                    const auto ray = face.floor + w.axis() * side - w.normal * deep - eye;
                                    double x = dot(ray, w.axis());
                                    double y = z - 1.59 - rise;
                                    double d = -dot(ray, w.normal);
                                    const double u = .5 + .5 * (x * film.sx / d + film.dx);
                                    const double v = .5 - .5 * (y * film.sy / d + film.dy);
                                    double paneX = offset + x * out / d, paneY = rise + 1.59 + y * out / d;
                                    double sx = (paneX - offset) / out, sy = (paneY - 1.59 - rise) / out;
                                    assert(std::abs(u - (.5 + (paneX + sx * 3.756 - face.offset) / 1.72)) <
                                           1.e-8);
                                    assert(std::abs(v - (.5 - (paneY + sy * 3.756 - 1.05) / 2.28)) < 1.e-8);
                                    ++checks;
                                }
                        assert(!Staff::choose(blocks, eye, height, w.normal, 0., false).weight);
                    }
            auto vp = [&](double distance, bool late) {
                return Staff::choose(blocks, w.center + w.normal * distance, w.height, w.normal * (-1.), 0.,
                                     late);
            };
            assert(!vp(-1., false).weight && !vp(.04, false).weight && !vp(18., false).weight);
            blocks.begin()->second.front().room = 0;
            assert(!vp(3., true).weight && vp(3., false).weight == 1.);
            blocks.clear();
            assert(!vp(3., false).weight);
        }
    std::cout << checks << " pane and camera projections agree.\n";
}

static std::vector<uint8_t> readFile(std::string name)
{
    std::ifstream input("Content/Seoul/Cast/" + name + ".bin", std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}

static void work()
{
    using namespace SeoulCast;
    Library lib;
    assert(lib.heads.load(readFile("Heads"), readFile("Hair")));
    assert(lib.heads.head.muscles.load(readFile("Expressions")));
    assert(lib.clothes.load(readFile("Wardrobe")));
    assert(lib.gear.load(readFile("Equipment")));
    unsigned printed = 0, quiet = 0, pinches = 0;
    for (unsigned room = 0; room < std::size(Staff::counters); ++room)
    {
        auto job = Staff::Shift::sample(room, 133 + room * 3, 2.8, .17, 5.);
        const auto& station = Staff::counters[room];
        const Look look{job.person, job.style, station.fabric, station.kit, false, 0, true};
        auto poses = pose(job.motion);
        Scene::Mesh employee;
        employee.build(lib, look, true);
        const auto& solid = employee.panels[unsigned(Scene::Layer::Solid)];
        assert(!solid.reading && !solid.carrying && !solid.holding);
        std::vector<Staff::Leaf> book;
        Staff::covers(room, job, [&](Staff::Leaf leaf) { book.push_back(leaf); });
        if (!job.item.width)
        {
            ++quiet;
            assert(book.empty());
            continue;
        }
        ++printed;
        assert(book.size() == 24);
        for (size_t j = 0; j < book.size(); j += 4)
        {
            auto a = book[j].p, b = book[j + 1].p, c = book[j + 2].p;
            auto dir = (b - a).cross(c - a).unit();
            assert(Scene::dot(dir, book[j].normal) > .999f);
        }
        for (const auto& v : book)
        {
            float u = v.u * 512 - (room % 2) * 256, vv = v.v * 3072 - (room / 2) * 384;
            assert(u > 8 && u < 248 && vv > 8 && vv < 376);
            assert(std::abs(Scene::dot(v.normal, v.tangent)) < .0001);
        }
        assert(std::abs(Scene::dot(book[0].p - book[4].p, book[0].normal) - .0093f) < .00001f);
        // The ordinary street pose cannot substitute for the holding hand.
        assert(job.hands.palm[0].pinch && job.hands.palm[1].pinch);
        for (unsigned id = 0; id < Scene::Count; ++id)
        {
            auto& panel = employee.panels[id];
            if (!panel.handRig || panel.vertices.empty())
                continue;
            auto run = [&](const Acting::Hands* working) {
                std::vector<Point> points;
                panel.animate(
                    Scene::Layer(id), lib.heads.head, poses, job.face, .17f,
                    [&](size_t i, const Scene::Sample& v) {
                        assert(points.size() == i);
                        assert(std::isfinite(v.p.x + v.p.y + v.p.z));
                        points.push_back(v.p);
                    },
                    {}, working);
                return points;
            };
            const auto free = run(nullptr), held = run(&job.hands);
            unsigned moved = 0;
            assert(free.size() == held.size());
            for (size_t i = 0; i < free.size(); ++i)
            {
                const auto delta = held[i] - free[i];
                moved += Scene::dot(delta, delta) > .00001f;
            }
            if (moved > 40)
                ++pinches;
        }
    }
    assert(printed == 13 && quiet == 3 && pinches >= printed);
    std::cout << "Verified 16 uniformed employees, " << printed
              << " fitted folios, moving fingers, atlas cells and face winding.\n";
}
int main()
{
    optics();
    work();
}
