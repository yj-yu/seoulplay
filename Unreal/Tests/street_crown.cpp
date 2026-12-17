// Test the unrestricted tree shapes independently of the atlas bake.
#include "StreetCrown.h"
#include <cassert>
#include <iostream>

using namespace Metro;
using namespace Arbor;

// Compare coordinates, not padding bytes or one platform's math library.
static bool equal(const Vertex& a, const Vertex& b)
{
    return a.p.x == b.p.x && a.p.z == b.p.z && a.p.h == b.p.h && a.u == b.u && a.v == b.v && a.rgb == b.rgb;
}

int main()
{
    using Tip = Crown::Tip;
    size_t count = 0, leaves = 0, triangles = 0;
    for (int species = 0; species < 4; ++species)
        for (bool avenue : {true, false})
            for (int i = 0; i < 104; ++i)
            {
                Tree tree{{472, 352, 95},
                          (avenue ? 6.5f : 8.f) + i % 17 * (avenue ? .28125f : .4375f),
                          float(i) * .074f,
                          .25f * species,
                          avenue};
                Mesh crown;
                Crown(tree, crown).grow();
                int arms = avenue ? StreetArms : ParkArms;
                std::array<int, StreetArms + 1> bases{};
                assert(crown.indices.size() % 3 == 0);
                assert(crown.indices.size() / 3 < 36500 && crown.indices.size() / 3 > 14800);
                if (i == 0)
                {
                    Mesh copy;
                    Crown(tree, copy).grow();
                    assert(std::equal(crown.vertices.begin(), crown.vertices.end(), copy.vertices.begin(),
                                      copy.vertices.end(), equal));
                    assert(crown.indices == copy.indices);
                }
                size_t tips = 0, joints = 0;
                for (size_t j = 0; j < crown.vertices.size(); ++j)
                {
                    const auto& v = crown.vertices[j];
                    float radius = std::hypot(v.p.x - tree.foot.x, v.p.z - tree.foot.z);
                    float above = v.p.h - tree.foot.h;
                    assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
                    assert(radius < tree.height * .52f);
                    assert(above > 2.5f && above < tree.height * 1.05f);
                    assert(v.v >= 0 && v.v <= 1);
                    auto flex = v.rgb >> 24;
                    if (v.u >= Crown::lamina)
                    {
                        // A shoot can emerge 41% along a lateral. Its first
                        // bud already has more than a third of full flex.
                        assert(v.u <= 5.f && flex > 255 / 3);
                        if (v.v >= .79f)
                            assert(flex == 255);
                        if (v.v == 0)
                            ++tips;
                    }
                    else
                    {
                        assert(v.u == Crown::grain);
                        if (flex == 0 && v.v == 0)
                        {
                            int seen = 0;
                            for (int a = 0; a <= arms; a++)
                            {
                                auto anchor = a == arms ? tree.spine(tree.height * .62f) : tree.fork(a).end;
                                auto d = Tip::from(anchor) - Tip::from(v.p);
                                if (std::sqrt(d.x * d.x + d.z * d.z + d.h * d.h) < tree.height * .0033f)
                                {
                                    bases[a]++;
                                    ++seen;
                                }
                            }
                            assert(seen == 1);
                            ++joints;
                        }
                    }
                }
                for (int j = 0; j <= arms; j++)
                    assert(bases[j] == 3 * Crown::leaders * (j == arms ? 2 : 1));
                assert(joints == size_t((arms + 2) * Crown::leaders * 3));
                assert(tips > 2800);
                for (size_t k = 0; k < crown.indices.size(); k += 3)
                {
                    auto pt = [&](int j) { return Tip::from(crown.vertices.at(crown.indices[k + j]).p); };
                    auto n = (pt(1) - pt(0)).cross(pt(2) - pt(0));
                    assert(n.x * n.x + n.z * n.z + n.h * n.h > 1e-12f);
                }
                ++count;
                leaves += tips;
                triangles += crown.indices.size() / 3;
            }
    std::cout << count << " crowns, " << leaves << " folded leaves, " << triangles
              << " triangles. Fork attachment, shape, bend weights and regeneration OK\n";
}
