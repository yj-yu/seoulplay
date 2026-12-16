#pragma once
#include "gl.h"
#include "lock_order.h"
#include <future>
#include "CastFeatures.h"
#include "CastAccessories.h"
#include "CastFibres.h"
#include "CastWhiskers.h"
#include "CastDrape.h"
#include "CastRain.h"

// Geometry is uploaded on the first sighting of a person. Blend streams and
// detail/street index buffers are shared by every face with the same topology.
struct Portraits
{
    Program program{"portrait"};
    LockOrder locks;
    GLuint lockBuffer{};
    size_t lockFirst{};
    SeoulCast::Art art;
    struct Mesh
    {
        Geometry face, hair;
        V low{-.078, -.081, -.102}, high{.114, .081, .124};
        void fit(SeoulCast::Point p)
        {
            low = {std::min(low.x, double(p.x)), std::min(low.y, double(p.y)), std::min(low.z, double(p.z))};
            high = {std::max(high.x, double(p.x)), std::max(high.y, double(p.y)),
                    std::max(high.z, double(p.z))};
        }
    };
    std::array<Mesh, SeoulCast::Last + 1> meshes;
    std::array<std::array<Mat, SeoulCast::Last + 1>, 2> frames{};
    const Mat& headgearFit(unsigned id, SeoulCast::Prop item)
    {
        auto& fit = frames[item == SeoulCast::Prop::Phones][id];
        if (fit.v[15] == 0)
        {
            const auto f = SeoulCast::HeadgearFit::measure(art.head, art.cast[id], item);
            auto pt = [](SeoulCast::Point v) { return V{v.x, v.y, v.z}; };
            fit = Mat::axes(pt(f.axis), {0, f.width, 0}, pt(f.up * f.height), pt(f.origin));
        }
        return fit;
    }
    GLuint atlas{}, pores{}, epidermis{}, motion{};
    GLsizei fineIndices{};
    GLuint indices[SeoulCast::StyleCount + 1][2]{};

    // Keep the fitted lids independently overridable. The five other
    // attributes pair a speech target with a muscle target. GL 3.3
    // converts an unnormalised ushort to a float exactly, leaving even
    // the smallest conforming device within its 16-attribute limit.
    struct Pair
    {
        uint16_t move[3], slope[3];
    };
    struct Performance
    {
        SeoulCast::Delta blink;
        std::array<Pair, SeoulCast::AccentCount> pairs;
        static uint16_t together(int low, int high) { return uint16_t((low + 128) | ((high + 128) << 8)); }
        void pack(const SeoulCast::Blend& speech, const SeoulCast::Inflection& muscle)
        {
            blink = speech[0];
            for (size_t j = 0; j < pairs.size(); ++j)
                for (int i = 0; i < 3; ++i)
                {
                    pairs[j].move[i] = together(speech[j + 1].move[i], muscle[j].move[i]);
                    pairs[j].slope[i] = together(speech[j + 1].slope[i], muscle[j].slope[i]);
                }
        }
    };
    static_assert(SeoulCast::ActionCount == SeoulCast::AccentCount + 1 && sizeof(Performance) == 66);

    Portraits()
    {
        if (!art.load(bytes("Content/Seoul/Cast/Heads.bin"), bytes("Content/Seoul/Cast/Hair.bin")) ||
            !art.head.muscles.load(bytes("Content/Seoul/Cast/Expressions.bin")) ||
            !art.head.muscles.matches(art.head.corners))
            throw std::runtime_error("Invalid cast geometry");
        // Thin fibres are blended after the skin and eyeballs. Keep one
        // shared index buffer and use the last range only at close range.
        std::vector<uint16_t> solid, fibres;
        auto& detail = art.head.detail;
        for (size_t i = 0; i < detail.size(); i += 3)
        {
            const auto kind = art.head.corners[detail[i]].kind;
            auto& range = kind == SeoulCast::Bristle || kind == SeoulCast::Lash || kind == SeoulCast::Brow
                              ? fibres
                              : solid;
            range.insert(range.end(), detail.data() + i, detail.data() + i + 3);
        }
        fineIndices = GLsizei(fibres.size());
        solid.insert(solid.end(), fibres.begin(), fibres.end());
        detail.swap(solid);
        atlas = asset(0, "Portrait");
        pores = asset(9, "SkinNormal");
        epidermis = asset(3, "Epidermis");
        GenBuffers(1, &motion);
        BindBuffer(GL_ARRAY_BUFFER, motion);
        std::vector<Performance> rig(art.head.poses.size());
        for (size_t i = 0; i < rig.size(); ++i)
            rig[i].pack(art.head.poses[i], art.head.muscles.poses[i]);
        BufferData(GL_ARRAY_BUFFER, rig.size() * sizeof(Performance), rig.data(), GL_STATIC_DRAW);
    }
    ~Portraits()
    {
        glDeleteTextures(1, &atlas);
        glDeleteTextures(1, &pores);
        glDeleteTextures(1, &epidermis);
        if (lockBuffer)
            DeleteBuffers(1, &lockBuffer);
        DeleteBuffers(1, &motion);
        for (auto& pair : indices)
            DeleteBuffers(2, pair);
    }

