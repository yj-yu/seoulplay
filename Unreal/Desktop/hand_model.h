#pragma once
#include "gl.h"
#include "HapticHand.h"

// One static vertex buffer. All seventeen joint matrices are local to
// the 47 cm demonstration model, keeping sub-millimetre cable detail.
struct HandModel
{
    Program shader{"haptic"};
    Geometry piece;
    static V point(SeoulCast::Point p) { return {p.x, p.y, p.z}; }
    static V base() { return at(Metro::Haeon::place(Metro::Haeon::spindle), Metro::Haeon::level + 1.13); }
    HandModel()
    {
        using namespace SeoulCast::Haptic;
        auto model = build();
        piece.start();
        constexpr int stride = sizeof(SeoulCast::Haptic::Vertex);
        static_assert(stride == 36);
        BufferData(GL_ARRAY_BUFFER, model.vertices.size() * stride, model.vertices.data(), GL_STATIC_DRAW);
        piece.attrib(0, 3, 0, stride);
        piece.attrib(1, 3, 12, stride);
        piece.attrib(2, 3, 24, stride);
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, piece.buffers[1]);
        piece.casters = piece.count = int(model.indices.size());
        BufferData(GL_ELEMENT_ARRAY_BUFFER, piece.count * 4, model.indices.data(), GL_STATIC_DRAW);
    }

    void draw(const Camera& cam, const SeoulCast::Haptic::Signal& input, double clock)
    {
        using namespace SeoulCast::Haptic;
        const auto pose = articulate(input);
        std::array<Mat, joints> transform;
        for (int i = 0; i < joints; i++)
        {
            auto& f = pose[i];
            transform[i] = Mat::axes(point(f.axisX), point(f.axisY), point(f.axisZ), point(f.offset));
        }
        static_assert(sizeof(Mat) == 16 * sizeof(float));
        UniformMatrix4fv(shader.loc("joint[0]"), joints, GL_TRUE, transform[0].v);
        shader.set("environment", 12);
        shader.set("offset", base() - cam.eye);
        shader.set("tick", clock);
        shader.set("tensionA", V{input.flex[0], input.flex[1], input.flex[2]});
        shader.set("tensionB", V{input.flex[3], input.flex[4], 0});
        piece.draw();
    }
};
