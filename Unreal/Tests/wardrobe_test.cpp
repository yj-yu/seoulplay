// Read the production skins. Test the GPU's CPU reference and the shared gait.
#include "CastHands.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>

using namespace SeoulCast;
static float length(Point a)
{
    return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}
static void fingerChains(const Wardrobe& art)
{
    for (bool slim : {false, true})
    {
        const auto& rig = art.hands[slim];
        for (unsigned side : {0u, 1u})
        {
            const auto& h = rig.pivot[side];
            for (unsigned frame = 0; frame <= 12; ++frame)
            {
                double t = frame / 12.;
                auto poseA =
                    Acting::articulate(rig, side, {(side ? 1.29 : -1.29) * t, .17 * t, .4 * t, t}, slim);
                auto poseB =
                    Acting::articulate(rig, side, {(side ? 1.29 : -1.29) * t, .17 * t, .4 * t, t, t}, slim);
                for (unsigned i = 1; i < HandJoints; ++i)
                {
                    const unsigned parent = (i - 1) % 3 ? i - 1 : 0;
                    const auto& bone = poseA[i];
                    // Every rotating link meets its parent, even at full opposition.
                    assert(length(bone.apply(h[i]) - poseA[parent].apply(h[i])) < 1.e-6f);
                    assert(length(bone.axisX.cross(bone.axisY) - bone.axisZ) < 1.e-6f);
                    float change = length(bone.axisZ - poseB[i].axisZ);
                    if (i < 4 || i > 6)
                        assert(change == 0.f);
                    if (frame == 12 && i == 5)
                        assert(change > 1.f);
                }
            }
        }
    }
}

// Each side of the neckline needs a rolled lip and an inward return.
// The two shirt blocks must also keep both silk charts clear of the
// undyed placket at street and conversation detail.
static void checkNeckwear(unsigned cut, const Outfit& outfit)
{
    const bool formal = cut / 2 == 3;
    auto chart = [](const ClothVertex& v) {
        if (v.type != 0 || v.u < 57344)
            return 0;
        if (v.v > 8192 && v.v < 16384)
            return 1;
        return v.v > 24576 && v.v < 32768 ? 2 : 0;
    };
    for (auto indices : {&outfit.detail, &outfit.street})
    {
        float back = 0, front = 0;
        int rolled = 0, inside = 0;
        constexpr int Height = 146, Width = 5;
        float cover[2][Width][Height]{};
        for (size_t i = 0; i < indices->size(); i += 3)
        {
            auto& v = outfit.vertices[(*indices)[i]];
            int island = chart(v);
            Point p[3];
            for (int j = 0; j < 3; ++j)
            {
                auto& w = outfit.vertices[(*indices)[i + j]];
                auto pos = w.position();
                p[j] = pos * 1000.f;
                assert(chart(w) == island);
                if (w.type == 3)
                {
                    assert(w.joints[0] == 1 && w.weights[0] == 255);
                    if (pos.x < -.033f)
                        back = std::max(back, pos.z);
                    if (pos.x > .05f)
                        front = std::max(front, pos.z);
                    if (w.v > 64000)
                    {
                        ++inside;
                        assert(std::abs(pos.y) < .041f);
                    }
                    rolled += w.v > 29000 && w.v < 54000;
                }
                if (island)
                {
                    assert(formal && !w.dye);
                    if (island == 1)
                    {
                        assert(w.u > 57470 && w.u < 59265);
                        assert(w.joints[0] == 1 && w.weights[0] == 255);
                    }
                }
            }
            if (!island)
                continue;
            // Orthographic depth in millimetres. The jacket covers the
            // bottom of the tie, so check the exposed centre of the blade,
            // the pinch immediately below the knot and the knot itself.
            auto a = p[0], b = p[1] - a, c = p[2] - a;
            float area = b.y * c.z - c.y * b.z;
            if (std::abs(area) < 1.e-5f)
                continue;
            int start = std::max(0, int(std::floor(std::min({a.z, p[1].z, p[2].z}))) - 1300);
            int end = std::min(Height, 1 + int(std::max({a.z, p[1].z, p[2].z})) - 1300);
            for (int y = 0; y < Width; ++y)
                for (int z = start; z < end; ++z)
                {
                    float u = 4 * y - 8 - a.y, d = 1300 + z - a.z;
                    float s = (u * c.z - d * c.y) / area;
                    float t = (d * b.y - u * b.z) / area;
                    if (s >= -1.e-5f && t >= -1.e-5f && s + t <= 1.00001f)
                    {
                        auto& depth = cover[island - 1][y][z];
                        depth = std::max(depth, a.x + s * b.x + t * c.x);
                    }
                }
        }
        assert(rolled > 70 && inside > 30);
        assert(front > 1.44f && back > front + .013f);
        if (formal)
            for (int y = 0; y < Width; ++y)
                for (int z = 0; z < Height; ++z)
                {
                    assert(cover[1][y][z] > 70.f);
                    assert(cover[0][y][z] > cover[1][y][z] + 1.f);
                }
    }
}

