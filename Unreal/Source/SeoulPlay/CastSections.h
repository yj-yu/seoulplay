#pragma once
#include "CastHands.h"
#include "CastAccessories.h"
#include "CastFeatures.h"
#include "CastFibres.h"
#include "CastWhiskers.h"
#include "CastDrape.h"

// Mesh preparation for Unreal's procedural mesh component. Kept portable so
// seam winding, compact LODs, tangents and animated attributes can be tested
// against the exact packaged art without a render device.
namespace SeoulCast
{
struct Equipment
{
    struct Piece
    {
        Packed p, n;
        uint8_t red, green, blue, finish;
    };
    static_assert(sizeof(Piece) == 16);
    struct Object
    {
        std::vector<Piece> vertices;
        std::vector<uint16_t> indices;
    };
    std::array<Object, unsigned(Prop::None)> items;
    bool load(std::span<const uint8_t> bytes)
    {
        Art::Cursor read{bytes};
        uint32_t magic{}, count{};
        if (!read.take(magic) || magic != 0x31505053u || !read.take(count) || count != items.size())
            return false;
        Equipment next;
        for (auto& item : next.items)
        {
            uint32_t n{}, q{};
            if (!read.take(n) || !read.take(q) || !n || n > 65535 || !q || q > n * 9 || q % 3 ||
                !read.read(item.vertices, n) || !read.read(item.indices, q))
                return false;
            for (auto j : item.indices)
                if (j >= n)
                    return false;
        }
        if (!read.data.empty())
            return false;
        *this = std::move(next);
        return true;
    }
};

struct Library
{
    Art heads;
    Wardrobe clothes;
    Equipment gear;
};

struct Look
{
    unsigned person{}, outfit{}, color{};
    Kit kit{};
    bool alloy{};
    unsigned canopy{};
    bool atWork{};
    bool operator==(const Look&) const = default;
};

namespace Scene
{
inline float dot(Point a, Point b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float linear(uint8_t c)
{
    float s = c / 255.f;
    return s <= .04045f ? s / 12.92f : std::pow((s + .055f) / 1.055f, 2.4f);
}
inline Point rgb(unsigned c)
{
    return {linear(uint8_t(c >> 16)), linear(uint8_t(c >> 8)), linear(uint8_t(c))};
}
struct Color
{
    uint8_t red{}, green{}, blue{}, value{};
    static Color from(Point p, float a)
    {
        auto u = [](float v) { return uint8_t(std::clamp(v, 0.f, 1.f) * 255.f + .5f); };
        return {u(p.x), u(p.y), u(p.z), u(a)};
    }
};

// Surface order matches Tools/cast_materials.py. Face and body live on
// separate components. Hair and hard accessories move with the head joint.
enum class Layer : unsigned
{
    Skin,
    Eyes,
    Fringe,
    Hair,
    Frames,
    Glass,
    Signal,
    Cloth,
    Solid,
    Gear,
    Count
};
constexpr unsigned Count = unsigned(Layer::Count);
struct Node
{
    Vertex base;
    Point tangent;
    Color color;
    uint16_t source{};
    bool flip{};
    uint8_t joint{};
    // For body sections use a stable pointer into the shared read-only library.
    const ClothVertex* cloth{};
};
struct Sample
{
    Point p, normal, tangent;
    float u, v;
};
inline Point orthogonal(Point n, Point x)
{
    x = x - n * dot(x, n);
    if (dot(x, x) < 1.e-12f)
        x = std::abs(n.z) > .92f ? Point{0, 1, 0}.cross(n) : Point{0, 0, 1}.cross(n);
    return x.unit();
}
// See portrait.frag. The ocular map is a pair of mirrored islands,
// tilted in opposite directions. Rotate the specular cap with the iris
// and leave lid contact on the original mesh.
inline Point opticalNormal(const Vertex& rest, const Vertex& moved)
{
    const bool right = rest.p.y > 0.f;
    const float a = right ? .13f : -.13f;
    const float u = (moved.u * 4096.f - 4.f) / 760.f - (right ? .295f : .704f);
    const float v = (moved.v * 4096.f - 2788.f) / 760.f - (right ? .704f : .296f);
    const float x = u - a * v, y = -.914f * (v + a * u);
    const float radius = std::sqrt(x * x + y * y);
    if (radius >= .204f || moved.normal.x < .01f)
        return moved.normal;
    const float du = (rest.u - moved.u) * (4096.f / 760.f), dv = (rest.v - moved.v) * (4096.f / 760.f);
    const float shape = 7.15f - 2.1f * float(Motion::ease((radius - .044f) / .149f));
    float by = x * shape + 5.f * (du - a * dv);
    float bz = y * shape - 5.f * (dv + a * du);
    Point cap{std::sqrt(std::max(.066f, 1.f - by * by - bz * bz)), by, bz};
    const float blend = float(Motion::ease((radius - .113f) / .091f));
    cap = cap.unit() * (1.f - blend);
    cap += moved.normal * blend;
    return cap.unit();
}

struct Panel
{
    unsigned cut{};
    Drape collar;
    std::span<const Delta> blink;
    bool holding{}, carrying{}, slim{}, reading{};
    const HandRig* handRig{};
    // Close-up whisker nodes form a suffix of the fringe panel. Their
    // source is a local barycentric rig, shared by the strand's corners.
    size_t firstWhisker{size_t(-1)};
    std::vector<Whiskers::Rig> roots;
    std::vector<Node> vertices;
    std::vector<int32_t> faces;
    void tangents()
    {
        auto axes = TextureAxes::gather(vertices.size(), faces,
                                        [&](int32_t i) -> const Vertex& { return vertices[i].base; });
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            auto& v = vertices[i];
            v.tangent = orthogonal(v.base.normal, axes[i].across);
            v.flip = dot(v.base.normal.cross(v.tangent), axes[i].along) < 0.f;
        }
    }

    // One uninterrupted write into the caller's arrays. No per-frame mesh
    // allocation or index rebuild when only the pose changes.
    template <class Emit>
    void animate(Layer layer, const Surface& head, Palette bones, const Expression& expression, float curl,
                 Emit emit, const Handset::Gesture& gesture = {}, const Acting::Hands* working = nullptr) const
    {
        if (handRig)
        {
            for (unsigned side = 0; side < 2; ++side)
            {
                Acting::Palm palm;
                palm.curl = curl;
                palm.holding = side ? holding : carrying;
                if (reading && !side)
                {
                    palm.phone = gesture;
                    palm.phone.active = true;
                }
                if (working)
                    palm = working->palm[side];
                auto hand = Acting::articulate(*handRig, side, palm, slim);
                for (unsigned i = 0; i < hand.size(); ++i)
                    bones[wrist(side) + i] = compose(bones[6 + side * 5], hand[i]);
            }
        }
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            const auto& node = vertices[i];
            const auto& v = node.base;
            Sample out{v.p, v.normal, node.tangent, v.u, v.v};
            if (node.cloth)
            {
                const auto& c = *node.cloth;
                Point position = v.p;
                const auto& first = bones[c.joints[0]];
                if (c.weights[0] == 255)
                {
                    out.p = first.apply(position);
                    out.normal = first.dir(v.normal);
                    out.tangent = first.dir(node.tangent);
                }
                else
                {
                    Point p, n, x;
                    for (int j = 0; j < 4 && c.weights[j]; ++j)
                    {
                        const auto& bone = bones[c.joints[j]];
                        float k = c.weights[j] / 255.f;
                        p += bone.apply(position) * k;
                        n += bone.dir(v.normal) * k;
                        x += bone.dir(node.tangent) * k;
                    }
                    out.p = p;
                    out.normal = n.unit();
                    out.tangent = orthogonal(out.normal, x);
                }
            }
            else if (i >= firstWhisker)
            {
                const auto& root = roots[node.source];
                auto pos = expression.apply(v, root.speech, nullptr, &root.expression);
                out = {pos.p, pos.normal, orthogonal(pos.normal, node.tangent), pos.u, pos.v};
            }
            else if (layer <= Layer::Fringe)
            {
                const auto* lid = blink.empty() ? nullptr : &blink[node.source];
                auto* extra = head.muscles.poses.empty() ? nullptr : &head.muscles.poses[node.source];
                auto pos = expression.apply(v, head.poses[node.source], lid, extra);
                if (int(v.kind) == Eye)
                    pos.normal = opticalNormal(v, pos);
                out = {pos.p, pos.normal, orthogonal(pos.normal, node.tangent), pos.u, pos.v};
            }
            else if (layer == Layer::Hair)
            {
                out.p = expression.hair.apply(v.p, cut);
                if (Drape::needed(cut) && v.p.z < -.016f)
                {
                    out.p = collar.slide(expression, v.p, out.p);
                    float hold = Drape::anchor(v.p.z);
                    out.normal = expression.counter(v.normal, hold).unit();
                    out.tangent = orthogonal(out.normal, expression.counter(node.tangent, hold));
                }
            }
            else if (layer == Layer::Solid)
            {
                const auto& rigid = bones[node.joint];
                out.p = rigid.apply(v.p);
                out.normal = rigid.dir(v.normal);
                out.tangent = rigid.dir(node.tangent);
            }
            emit(i, out);
        }
    }
};

// Per-head GPU data remains constant across both detail levels. Keep all
// sub-vertex details on the skin chart, including freckles and lip colour.
// Offsets in floats are shared with the skin graph in cast_materials.py.
struct Complexion
{
    Point traits, mole, chart;
    static Complexion from(const Shape& actor)
    {
        const auto f = features(actor.id);
        return {{f.scatter, f.growth, f.lip},
                {f.u, f.v, f.radius},
                {float(actor.skin % 3), float(actor.skin / 3), float(actor.id)}};
    }
    static Point folds(const Expression& face)
    {
        const auto& weight = face.weight;
        const auto& k = face.accents;
        return {std::min(1.2f, weight[Expression::Brows] + k[Knit] * .83f + k[Worry] * .48f),
                std::min(1.2f, weight[Expression::Blink] * .42f + weight[Expression::Smile] * .97f +
                                   k[Cheek] * (1.f - weight[Expression::Blink]) * .84f),
                std::min(1.2f, .58f * weight[Expression::Smile] + .3f * weight[Expression::Open] +
                                   .54f * weight[Expression::Round] + k[Dimple] + .45f * k[Frown])};
    }
};

struct Mesh
{
    std::array<Panel, Count> panels;

