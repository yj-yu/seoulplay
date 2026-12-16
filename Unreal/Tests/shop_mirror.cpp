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
    std::cout << checks << " pane and virtual-image projection checks passed.\n";
}
