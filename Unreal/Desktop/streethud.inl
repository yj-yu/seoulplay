// Outdoor walking overlay. Leave the centre and the two sight lines
// at shoulder height free. These fades stay in UI space after tonemapping.
StreetLabels tags;
static constexpr U seaGlass = 0x9eefdfff, ivory = 0xf7f4eaff, honeyLight = 0xffd495ff;
void scrim(double x, double y, double w, double h, double level, double plateau = .52)
{
    const double u[] = {0., plateau, 1.};
    const double v[] = {0., .53, 1.};
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
            for (int n : {0, 1, 2, 0, 2, 3})
            {
                int a = i + (n == 1 || n == 2), b = j + (n >= 2);
                double k = a == 2 || b == 2 ? 0. : level * (a ? .86 : 1.) * (b ? .83 : 1.);
                vertex(x + w * u[a], y + h * v[b], alpha(0x07121bff, k));
            }
}
void streetHeading(std::string_view title, U color)
{
    box(width - 37, 34, 4, 19, color);
    shadow(title, width - 51, 31, 18, color, 1);
}
void streetStatus(const Game& g, int closest, const char* weather)
{
    tags.prepare(g, width, height);
    scrim(0, 0, 408, 185, .83, .67);
    if (g.nearbyResident() >= 0 || g.localWalk())
        scrim(width, 0, -443, 225, .89, .64);
    scrim(width, height, -429, -296, .84, .69);
    // Soft falloff under the bottom line including the action key.
    for (int i : {0, 1, 2, 0, 2, 3})
        vertex((i == 1 || i == 2) ? width : 0., height - (i >= 2 ? 0. : 142.),
               i >= 2 ? 0x050c17d0 : 0x050c1700);
    box(35, 33, 4, 24, seaGlass);
    shadow(names[closest], 52, 26, 26, ivory);
    shadow(weather, 190, 35, 16, seaGlass);
    if (g.fm.subtitle > 0 && g.fm.listening >= 0 && g.canPhotograph())
    {
        auto words = g.fm.transcript(g.relay);
        box(34, 73, words ? 800 : 534, 39, dark, 5);
        text(words ? "FM   /   AI 자막" : "FM   /   반주", 49, 83, 16, amber);
        text(words ? words : Airwave::shows[g.fm.listening].title, 177, 83, 16, white);
    }
    else
    {
        auto hint = [&](double x, double y, const char* key, const char* action) {
            shadow(key, x, y, 15, seaGlass);
            shadow(action, x + 65, y, 16, ivory);
        };
        hint(36, 73, "U / B", "새벽우편");
        hint(36, 99, "I / RB", "공방");
        hint(193, 73, "L", "사진첩");
        if (g.canPhotograph())
            hint(193, 99, "F6 / RT", "거리 촬영");
    }
    int route = g.post.routeFor(g.nearbyResident());
    if (route >= 0)
    {
        box(34, 132, 369, 36, 0x0c1823c8);
        text(print("%s    /    E 또는 LB로 대화", Post::letters[route].title), 48, 140, 16, inks[route]);
    }
    if (g.appeal.active())
    {
        double y = route >= 0 ? 178 : 132;
        box(34, y, 435, 36, 0x0c1823c8);
        text(print("0번 대기표   /   %s    ·    수첩 U / B 후 G / VIEW", Appeal::names[g.appeal.next()]), 48,
             y + 8, 16, lime);
    }
}
void nearbyActivity(const Game& g, Pos delta, int row, std::string_view name, U color, bool ready,
                    bool cat = false)
{
    double y = height - 99. - row * 35.;
    Pos origin{width - 288., y + 10.};
    if (cat && ready)
        paw(origin, color);
    else if (ready || delta.length() < .1)
    {
        disk(origin, 7, color, 16);
        disk(origin, 3, 0x152632ff, 16);
    }
    else
    {
        double a = std::atan2(delta.x, delta.y) - g.look;
        Pos heading{std::sin(a), -std::cos(a)}, side{heading.y, -heading.x};
        for (double sign : {-1., 1.})
            line(origin + heading * 7., origin - heading * 4. + side * (sign * 7.), 2.7, color);
    }
    shadow(name, width - 265, y, 16, color);
    shadow(print("%.1f m", delta.length()), width - 37, y, 16, ivory, 1);
}
void streetTag(Pos p, std::string_view title, U color)
{
    if (p.x <= 0)
        return;
    for (double sign : {-1., 1.})
    {
        for (int i : {0, 1, 2, 0, 2, 3})
        {
            bool end = i == 1 || i == 2;
            vertex(p.x + sign * (end ? 80. : 0.), p.y - (i < 2 ? 38. : 10.), end ? 0x06131910 : 0x061319df);
        }
        const double edge = p.x < 109. ? -1. : p.x > width - 109. ? 1. : 0.;
        Pos tip = edge == 0. ? p : Pos{p.x + edge * 78., p.y - 24.};
        Pos wing = edge == 0. ? Pos{sign * 6., -6.} : Pos{-edge * 6., sign * 6.};
        line(tip, tip + wing, 5., 0x00000090);
        line(tip, tip + wing, 2.6, color);
    }
    shadow(title, p.x, p.y - 34., 16, color, .5);
}
