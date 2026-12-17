// Render through the shipping HDR shader with alternating far depths and
// uniform radiance. At full defocus the background contributes warm light,
// but a one-pixel silhouette from the original depth buffer must disappear.
#include "../Desktop/defocus.h"
#include <cassert>
#include <cstdio>

constexpr int W = 768, H = 432;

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
    GLuint vao;
    GenVertexArrays(1, &vao);
    BindVertexArray(vao);
    Defocus aperture;
    bind(Defocus::Middle, frame);
    bind(Defocus::Distant, distances);
    Program lens{"sky"};
    lens.use();
    lens.set("frame", 0);
    lens.set("depth", 1);
    lens.set("shadow", 2);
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
        glViewport(0, 0, W, H);
        aperture.draw(lens, W, H, 0, focused ? 1.2 : 0.);
        if (focused)
        {
            assert(aperture.ready);
            for (int slot : Defocus::Slot)
            {
                ActiveTexture(GL_TEXTURE0 + slot);
                GLint resident{};
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &resident);
                assert(GLuint(resident) == (slot == Defocus::Middle ? frame : distances));
            }
        }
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
    // Half the view is a lit curtain at 2.3m, alternating one column
    // at a time with the city behind it. At half resolution, each texel
    // sees a whole period. The layers have different colours and the
    // city contains a bright vertical source. The radius must not jump
    // from column to column as the sensor crosses its reflection.
    for (int i = 0; i < area; ++i)
    {
        int x = i % width / scale;
        bool close = x < W / 4, reed = x % 2;
        depth[i] = rawZ(close ? 1.2f : reed ? 2.3f : 88.f);
        int distance = std::abs(x - W / 2);
        colors[4 * i] = close ? (reed ? 212 : 18) : reed ? 13 : (distance < 4 ? 245 : 5);
        colors[4 * i + 1] = close ? 58 : reed ? 66 : 4;
        colors[4 * i + 2] = close ? 18 : reed ? 12 : 124;
    }
    bind(0, frame);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, colors.data());
    GenerateMipmap(GL_TEXTURE_2D);
    bind(1, distances);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
    auto city = draw(true, false), layered = draw(true, true);
    int edge = 0, ripple = 0, peak = 0, subject = 0;
    for (int x = W / 2 - 16; x <= W / 2 + 16; x++)
    {
        int k = 4 * x;
        edge += std::abs(int(city[k]) - city[k + 4]);
        ripple += std::abs(int(layered[k]) - layered[k + 4]);
        peak = std::max(peak, int(layered[k]));
    }
    for (int i = 32; i < 4 * (W / 4 - 16); ++i)
        subject = std::max(subject, std::abs(int(city[i]) - layered[i]));
    std::printf("%dx AA, alternating depths %d / %d, peak %d, in-focus delta %d\n", scale * scale, edge, ripple,
                peak, subject);
    assert(edge > 900 && ripple < edge / 4 && peak > 110 && subject <= 1);
    // Round up both dimensions on an odd resize.
    glViewport(0, 0, W - 1, H - 3);
    aperture.draw(lens, W - 1, H - 3, 0, 1.2);
    assert(aperture.ready && aperture.width == W / 2 && aperture.height == (H - 2) / 2);
    assert(glGetError() == GL_NO_ERROR);
    GLuint images[] = {frame, distances, light};
    glDeleteTextures(3, images);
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
