#pragma once
#include "gl.h"

// A periodic volume for the cloud deck. The first channel is a low
// frequency weather field, the second a cellular field with rounded
// lobes. The same small brick is sampled at several scales in the sky pass.
struct CloudVolume
{
    static constexpr int Edge = 64;
    using Voxel = std::array<uint8_t, 2>;
    static std::vector<Voxel> make()
    {
        constexpr int spacing = 8, cells = Edge / spacing;
        struct Feature
        {
            float x, y, z;
        };
        std::array<Feature, cells * cells * cells> seeds{};
        std::vector<float> values(Edge * Edge * Edge);
        uint32_t state = 0x32ce17bfU;
        auto random = [&]() {
            state = 1664525U * state + 1013904223U;
            return float(state >> 8) * (1.f / 16777216.f);
        };
        for (auto& p : seeds)
            p = {.08f + .84f * random(), .08f + .84f * random(), .08f + .84f * random()};
        for (auto& v : values)
            v = random();
        auto index = [](int x, int y, int z, int size) {
            const auto mask = unsigned(size - 1);
            return (x & mask) + size * ((y & mask) + size * (z & mask));
        };
        auto value = [&](int x, int y, int z, int size) {
            int step = Edge / size, i = x / step, j = y / step, k = z / step;
            auto weight = [&](int v) {
                float f = (v % step + .5f) / step;
                return f * f * (3.f - 2.f * f);
            };
            float a = weight(x), b = weight(y), c = weight(z);
            auto row = [&](int r, int s) {
                auto l = index(i, r, s, size), h = index(i + 1, r, s, size);
                return values[l] + (values[h] - values[l]) * a;
            };
            auto plane = [&](int s) { return row(j, s) * (1 - b) + row(j + 1, s) * b; };
            return plane(k) * (1 - c) + plane(k + 1) * c;
        };
        auto byte = [](float v) { return uint8_t(255.f * std::clamp(v, 0.f, 1.f) + .5f); };
        std::vector<Voxel> brick(Edge * Edge * Edge);
        for (int z = 0; z < Edge; ++z)
            for (int y = 0; y < Edge; ++y)
                for (int x = 0; x < Edge; ++x)
                {
                    int i = x / spacing, j = y / spacing, k = z / spacing;
                    float dx = (x + .5f) / spacing, dy = (y + .5f) / spacing, dz = (z + .5f) / spacing;
                    float near2 = 2.f;
                    for (int w = k - 1; w <= k + 1; ++w)
                        for (int v = j - 1; v <= j + 1; ++v)
                            for (int u = i - 1; u <= i + 1; ++u)
                            {
                                const auto& s = seeds[index(u, v, w, cells)];
                                float fx = dx - (u + s.x), fy = dy - (v + s.y), fz = dz - (w + s.z);
                                near2 = std::min(near2, fx * fx + fy * fy + fz * fz);
                            }
                    float field = .53f * value(x, y, z, 4) + .27f * value(x, y, z, 8) +
                                  .14f * value(x, y, z, 16) + .06f * value(x, y, z, 32);
                    brick[index(x, y, z, Edge)] = {byte(field), byte(1.f - std::sqrt(near2))};
                }
        return brick;
    }
    static GLuint upload(int unit)
    {
        auto brick = make();
        ActiveTexture(GL_TEXTURE0 + unit);
        GLuint name;
        glGenTextures(1, &name);
        glBindTexture(GL_TEXTURE_3D, name);
        TexImage3D(GL_TEXTURE_3D, 0, GL_RG8, Edge, Edge, Edge, 0, GL_RG, GL_UNSIGNED_BYTE, brick.data());
        for (auto axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R})
            glTexParameteri(GL_TEXTURE_3D, axis, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return name;
    }
};
