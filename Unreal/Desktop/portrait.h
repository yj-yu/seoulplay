#pragma once
#include "gl.h"
#include "CastFeatures.h"

// Geometry is uploaded on the first sighting of a person. Blend streams and
// detail/street index buffers are shared by every face with the same topology.
struct Portraits
{
    Program program{"portrait"};
    SeoulCast::Art art;
    struct Mesh
    {
        Geometry face, hair;
    };
    std::array<Mesh, SeoulCast::Last + 1> meshes;
    GLuint atlas{}, pores{}, motion{};
    GLuint indices[SeoulCast::StyleCount + 1][2]{};

    Portraits()
    {
        if (!art.load(bytes("Content/Seoul/Cast/Heads.bin")))
            throw std::runtime_error("Invalid cast geometry");
        atlas = asset(0, "Portrait");
        pores = asset(9, "SkinNormal");
        GenBuffers(1, &motion);
        BindBuffer(GL_ARRAY_BUFFER, motion);
        BufferData(GL_ARRAY_BUFFER, art.head.poses.size() * sizeof(SeoulCast::Blend), art.head.poses.data(),
                   GL_STATIC_DRAW);
    }
    ~Portraits()
    {
        glDeleteTextures(1, &atlas);
        glDeleteTextures(1, &pores);
        DeleteBuffers(1, &motion);
        for (auto& pair : indices)
            DeleteBuffers(2, pair);
    }

    static V linear(unsigned color)
    {
        auto channel = [&](int shift) { return std::pow(((color >> shift) & 255) / 255., 2.2); };
        return {channel(16), channel(8), channel(0)};
    }

    void submit(Geometry& batch, const SeoulCast::Actor& actor, unsigned group, bool high)
    {
        const auto& surface = group ? art.styles[group - 1] : art.head;
        if (!batch.vao)
        {
            using Vertex = SeoulCast::Vertex;
            auto data = surface.vertices(actor);
            batch.start();
            BufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STATIC_DRAW);
            batch.attrib(0, 3, offsetof(Vertex, p), sizeof(Vertex));
            batch.attrib(1, 2, offsetof(Vertex, u), sizeof(Vertex));
            batch.attrib(2, 3, offsetof(Vertex, normal), sizeof(Vertex));
            batch.attrib(3, 2, offsetof(Vertex, kind), sizeof(Vertex));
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
                };
                std::vector<Guide> guides(data.size());
                for (size_t i = 0; i < data.size(); ++i)
                    guides[i] = {flow[i].across.unit(), flow[i].along.unit(),
                                 SeoulCast::HairMotion::bind(data[i].p, actor.look.cut)};
                BindBuffer(GL_ARRAY_BUFFER, batch.buffers[1]);
                BufferData(GL_ARRAY_BUFFER, guides.size() * sizeof(Guide), guides.data(), GL_STATIC_DRAW);
                batch.attrib(4, 3, offsetof(Guide, across), sizeof(Guide));
                batch.attrib(5, 3, offsetof(Guide, along), sizeof(Guide));
                batch.attrib(6, 3, offsetof(Guide, bind), sizeof(Guide));
            }
            else
            {
                BindBuffer(GL_ARRAY_BUFFER, motion);
                for (unsigned j = 0; j < SeoulCast::ActionCount; ++j)
                {
                    batch.attrib(4 + j, 3, j * 6, sizeof(SeoulCast::Blend), GL_BYTE);
                    batch.attrib(4 + SeoulCast::ActionCount + j, 3, j * 6 + 3, sizeof(SeoulCast::Blend),
                                 GL_BYTE);
                }
            }
        }
        BindVertexArray(batch.vao);
        auto& buffer = indices[group][high ? 1 : 0];
        const auto& list = high ? surface.detail : surface.street;
        if (!buffer)
        {
            GenBuffers(1, &buffer);
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);
            BufferData(GL_ELEMENT_ARRAY_BUFFER, list.size() * sizeof(uint16_t), list.data(), GL_STATIC_DRAW);
        }
        else
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);
        glDrawElements(GL_TRIANGLES, GLsizei(list.size()), GL_UNSIGNED_SHORT, nullptr);
    }

    void draw(Program& current, const Mat& model, unsigned id, const SeoulCast::Expression& e, bool high,
              bool shadow, bool self, V tone, V dye)
    {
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
        active.set("pressLips", e.weight[SeoulCast::Expression::Press]);
        active.set("detail", V{e.weight[3], e.weight[4], actor.look.skin >= 3 ? 1. : 0.});
        if (shadow)
            active.set("posed", 1);
        submit(mesh.face, actor, 0, high);
        auto point = [](SeoulCast::Point p) { return V{p.x, p.y, p.z}; };
        active.set("ends", point(e.hair.ends));
        active.set("part", point(e.hair.part));
        active.set("flutter", point(e.hair.flutter));
        if (shadow)
            active.set("posed", 2);
        submit(mesh.hair, actor, actor.look.cut + 1, high);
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
