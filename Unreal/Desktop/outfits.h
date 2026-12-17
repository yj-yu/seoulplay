#pragma once
#include "gl.h"
#include "CastActing.h"
#include "CastDrape.h"
#include "CastRain.h"

// Keep the original joint transforms for gestures, instruments and props.
// A single skinned draw interpolates the surface between those same pivots.
struct Outfits
{
    using Matrices = std::array<Mat, SeoulCast::JointCount>;
    Program cloth{"cloth"};
    SeoulCast::Wardrobe art;
    // Lazy meshes are shared by every person who wears the same grade.
    // Generate both LODs on the same fitted surface. No per-frame re-fit.
    static constexpr unsigned Variants = SeoulCast::Sections * SeoulCast::Cut::Count;
    std::array<Geometry, Variants> buffers;
    GLuint fabric{}, relief{};
    std::array<std::unique_ptr<SeoulCast::Drape>, Variants> collars;
    const SeoulCast::Drape* collar(unsigned cut, unsigned style, SeoulCast::Kit kit, unsigned person)
    {
        if (!SeoulCast::Drape::needed(cut))
            return nullptr;
        const unsigned grade = SeoulCast::Cut::forPerson(person);
        auto& hull = collars[grade * SeoulCast::Sections + SeoulCast::section(style, kit)];
        if (!hull)
        {
            hull = std::make_unique<SeoulCast::Drape>();
            hull->fit(art, style, kit, grade);
        }
        return hull.get();
    }
    Outfits()
    {
        if (!art.load(bytes("Content/Seoul/Cast/Wardrobe.bin")))
            throw std::runtime_error("Invalid wardrobe");
        fabric = asset(1, "Cloth");
        relief = asset(6, "ClothNormal");
    }
    ~Outfits()
    {
        glDeleteTextures(1, &fabric);
        glDeleteTextures(1, &relief);
    }
    static Mat skinMatrix(Mat transform, unsigned bone)
    {
        auto p = SeoulCast::pivots[bone];
        return transform * Mat::axes({1, 0, 0}, {0, 1, 0}, Up, {-p.x, -p.y, -p.z});
    }
    void upload(unsigned outfit, unsigned grade, Geometry& geo)
    {
        using Vertex = SeoulCast::ClothVertex;
        const auto& src = art.sets[outfit];
        std::vector<Vertex> fitted;
        const auto* data = src.vertices.data();
        if (grade)
        {
            fitted = src.vertices;
            const auto pattern = SeoulCast::Cut::measure(grade);
            for (auto& v : fitted)
                pattern.fit(v);
            data = fitted.data();
        }
        geo.start();
        BufferData(GL_ARRAY_BUFFER, src.vertices.size() * sizeof(Vertex), data, GL_STATIC_DRAW);
        geo.attrib(0, 3, offsetof(Vertex, p), sizeof(Vertex), GL_SHORT);
        geo.attrib(1, 3, offsetof(Vertex, n), sizeof(Vertex), GL_SHORT);
        geo.attrib(2, 2, offsetof(Vertex, u), sizeof(Vertex), GL_UNSIGNED_SHORT);
        geo.attrib(3, 4, offsetof(Vertex, joints), sizeof(Vertex), GL_UNSIGNED_BYTE);
        geo.attrib(4, 4, offsetof(Vertex, weights), sizeof(Vertex), GL_UNSIGNED_BYTE);
        geo.attrib(5, 3, offsetof(Vertex, type), sizeof(Vertex), GL_UNSIGNED_BYTE);
        std::vector<uint16_t> indices = src.detail;
        indices.insert(indices.end(), src.street.begin(), src.street.end());
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, geo.buffers[1]);
        BufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint16_t), indices.data(), GL_STATIC_DRAW);
    }
    void draw(Program& current, unsigned outfit, const Matrices& pose, V pigment, V skin, int weave,
              int hiddenHands, bool detailed, SeoulCast::Kit kit = SeoulCast::Kit::None, double left = .0,
              double right = .0, unsigned person = 0, const SeoulCast::Acting::Hands& hands = {},
              const Mat& passLight = {}, const SeoulCast::Rainwear::Rain& rain = {}, V uniform = {})
    {
        cloth.use();
        cloth.set("passLight", passLight);
        cloth.set("shiftKit", uniform);
        cloth.set("weatherFilm", V{rain.head.x, rain.head.y, rain.head.z});
        cloth.set("coatRain", V{rain.coat.x, rain.coat.y, rain.coat.z});
        cloth.set("pigment", pigment);
        const unsigned wash = SeoulCast::trouserColor(person);
        auto channel = [&](unsigned shift) { return std::pow(((wash >> shift) & 255u) / 255., 2.2); };
        cloth.set("wash", V{channel(16), channel(8), channel(0)});
        cloth.set("skinTone", skin);
        cloth.set("weave", weave);
        cloth.set("silk", int(SeoulCast::tieSilk(person)));
        cloth.set("pattern", int(outfit / 2));
        cloth.set("hiddenHands", hiddenHands);
        static_assert(sizeof(Mat) == 16 * sizeof(float));
        static_assert(SeoulCast::SkinJoints == 44);
        std::array<Mat, SeoulCast::SkinJoints> bones;
        std::copy(pose.begin(), pose.end(), bones.begin());
        auto axis = [](SeoulCast::Point v) { return V{v.x, v.y, v.z}; };
        for (unsigned side = 0; side < 2; ++side)
        {
            auto palm = hands.palm[side];
            palm.curl = side ? right : left;
            auto hand = SeoulCast::Acting::articulate(art.hands[outfit & 1u], side, palm, bool(outfit & 1u));
            for (unsigned i = 0; i < hand.size(); ++i)
            {
                const auto& m = hand[i];
                bones[SeoulCast::wrist(side) + i] =
                    pose[6 + side * 5] * Mat::axes(axis(m.axisX), axis(m.axisY), axis(m.axisZ), axis(m.offset));
            }
        }
        UniformMatrix4fv(cloth.loc("bones[0]"), GLsizei(bones.size()), GL_TRUE, bones.front().v);
        const unsigned grade = SeoulCast::Cut::forPerson(person);
        auto submit = [&](unsigned id) {
            auto& geo = buffers.at(grade * SeoulCast::Sections + id);
            if (!geo.vao)
                upload(id, grade, geo);
            const auto& shape = art.sets[id];
            BindVertexArray(geo.vao);
            auto offset = detailed ? size_t(0) : shape.detail.size() * sizeof(uint16_t);
            glDrawElements(GL_TRIANGLES, GLsizei((detailed ? shape.detail : shape.street).size()),
                           GL_UNSIGNED_SHORT, reinterpret_cast<const void*>(offset));
        };
        submit(outfit);
        if (kit != SeoulCast::Kit::None)
            submit(SeoulCast::section(outfit, kit));
        current.use();
    }
};
