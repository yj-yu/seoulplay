// Han River theatre. The landing is on dry ground on the south bank,
// west of the slip roads. Use the same coordinates in each streaming
// tile, for deck elevations and for the light formation over the river.
namespace HanStage
{
inline constexpr Key stage{6, 8}, shore{6, 9};
constexpr Pos origin{3061.92, -4379.13};
constexpr Pos along{-.59579375, .80313748}, out{-.80313748, -.59579375};
constexpr double start = -328., end = 32., level = 13.82;
inline Pos place(double x, double y)
{
    return origin + along * x + out * y;
}
inline Pos place(Pos p)
{
    return place(p.x, p.y);
}
inline Pos local(Pos p)
{
    Pos d = p - origin;
    return {d.x * along.x + d.y * along.y, d.x * out.x + d.y * out.y};
}
inline double ease(double x)
{
    double v = std::clamp(x, 0., 1.);
    return v * v * (3. - 2. * v);
}
inline double spine(double x)
{
    return 36. * (1. - ease((x + 251.) / 149.));
}
inline double rim(double x, int side)
{
    // The spectator space flares out away from the bridge.
    double bow = ease((30. - std::abs(x)) / 19.);
    return side < 0 ? spine(x) - 3. : spine(x) + 3. + 18. * bow;
}
inline double height(double x, double y)
{
    // The entrance follows the bank's measured crossfall, then levels
    // out. The longest ramp climbs 3.82 m in 137 m without any steps.
    return 9.994 + (level - 9.994) * ease((x - start) / 137.) +
           .0116 * (y - 36.) * (1. - ease((x - start) * .25));
}
inline bool support(Pos p, double& h)
{
    const auto q = local(p);
    if (q.x < start || q.x > end || q.y < -3. || q.y > 39.)
        return false;
    if (q.y < rim(q.x, -1) || q.y > rim(q.x, 1))
        return false;
    h = height(q.x, q.y);
    return true;
}
} // namespace HanStage
