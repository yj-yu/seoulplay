#pragma once
#include "humpback.h"
#include "wave_hall.h"

// Render the artwork once, in linear HDR, then let the main camera, the
// six reflection faces and shop windows all sample this same instant.
struct TidePool
{
    Program sea{"current", false}, breach{"cetacean", false}, school{"shoal", false};
    Geometry animal;
    GLuint frame = 0, film = 0, z = 0;
    int width = 0;
    ~TidePool()
    {
        if (frame)
            DeleteFramebuffers(1, &frame);
        if (film)
            glDeleteTextures(1, &film);
        if (z)
            glDeleteTextures(1, &z);
    }
    void sculpt()
    {
        Rorqual::Sculpture whale;
        whale.build();
        using Vertex = Rorqual::Vertex;
        animal.start();
        BufferData(GL_ARRAY_BUFFER, whale.vertices.size() * sizeof(Vertex), whale.vertices.data(),
                   GL_STATIC_DRAW);
        animal.attrib(0, 3, 0, sizeof(Vertex));
        animal.attrib(1, 3, offsetof(Vertex, nx), sizeof(Vertex));
        animal.attrib(2, 2, offsetof(Vertex, along), sizeof(Vertex));
        animal.attrib(3, 1, offsetof(Vertex, part), sizeof(Vertex));
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, animal.buffers[1]);
        BufferData(GL_ELEMENT_ARRAY_BUFFER, whale.indices.size() * sizeof(uint32_t), whale.indices.data(),
                   GL_STATIC_DRAW);
        animal.count = animal.casters = int(whale.indices.size());
    }

    void render(GLuint triangle, int size, double time, V vantage, int story = 0, double pulse = 1.)
    {
        if (!animal.count)
            sculpt();
        ActiveTexture(GL_TEXTURE0);
        GLint previous = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        if (!frame)
            GenFramebuffers(1, &frame);
        BindFramebuffer(GL_FRAMEBUFFER, frame);
        int h = size * 9 / 16;
        if (width != size)
        {
            if (film)
                glDeleteTextures(1, &film);
            if (z)
                glDeleteTextures(1, &z);
            z = texture(0, size, h, GL_DEPTH_COMPONENT32F);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
            film = texture(0, size, h, GL_R11F_G11F_B10F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, film, 0);
            if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Incomplete tide display");
            width = size;
        }
        glViewport(0, 0, size, h);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);
        V lamp = story == 2 ? V{5.96, 2.623, 1.35} : V{2.22, 3.91, 4.466};
        sea.use();
        sea.set("seconds", time);
        sea.set("lamp", lamp);
        sea.set("vantage", vantage);
        sea.set("pass", 0);
        sea.set("pulse", pulse);
        BindVertexArray(triangle);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);
        school.use();
        school.set("ocean", 0);
        school.set("seconds", time);
        school.set("vantage", vantage);
        school.set("recovered", story);
        DrawArraysInstanced(GL_TRIANGLES, 0, 216, story == 2 ? 192 : 62);
        breach.use();
        breach.set("ocean", 0);
        breach.set("vantage", vantage);
        breach.set("seconds", time);
        breach.set("lamp", lamp);
        breach.set("juvenile", 0);
        animal.draw();
        if (story == 1)
        {
            breach.set("juvenile", 1);
            animal.draw();
        }
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        sea.use();
        sea.set("pass", 1);
        BindVertexArray(triangle);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDisable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_DEPTH_TEST);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        bind(0, film);
        GenerateMipmap(GL_TEXTURE_2D);
        bind(0, GLuint(previous));
    }
};

// The sculpture and the light box use different draw programs. No new
// texture unit is reserved by the street materials, which can use all 16.
struct TideDisplay
{
    Program screen{"marquee"};
    TidePool installation;
    Geometry panel;
    double last = -100.;
    int previousStory = -1;
    bool watched = false;
    bool active = false;
    void update(GLuint triangle, const Camera& camera, bool nearby, bool high, double time, int story = 0,
                double pulse = 1.)
    {
        V delta = camera.eye - WaveHall::centre;
        double range = std::sqrt(delta.dot(delta));
        active = nearby && range < 475.;
        if (!active)
            return;
        if (!panel.count)
        {
            auto m = WaveHall::glass();
            panel.load(m, 0, 0);
        }
        bool visible = camera.visible(WaveHall::centre, 19.);
        double interval = visible ? (range < 88. ? 0. : range < 187. ? .066 : .16) : .5;
        if (visible == watched && story == previousStory && time >= last && time - last < interval)
            return;
        double size = camera.scale * 44. / std::max(range, 8.);
        int width = size > 1.25 ? (high ? 1664 : 1152) : size > .51 ? 768 : 352;
        // A glance away still feeds the cubemap without reallocating the
        // target. Hysteresis prevents churn near both resolution thresholds.
        if (!visible)
            width = installation.film ? installation.width : 352;
        else if (installation.width == 768 && size > .48 && size < 1.31)
            width = 768;
        else if (installation.width == 352 && size < .546)
            width = 352;
        else if (installation.width > 768 && size > 1.16)
            width = high ? 1664 : 1152;
        previousStory = story;
        watched = visible;
        auto n = delta.norm();
        V vantage{std::clamp(.88 * n.x + .48 * n.y, -.73, .73), std::clamp(n.z + .42, -.44, .41), 0.};
        installation.render(triangle, width, time, vantage, story, pulse);
        last = time;
    }
    void draw(const Mat& vp, V eye, V sun, int weather)
    {
        if (!active)
            return;
        ActiveTexture(GL_TEXTURE0);
        GLint previous = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        bind(0, installation.film);
        screen.use();
        screen.set("movie", 0);
        screen.set("eye", eye);
        screen.set("vp", vp);
        screen.set("weather", weather);
        screen.set("sun", sun);
        panel.draw();
        bind(0, GLuint(previous));
    }
};
