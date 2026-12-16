#pragma once
#include "Metro.h"

// The final two columns of the city atlas hold the outdoor art and civic displays.
// Inset two texels so a live notice never samples the next outcome.
namespace Civic
{
using Metro::Mesh;
using Metro::Point;
enum Display
{
    Print = 10,
    Notice = 12,
    Name = 14,
    Forecast = 16,
    Diner = 18,
    Audit = 20,
    Station = 22
};
inline void face(Mesh& signs, Point a, Point b, Point c, Point d, Display display, int y, int height)
{
    float top = (y + 2.f) / 4096.f, bottom = (y + height - 2.f) / 4096.f;
    float l = float(display) + .004f, r = float(display) + .996f;
    auto k = signs.add(a, 0xffffff, l, bottom);
    signs.add(b, 0xffffff, r, bottom);
    signs.add(c, 0xffffff, r, top);
    signs.add(d, 0xffffff, l, top);
    signs.tri(k, k + 1, k + 2);
    signs.tri(k, k + 2, k + 3);
}
} // namespace Civic
