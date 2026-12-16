// Headless offscreen check for the actual curve, rig and LED render target.
// Run with the same flags and SDL configuration as bay_lighting.cpp.
#include "../Desktop/tide_pool.h"
#include "../Desktop/walk_camera.h"
#include <cassert>
#include <iostream>

static void hull()
{
    Rorqual::Sculpture whale;
    whale.build();
    std::array<int, 8> surfaces{};
    for (const auto& v : whale.vertices)
    {
        assert(std::isfinite(v.x + v.y + v.z + v.along + v.angle));
        assert(std::abs(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz - 1.f) < 1.e-5);
        ++surfaces.at(unsigned(v.part));
    }
    assert(whale.indices.size() / 3 > 65000);
    for (int n : surfaces)
        assert(n > 0);
    for (auto i : whale.indices)
        assert(i < whale.vertices.size());

    auto panel = WaveHall::glass();
    assert(panel.indices.size() == 6 * WaveHall::sections);
    double arc = 0;
    for (size_t i = 0; i < panel.vertices.size(); i += 2)
    {
        const auto& low = panel.vertices[i];
        const auto& high = panel.vertices[i + 1];
        assert(low.v == 0 && high.v == 1 && low.u == high.u);
        assert(std::abs(high.p.h - low.p.h - WaveHall::height) < .001);
        if (i)
        {
            const auto& prev = panel.vertices[i - 2];
            assert(prev.u < low.u);
            arc += std::hypot(low.p.x - prev.p.x, low.p.z - prev.p.z);
        }
    }
    assert(panel.vertices.front().u == 0 && panel.vertices.back().u == 1 && arc > 28. && arc < 34.);
    Tile empty;
    WaveHall::bezel(empty);
    assert(empty.meshes[Solid].vertices.empty());
    std::cout << "Gangnam screen " << arc << " x " << WaveHall::height << " m, " << whale.indices.size() / 3
              << " whale faces\n";

    struct Court : AfterRain::Surface
    {
        bool clear(Pos, double, bool) const override { return true; }
        double elevation(Pos) const override { return 31.; }
        bool offRoad(Pos) const override { return true; }
    } city;
    // The third-person boom used to bottom out and cancel upward tilt.
    WalkCamera follow;
    Camera c;
    double last = -1;
    for (int step = 0; step <= 114; step++)
    {
        follow.frame(c, city, {}, 31., .2, -.01 * step, 16. / 9., 0, 0, step * .03);
        assert(c.front.z > last && c.eye.z >= 31.43);
        last = c.front.z;
    }
    assert(last > .89);
}

static void photography()
{
    GLuint vao;
    GenVertexArrays(1, &vao);
    GLuint previous = texture(0, 4, 4, GL_RGB8);
    TidePool pool;
    using Buffer = std::vector<float>;
    auto run = [&](double t, double side, int story, double pulse = 1.) {
        pool.render(vao, 384, t, {side, .06, 0}, story, pulse);
        GLint binding = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
        assert(GLuint(binding) == previous && glIsEnabled(GL_DEPTH_TEST) && !glIsEnabled(GL_BLEND));
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &binding);
        assert(!binding);
        BindFramebuffer(GL_FRAMEBUFFER, pool.frame);
        Buffer rgb(384 * 216 * 3);
        glReadPixels(0, 0, 384, 216, GL_RGB, GL_FLOAT, rgb.data());
        assert(glGetError() == GL_NO_ERROR);
        double total = 0.;
        for (auto v : rgb)
        {
            assert(std::isfinite(v) && v >= 0.);
            total += v;
        }
        assert(total / rgb.size() > .025 && total / rgb.size() < 1.28);
        return rgb;
    };
    auto changed = [](const Buffer& a, const Buffer& b) {
        size_t n = 0;
        for (size_t i = 0; i < a.size(); i += 3)
            n += std::abs(a[i] - b[i]) + std::abs(a[i + 1] - b[i + 1]) + std::abs(a[i + 2] - b[i + 2]) > .07;
        return n;
    };
    auto sea = run(3.1, 0, 0);
    assert(sea == run(3.1, 0, 0));
    assert(changed(sea, run(3.1, .52, 0)) > 7000);
    assert(changed(sea, run(4.32, 0, 0)) > 18000);
    assert(changed(sea, run(3.1, 0, 1)) > 800);
    assert(changed(sea, run(3.1, 0, 2)) > 11000);
    assert(changed(sea, run(3.1, 0, 0, .18)) > 350);
    std::cout << "Verified both installations, sound pulse, animation, parallax and GL state\n";
    glDeleteTextures(1, &previous);
    DeleteVertexArrays(1, &vao);
}

int main()
{
    hull();
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Soundings", 0, 0, 384, 216, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto ctx = SDL_GL_CreateContext(window);
    assert(ctx);
    initGL();
    photography();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