    // All corners of a source triangle use one material. Strip unreferenced
    // vertices in the street LOD before handing the section to the engine.
    template <class Pick, class Create>
    void append(size_t n, const std::vector<uint16_t>& faces, Pick pick, Create create)
    {
        std::vector<int32_t> lookup(n, -1);
        for (size_t i = 0; i < faces.size(); i += 3)
        {
            Layer layer = pick(faces[i]);
            if (layer == Layer::Count)
                continue;
            auto& panel = panels[unsigned(layer)];
            for (int j : {0, 2, 1})
            {
                uint16_t src = faces[i + j];
                auto& mapped = lookup[src];
                if (mapped < 0)
                {
                    mapped = int32_t(panel.vertices.size());
                    panel.vertices.push_back(create(src));
                }
                panel.faces.push_back(mapped);
            }
        }
    }

    void head(const Surface& surface, const Actor& actor, bool close)
    {
        const auto& shape = actor.look;
        auto vertices = surface.vertices(actor);
        const auto grey = Fibres::Greying::pattern(shape.id).fit(vertices, shape.id);
        if (!vertices.empty() && vertices.front().kind != float(Hair))
            Whiskers::shade(vertices, shape);
        auto pick = [&](uint16_t i) {
            switch (surface.corners[i].kind)
            {
            case Skin:
            case Neck:
                return Layer::Skin;
            case Eye:
            case Tear:
            case Mouth:
            case Tongue:
            case Teeth:
                return Layer::Eyes;
            case Lash:
            case Bristle:
            case Brow:
                return Layer::Fringe;
            case Hair:
                return Layer::Hair;
            default:
                return Layer::Frames;
            }
        };
        const auto skin = rgb(shape.complexion), hair = rgb(shape.pigment);
        const auto style = features(shape.id);
        auto node = [&](uint16_t i) {
            const auto& v = vertices[i];
            const auto kind = surface.corners[i].kind;
            Point color{.82f, .79f, .755f};
            float rough = .25f;
            if (kind == Skin || kind == Neck)
            {
                auto chart = neutralSkin(shape.skin);
                Point p = v.p;
                auto patch = [&](float y, float z, float w, float h) {
                    float dx = (std::abs(p.y) - y) / w, dy = (p.z - z) / h;
                    return std::exp(-dx * dx - dy * dy) * std::clamp((p.x - .034f) * 20.f, 0.f, 1.f);
                };
                float lip = patch(0, -.032f, .024f, .009f);
                float cheek = patch(.046f, .003f, .025f, .019f);
                float nose = patch(0, .013f, .014f, .026f);
                float socket = patch(.033f, .038f, .022f, .011f);
                float tint = 1.f - .115f * cheek;
                // Micro-details, lips and beard belong to the pixel shader.
                // Retain only smooth colour and oiliness in the vertex data.
                color = Point{skin.x / chart.x * .326f, skin.y / chart.y * .35f * tint,
                              skin.z / chart.z * .371f * tint} *
                        (1.f - socket * .22f);
                rough = .54f - .118f * nose - (.10f + .094f * style.lip) * lip;
            }
            else if (kind == Hair)
            {
                const float root = 1.f - surface.corners[i].ao / 255.f;
                const Point tint = grey.empty() ? hair : Fibres::Greying::grade(hair, grey[i]);
                color = tint * (1.f - .46f * root);
                color += skin * (.36f * root * root);
                rough = .425f + .095f * root + .058f * (1.f - v.ambient);
            }
            else if (kind == Tear)
            {
                color = (v.v * 4096.f < 3000.f) ? Point{.327f, .118f, .097f} : Point{.31f, .118f, .088f};
                rough = .18f;
            }
            else if (kind == Bristle || (kind == Lash && v.u > .5f))
            {
                const float tip = std::clamp((v.u * 4096.f - 2100.f) / 64.f, 0.f, 1.f);
                if (kind == Bristle)
                {
                    const float seed = browSample(surface.corners[i], shape);
                    const float ash = std::clamp((hair.y - .055f) * 3.25f, 0.f, 1.f);
                    const float age = float(shape.skin % 3);
                    const float silver = age > 1.5f ? .075f + .31f * ash : ash * (.015f + .04f * age);
                    color = (hair * .081f + Point{.024f, .014f, .009f}) * (.62f + .98f * seed);
                    if (seed < silver)
                        color = Point{.308f, .276f, .235f} * (.67f + .35f * seed);
                    color += skin * (.031f * tip);
                    rough = .49f + .106f * seed;
                }
                else
                {
                    color = Point{.02f, .013f, .01f};
                    color += skin * (.105f * tip + (v.v * 4096.f > 3000.f ? .14f : .0f));
                    rough = .62f;
                }
            }
            else if (kind == Brow || kind == Lash)
            {
                color = hair * (kind == Brow ? .071f : .26f);
                color += Point{.03f, .019f, .012f};
                rough = .68f;
            }
            else if (kind == Mouth)
            {
                color = {.025f, .005f, .007f};
                rough = .51f;
            }
            else if (kind == Tongue)
            {
                color = Point{.254f, .184f, .174f} * std::clamp((v.p.x - .042f) * 23.f, .06f, .92f);
                rough = .46f;
            }
            else if (kind == Teeth)
            {
                const float depth = std::clamp((v.p.x - .054f) * 29.f, .12f, .99f);
                const float side = std::clamp(1.27f - std::abs(v.p.y) * 42.f, .20f, 1.f);
                color = Point{.98f, .91f, .83f} * (depth * side);
                rough = .275f;
            }
            else if (kind == Eye)
            {
                // Eyes share a draw with the wet lower rim and mouth.
                // Only the corneal surface has roughness below .15.
                float melanin = float((shape.id * 5317u) % 23u) / 22.f;
                // UV0 moves with the eye. Store the neutral coordinates
                // in RG so that the shadow remains under the upper lid.
                // B carries both the island and its light visibility.
                bool right = v.p.y > 0.f;
                const float u = (v.u * 4096.f - 4.f) / 760.f - (right ? .295f : .704f);
                const float w = (v.v * 4096.f - 2788.f) / 760.f - (right ? .704f : .296f);
                color = {.5f + u, .5f + w, (right ? .5f : 0.f) + .48f * v.ambient};
                rough = .099f + .039f * melanin;
                return Node{v, {}, Color::from(color, rough), i};
            }
            return Node{v, {}, Color::from(color * v.ambient, rough), i};
        };
        append(vertices.size(), close ? surface.detail : surface.street, pick, node);
        if (close && !surface.corners.empty() && surface.corners.front().kind == Hair)
            edgeHair(surface, actor, vertices);
        else if (close && Whiskers::cut(shape.id).density)
            facialHair(surface, shape, vertices);
    }

