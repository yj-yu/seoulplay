#pragma once
#include "shelter.h"
inline void pavilion(Tile& tile, Mesh& signs)
{
    if (tileOf(Shelter::door) != tile.key)
        return;
    auto& m = tile.meshes[Solid];
    float x = float(Shelter::door.x - tile.east), z = float(-Shelter::door.y - tile.south);
    float h = tile.sample(x, z);
    auto at = [&](float u, float v, float y) { return Point{x + u, z - v, h + y}; };
    auto box = [&](float l, float r, float a, float b, float low, float high, uint32_t shade,
                   bool solid = false, bool lit = false) {
        Point floor[] = {at(l, a, low), at(r, a, low), at(r, b, low), at(l, b, low)};
        Point top[] = {at(l, a, high), at(r, a, high), at(r, b, high), at(l, b, high)};
        float phase = lit ? -8.f : 0.f;
        for (int i = 0; i < 4; ++i)
        {
            int j = (i + 1) % 4;
            m.quad(floor[i], floor[j], top[j], top[i], shade, 1, 1, phase);
        }
        m.quad(top[0], top[1], top[2], top[3], shade, 1, 1, phase);
        m.quad(floor[3], floor[2], floor[1], floor[0], shade, 1, 1, phase);
        if (solid)
        {
            Parcel p{};
            p.x0 = x + l;
            p.x1 = x + r;
            p.z0 = z - b;
            p.z1 = z - a;
            p.ring.assign(floor, floor + 4);
            tile.buildings.push_back(std::move(p));
        }
    };
    const uint32_t steel = 0x203843, oak = 0xbb8152, tileWhite = 0xe7dfcc;
    // Recessed timber lobby and two waiting benches. Leave both paths to the desk clear.
    box(-5, 5, 5.8, 6, -1, 3.6, steel, true);
    for (int sign : {-1, 1})
    {
        float edge = sign * 4.9f;
        box(edge - .1f, edge + .1f, 0, 5.8, -1, 3.6, steel, true);
        float wall = sign * 3.25f;
        box(wall - 1.55f, wall + 1.55f, 0, .24f, -1, 3.6, 0x296266, true);
        for (int k = 0; k < 10; k++)
        {
            float u = sign * (1.82f + .315f * k);
            box(u - .057f, u + .057f, -.11f, 0, .1f, 3.45f, oak);
        }
        box(wall - 1.53f, wall + 1.53f, -.15f, -.1f, 2.35f, 2.42f, 0xffcc91, false, true);
        box(wall - .95f, wall + .95f, 3.3f, 3.85f, -.6f, .5f, oak, true);
        box(wall - .95f, wall + .95f, 3.83f, 3.92f, .5f, .99f, oak);
        box(wall - .95f, wall + .95f, 3.26f, 3.87f, .47f, .55f, 0x549fa0);
        for (int i = 0; i < 6; ++i)
        {
            float u = sign * (1.7f + .51f * i);
            box(u - .22f, u + .22f, 5.52f, 5.8f, .15f, 2.42f, i % 2 ? 0x85a3a3 : tileWhite);
            box(u - .11f, u + .11f, 5.48f, 5.52f, 1.25f, 1.29f, steel);
        }
    }
    box(-5.55f, 5.55f, -1.35f, 6.4f, 3.52f, 3.84f, steel);
    box(-5.55f, 5.55f, -1.38f, 6.4f, 3.84f, 3.96f, tileWhite);
    box(-5.4f, 5.4f, -1.39f, -1.35f, 3.61f, 3.68f, 0xffdd99, false, true);
    for (int j = 0; j < 4; ++j)
        box(-4.65f, 4.65f, j * 1.5f, j * 1.5f + .1f, 3.46f, 3.53f, 0xffe4bb, false, true);
    box(-1.38f, 1.38f, 4.7f, 5.5f, -.5f, 1.02f, steel, true);
    box(-1.4f, 1.4f, 4.66f, 5.55f, 1.02f, 1.1f, oak);
    box(-.38f, .38f, 4.7f, 5.23f, 1.1f, 1.16f, tileWhite);
    box(-.012f, .012f, 4.7f, 5.23f, 1.16f, 1.17f, steel);
    // Ruled pages, cover, pen and an under-cabinet reading light.
    box(-.4f, .4f, 4.68f, 5.25f, 1.1f, 1.115f, 0x8e3726);
    for (int i = 0; i < 7; ++i)
    {
        float v = 4.76f + i * .061f;
        box(-.32f, -.06f, v, v + .009f, 1.16f, 1.163f, steel);
        box(.06f, .30f - .04f * (i % 3), v, v + .009f, 1.16f, 1.163f, 0x326283);
    }
    box(.45f, .48f, 4.79f, 5.09f, 1.1f, 1.13f, 0x2e4955);
    box(-1.51f, 1.51f, 5.76f, 5.8f, 1.13f, 2.55f, 0x568488);
    box(-1.53f, 1.53f, 5.37f, 5.8f, 2.5f, 2.62f, oak);
    box(-1.43f, 1.43f, 5.4f, 5.51f, 2.46f, 2.51f, 0xffe8be, false, true);
    for (int i = 0; i < 4; ++i)
    {
        float u = -.98f + i * .64f;
        box(u - .23f, u + .23f, 5.74f, 5.76f, 1.4f, 2.11f, i == 2 ? 0xebba69 : tileWhite);
        box(u - .17f, u + .17f, 5.73f, 5.74f, 1.97f, 2.f, steel);
        for (int k = 0; k < 5; ++k)
            box(u - .17f, u + .14f, 5.73f, 5.74f, 1.55f + .07f * k, 1.56f + .07f * k, 0x536071);
    }
    box(-1.84f, 1.84f, -.3f, .23f, 2.55f, 3.51f, steel);
    float row = 15.f / 32;
    auto id = signs.add(at(-1.8f, -.32f, 2.58f), 0xffffff, .002f, row + .0305f);
    signs.add(at(1.8f, -.32f, 2.58f), 0xffffff, .998f, row + .0305f);
    signs.add(at(1.8f, -.32f, 3.48f), 0xffffff, .998f, row + .0005f);
    signs.add(at(-1.8f, -.32f, 3.48f), 0xffffff, .002f, row + .0005f);
    signs.tri(id, id + 1, id + 2);
    signs.tri(id, id + 2, id + 3);
}
