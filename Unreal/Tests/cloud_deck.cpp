// A real GL readback of the projection and the matching ground illumination.
// No city mesh or player profile is necessary.
#include "../Desktop/cloud_deck.h"
#include <cassert>
#include <cstdio>

namespace
{
constexpr int W = 256, H = 256;
using Buffer = std::vector<float>;
void check()
{
    GLuint vao;
    GenVertexArrays(1, &vao);
    CloudDeck deck;
    const V gangnam{4383.5, 7600., 33.};
    const V daylight = V{-.61, -.57, .91}.norm();
    auto render = [&](V eye, double time, int weather = 0, int edge = W) {
        auto sun = weather == 1 ? V{-.84, -.34, .31}.norm() : daylight;
        deck.update(vao, eye, sun, weather, time, 1280, edge * 9 / 4);
        assert(!deck.failed && deck.edge == edge);
        assert(glGetError() == GL_NO_ERROR);
    };
    auto read = [&](bool ground = false) {
        int n = ground ? deck.edge / 4 : deck.edge;
        int x = ground ? deck.current * n : 0;
        int y = ground ? 2 * deck.edge : deck.current * n;
        Buffer image(n * n * 4);
        BindFramebuffer(GL_FRAMEBUFFER, deck.frame);
        glReadPixels(x, y, n, n, GL_RGBA, GL_FLOAT, image.data());
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        assert(glGetError() == GL_NO_ERROR);
        for (float v : image)
            assert(std::isfinite(v) && v >= 0.f && v < 24.f);
        return image;
    };
    auto opacity = [](const Buffer& p) {
        double sum = 0;
        for (size_t i = 3; i < p.size(); i += 4)
        {
            assert(p[i] <= 1.f);
            sum += 1. - p[i];
        }
        return sum / (p.size() / 4);
    };
    auto energy = [](const Buffer& p) {
        double sum = 0;
        for (size_t i = 1; i < p.size(); i += 4)
            sum += p[i];
        return sum / (p.size() / 4);
    };
    render(gangnam, 0.);
    const auto day = read(), shadow = read(true);
    double cover = opacity(day), shade = opacity(shadow);
    std::printf("Clear cloud cover %.3f, projected attenuation %.3f\n", cover, shade);
    assert(cover > .08 && cover < .82 && shade > .02 && shade < .95);
    // The horizon must remain continuous across all four sides.
    for (int i = 0; i < W; ++i)
        for (int j : {i, i * W, i * W + W - 1, i + W * (H - 1)})
            assert(day[4 * j + 3] == 1.f && day[4 * j] == 0.f);
    // Pan and wind transport the current cover while the second page
    // is rebuilt. A partial render must never alter the visible page.
    V next = gangnam + V{29., -12., 6.};
    for (int i = 0; i < 38 && !deck.ready; ++i)
    {
        render(next, .01 * i);
        assert(!deck.current && deck.blend == 0.);
    }
    assert(deck.ready && read() == day && read(true) == shadow);
    render(next, .47);
    assert(deck.blend > 0. && deck.blend < 1.);
    for (int i = 1; i <= 4; ++i)
        render(next, .47 + .1 * i);
    assert(deck.current == 1 && read() != day && read(true) != shadow);
    // Weather and teleports must replace the projection without a crossfade.
    render(next, .87, 1);
    assert(deck.current == 0 && !deck.ready && deck.row == 0 && read() != day);
    render(next, .87, 2);
    double wet = opacity(read());
    render(next, .87, 3);
    auto night = read();
    std::printf("Rain cover %.3f, scattered green day %.4f / night %.4f\n", wet, energy(day), energy(night));
    assert(wet > cover + .23 && energy(day) > 5. * energy(night));
    render(next + V{-9825., 2048., 0.}, .88, 3);
    assert(deck.row == 0 && read() != night);
    render(gangnam, 0.);
    assert(read() == day && read(true) == shadow);
    // A 30 Hz flight at boost speed should amortise updates and finish
    // them before a forced teleport refresh, even when climbing.
    int swaps = 0;
    for (int i = 1; i <= 90; ++i)
    {
        int page = deck.current;
        render(gangnam + V{8. * i, 0., 6. * i}, double(i) / 30.);
        if (page != deck.current)
            ++swaps;
        else
            assert(deck.row > 0);
    }
    std::printf("Boost flight completed %d gradual transitions\n", swaps);
    assert(swaps >= 4);
    render({0., 0., 1450.}, 4., 0, 128);
    assert(read().size() == 128 * 128 * 4 && deck.row == 0);
    render(gangnam, 0.);
    assert(read() == day);
    DeleteVertexArrays(1, &vao);
}
} // namespace

int main()
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Cloud deck test", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto ctx = SDL_GL_CreateContext(window);
    assert(ctx);
    initGL();
    check();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