    void facialHair(const Surface& surface, const Shape& shape, std::span<const Vertex> fitted)
    {
        auto& panel = panels[unsigned(Layer::Fringe)];
        unsigned sequence = shape.id;
        panel.firstWhisker = panel.vertices.size();
        // Keep the per-frame CPU upload bounded. One tapered strip
        // stands in for a pair of neighbouring finer hairs in this LOD.
        Whiskers::grow(surface, fitted, shape, [&](const Whiskers::Strand& strand, const Whiskers::Rig& rig) {
            if (++sequence % 2)
                return;
            const auto index = uint16_t(panel.roots.size());
            panel.roots.push_back(rig);
            const auto n = strand.normal;
            Point shade =
                Point{.021f, .013f, .010f} * (1.f - strand.grey) + Point{.34f, .318f, .29f} * strand.grey;
            const int spans = strand.tip.z < -.0025f ? 2 : 1;
            for (int step = 0; step <= spans; ++step)
            {
                const float t = float(step) / spans;
                const auto wing = strand.tangent(t).cross(n).unit() * (2.15f * strand.width(t));
                const int32_t start = int32_t(panel.vertices.size());
                if (step)
                    panel.faces.insert(panel.faces.end(),
                                       {start - 2, start - 1, start + 1, start + 1, start, start - 2});
                const auto color =
                    Color::from(shade * (strand.ambient * strand.shade * (.54f + .46f * t)), .58f);
                // Same neutral swatch as the individual eyebrow guard hairs.
                for (float sign : {-1.f, 1.f})
                {
                    Vertex v{strand.center(t) + wing * sign,
                             n,
                             (2101.f + t * 61.f) / 4096.f,
                             (2998.f + sign * 11.f) / 4096.f,
                             float(Bristle),
                             strand.ambient,
                             0.f};
                    panel.vertices.push_back({v, {}, color, index});
                }
            }
        });
    }

