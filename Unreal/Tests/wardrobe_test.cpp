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
            measureSoles(i, outfit);
        }
        else
            assert(materials[4] && materials[5]);
    }
    std::cout << "Verified " << Outfits << " skins, " << Sections - Outfits
              << " fitted kits, seated soles, step contact, weighted joints and corrupt art rejection.\n";
}
