#include "shop_mirror.h"
#include <cassert>
#include <iostream>

static std::array<double, 4> project(const Camera& lens, V world)
{
    std::array<double, 4> value{};
    V d = world - lens.eye;
    for (int j = 0; j < 4; ++j)
    {
        auto* m = lens.vp.v + 4 * j;
        value[j] = d.x * m[0] + d.y * m[1] + d.z * m[2] + m[3];
    }
    return value;
}

int pavingChecks()
{
    int checks = 0;
    for (double shift : {0., -11791.1, 18400.047})
        for (double slope : {-.087, 0., .063})
            for (double bank : {-.072, 0., .024})
                for (double yaw : {.0, .73, 1.5, 4.4})
                    for (double size : {.82, 1.79, 3.75})
                    {
                        Camera view;
                        V eye{shift, shift * .68, 9. + size};
                        view.view(eye, {std::cos(yaw), std::sin(yaw), -.13}, 16. / 9., 1.73);
                        auto sample = [&](Pos p, double h) {
                            assert(std::abs(h - 9.) < 2.);
                            return 9. + (p.x - eye.x) * slope + (-p.y - eye.y) * bank;
                        };
                        V plane = ShopMirror::roadPlane(view, 9., sample);
                        double dist = std::sqrt(plane.dot(plane));
                        assert(dist > .25);
                        V n = plane.norm(), expected = V{-slope, -bank, 1.}.norm();
                        assert(std::abs(n.dot(expected) - 1.) < 1.e-9);
                        assert(std::abs(dist - size * n.z) < 1.e-7);
                        auto film = ShopMirror::reflected(view, n, dist);
                        for (double d : {2., 4.5, 11., 26., 52.})
                        {
                            V p = eye + V{std::cos(yaw), std::sin(yaw), 0.} * d;
                            p.z = sample(Pos{p.x, -p.y}, 9.);
                            auto road = project(film, p);
                            auto stripe = project(film, p + n * .01);
                            assert(road[2] + road[3] < .0 && stripe[2] + stripe[3] < .0);
                            for (double height : {.061, .34, 3., 10., 29.})
                            {
                                V point = p + Up * height;
                                V reflected = point - n * (2. * (point - p).dot(n));
                                auto image = project(film, point);
                                auto main = project(view, reflected);
                                assert(image[2] + image[3] > .0);
                                for (int axis : {0, 1, 3})
                                    assert(std::abs(main[axis] - image[axis]) < .00002);
                                ++checks;
                            }
                        }
                    }
    Camera vi;
    vi.view(V{0., 0., 2.}, {.1, 1., 0.}, 1.7, 1.31);
    auto screen = [&](double h) { return ShopMirror::roadPlane(vi, 1., [&](Pos, double) { return h; }); };
    assert(screen(1.).z == 1.);
    assert(screen(-15.).z == .0);
    assert(screen(2.1).z == .0);
    vi.view(V{0., 0., 2.}, {.1, 1., 1.8}, 1.7, 1.31);
    assert(screen(1.).z == .0);
    return checks;
}

int main()
{
    int checks = 0;
    for (double shift : {.0, 17723.625, -13333.03125})
    {
        V center{shift, shift * .33, 5.014};
        for (double yaw : {.0, .56, 1.37, 3.83, 4.79})
        {
            V n{std::sin(yaw), std::cos(yaw), 0.};
            V t{n.y, -n.x, 0.};
            Block::Display pane{center, n, 4.31f, 1};
            for (double distance : {.136, 1.28, 3.49, 9.21})
                for (double along : {-.74, .0, .68})
                {
                    Camera view;
                    V eye = center + n * distance + t * (along * distance) + Up * .176;
                    view.view(eye, center - eye, 16. / 9., 1.73);
                    assert(ShopMirror::score(view, pane) > .0);
                    const auto reflected = ShopMirror::reflected(view, n, distance);
                    V mirror = eye - n * (2. * distance);
                    assert((reflected.eye - mirror).dot(reflected.eye - mirror) < 1.e-12);
                    assert(ShopMirror::score(reflected, pane) == 0.);
                    for (double x : {-3.92, .0, 4.27})
                        for (double height : {-1.49, .1, 1.24})
                        {
                            V glass = center + t * x + Up * height;
                            auto a = project(view, glass);
                            auto b = project(reflected, glass);
                            // Same screen ray. The glazing itself must fail
                            // the near plane test even in the outer districts.
                            for (int axis : {0, 1, 3})
                                assert(std::abs(a[axis] - b[axis]) < .00001);
                            assert(b[2] + b[3] < -.01);
                            auto back = project(reflected, glass - n * .004);
                            auto front = project(reflected, glass + n * .044);
                            assert(back[2] + back[3] < 0.);
                            assert(front[2] + front[3] > 0.);
                            ++checks;
                        }
                    for (double depth : {.083, 1.32, 5.84, 16.14})
                    {
                        V p = center + t * 2.4 + n * depth + Up * .64;
                        auto a = project(view, p - n * (2. * depth));
                        auto b = project(reflected, p);
                        for (int axis : {0, 1, 3})
                            assert(std::abs(a[axis] - b[axis]) < .00001);
                        ++checks;
                    }
                }
        }
    }
    std::cout << pavingChecks() << " wet-road projection checks passed.\n";
    std::cout << checks << " pane and virtual-image projection checks passed.\n";
}
