// Bake the two distant representations from the same branches used at
// walking distance. Orthographic, double sided, four coverage samples.
// Run via Desktop/foliage.py. No renderer, game state or external assets.
#include "StreetCrown.h"
#include <array>
#include <fstream>
#include <stdexcept>

using namespace Metro;
using namespace Arbor;
struct Plate
{
    using Tip = Crown::Tip;
    static constexpr int w = 512, h = 1024, samples = 2, width = w * samples, height = h * samples;
    struct Pixel
    {
        uint8_t r, g, b, a;
    };
    static_assert(sizeof(Pixel) == 4);
    struct Sample
    {
        float depth = -1.e9f;
        Pixel dye{};
    };
    std::vector<Sample> zbuffer;
    float x0 = 1.e4f, x1 = -1.e4f, y0 = 1.e4f, y1 = -1.e4f;
    Plate() : zbuffer(size_t(width) * height) {}

    static float side(Tip a, Tip b, Tip p) { return (b.x - a.x) * (p.h - a.h) - (b.h - a.h) * (p.x - a.x); }
    static Pixel tone(uint32_t c, float light)
    {
        auto component = [&](int shift) {
            return uint8_t(std::min(255.f, ((c >> shift) & 255u) * light + .5f));
        };
        return {component(16), component(8), component(0), 255};
    }
    void expose(const Mesh& mesh, bool skyline)
    {
        for (auto& v : mesh.vertices)
        {
            x0 = std::min(x0, v.p.x);
            y0 = std::min(y0, v.p.h);
            x1 = std::max(x1, v.p.x);
            y1 = std::max(y1, v.p.h);
        }
        float radius = std::max(-x0, x1);
        if (skyline)
        {
            x0 = -radius;
            x1 = radius;
        }
        auto transform = [&](Point p) {
            return Tip{width * (.049f + .902f * (p.x - x0) / (x1 - x0)), p.z,
                       height * (.024f + .957f * (y1 - p.h) / (y1 - y0))};
        };
        for (size_t k = 0; k < mesh.indices.size(); k += 3)
        {
            auto corner = [&](size_t j) -> const Vertex& { return mesh.vertices[mesh.indices[k + j]]; };
            const auto& v = corner(0);
            Tip a = transform(v.p), b = transform(corner(1).p), c = transform(corner(2).p);
            float signedArea = side(a, b, c);
            if (std::abs(signedArea) < .0001f)
                continue;
            auto point = [&](int j) { return Tip::from(corner(j).p); };
            Tip n = (point(1) - point(0)).cross(point(2) - point(0)).unit();
            float lambert = std::abs(.336f * n.x + .188f * n.z + .921f * n.h);
            float ao = std::clamp(.813f + .41f * (1.f - a.h / height) + .078f * a.z, .67f, 1.19f);
            auto dye = tone(v.rgb, ao * (.696f + .39f * lambert));
            int right = int(std::max({a.x, b.x, c.x})), bottom = int(std::max({a.h, b.h, c.h}));
            for (int j = int(std::min({a.h, b.h, c.h})); j <= bottom; ++j)
                for (int i = int(std::min({a.x, b.x, c.x})); i <= right; ++i)
                {
                    Tip p{i + .5f, 0.f, j + .5f};
                    float u = side(b, c, p) / signedArea, v = side(c, a, p) / signedArea, t = 1.f - u - v;
                    if (u < 0 || v < 0 || t < 0)
                        continue;
                    float depth = a.z * u + b.z * v + c.z * t;
                    auto& target = zbuffer.at(j * width + i);
                    if (depth > target.depth)
                        target = {depth, dye};
                }
        }
    }

    void print(Pixel* dest, int stride, int species)
    {
        static constexpr Pixel clear[] = {
            {136, 140, 57, 0}, {92, 117, 43, 0}, {53, 97, 56, 0}, {196, 138, 37, 0}};
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                int red = 0, green = 0, blue = 0, count = 0;
                for (int k = 0; k < samples; k++)
                    for (int j = 0; j < samples; j++)
                    {
                        auto c = zbuffer[(samples * y + k) * width + samples * x + j].dye;
                        if (!c.a)
                            continue;
                        red += c.r;
                        green += c.g;
                        blue += c.b;
                        ++count;
                    }
                Pixel p = clear[species];
                if (count)
                {
                    p = {uint8_t(red / count), uint8_t(green / count), uint8_t(blue / count),
                         uint8_t(255 * count / (samples * samples))};
                }
                dest[y * stride + x] = p;
            }
    }
};

int main(int argc, char** argv)
{
    if (argc != 2)
        return 1;
    constexpr int w = Plate::w * 4, h = Plate::h;
    std::vector<Plate::Pixel> atlas(w * h * 2);
    for (int s = 0; s < 4; ++s)
    {
        Tree tree{{}, 8.13f + s * .613f, 1.065f + s * .755f, s * .25f, true};
        for (bool full : {false, true})
        {
            Plate image;
            Mesh crown, unused;
            Crown model(tree, crown);
            if (full)
            {
                tree.grow(crown, unused);
                model.grow();
            }
            else
            {
                // Two sprays cross at a branch junction. Avoid putting a
                // second trunk into the cutout for every fork of a tree.
                Point start = tree.spine(tree.height * .511f);
                model.bough(start, 1.18f, true, .09f);
                model.bough(start, 2.6f, false, .078f);
            }
            image.expose(crown, full);
            image.print(atlas.data() + s * Plate::w + (full ? w * h : 0), w, s);
        }
    }
    std::ofstream out(argv[1], std::ios::binary);
    out.write(reinterpret_cast<const char*>(atlas.data()), atlas.size() * sizeof(Plate::Pixel));
    if (!out)
        throw std::runtime_error("Could not write the tree atlas");
}
