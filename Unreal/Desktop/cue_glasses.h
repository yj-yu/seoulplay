#pragma once
#include "gl.h"
#include "flight_display.h"
#include "CueFrame.h"

struct CueGlasses
{
    Program program{"cueglass", false};
    Geometry frame;

    void prepare()
    {
        if (frame.vao)
            return;
        using namespace SeoulCast::Optic;
        Frame shape;
        frame.start();
        frame.attrib(0, 3, offsetof(SeoulCast::Optic::Vertex, x), sizeof(SeoulCast::Optic::Vertex));
        frame.attrib(1, 3, offsetof(SeoulCast::Optic::Vertex, nx), sizeof(SeoulCast::Optic::Vertex));
        frame.attrib(2, 3, offsetof(SeoulCast::Optic::Vertex, u), sizeof(SeoulCast::Optic::Vertex));
        frame.casters = shape.solid;
        frame.count = int(shape.mesh.size());
        BufferData(GL_ARRAY_BUFFER, frame.count * sizeof(SeoulCast::Optic::Vertex), shape.mesh.data(),
                   GL_STATIC_DRAW);
    }
    void castShadow(Program& shader, const Mat& model)
    {
        prepare();
        shader.set("model", model);
        BindVertexArray(frame.vao);
        glDrawArrays(GL_TRIANGLES, 0, frame.casters);
    }
    void draw(const Mat& model, const Camera& cam, const FlightStory& q, const FlightDisplay& lamps,
              int weather, V sun, bool mirror)
    {
        prepare();
        program.use();
        program.set("model", model);
        program.set("vp", cam.vp);
        program.set("eye", cam.eye);
        program.set("sun", sun);
        program.set("weather", weather);
        program.set("river", at(HanStage::out));
        program.set("along", at(HanStage::along));
        program.set("environment", 12);
        program.set("formation", FlightDisplay::unit);
        bool reflect = lamps.reflecting && !mirror;
        program.set("facet", int(reflect));
        program.set("inspect", q.inspecting() ? 1. : 0.);
        program.set("echo", q.inspecting()
                                ? V{CueScan::strength(0, q.scan.cursor), CueScan::strength(1, q.scan.cursor),
                                    CueScan::strength(2, q.scan.cursor)}
                                : V{});
        program.set("marked", int(q.isolated));
        if (reflect)
            bind(FlightDisplay::unit, lamps.eyeFilm);
        BindVertexArray(frame.vao);
        glDrawArrays(GL_TRIANGLES, 0, frame.casters);

        // Preserve the deferred material code of the skin behind each
        // lens. Its independent radiance is already premultiplied.
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_TRIANGLES, frame.casters, frame.count - frame.casters);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