    void edgeHair(const Surface& surface, const Actor& actor, std::span<const Vertex> fitted)
    {
        auto& panel = panels[unsigned(Layer::Hair)];
        if (panel.vertices.empty())
            return;
        const auto& shape = actor.look;
        const auto grey = Fibres::Greying::pattern(shape.id);
        const auto dye = rgb(shape.pigment);
        const auto hem = Fibres::Boundary(surface, fitted, shape);
        for (auto& node : panel.vertices)
        {
            const float taper = hem.edge(node.source);
            if (taper > .001f)
                node.color.value = uint8_t((.65f + .34f * taper) * 255.f + .5f);
        }
        unsigned sequence = shape.id;
        const auto ordinary = panel.vertices.size();
        // Keep CPU-skinned uploads bounded per nearby head. The temporal
        // coverage mask combines a small cluster on each tapered ribbon.
        Fibres::trace(
            surface, fitted, shape,
            [&](std::span<const Fibres::Sample> strand) {
                if (++sequence % 5u != 0 || panel.vertices.size() - ordinary + 2 * strand.size() > 22000)
                    return;
                const float multiplier = std::clamp(.93f * strand.front().shade, .5f, 1.42f);
                const auto tint = Fibres::Greying::grade(dye, grey.filament(strand.front(), shape.id));
                for (const auto& sample : strand)
                {
                    const int32_t start = int32_t(panel.vertices.size());
                    if (sample.age > 0.f)
                        panel.faces.insert(panel.faces.end(),
                                           {start - 2, start - 1, start + 1, start + 1, start, start - 2});
                    const auto lateral = sample.tangent.cross(sample.radial);
                    const auto wing = lateral * (.000084f + 1.95f * sample.radius);
                    const auto shade = tint * (sample.ambient * multiplier);
                    for (int i = 0; i < 2; ++i)
                    {
                        auto center = sample.center;
                        center += wing * (i ? 1.f : -1.f);
                        Vertex base{center,      sample.radial,  float(i), sample.age,
                                    float(Hair), sample.ambient, 0.f};
                        panel.vertices.push_back({base, {}, Color::from(shade, .32f), sample.source});
                    }
                }
            },
            &hem);
    }

