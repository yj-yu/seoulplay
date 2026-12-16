#pragma once
#include "gl.h"

// The digital sculpture inside Gangnam's media wall. Model coordinates are
// metres: +X toward the rostrum, +Y toward the near flipper, +Z dorsal.
// Parameters, normals and fin identities survive the trip to the vertex shader.
namespace Rorqual
{
constexpr double Pi = 3.141592653589793;
enum Surface
{
    Hide,
    Fluke,
    Flipper,
    Dorsal,
    Eyelid,
    Iris,
    Callosity,
    Blowhole
};

struct Vertex
{
    float x, y, z, nx, ny, nz, along, angle, part;
};

struct Sculpture
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    template <typename T, size_t N> static T spline(const T (&knots)[N], double span)
    {
        double t = std::clamp(span, 0., 1.) * (N - 1);
        int j = std::min(int(t), int(N) - 2);
        double b = t - j;
        const auto& m = knots[std::max(j - 1, 0)];
        const auto& p = knots[j];
        const auto& q = knots[j + 1];
        const auto& r = knots[std::min(j + 2, int(N) - 1)];
        return p + (q - m + (m * 2. - p * 5. + q * 4. - r + (p * 3. - m - q * 3. + r) * b) * b) * (.5 * b);
    }
    // Match the two sides of a closed ring, including their tangents.
    // Use the vector from the centreline to choose the outward normal;
    // mirrored fins have opposite parameter-space winding.
    template <typename F> void loft(Surface part, int rows, int sides, F sample)
    {
        auto first = uint32_t(vertices.size());
        for (int i = 0; i <= rows; i++)
        {
            double t = double(i) / rows;
            for (int j = 0; j <= sides; j++)
            {
                double a = 2. * Pi * j / sides;
                V p = sample(t, a);
                V tangent = sample(t + .0002, a) - sample(t - .0002, a);
                V ring = sample(t, a + .001) - sample(t, a - .001);
                V hint = p - sample(t, a + Pi);
                V n = ring.cross(tangent);
                if (n.dot(n) < 1.e-24)
                    n = hint;
                if (n.dot(hint) < 0)
                    n = n * (-1.);
                n = n * (1. / std::sqrt(n.dot(n)));
                vertices.push_back({float(p.x), float(p.y), float(p.z), float(n.x), float(n.y), float(n.z),
                                    float(t), float(a), float(part)});
                if (!i || !j)
                    continue;
                uint32_t k = first + uint32_t(i * (sides + 1) + j);
                indices.insert(indices.end(), {k - sides - 2, k - sides - 1, k, k - sides - 2, k, k - 1});
            }
        }
    }

    // Stations from the lips to the narrow caudal peduncle. The head is
    // flattened above the mouth and the keel narrows ahead of the flukes.
    static V body(double t, double angle)
    {
        static constexpr V stations[] = {
            {0., .024, .032},     {.081, .497, .234},   {.389, .756, .411},   {1., .973, .621},
            {1.85, 1.121, .849},  {2.68, 1.214, 1.047}, {3.57, 1.279, 1.115}, {4.38, 1.334, 1.259},
            {5.49, 1.354, 1.373}, {6.43, 1.246, 1.298}, {7.45, 1.052, 1.143}, {8.33, .815, .988},
            {9.02, .594, .828},   {9.84, .425, .684},   {10.53, .296, .537},  {11.42, .181, .413},
            {12.23, .142, .298},  {12.62, .207, .188},  {12.86, .16, .073},   {12.97, .027, .019}};
        auto [s, w, h] = spline(stations, t);
        double d = std::cos(angle), lateral = std::sin(angle);
        double front = 1. - std::clamp((s - 3.74) * 1.15, 0., 1.);
        double belly = std::max(0., -d);
        // Pleats fan out under the throat, then recede into the abdomen.
        double folds = std::min(1., 4. * belly) * std::min(1., s) * std::clamp((7.5 - s) * .51, 0., 1.);
        double pleat = folds * (.012 + .012 * std::cos(48. * angle));
        double seam = d - .061 - .038 * std::sin(s * 1.39);
        double lip = front * std::exp(-seam * seam * 281.);
        double crown = std::exp(-lateral * lateral * 115.) * std::max(0., d) * front;
        const double offset = .105 - .131 * std::sin(s * .49) + .035 * std::sin(s * .987);
        return {6.45 - s, (w * (1. - .071 * lip) + pleat) * lateral,
                offset + d * (h * (1. - .22 * front * std::max(0., d)) + pleat) +
                    crown * .08 * std::min(1., s)};
    }

