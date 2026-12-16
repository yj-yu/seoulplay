// Render through the shipping HDR shader with alternating far depths and
// uniform radiance. At full defocus the background contributes warm light,
// but a one-pixel silhouette from the original depth buffer must disappear.
#include "../Desktop/gl.h"
#include <cassert>
#include <cstdio>

constexpr int W = 256, H = 144;

static void check(int scale)
{
    const int width = W * scale, height = H * scale;
    const int area = width * height;
    std::vector<uint8_t> colors(area * 4, 25);
    std::vector<float> depth(area);
    auto rawZ = [](float z) { return (4400.f - 4400.f * .18f / z) / 4399.82f; };
    for (int i = 0; i < area; ++i)
    {
        const int x = i % width / scale;
        float z = x % 2 ? 124.f : 19.f;
        if (x < 32)
            z = 1.2f;
        depth[i] = rawZ(z);
        colors[4 * i + 3] = 255;
    }
    GLuint frame = texture(0, width, height, GL_RGBA16F, colors.data());
    GLuint distances = texture(1, width, height, GL_DEPTH_COMPONENT32F);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
    float white = 1.f;
    GLuint light = texture(2, 1, 1, GL_DEPTH_COMPONENT32F, &white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    GLuint reduced = texture(3, W / 2, H / 2, GL_RGBA16F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    bind(3, 0);

    GLuint vao, buffer;
    GenVertexArrays(1, &vao);
    BindVertexArray(vao);
    GenFramebuffers(1, &buffer);
    BindFramebuffer(GL_FRAMEBUFFER, buffer);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reduced, 0);
    assert(CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    Program lens{"sky"};
    lens.use();
    lens.set("frame", 0);
    lens.set("depth", 1);
    lens.set("shadow", 2);
    lens.set("background", 3);
    lens.set("light", Mat::axes({.001, 0, 0}, {0, .001, 0}, {0, 0, .001}));
    lens.set("front", V{0, 1, 0});
    lens.set("sun", V{0, 1, 0});
    lens.set("across", V{.10, 0, 0});
    lens.set("up", V{0, 0, .06});
    lens.set("weather", 1);
    lens.set("exposure", 1.);
    lens.set("supersampled", int(scale == 2));
    auto draw = [&](bool interior, bool focused) {
        lens.set("indoors", int(interior));
        lens.set("focus", focused ? 1.2 : 0.);
        if (focused)
        {
            bind(3, 0);
            BindFramebuffer(GL_FRAMEBUFFER, buffer);
            glViewport(0, 0, W / 2, H / 2);
            lens.set("filterStage", 1);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            bind(3, reduced);
            GenerateMipmap(GL_TEXTURE_2D);
        }
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, W, H);
        lens.set("filterStage", 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        std::array<uint8_t, W * 4> row{};
        glReadPixels(0, H / 2, W, 1, GL_RGBA, GL_UNSIGNED_BYTE, row.data());
        assert(glGetError() == GL_NO_ERROR);
        return row;
    };
    auto normal = draw(false, false), indoors = draw(true, true), sunset = draw(false, true);
    int high = 0, low = 0, red = 0, blue = 0;
    for (int x = W / 4; x < 3 * W / 4; x += 2)
    {
        int i = 4 * x;
        high += std::abs(normal[i + 4] - normal[i]);
        low += std::abs(sunset[i + 4] - sunset[i]);
        red += sunset[i] - indoors[i];
        blue += sunset[i + 2] - indoors[i + 2];
    }
    std::printf("%dx AA, depth contrast %d / %d, haze %d / %d\n", scale * scale, high, low, red, blue);
    assert(high > W && low < high / 6 && red > W && red > blue);
    assert(std::abs(sunset[48] - indoors[48]) <= 1);
    GLuint images[] = {frame, distances, light, reduced};
    glDeleteTextures(4, images);
    DeleteFramebuffers(1, &buffer);
    DeleteVertexArrays(1, &vao);
}

int main()
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* win = SDL_CreateWindow("Lens test", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(win);
    auto ctx = SDL_GL_CreateContext(win);
    assert(ctx);
    initGL();
    check(1);
    check(2);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