    void body(const Outfit& outfit, const Look& look, const Shape& actor, bool close)
    {
        const Point skin = rgb(actor.complexion);
        const Point cloth = rgb(look.color);
        const auto fit = Cut::measure(Cut::forPerson(look.person));
        const unsigned pattern = look.outfit / 2;
        constexpr float finish[] = {.71f, .71f, .71f, .71f, .71f, .34f, .44f, .81f};
        constexpr float chart[] = {.064f, .047f, .065f, .019f, .098f, .098f, .098f, .098f};
        static_assert(std::size(chart) * 2 == Outfits && std::size(chart) == std::size(finish));
        const unsigned wash = trouserColor(look.person);
        const Point legs = rgb(wash);
        auto pick = [&](uint16_t i) {
            const auto& c = outfit.vertices[i];
            if (c.type == 8 && !look.alloy)
                return Layer::Count;
            if (!c.type && look.alloy && c.joints[0] == 6 && c.p[2] < 16704)
                return Layer::Count;
            if (c.type < 2)
                return Layer::Cloth;
            if (c.type < 4)
                return Layer::Solid;
            return Layer::Gear;
        };
        auto node = [&](uint16_t i) {
            const auto& c = outfit.vertices[i];
            Vertex v{c.position(),  c.normal(),    c.u / 65535.f,
                     c.v / 65535.f, float(c.type), c.occlusion / 255.f};
            fit.adjust(c, v.p, &v.normal);
            Point tint{1.f, 1.f, 1.f};
            // Each quarter of the alpha range encodes roughness for one
            // material response (undyed rubber/fabric, coat, denim, twill).
            // Decoded in Tools/cast_materials.py without another UV channel.
            float alpha = .25f * (c.type == 1 ? .43f : .71f);
            if (!c.type && v.u > .875f && v.v > .125f && v.v < .25f)
            {
                v.u += tieSilk(look.person) / 32.f;
                alpha = .25f * .37f;
            }
            else if (!c.type && c.dye >= 128)
            {
                tint = cloth * (1.f / (32.f * chart[pattern]));
                alpha = .25f * (1.f + finish[pattern]);
            }
            else if (!c.type && look.outfit >= Tailored && wash && !c.dye && v.v < .875f)
            {
                tint = legs;
                alpha = .25f * ((pattern == 6 ? 3.f : 2.f) + .74f);
            }
            if (c.type == 2)
            {
                if (look.alloy && v.p.y < 0.)
                {
                    float t = v.u * 4.14f;
                    float seam = std::abs(t - std::round(t));
                    tint = t > .84f && seam < .136f ? Point{.026f, .043f, .052f} : Point{.56f, .57f, .53f};
                    alpha = .33f;
                }
                else
                {
                    const float pad = Motion::ease((v.u * 4.14 - 3.28) / .31);
                    const float nail = float(Motion::ease((v.v * pad - .37) / .27));
                    const float tip = float(Motion::ease((v.u * 4.14 - 1.04) / 2.87));
                    tint = {skin.x * (.89f + .07f * tip), skin.y * (.81f - .086f * tip),
                            skin.z * (.77f - .09f * tip)};
                    tint = tint * (1.f - .49f * nail);
                    tint += Point{.58f, .337f, .273f} * (.49f * nail);
                    alpha = .52f - .27f * nail;
                }
            }
            if (c.type == 3)
            {
                auto facing = pattern == 3   ? Point{.67f, .678f, .733f}
                              : pattern == 0 ? Point{.088f, .106f, .118f}
                                             : Point{.051f, .062f, .076f};
                tint = facing * (1.1f * v.u);
                alpha = .75f;
            }
            if (c.type >= 4)
                alpha = c.type == 6 ? .19f : c.type == 4 ? .69f : c.type == 7 ? .5f : .36f;
            return Node{v, {}, Color::from(tint * v.ambient, alpha), i, false, 0, &c};
        };
        append(outfit.vertices.size(), close ? outfit.detail : outfit.street, pick, node);
    }