    void oval(Surface material, V centre, V radius, int rings = 10, int slices = 16)
    {
        loft(material, rings, slices, [=](double t, double a) {
            double b = (std::clamp(t, 0., 1.) - .5) * (Pi - .004);
            double c = std::cos(b);
            return centre + V{radius.x * c * std::cos(a), radius.y * c * std::sin(a), radius.z * std::sin(b)};
        });
    }

    void build()
    {
        vertices.reserve(43000);
        indices.reserve(245000);
        loft(Hide, 152, 160, body);
        for (double side : {-1., 1.})
        {
            // Paired, swept flukes. The notch, white trailing edge and
            // scallops are in the silhouette, even when seen from below.
            loft(Fluke, 60, 30, [=](double t, double a) {
                constexpr V lobe[] = {{.0, 12.821, .173},   {.249, 12.771, .51},  {.672, 12.76, .729},
                                      {1.27, 12.839, .728}, {1.79, 13.049, .611}, {2.263, 13.216, .428},
                                      {2.58, 13.399, .198}, {2.755, 13.591, .018}};
                auto [reach, mid, chord] = spline(lobe, t);
                double rear = std::max(0., -std::cos(a));
                double tooth = .038 * rear * rear * std::sin(96. * t) * std::sin(Pi * t);
                return V{6.45 - mid + std::cos(a) * chord + tooth, reach * side,
                         .086 + .18 * std::sin(4.57 * t) + chord * (std::sin(a) * .192 + .095 * std::cos(a))};
            });
            loft(Flipper, 66, 30, [=](double t, double a) {
                constexpr V rim[] = {{1.042, 4.95, .61},   {1.407, 5.10, .575},  {1.752, 5.37, .492},
                                     {2.229, 5.77, .428},  {2.678, 6.186, .449}, {3.084, 6.714, .471},
                                     {3.455, 7.227, .364}, {3.747, 7.67, .174},  {3.891, 7.936, .012}};
                auto [reach, mid, chord] = spline(rim, t);
                // Bumps on the leading edge reduce stall at high incidence.
                double bumps =
                    std::pow(std::max(0., std::cos(a)), 4.) * .081 * std::sin(64. * t) * std::sin(Pi * t);
                double shift = std::cos(a) * chord + bumps;
                return V{6.45 - mid + shift, (reach + .28 * shift) * side,
                         -.51 - 1.75 * t - .32 * std::sin(t * 4.05) + chord * .249 * std::sin(a) -
                             .207 * shift};
            });
            auto eye = body(.337, side * (Pi * .5 - .061));
            eye.y += side * .033;
            oval(Eyelid, eye, {.151, .041, .096});
            oval(Iris, eye + V{.018, .029 * side, .014}, {.067, .041, .061}, 16, 24);
            // Tubercles on three rows of the rostrum, varying in size.
            for (int row = 0; row < 3; row++)
                for (int j = 0; j < 8; j++)
                {
                    double t = .058 + .027 * j + .007 * std::sin(row * 12. + j * 33.);
                    double phi = .284 + row * .442 + .084 * std::cos(j * 1.74 + row);
                    auto p = body(t, phi * side);
                    double size = .037 + .011 * std::sin(16.41 * j + .2 * row);
                    oval(Callosity, p, {size * 1.65, size * .95, size}, 6, 10);
                }
            oval(Blowhole, body(.344, side * .113), {.175, .049, .035}, 8, 20);
        }
        loft(Dorsal, 36, 22, [](double t, double a) {
            constexpr V ridge[] = {{.665, 9.034, 1.13}, {.913, 8.96, .841},   {1.06, 9.032, .557},
                                   {1.19, 9.135, .34},  {1.378, 9.282, .216}, {1.56, 9.538, .115},
                                   {1.65, 9.726, .007}};
            auto [rise, mid, chord] = spline(ridge, t);
            return V{6.45 - mid + std::cos(a) * chord, .262 * chord * std::sin(a), rise};
        });
    }
};
} // namespace Rorqual
