// Render each district toward City Hall without any full-detail street
// tiles. Far colour must survive, depth must be available to the walker,
// and there must be no sky leaks beneath the surveyed horizon.
#include "../Desktop/horizon.h"
#include <cassert>
#include <cstdio>
namespace
{
constexpr int W = 320, H = 180;
void check()
{
    GLuint frame;
    GenFramebuffers(1, &frame);
    BindFramebuffer(GL_FRAMEBUFFER, frame);
    GLuint color = texture(3, W, H, GL_RGBA16F), z = texture(4, W, H, GL_DEPTH_COMPONENT32F);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
    assert(CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    Horizon distant;
    distant.upload(Horizon::survey());
    CityStream city;
    Camera cam;
    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    std::vector<float> raw(W * H * 4), depth(W * H);
    size_t maxRoofs = 0, leaks = 0;
    auto render = [&](int site, int weather) {
        V eye = at(place(site), 704.);
        cam.view(eye, V{-eye.x, -eye.y, 0.}.norm() - V{0., 0., .26}, double(W) / H, 2.08);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        auto& p = distant.shader;
        p.use();
        p.set("vp", cam.vp);
        p.set("eye", cam.eye);
        p.set("sun", V{-.61, -.57, .91}.norm());
        p.set("weather", weather);
        p.set("cloudDeck", 16);
        distant.draw(cam, city, weather);
        size_t roofs = 0;
        for (auto r : distant.blocks)
            roofs += r.end - r.first;
        maxRoofs = std::max(maxRoofs, roofs);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_FLOAT, raw.data());
        glReadPixels(0, 0, W, H, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
        assert(glGetError() == GL_NO_ERROR);
        uint32_t sky = 0, earth = 0;
        double green = 0.;
        for (size_t i = 0; i < depth.size(); ++i)
        {
            assert(depth[i] == 1.f);
            for (int c = 0; c < 4; ++c)
                assert(std::isfinite(raw[i * 4 + c]) && raw[i * 4 + c] >= 0.f);
            if (raw[4 * i + 3] > .99f)
            {
                ++earth;
                green += raw[4 * i + 1];
            }
            else
            {
                ++sky;
                if (i < W * H / 3)
                    ++leaks;
            }
        }
        assert(sky > W && earth > W * H / 2);
        return green / earth;
    };
    double green = 0;
    for (int i = DistrictStart; i < SiteCount; i++)
        green += render(i, 0);
    auto day = render(3, 0), night = render(3, 3);
    std::printf("25 districts: mean %.3f, day %.4f night %.4f, %zu roofs max, %zu lower sky samples\n",
                green / (SiteCount - DistrictStart), day, night, maxRoofs, leaks);
    assert(day > night * 1.5 && maxRoofs > 5000 && maxRoofs < 200000 && leaks < 16);
    // The two glass lanterns must remain identifiable through the
    // distant-only pass with no streamed block behind them.
    auto gallery = [&](V target, double distance) {
        V eye = target + V{0., distance, 0.};
        cam.view(eye, (target - eye).norm(), double(W) / H, 2.56);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        auto& p = distant.shader;
        p.use();
        p.set("vp", cam.vp);
        p.set("eye", cam.eye);
        p.set("weather", 3);
        distant.draw(cam, city, 3);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_FLOAT, raw.data());
        float brightest = 0.f;
        size_t lit = 0;
        for (int y = H / 2 - 13; y <= H / 2 + 13; ++y)
            for (int x = W / 2 - 7; x <= W / 2 + 7; ++x)
            {
                auto pixel = &raw[(y * W + x) * 4];
                assert(std::isfinite(pixel[0] + pixel[1] + pixel[2]));
                brightest = std::max(brightest, pixel[2]);
                if (pixel[2] > .18f)
                    ++lit;
            }
        std::printf("Crown from %.0fm: %zu lights, %.3f peak blue\n", distance, lit, brightest);
        assert(lit >= 5 && brightest > .26f);
    };
    gallery({900., 1697.52, 412.}, 480.);
    gallery({10985.6, 5991.3, 544.}, 790.);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteTextures(1, &color);
    glDeleteTextures(1, &z);
    DeleteFramebuffers(1, &frame);
}
} // namespace

int main()
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Distant city test", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto ctx = SDL_GL_CreateContext(window);
    assert(ctx);
    initGL();
    check();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