    // Zero is a rigid part of the head component. Positive indices bind
    // to the shared body palette, in metres from the supplied pivot.
    void prop(const Equipment& props, Prop item, uint8_t joint = 0, unsigned enamel = 0,
              const HeadgearFit* fitting = nullptr)
    {
        if (item == Prop::None)
            return;
        auto& part = props.items[unsigned(item)];
        const bool hand = item == Prop::MarketBag || item == Prop::Case;
        const bool device = item == Prop::Handset;
        const bool slim = panels[unsigned(Layer::Solid)].slim;
        const Transform mount = device                 ? Handset::device(slim)
                                : item == Prop::Canopy ? Rainwear::grip(slim)
                                : hand                 ? Market::grip(slim)
                                                       : Transform{};
        auto pick = [&](uint16_t i) {
            if (part.vertices[i].finish == 22)
                return Layer::Glass;
            if (!joint && part.vertices[i].finish == 13)
                return Layer::Signal;
            return joint ? Layer::Solid : Layer::Frames;
        };
        auto node = [&](uint16_t i) {
            const auto& a = part.vertices[i];
            auto pt = [](Packed p) { return Point{float(p.x), float(p.y), float(p.z)}; };
            Point p = pt(a.p) * (1.f / 32000.f), n = pt(a.n).unit();
            if (fitting)
            {
                p = fitting->place(p);
                n = fitting->normal(n);
            }
            // The front glass carries the route in local display coordinates.
            const bool screen = device && a.finish == 60;
            float u = screen ? .5f + p.y * 10.f : 0.f, v = screen ? .5f + p.z * 4.f : 0.f;
            if (item == Prop::Canopy || hand || device)
            {
                p = mount.apply(p);
                n = mount.dir(n);
            }
            // A handset is already in bind space. Its joint is the
            // rotating palm, beyond the fixed elbow and knee pivots.
            if (joint && !device)
                p += pivots[joint];
            if (dot(n, n) < .2f)
                n = {0, 0, 1};
            Point albedo{linear(a.red), linear(a.green), linear(a.blue)};
            if (a.finish == 27 || a.finish == 59)
                albedo = rgb(enamel);
            if (a.finish == 32)
                albedo = rgb(enamel) * (a.red / 255.f);
            float roughness = screen                             ? .047f
                              : a.finish == 59                   ? .46f
                              : a.finish == 33                   ? .084f
                              : a.finish == 32                   ? .36f
                              : a.finish == 22                   ? .055f
                              : a.finish == 28 || a.finish == 29 ? .12f
                              : a.finish == 23 || a.finish == 27 ? .38f
                              : a.finish == 6 || a.finish == 21  ? .29f
                              : a.finish == 58                   ? .52f
                              : a.finish == 24                   ? .78f
                                                                 : .60f;
            return Node{
                {p, n, u, v, screen ? 60.f : 0.f, 1.f}, {}, Color::from(albedo, roughness), i, false, joint};
        };
        append(part.vertices.size(), part.indices, pick, node);
    }

