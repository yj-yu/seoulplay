// Use the actual HDR render target and scatter path, including a resize
// and a return to normal play after a supersampled photo.
#include "../Desktop/bloom.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
constexpr int W = 256, H = 192;
void check()
{
    GLuint vao;
    GenVertexArrays(1, &vao);
    GLuint sign = texture(0, 1, 1, GL_RGBA8);
    Bloom bloom;
    auto render = [&](int w, int h, int scale, bool lit, bool poison = false) {
        int ws = w * scale, hs = h * scale;
        std::vector<float> pixels(ws * hs * 4, .08f);
        if (lit)
            for (int y = 0; y < hs; ++y)
                for (int x = 0; x < ws; ++x)
                {
                    if (std::abs(2 * x + 1 - ws) >= 4 * scale || std::abs(2 * y + 1 - hs) >= 4 * scale)
                        continue;
                    auto* dst = &pixels[(y * ws + x) * 4];
                    dst[0] = .75f;
                    dst[1] = 6.f;
                    dst[2] = 1.5f;
                }
        if (poison)
        {
            pixels[4 * ws + 4] = std::numeric_limits<float>::quiet_NaN();
            pixels[4 * (ws + 5) + 1] = std::numeric_limits<float>::infinity();
            pixels[4 * (ws + 9) + 2] = -std::numeric_limits<float>::infinity();
        }
        GLuint source = texture(3, ws, hs, GL_RGBA16F);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, ws, hs, GL_RGBA, GL_FLOAT, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        assert(bloom.filter(source, vao, w, h, scale == 2, 3));
        int width = (w + 1) / 2, height = (h + 1) / 2;
        assert(bloom.level[0].w == width && bloom.level[0].h == height);
        assert(bloom.count > 0 && bloom.count <= Bloom::Steps);
        pixels.resize(width * height * 4);
        glReadPixels(0, 0, width, height, GL_RGBA, GL_FLOAT, pixels.data());
        bloom.restore();
        GLint resident = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &resident);
        assert(GLuint(resident) == sign);
        assert(!glIsEnabled(GL_BLEND));
        glDeleteTextures(1, &source);
        assert(glGetError() == GL_NO_ERROR);
        double energy = 0;
        for (auto v : pixels)
            assert(std::isfinite(v) && v >= 0 && v < 12);
        for (int i = 0; i < width * height; ++i)
            energy += pixels[4 * i + 1];
        if (!lit)
            assert(energy == 0.);
        if (lit && w == W && h == H)
        {
            auto sample = [&](int x, int y, int c = 1) {
                return pixels[((height / 2 + y) * width + width / 2 + x) * 4 + c];
            };
            std::printf("HDR %dx%d x%d, energy %.4f / centre %.4f / tail %.6f\n", w, h, scale, energy,
                        sample(0, 0), sample(10, 0));
            assert(sample(0, 0) > 3 && sample(10, 0) > .0001f);
            // A green light should not bleach into white dots. Inspect
            // both axes and the diagonal for rings or satellite peaks.
            assert(std::abs(8 * sample(0, 0, 0) - sample(0, 0)) < .08);
            assert(std::abs(4 * sample(0, 0, 2) - sample(0, 0)) < .12);
            for (int i = 1; i < 32; ++i)
            {
                assert(sample(i, 0) <= sample(i - 1, 0) + 1.e-5f);
                assert(sample(0, i) <= sample(0, i - 1) + 1.e-5f);
                assert(sample(i, i) <= sample(i - 1, i - 1) + 1.e-5f);
                assert(std::abs(sample(-i - 1, 0) - sample(i, 0)) < .002f);
            }
        }
        return energy;
    };
    render(W, H, 1, false);
    double base = render(W, H, 1, true);
    assert(base > 25. && base < 55.);
    assert(std::abs(render(W, H, 2, true) - base) < .01 * base);
    render(W, H, 2, false);
    render(W, H, 1, false, true);
    assert(std::abs(render(W, H, 2, true, true) - base) < .01 * base);
    assert(render(W + 1, H + 1, 1, true) > 0.);
    render(1, 1, 2, false);
    assert(bloom.count == 1);
    assert(render(W, H, 1, true) == base);
    bloom.release();
    assert(render(W, H, 1, true) == base);
    bloom.release();
    DeleteFramebuffers(1, &bloom.frame);
    glDeleteTextures(1, &sign);
    DeleteVertexArrays(1, &vao);
}
} // namespace

int main()
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Bloom test", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto ctx = SDL_GL_CreateContext(window);
    assert(ctx);
    initGL();
    check();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