// Follow actual triangle connectivity. A pair of unjoined straps can
// look right head-on and still end halfway down the wearer's back.
static void checkLoop(const Outfit& piece)
{
    for (auto indices : {&piece.detail, &piece.street})
    {
        std::vector<unsigned> parent(piece.vertices.size());
        for (unsigned i = 0; i < parent.size(); ++i)
            parent[i] = i;
        auto root = [&](unsigned i) {
            while (parent[i] != i)
            {
                parent[i] = parent[parent[i]];
                i = parent[i];
            }
            return i;
        };
        for (size_t i = 0; i < indices->size(); i += 3)
        {
            auto a = root((*indices)[i]);
            parent[root((*indices)[i + 1])] = a;
            parent[root((*indices)[i + 2])] = a;
        }
        std::vector<unsigned> regions(parent.size());
        for (auto i : *indices)
        {
            auto& v = piece.vertices[i];
            // Exclude separate return edges and the printed apron front.
            if (v.type != 4 || v.v >= 43008)
                continue;
            auto& seen = regions[root(i)];
            auto p = v.position();
            if (p.x > .06f && p.z < 1.34f)
                seen |= p.y < 0 ? 1 : 2;
            if (p.z > 1.45f)
                seen |= p.y < 0 ? 4 : 8;
            if (p.x < -.04f && std::abs(p.y) < .016f && p.z > 1.36f)
                seen |= 16;
        }
        assert(std::count(regions.begin(), regions.end(), 31u) == 1);
    }
}

// A foot rolling off the ground used to drive the upper leather through
// the back of the trouser leg. Work in calf space (the same transform is
// applied to both surfaces above this joint). Test the decoded triangles
// in both directions so even a heel touching between vertices is caught.
struct AnklePatch
{
    Point p[3];
    float left, right, front, back, low, high;

    AnklePatch(Point a, Point b, Point c)
        : p{a, b, c}, left(std::min({a.y, b.y, c.y})), right(std::max({a.y, b.y, c.y})),
          front(std::max({a.x, b.x, c.x})), back(std::min({a.x, b.x, c.x})), low(std::min({a.z, b.z, c.z})),
          high(std::max({a.z, b.z, c.z}))
    {
    }

