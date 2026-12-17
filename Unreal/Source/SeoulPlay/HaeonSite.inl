// Included inside Metro after the footprint reader's types. Frame measured
// at the midpoint of the south-west edge of the original ten-storey block.
// +x to the right of the door, +y into the building, z above the upper floor.
namespace Haeon
{
inline constexpr Key block{8, 14};
inline constexpr int parcel = 251;
inline constexpr Pos door{4285.9, -7277.9};
inline constexpr Pos right{.358982015769, -.933344476790}, inward{.933344476790, .358982015769};
constexpr float level = 27.794f, eave = 6.02f, drop = .411f, run = 5.48f;
constexpr float width = 5.10f, end = 11.39f, throat = 1.48f;
inline constexpr Pos counter{0, 8.78}, spindle{0, 8.536};
inline constexpr Pos nurse{-3.32, 6.61}, cleaner{3.26, 6.84};

inline Pos place(double x, double y)
{
    return door + right * x + inward * y;
}
inline Pos place(Pos local)
{
    return place(local.x, local.y);
}
inline Pos local(Pos p)
{
    Pos d = p - door;
    return {d.x * right.x + d.y * right.y, d.x * inward.x + d.y * inward.y};
}
inline bool owns(Key key, int id)
{
    return id == parcel && key == block;
}
inline bool room(Pos p)
{
    // Include the threshold under round trips through city coordinates.
    return p.y >= -1.e-7 && p.y <= end + 1.e-7 && std::abs(p.x) <= width + 1.e-7;
}
inline float rise(float y)
{
    return -drop * std::clamp(1.f - y / run, 0.f, 1.f);
}
// The pavement falls across the doorway as well as along it. A shallow
// splayed sill takes up the last 19–30 mm without a step at either foot.
constexpr float apron = .56f, flare = .21f;
inline bool onSill(Pos p)
{
    return p.y >= -apron && p.y < 0. && std::abs(p.x) < throat + flare;
}
inline float sill(float x, float y)
{
    float t = std::clamp(1.f + y / apron, 0.f, 1.f);
    t *= std::clamp((throat + flare - std::abs(x)) / flare, 0.f, 1.f);
    const float paving = -.43501f + .003565f * x + .00923f * y;
    return paving - (paving + drop) * t;
}
inline double floorHeight(Pos p)
{
    return level + (std::abs(p.x) <= throat ? rise(float(p.y)) : 0.f);
}
// Share the same support under a moving sole and the centre of the
// collision capsule. Outside the clinic, use the normal paving lookup.
inline bool support(Pos p, double& h)
{
    const Pos q = local(p);
    if (room(q))
        h = floorHeight(q);
    else if (onSill(q))
        h = level + sill(float(q.x), float(q.y));
    else
        return false;
    return true;
}
} // namespace Haeon