    void machine(const Equipment& props, Look look)
    {
        bool courier = look.kit == Kit::Pack;
        prop(props, Prop::BotHead, 0, look.color);
        prop(props, Prop::BotBody, 1, look.color);
        prop(props, courier ? Prop::BotID07 : Prop::BotID03, 1);
        if (courier)
            prop(props, Prop::BotCargo, 1, look.color);
        static_assert(unsigned(Prop::BotHandR) - unsigned(Prop::BotHipL) + 1 == JointCount - 2);
        for (uint8_t i = 2; i < JointCount; ++i)
            prop(props, Prop(unsigned(Prop::BotHipL) + i - 2), i, look.color);
    }

    // Keep lib alive for the lifetime of this mesh.
    void build(const Library& lib, Look look, bool close)
    {
        *this = Mesh{};
        if (look.person == Robot)
            machine(lib.gear, look);
        else
        {
            const auto& actor = lib.heads.cast[look.person];
            head(lib.heads.head, actor, close);
            head(lib.heads.styles[actor.look.cut], actor, close);
            auto& style = panels[unsigned(Layer::Hair)];
            style.cut = actor.look.cut;
            if (Drape::needed(style.cut))
                style.collar.fit(lib.clothes, look.outfit, look.kit, Cut::forPerson(look.person));
            for (unsigned i = 0; i <= unsigned(Layer::Fringe); ++i)
                panels[i].blink = actor.blink;
            const auto accessory = look.atWork ? Prop::None : headgear(look.person);
            if (accessory <= Prop::Phones)
            {
                const auto fit = HeadgearFit::measure(lib.heads.head, actor, accessory);
                prop(lib.gear, accessory, 0, 0, &fit);
            }
            else
                prop(lib.gear, accessory);
            panels[unsigned(Layer::Solid)].slim = bool(look.outfit & 1u);
            panels[unsigned(Layer::Solid)].handRig = &lib.clothes.hands[look.outfit & 1u];
            body(lib.clothes.sets[look.outfit], look, actor.look, close);
            if (look.kit != Kit::None)
                body(lib.clothes.sets[section(look.outfit, look.kit)], look, actor.look, close);
            if (look.kit == Kit::Pack)
                prop(lib.gear, look.person == 29 ? Prop::HikingPack : Prop::Backpack, 1);
            else if (look.kit == Kit::Sling)
                prop(lib.gear, Prop::Satchel, 1);
            else if (look.kit == Kit::Guide)
                prop(lib.gear, Prop::Survey, 1);
            if (!look.atWork && Market::carrying(look.person))
            {
                panels[unsigned(Layer::Solid)].carrying = true;
                prop(lib.gear, Market::paper(look.person) ? Prop::Case : Prop::MarketBag, 6);
            }
            if (!look.atWork && Handset::carries(look.person))
            {
                panels[unsigned(Layer::Solid)].reading = true;
                prop(lib.gear, Prop::Handset, uint8_t(wrist(0)), Handset::finish(look.person));
            }
            if (look.canopy)
            {
                panels[unsigned(Layer::Solid)].holding = true;
                prop(lib.gear, Prop::Canopy, 11, look.canopy);
            }
        }
        for (auto& panel : panels)
            panel.tangents();
    }
};
} // namespace Scene
} // namespace SeoulCast