    bool touches(const AnklePatch& b) const
    {
        auto dot = [](Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
        const Point u = p[1] - p[0], v = p[2] - p[0];
        for (int j = 0; j < 3; ++j)
        {
            Point d = b.p[(j + 1) % 3] - b.p[j], t = b.p[j] - p[0];
            auto h = d.cross(v);
            float det = dot(u, h);
            if (std::abs(det) < 1.e-12f)
                continue;
            float x = dot(t, h) / det;
            if (x < 0.f || x > 1.f)
                continue;
            auto q = t.cross(u);
            float y = dot(d, q) / det;
            if (y < 0.f || x + y > 1.f)
                continue;
            float distance = dot(v, q) / det;
            if (distance >= 0.f && distance <= 1.f)
                return true;
        }
        return false;
    }
};

static void checkHems(const Outfit& garment)
{
    for (auto angles : {std::pair{0., 0.}, std::pair{-.47, -.1}, std::pair{.48, .1}, std::pair{.875, 0.},
                        std::pair{1.02, -.2}})
    {
        Palette bones{};
        for (int j : {4, 9})
            bones[j] = turn(pivots[j], angles.first, 0., angles.second);
        for (const auto* indices : {&garment.detail, &garment.street})
        {
            std::vector<AnklePatch> boots, trousers;
            auto& v = garment.vertices;
            for (size_t i = 0; i < indices->size(); i += 3)
            {
                auto& a = v[(*indices)[i]];
                if (a.position().z > .34f || a.type > 1)
                    continue;
                (a.type == 1 ? boots : trousers)
                    .emplace_back(a.skin(bones).p, v[(*indices)[i + 1]].skin(bones).p,
                                  v[(*indices)[i + 2]].skin(bones).p);
            }
            assert(!boots.empty() && !trousers.empty());
            std::sort(boots.begin(), boots.end(), [](auto& a, auto& b) { return a.high > b.high; });
            for (auto& cloth : trousers)
                for (const auto& boot : boots)
                {
                    if (boot.high < cloth.low)
                        break;
                    if (boot.low > cloth.high || boot.right < cloth.left || boot.left > cloth.right ||
                        boot.back > cloth.front || boot.front < cloth.back)
                        continue;
                    assert(!boot.touches(cloth) && !cloth.touches(boot));
                }
        }
    }
}

static void measureSoles(unsigned id, const Outfit& outfit)
{
    // Exercise an entire stride in both directions at extremes of actor height.
    for (int mode = 0; mode < 6; ++mode)
    {
        double scale = mode % 2 ? .93 : 1.05;
        double speed = mode < 2 ? 1.32 : mode < 4 ? 2.42 : 6.6;
        double radians = mode < 2 ? 5.14 : 2.85;
        double previous = 0.;
        for (int i = -15; i <= 45; ++i)
        {
            const double phase = i * 6.283185307179586 / 60.;
            auto m = Motion::sample(phase, 1., speed, radians, scale, i / 60., id);
            auto bones = pose(m);
            assert(std::isfinite(m.height) && m.height > -.15 && m.height < .08);
            for (int side = 0; side < 2; ++side)
            {
                const auto& leg = m.leg[side];
                int j = 4 + side * 5;
                auto a = bones[j].apply(pivots[j]);
                assert(std::abs(a.z - leg.ankle) < .000002);
                assert(std::abs(a.x - leg.reach) < .000002);
                assert(std::abs(a.y - pivots[j].y) < .000002);
                // A planted ankle should not slide along the road.
                if (side == 0 && i >= 0 && i <= 14)
                {
                    double world = a.x * scale + phase / radians;
                    if (i > 0)
                        assert(std::abs(world - previous) < .000003);
                    previous = world;
                }
            }
            double floor[2] = {1.e6, 1.e6};
            for (const auto& v : outfit.vertices)
                if (v.type == 1)
                {
                    int side = v.p[1] > 0;
                    floor[side] = std::min(floor[side], double(v.skin(bones).p.z));
                }
            for (int j = 0; j < 2; ++j)
                assert(std::abs(floor[j] - m.leg[j].clearance) < .006);
        }
    }
    for (double seat : {.525, .565})
    {
        double size = .93;
        auto m = Motion::sample(1., 0., 0., 5.14, size, 1., id, seat);
        auto bones = pose(m);
        for (int j : {4, 9})
        {
            auto ankle = bones[j].apply(pivots[j]);
            assert(std::abs(ankle.z - .946 + seat / size - .118) < .000002);
        }
    }
}

int main()
{
    std::ifstream file("Content/Seoul/Cast/Wardrobe.bin", std::ios::binary);
    assert(file.good());
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(file), {});
    Wardrobe clothing;
    assert(clothing.load(bytes));
    fingerChains(clothing);
    auto savedBone = bytes.back();
    bytes.back() = 0xff;
    assert(!clothing.load(bytes));
    bytes.back() = savedBone;
    for (auto end : {size_t(0), size_t(23), bytes.size() / 2, bytes.size() - 1})
        assert(!clothing.load(std::span(bytes).first(end)));
    for (int field : {0, 4, 8, 12, 16, 20, 24 + 16, 24 + 20, 24 + 24, 24 + 27})
    {
        uint8_t saved = bytes[field];
        bytes[field] ^= 0xff;
        assert(!clothing.load(bytes));
        bytes[field] = saved;
    }
    bytes.push_back(0);
    assert(!clothing.load(bytes));
    std::array<unsigned, Outfits> worn{};
    for (unsigned person = 9; person <= Last; ++person)
        for (int choice = -1; choice < 5; ++choice)
        {
            auto id = outfitFor(person, choice);
            assert(id < Outfits);
            ++worn[id];
            assert((id >= Tailored) == (trouserColor(person) != 0));
            unsigned extra = section(id, serviceFor(person));
            assert(extra < Sections);
            if (person >= Player && person < Client)
                assert(id / 2 == unsigned(std::clamp(choice, 0, 3)));
        }
    assert(std::find(worn.begin(), worn.end(), 0u) == worn.end());
    assert(serviceFor(Shelter) == Kit::Pass && serviceFor(12) == Kit::Camera);
    Palette neutral{};
    for (unsigned i = 0; i < Sections; ++i)
    {
        auto& outfit = clothing.sets[i];
        std::array<int, 9> materials{};
        int mixed = 0, recessed = 0;
        for (const auto& v : outfit.vertices)
        {
            auto rest = v.skin(neutral);
            assert(length(rest.p - v.position()) < .000001f);
            assert(std::abs(length(rest.normal) - 1.f) < .0001f);
            assert(rest.p.z >= -.019f && rest.p.z < 1.56f);
            assert(rest.ambient >= .25f && rest.ambient <= 1.f);
            recessed += rest.ambient < .75f;
            ++materials[v.type];
            mixed += v.weights[1] > 0;
        }
        assert(outfit.street.size() < outfit.detail.size());
        if (i < Outfits)
        {
            checkNeckwear(i, outfit);
            assert(mixed > 800 && recessed > 150);
            for (int k : {0, 1, 2, 3, 8})
                assert(materials[k] > 0);
            if (i >= Tailored)
            {
                assert(materials[7] > 25);
                for (auto indices : {&outfit.detail, &outfit.street})
                {
                    // Maker marks occupy four non-overlapping strips in
                    // the atlas, next to the six dyeable swatches.
                    const unsigned row = (i - Tailored) / 2;
                    int badge = 0, cuffs[2]{}, fastener = 0;
                    const ClothVertex* left = nullptr;
                    const ClothVertex* right = nullptr;
                    for (uint16_t j : *indices)
                    {
                        const auto& v = outfit.vertices[j];
                        if (v.type == 7 && v.u >= 49152 && v.u < 57344 && v.v >= 57344)
                        {
                            assert((v.v - 57344u) / 2048 == row);
                            assert(!v.dye && v.position().x > .05f);
                            if (!left || left->u > v.u)
                                left = &v;
                            if (!right || right->u < v.u)
                                right = &v;
                            ++badge;
                        }
                        auto p = v.position();
                        if (v.type == 5 && p.z > 1.448f && std::abs(p.y) < .017f && p.x > .056f)
                        {
                            assert(v.weights[0] == 255 && v.joints[0] == 1);
                            ++fastener;
                        }
                        if (v.type == 0 && v.dye && v.position().z < .92f && v.position().z > .85f)
                        {
                            if (v.joints[0] == 6)
                                ++cuffs[0];
                            if (v.joints[0] == 11)
                                ++cuffs[1];
                        }
                    }
                    assert(badge >= 60 && cuffs[0] > 40 && cuffs[1] > 40);
                    // The camera looks down -X. Positive Y is the wearer's
                    // right, so Korean text must increase towards -Y.
                    assert(left && right && left->position().y > right->position().y + .02f);
                    if (row == 1 || row == 2)
                        assert(fastener > 50);
                }
            }
            checkHems(outfit);
            measureSoles(i, outfit);
        }
        else
        {
            assert(materials[4] && materials[5]);
            if (i / Outfits <= unsigned(Kit::Apron))
                checkLoop(outfit);
        }
    }
    std::cout << "Verified " << Outfits << " skins, " << Sections - Outfits
              << " fitted kits, seated soles, step contact, weighted joints and corrupt art rejection.\n";
}
