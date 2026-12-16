// Exercise the same projection included in city.frag and in the Wall and
// Office materials. No art or customer profile is needed for these probes.
#include "../Desktop/gl.h"
#include <cassert>
#include <cstdio>

namespace
{
constexpr int W = 512, H = 256;
using Buffer = std::vector<float>;
GLuint projection()
{
    const auto body = bytes("Desktop/shaders/bay.glsl");
    const auto skin = bytes("Desktop/shaders/elevation.glsl");
    std::string test = R"(#version 330
uniform float clockTime, footprint, office, night, mask, address;
uniform vec3 look;
out vec4 frag;
vec4 elevation(vec2 BayUV,float Address,vec3 Painted,float Aperture,vec2 Deriv){
)" + std::string(skin.begin(), skin.end()) +
                       R"(
}
vec3 bay(vec2 BayUV, vec3 ToViewer, float Clock, float Office, float NightLevel,
         float Glazing, float Footprint, float Address) {
)" + std::string(body.begin(), body.end()) +
                       R"(
}
void main(){
    vec2 bayUV = gl_FragCoord.xy/vec2(24.,32.);
    vec4 front=elevation(bayUV,address,vec3(.3),mask,vec2(footprint));
    frag=vec4(bay(bayUV,look,clockTime,office,night,front.a*front.a,footprint,address),front.a);
}
)";
    GLuint program = CreateProgram();
    for (int type : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER})
    {
        GLuint shader = CreateShader(type);
        const char* source =
            type == GL_FRAGMENT_SHADER
                ? test.c_str()
                : "#version 330\nvoid "
                  "main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.);}";
        ShaderSource(shader, 1, &source, nullptr);
        CompileShader(shader);
        GLint ok = 0;
        GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char report[2048]{};
            GetShaderInfoLog(shader, sizeof report, nullptr, report);
            throw std::runtime_error(report);
        }
        AttachShader(program, shader);
        DeleteShader(shader);
    }
    LinkProgram(program);
    GLint linked = 0;
    GetProgramiv(program, GL_LINK_STATUS, &linked);
    assert(linked);
    return program;
}

void check()
{
    GLuint vao, buffer;
    GenVertexArrays(1, &vao);
    BindVertexArray(vao);
    auto program = projection();
    UseProgram(program);
    auto image = texture(0, W, H, GL_RGBA16F);
    GenFramebuffers(1, &buffer);
    BindFramebuffer(GL_FRAMEBUFFER, buffer);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image, 0);
    assert(CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glViewport(0, 0, W, H);
    auto render = [&](float night, float time, float office, float angle, float size, float mask = 1.f,
                      float address = 0.f) {
        auto uniform = [&](const char* name, float value) {
            Uniform1f(GetUniformLocation(program, name), value);
        };
        uniform("night", night);
        uniform("clockTime", time);
        uniform("office", office);
        uniform("footprint", size);
        uniform("mask", mask);
        uniform("address", address);
        Uniform3f(GetUniformLocation(program, "look"), angle, -.072f, 1.f - std::abs(angle));
        glDrawArrays(GL_TRIANGLES, 0, 3);
        Buffer data(W * H * 4);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_FLOAT, data.data());
        assert(glGetError() == GL_NO_ERROR);
        for (float value : data)
            assert(std::isfinite(value) && value >= 0.f && value < 4.f);
        return data;
    };
    auto energy = [](const Buffer& a) {
        double total = 0;
        for (size_t i = 0; i < a.size(); i += 4)
            total += a[i] + a[i + 1] + a[i + 2];
        return total / (3. * W * H);
    };
    auto changed = [](const Buffer& a, const Buffer& b) {
        unsigned count = 0;
        for (size_t i = 0; i < a.size(); i += 4)
            count += std::abs(a[i] - b[i]) > .003f;
        return count;
    };
    const auto a = render(1, 0, 1, 0, .025f);
    const auto b = render(1, 2, 1, 0, .025f);
    const auto day = render(0, 0, 1, 0, .025f);
    auto movement = changed(a, b);
    auto parallax = changed(a, render(1, 0, 1, .27f, .025f));
    std::printf("Night %.4f / day %.4f, %u moving and %u parallax samples\n", energy(a), energy(day), movement,
                parallax);
    assert(a == render(1, 0, 1, 0, .025f));
    assert(energy(a) > 4. * energy(day));
    assert(movement > 16 && movement < W * H / 12 && parallax > W * H / 5);
    assert(energy(render(1, 0, 1, 0, .01f, 0)) == 0.);
    // A near-grazing angle or an occluded pane must remain well defined.
    render(.5f, 2, 1, 1, .035f);
    render(.5f, 2, 1, -1, .035f);
    // No walker behind a private curtain or a subpixel window.
    assert(render(1, 0, 0, 0, .02f) == render(1, 5, 0, 0, .02f));
    assert(render(1, 0, 1, 0, .52f) == render(1, 9, 1, .75f, .52f));
    // All seven finishes carry distinct addresses. Re-streaming must not
    // re-roll the windows. A ceramic pier or a vent must stay opaque.
    assert(a == render(1, 0, 1, 0, .025f, 1, 255));
    for (int style = 0; style < 7; ++style)
    {
        float code = float(16 + style * 32);
        float office = style < 5 ? 1.f : 0.f;
        auto frame = render(1, 0, office, 0, .009f, 1, code);
        assert(frame == render(1, 0, office, 0, .009f, 1, code));
        assert(changed(frame, render(1, 0, office, 0, .009f, 1, code + 11)) > W * H / 8);
        assert(energy(frame) > .015 && energy(frame) < .47);
        assert(energy(render(1, 0, office, 0, .009f, 0, code)) == 0.);
        unsigned blocked = 0;
        for (size_t i = 0; i < frame.size(); i += 4)
            if (frame[i + 3] == 0)
            {
                assert(frame[i] + frame[i + 1] + frame[i + 2] == 0);
                ++blocked;
            }
        if (style < 5)
            assert(blocked > W * H / 24);
        auto far = render(1, 0, office, 0, .5f, 1, code);
        assert(far == render(1, 0, office, .91f, .5f, 1, code));
        if (style < 5)
            assert(changed(far, render(1, 60, office, 0, .5f, 1, code)) > 0);
    }
    glDeleteTextures(1, &image);
    DeleteFramebuffers(1, &buffer);
    DeleteVertexArrays(1, &vao);
}
} // namespace

int main()
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto* window = SDL_CreateWindow("Window test", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(window);
    auto ctx = SDL_GL_CreateContext(window);
    assert(ctx);
    initGL();
    check();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