    // Reuse a bounded set of GPU buffers around the camera. Distant and
    // shadow meshes retain the original clump silhouette at no extra cost.
    struct Detail
    {
        unsigned id{};
        uint64_t touch{};
        Geometry geometry;

        Geometry beard;
        void jaw(const SeoulCast::Surface& head, const SeoulCast::Actor& actor)
        {
            using namespace SeoulCast;
            beard.count = 0;
            if (!Whiskers::cut(actor.look.id).density)
                return;
            struct Wire
            {
                SeoulCast::Point center;
                float side, age;
                SeoulCast::Point normal;
                float kind, ambient, radius;
                SeoulCast::Point tangent;
                float grey, shade;
                std::array<Pair, AccentCount> poses;
            };
            auto skin = head.vertices(actor);
            SeoulCast::Whiskers::shade(skin,actor.look);
            std::vector<Wire> wires;
            std::vector<uint32_t> indices;
            wires.reserve(24000);
            indices.reserve(48000);
            Whiskers::grow(head, skin, actor.look, [&](const Whiskers::Strand& hair, const Whiskers::Rig& rig) {
                Performance pose{};
                pose.pack(rig.speech, rig.expression);
                const int spans = hair.tip.z < -.0025f ? 2 : 1;
                uint32_t base = uint32_t(wires.size());
                for (int step = 0; step <= spans; ++step)
                {
                    float t = float(step) / spans;
                    for (float side : {-1.f, 1.f})
                        wires.push_back({hair.center(t), side, t, hair.normal, 12.f, hair.ambient,
                                         hair.width(t), hair.tangent(t), hair.grey, hair.shade, pose.pairs});
                    if (step < spans)
                        indices.insert(indices.end(), {base, base + 1, base + 3, base + 3, base + 2, base});
                    base += 2;
                }
            });
            if (wires.empty())
                return;
            if (!beard.vao)
            {
                beard.start();
                beard.attrib(0, 3, offsetof(Wire, center), sizeof(Wire));
                beard.attrib(1, 2, offsetof(Wire, side), sizeof(Wire));
                beard.attrib(2, 3, offsetof(Wire, normal), sizeof(Wire));
                beard.attrib(3, 3, offsetof(Wire, kind), sizeof(Wire));
                // Facial hair has no eyelid channel. Reuse those two
                // attributes to store strand directions and pigmentation.
                beard.attrib(4, 3, offsetof(Wire, tangent), sizeof(Wire));
                beard.attrib(10, 2, offsetof(Wire, grey), sizeof(Wire));
                for (unsigned j = 0; j < AccentCount; ++j)
                {
                    auto offset = offsetof(Wire, poses) + j * sizeof(Pair);
                    beard.attrib(5 + j, 3, offset + offsetof(Pair, move), sizeof(Wire), GL_UNSIGNED_SHORT);
                    beard.attrib(11 + j, 3, offset + offsetof(Pair, slope), sizeof(Wire), GL_UNSIGNED_SHORT);
                }
            }
            BindVertexArray(beard.vao);
            BindBuffer(GL_ARRAY_BUFFER, beard.buffers[0]);
            BufferData(GL_ARRAY_BUFFER, wires.size() * sizeof(Wire), wires.data(), GL_STATIC_DRAW);
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, beard.buffers[1]);
            BufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(),
                       GL_STATIC_DRAW);
            beard.count = int(indices.size());
        }

        void load(const SeoulCast::Surface& surface, const SeoulCast::Actor& actor)
        {
            struct Edge
            {
                SeoulCast::Point center;
                float side, time;
                SeoulCast::Point tangent;
                float kind, ambient, melanin;
                float radius, brightness;
                SeoulCast::Point sway;
            };
            const auto fitted = surface.vertices(actor);
            const auto grey = SeoulCast::Fibres::Greying::pattern(actor.look.id);
            std::vector<Edge> strips;
            std::vector<uint32_t> triangles;
            strips.reserve(actor.look.cut == 4 ? 90000 : 54000);
            triangles.reserve(strips.capacity() * 3);
            SeoulCast::Fibres::trace(
                surface, fitted, actor.look, [&](std::span<const SeoulCast::Fibres::Sample> strand) {
                    const float dark = grey.filament(strand.front(), actor.look.id);
                    uint32_t base = uint32_t(strips.size());
                    for (const auto& s : strand)
                    {
                        auto bind = SeoulCast::HairMotion::bind(s.center, actor.look.cut);
                        for (float side : {-1.f, 1.f})
                            strips.push_back({s.center, side, s.age, s.tangent, 11.f, s.ambient, dark, s.radius,
                                              s.shade, bind});
                        if (s.age < 1.f)
                            triangles.insert(triangles.end(),
                                             {base, base + 1, base + 3, base + 3, base + 2, base});
                        base += 2;
                    }
                });
            if (!geometry.vao)
            {
                geometry.start();
                geometry.attrib(0, 3, offsetof(Edge, center), sizeof(Edge));
                geometry.attrib(1, 2, offsetof(Edge, side), sizeof(Edge));
                geometry.attrib(2, 3, offsetof(Edge, tangent), sizeof(Edge));
                geometry.attrib(3, 3, offsetof(Edge, kind), sizeof(Edge));
                geometry.attrib(4, 2, offsetof(Edge, radius), sizeof(Edge));
                geometry.attrib(6, 3, offsetof(Edge, sway), sizeof(Edge));
            }
            BindVertexArray(geometry.vao);
            BindBuffer(GL_ARRAY_BUFFER, geometry.buffers[0]);
            BufferData(GL_ARRAY_BUFFER, strips.size() * sizeof(Edge), strips.data(), GL_STATIC_DRAW);
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry.buffers[1]);
            BufferData(GL_ELEMENT_ARRAY_BUFFER, triangles.size() * sizeof(uint32_t), triangles.data(),
                       GL_STATIC_DRAW);
            geometry.count = int(triangles.size());
            id = actor.look.id;
        }
    };
    std::array<Detail, 12> detailCache;
    uint64_t stamp = 0;
    // Retain only the focused, partially covered samples for the final lens.
    // Alpha in the main picture belongs to skin diffusion and reflections.
    // Writing a solid depth for a single fine hair would erase what is behind it.
    enum class Pass
    {
        All,
        Opaque,
        Coverage
    };
    struct Subject
    {
        Mat model;
        unsigned id;
        SeoulCast::Expression performance;
        bool self;
        V tone, dye;
        double depth;
        const SeoulCast::Drape* collar;
        size_t first{};
        SeoulCast::Rainwear::Rain rain{};
    };
    std::vector<Subject> queue;
    V viewer, forwardAxis;
    double sharpLimit{};

    void beginLens(const Camera& cam, double focus)
    {
        queue.clear();
        viewer = cam.eye;
        forwardAxis = cam.front;
        sharpLimit = focus > 0. ? focus + std::min(.44, .23 * focus) + .08 : 0.;
    }
    // Only one CPU job per focused frame. It reads the captured poses
    // while the rendering thread submits interiors, rain and scenery.
    // The future lives on the render stack so it joins even on an error.
    std::future<void> orderLens()
    {
        if (queue.empty())
            return {};
        std::stable_sort(queue.begin(), queue.end(),
                         [](const auto& a, const auto& b) { return a.depth > b.depth; });
        return std::async(std::launch::async | std::launch::deferred, [this] {
            locks.indices.clear();
            for (auto& s : queue)
            {
                s.first = locks.indices.size();
                auto& actor = art.cast[s.id];
                locks.append(art.styles[actor.look.cut], actor, s.performance, s.collar,
                             LockOrder::localEye(s.model, viewer));
            }
        });
    }

    void paintLens()
    {
        // Upload once for the entire pair, with the draw starting at
        // each subject's own offset. Do not change a VAO's element binding.
        if (!lockBuffer)
            GenBuffers(1, &lockBuffer);
        BindBuffer(GL_ARRAY_BUFFER, lockBuffer);
        BufferData(GL_ARRAY_BUFFER, locks.indices.size() * sizeof(uint16_t), locks.indices.data(),
                   GL_STREAM_DRAW);
        program.use();
        program.set("optical", 1);
        program.set("opaqueDepth", 4);
        for (const auto& s : queue)
        {
            lockFirst = s.first;
            draw(program, s.model, s.id, s.performance, true, false, s.self, s.tone, s.dye, s.collar,
                 Pass::Coverage, {}, s.rain);
        }
        program.set("opaqueDepth", 0);
        program.set("optical", 0);
    }
    static void blend(bool deferred)
    {
        glEnable(GL_BLEND);
        glBlendFunc(deferred ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, deferred ? GL_TRUE : GL_FALSE);
    }
    void wisps(const SeoulCast::Actor& actor, Pass pass)
    {
        auto it = std::find_if(detailCache.begin(), detailCache.end(),
                               [&](const auto& q) { return q.id == actor.look.id; });
        if (it == detailCache.end())
        {
            it = std::min_element(detailCache.begin(), detailCache.end(),
                                  [](const auto& a, const auto& b) { return a.touch < b.touch; });
            it->jaw(art.head, actor);
            it->load(art.styles[actor.look.cut], actor);
        }
        it->touch = ++stamp;
        if (!it->geometry.count && !it->beard.count)
            return;
        GLint viewport[4]{};
        glGetIntegerv(GL_VIEWPORT, viewport);
        Uniform2f(program.loc("pixels"), float(viewport[2]), float(viewport[3]));
        blend(pass == Pass::Coverage);
        program.set("fringePass", 3);
        it->beard.draw();
        it->geometry.draw();
        program.set("fringePass", 0);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    static V linear(unsigned color)
    {
        auto channel = [&](int shift) { return std::pow(((color >> shift) & 255) / 255., 2.2); };
        return {channel(16), channel(8), channel(0)};
    }

    void submit(Geometry& batch, const SeoulCast::Actor& actor, unsigned group, bool high, bool shadow,
                Pass pass)
    {
        const auto& surface = group ? art.styles[group - 1] : art.head;
        if (!batch.vao)
        {
            using Vertex = SeoulCast::Vertex;
            auto data = surface.vertices(actor);
            if (!group)
                SeoulCast::Whiskers::shade(data,actor.look);
            if (!group && !actor.blink.empty())
            {
                // Widen only the raster footprint. The neutral swatch V
                // carries a signed transverse coordinate for coverage.
                for (size_t i = 0; i + 1 < data.size(); ++i)
                {
                    auto& a = data[i];
                    if (a.kind != float(SeoulCast::Bristle) && a.kind != float(SeoulCast::Lash))
                        continue;
                    auto& b = data[++i];
                    // A negative value in the GPU neck-weight slot carries a
                    // brow sample without adding another vertex attribute.
                    if (a.kind == float(SeoulCast::Bristle))
                        a.collar = b.collar = -SeoulCast::browSample(surface.corners[i], actor.look);
                    auto across = (b.p - a.p) * .5f;
                    const auto expand = across.unit() * .00033f - across;
                    a.p = a.p - expand;
                    b.p += expand;
                    a.v -= 22.f / 4096.f;
                    b.v += 22.f / 4096.f;
                }
            }
            batch.start();
            BufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STATIC_DRAW);
            batch.attrib(0, 3, offsetof(Vertex, p), sizeof(Vertex));
            batch.attrib(1, 2, offsetof(Vertex, u), sizeof(Vertex));
            batch.attrib(2, 3, offsetof(Vertex, normal), sizeof(Vertex));
            batch.attrib(3, 3, offsetof(Vertex, kind), sizeof(Vertex));
            if (group)
            {
                // The same attribute slots used for poses on the face can
                // carry the smooth UV directions and sway weights for hair.
                // Shared index buffers leave the second mesh buffer free.
                using Axes = SeoulCast::TextureAxes;
                auto flow = Axes::gather(data.size(), surface.detail,
                                         [&](uint16_t i) -> const Vertex& { return data[i]; });
                struct Guide
                {
                    SeoulCast::Point across, along, bind;
                    float pigment, taper, melanin;
                };
                const auto grey = SeoulCast::Fibres::Greying::pattern(actor.look.id).fit(data, actor.look.id);
                SeoulCast::Fibres::Boundary hem(surface, data, actor.look);
                for (const auto& v : data)
                    meshes[actor.look.id].fit(v.p);
                std::vector<Guide> guides(data.size());
                for (size_t i = 0; i < data.size(); ++i)
                    guides[i] = {flow[i].across.unit(), flow[i].along.unit(),
                                 SeoulCast::HairMotion::bind(data[i].p, actor.look.cut),
                                 surface.corners[i].ao / 255.f, hem.edge(i), grey.empty() ? 0.f : grey[i]};
                BindBuffer(GL_ARRAY_BUFFER, batch.buffers[1]);
                BufferData(GL_ARRAY_BUFFER, guides.size() * sizeof(Guide), guides.data(), GL_STATIC_DRAW);
                batch.attrib(4, 3, offsetof(Guide, across), sizeof(Guide));
                batch.attrib(5, 3, offsetof(Guide, along), sizeof(Guide));
                batch.attrib(6, 3, offsetof(Guide, bind), sizeof(Guide));
                batch.attrib(7, 3, offsetof(Guide, pigment), sizeof(Guide));
            }
            else
            {
                BindBuffer(GL_ARRAY_BUFFER, motion);
                using Lid = SeoulCast::Delta;
                batch.attrib(4, 3, offsetof(Performance, blink) + offsetof(Lid, move), sizeof(Performance),
                             GL_BYTE);
                batch.attrib(10, 3, offsetof(Performance, blink) + offsetof(Lid, slope), sizeof(Performance),
                             GL_BYTE);
                for (unsigned j = 0; j < SeoulCast::AccentCount; ++j)
                {
                    auto offset = offsetof(Performance, pairs) + j * sizeof(Pair);
                    batch.attrib(5 + j, 3, offset + offsetof(Pair, move), sizeof(Performance),
                                 GL_UNSIGNED_SHORT);
                    batch.attrib(11 + j, 3, offset + offsetof(Pair, slope), sizeof(Performance),
                                 GL_UNSIGNED_SHORT);
                }
                if (!actor.blink.empty())
                {
                    constexpr auto slot = 4 + SeoulCast::Expression::Blink;
                    BindBuffer(GL_ARRAY_BUFFER, batch.buffers[1]);
                    BufferData(GL_ARRAY_BUFFER, actor.blink.size() * sizeof(Lid), actor.blink.data(),
                               GL_STATIC_DRAW);
                    batch.attrib(slot, 3, offsetof(Lid, move), sizeof(Lid), GL_BYTE);
                    batch.attrib(slot + SeoulCast::ActionCount, 3, offsetof(Lid, slope), sizeof(Lid), GL_BYTE);
                }
            }
        }
        BindVertexArray(batch.vao);
        auto& buffer = indices[group][high ? 1 : 0];
        const auto& list = high ? surface.detail : surface.street;
        if (pass == Pass::Coverage && group)
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, lockBuffer);
        else if (!buffer)
        {
            GenBuffers(1, &buffer);
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);
            BufferData(GL_ELEMENT_ARRAY_BUFFER, list.size() * sizeof(uint16_t), list.data(), GL_STATIC_DRAW);
        }
        else
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);
        const GLsizei fibres = !group && high && !actor.blink.empty() ? fineIndices : 0;
        GLsizei opaque = GLsizei(list.size()) - fibres;
        if (pass != Pass::Coverage)
            glDrawElements(GL_TRIANGLES, opaque, GL_UNSIGNED_SHORT, nullptr);
        if ((fibres || (high && group)) && !shadow && pass != Pass::Opaque)
        {
            blend(pass == Pass::Coverage);
            // A second pass on the cut catches the tips below the opaque
            // coverage threshold against the already rendered scalp.
            program.set("fringePass", group ? 2 : 1);
            const size_t first = !group ? size_t(opaque) : pass == Pass::Coverage ? lockFirst : 0;
            glDrawElements(GL_TRIANGLES, group ? opaque : fibres, GL_UNSIGNED_SHORT,
                           reinterpret_cast<const void*>(first * sizeof(uint16_t)));
            program.set("fringePass", 0);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }

    void draw(Program& current, const Mat& model, unsigned id, const SeoulCast::Expression& e, bool high,
              bool shadow, bool self, V tone, V dye, const SeoulCast::Drape* collar = nullptr,
              Pass pass = Pass::All, const Mat& passLight = {}, const SeoulCast::Rainwear::Rain& rain = {})
    {
        if (pass == Pass::All && high && !shadow && sharpLimit > 0.)
        {
            V center{model.v[3], model.v[7], model.v[11]};
            const auto depth = (center - viewer).dot(forwardAxis);
            if (depth > .18 && depth <= sharpLimit)
            {
                queue.push_back({model, id, e, self, tone, dye, depth, collar, 0, rain});
                pass = Pass::Opaque;
            }
        }
        auto& actor = art.cast.at(id);
        auto& mesh = meshes[id];
        if (shadow)
        {
            current.set("model", model);
            current.set("trees", 0);
            current.set("cutout", 1);
        }
        else
        {
            program.use();
            program.set("model", model);
            program.set("softLocks", int(pass != Pass::All));
            program.set("passLight", passLight);
            program.set("weatherFilm", V{rain.head.x, rain.head.y, rain.head.z});
            const auto style = SeoulCast::features(id);
            program.set("skinStyle", V{style.scatter, style.growth, style.lip});
            program.set("mark", V{style.u, style.v, style.radius});
            program.set("identity", double(id));
            const auto source = SeoulCast::neutralSkin(actor.look.skin);
            program.set("sourceSkin", V{source.x, source.y, source.z});
            program.set("ageMap", double(actor.look.skin % 3));
            program.set("tone", self ? tone : linear(actor.look.complexion));
            program.set("dye", self ? dye : linear(actor.look.pigment));
            const auto a = e.eyeShift(-1.f), b = e.eyeShift(1.f);
            Uniform2f(program.loc("eyeA"), a[0], a[1]);
            Uniform2f(program.loc("eyeB"), b[0], b[1]);
            program.set("environment", 12);
        }
        auto& active = shadow ? current : program;
        active.set("action", V{e.weight[0], e.weight[1], e.weight[2]});
        active.set("crease",
                   V{e.accents[SeoulCast::Knit], e.accents[SeoulCast::Worry], e.accents[SeoulCast::Cheek]});
        active.set("corners", V{e.accents[SeoulCast::Frown], e.accents[SeoulCast::Dimple], e.bias});
        active.set("lidRise", e.lidRise());
        active.set("pressLips", e.weight[SeoulCast::Expression::Press]);
        Uniform2f(active.loc("tongue"), e.tongueTip, e.tongueBack);
        active.set("detail", V{e.weight[3], e.weight[4], actor.look.skin >= 3 ? 1. : 0.});
        auto point = [](SeoulCast::Point p) { return V{p.x, p.y, p.z}; };
        active.set("neck", Mat::axes(point(e.collar[0]), point(e.collar[1]), point(e.collar[2])));
        if (shadow)
            active.set("posed", 1);
        submit(mesh.face, actor, 0, high, shadow, pass);
        active.set("draped", collar ? 1 : 0);
        if (collar)
            Uniform1fv(active.loc("hull[0]"), static_cast<GLsizei>(collar->planes.size()), collar->planes.data());
        active.set("ends", point(e.hair.ends));
        active.set("part", point(e.hair.part));
        active.set("flutter", point(e.hair.flutter));
        if (shadow)
            active.set("posed", 2);
        submit(mesh.hair, actor, actor.look.cut + 1, high, shadow, pass);
        if (high && !shadow && pass != Pass::Opaque)
            wisps(actor, pass);
        if (shadow)
        {
            current.set("posed", 0);
            current.set("trees", 10);
            current.set("cutout", 0);
        }
        else
            current.use();
    }
};
