#pragma once
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include <SDL_opengl.h>
#include <filesystem>
#include <cstring>
#include <fstream>
#include <memory>
#include <map>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <vector>
#include "CityLife.h"
using namespace Metro;
using AfterRain::forward;
using AfterRain::right;
namespace fs = std::filesystem;

struct V
{
    double x = 0, y = 0, z = 0;
    V operator+(V b) const
    {
        return {x + b.x, y + b.y, z + b.z};
    }
    V operator-(V b) const
    {
        return {x - b.x, y - b.y, z - b.z};
    }
    V operator*(double s) const
    {
        return {x * s, y * s, z * s};
    }
    double dot(V b) const
    {
        return x * b.x + y * b.y + z * b.z;
    }
    V cross(V b) const
    {
        return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
    }
    V norm() const
    {
        return *this * (1. / std::max(.000001, std::sqrt(dot(*this))));
    }
};
constexpr V Up{0, 0, 1};
inline V at(Pos p, double h = 0)
{
    return {p.x, -p.y, h};
}
struct Mat
{
    float v[16]{};
    Mat operator*(const Mat& b) const
    {
        Mat r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                for (int k = 0; k < 4; ++k)
                    r.v[4 * i + j] += v[4 * i + k] * b.v[4 * k + j];
        return r;
    }
    static Mat rows(V a, V b, V c, V t = {})
    {
        Mat r;
        int i = 0;
        for (auto n : {a, b, c})
        {
            r.v[i++] = n.x;
            r.v[i++] = n.y;
            r.v[i++] = n.z;
            r.v[i++] = -n.dot(t);
        }
        r.v[15] = 1;
        return r;
    }
    static Mat axes(V a = {1, 0, 0}, V b = {0, 1, 0}, V c = Up, V t = {})
    {
        Mat m = rows({a.x, b.x, c.x}, {a.y, b.y, c.y}, {a.z, b.z, c.z});
        m.v[3] = t.x;
        m.v[7] = t.y;
        m.v[11] = t.z;
        return m;
    }
    static Mat rotate(double ang, V t = {})
    {
        double s = std::sin(ang), c = std::cos(ang);
        return axes({c, 0, s}, {0, 1, 0}, {-s, 0, c}, t);
    }
    static Mat model(Pos p, double h, double yaw, double slope = 0)
    {
        V f = at(forward(yaw)), r = at(right(yaw));
        return axes(f, r, Up, at(p, h)) * rotate(slope);
    }
};
struct Camera
{
    V eye, front, across, up;
    double aspect = 1, scale = 1;
    Mat vp;
    void view(V e, V d, double ratio, double lens)
    {
        eye = e;
        front = d.norm();
        across = Up.cross(front).norm();
        up = front.cross(across);
        aspect = ratio;
        scale = lens;
        Mat projection;
        projection.v[0] = lens / ratio;
        projection.v[5] = lens;
        projection.v[10] = -4400.18 / 4399.82;
        projection.v[11] = -2 * .18 * 4400 / 4399.82;
        projection.v[14] = -1;
        // Keep the large world translation out of the projection. Subtract
        // eye first in every scene vertex shader so close layers (facade
        // panels, markings and frame edges) keep their depth separation.
        vp = projection * Mat::rows(across, up, front * (-1));
    }
    bool visible(V point, double radius) const
    {
        V d = point - eye;
        double z = front.dot(d), w = aspect / scale, l = 1 / scale;
        return z >= -radius && std::abs(across.dot(d)) < z * w + std::hypot(1., w) * radius &&
               std::abs(up.dot(d)) < z * l + std::hypot(1., l) * radius;
    }
};
std::vector<unsigned char> bytes(const std::string& name, bool required = true)
{
    std::ifstream file(name, std::ios::binary | std::ios::ate);
    if (!file)
    {
        if (required)
            throw std::runtime_error("Missing " + name);
        return {};
    }
    std::vector<unsigned char> data(size_t(file.tellg()));
    file.seekg(0);
    if (!file.read((char*)data.data(), data.size()))
        throw std::runtime_error("Read error " + name);
    return data;
}
// SDL resolves modern OpenGL functions for both WGL and GLX.
#define API_LIST(X)                                                                                            \
    X(TexImage3D, TEXIMAGE3D) X(GenVertexArrays, GENVERTEXARRAYS)                                              \
    X(BindVertexArray, BINDVERTEXARRAY) X(DeleteVertexArrays, DELETEVERTEXARRAYS) X(GenBuffers, GENBUFFERS)    \
        X(BindBuffer, BINDBUFFER) X(BufferData, BUFFERDATA) X(DeleteBuffers, DELETEBUFFERS)                    \
            X(VertexAttribDivisor, VERTEXATTRIBDIVISOR) X(DrawArraysInstanced, DRAWARRAYSINSTANCED)            \
            X(EnableVertexAttribArray, ENABLEVERTEXATTRIBARRAY) X(VertexAttribPointer, VERTEXATTRIBPOINTER)    \
                X(CreateProgram, CREATEPROGRAM) X(CreateShader, CREATESHADER) X(ShaderSource, SHADERSOURCE)    \
                    X(CompileShader, COMPILESHADER) X(AttachShader, ATTACHSHADER) X(LinkProgram, LINKPROGRAM)  \
                        X(GetShaderiv, GETSHADERIV) X(GetProgramiv, GETPROGRAMIV)                              \
                            X(GetShaderInfoLog, GETSHADERINFOLOG) X(GetProgramInfoLog, GETPROGRAMINFOLOG)      \
                                X(DeleteShader, DELETESHADER) X(UseProgram, USEPROGRAM)                        \
                                    X(GetUniformLocation, GETUNIFORMLOCATION)                                  \
                                        X(UniformMatrix4fv, UNIFORMMATRIX4FV) X(Uniform1i, UNIFORM1I)          \
                                            X(Uniform1f, UNIFORM1F) X(Uniform2f, UNIFORM2F)                    \
                                                X(Uniform3f, UNIFORM3F) X(Uniform1fv, UNIFORM1FV)              \
                                                X(ActiveTexture, ACTIVETEXTURE)                                \
                                                    X(GenerateMipmap, GENERATEMIPMAP)                          \
                                                    X(DrawBuffers, DRAWBUFFERS)                                \
                                                        X(GenFramebuffers, GENFRAMEBUFFERS)                    \
                                                        X(DeleteFramebuffers, DELETEFRAMEBUFFERS)              \
                                                            X(BindFramebuffer, BINDFRAMEBUFFER)                \
                                                                X(FramebufferTexture2D, FRAMEBUFFERTEXTURE2D)  \
                                                                    X(CheckFramebufferStatus,                  \
                                                                      CHECKFRAMEBUFFERSTATUS)
#define DECLARE_GL(name, type) static PFNGL##type##PROC name;
API_LIST(DECLARE_GL)
inline void initGL()
{
#define LOAD_GL(name, type)                                                                                    \
    name = (PFNGL##type##PROC)SDL_GL_GetProcAddress("gl" #name);                                               \
    if (!name)                                                                                                 \
        throw std::runtime_error("Missing gl" #name);
    API_LIST(LOAD_GL)
}
struct Program
{
    GLuint id;
    Program(const std::string& name, bool common = true)
    {
        id = CreateProgram();
        auto load = [](std::string filename) {
            auto data = bytes("Desktop/shaders/" + filename);
            return std::string(data.begin(), data.end());
        };
        char log[4096]{};
        GLint ok;
        for (int kind : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER})
        {
            GLuint shader = CreateShader(kind);
            std::string code = kind == GL_VERTEX_SHADER
                                   ? load(name + ".vert")
                                   : (common ? load("common.glsl") : "") + load(name + ".frag");
            if (code.find("#include") != std::string::npos)
            {
                for (const char* file :
                     {"canopy.glsl", "face_pose.glsl", "drape.glsl", "shoproom.glsl", "atrium.glsl", "fabric_rain.glsl", "shift_kit.glsl", "droplets.glsl",
                      "bay.glsl", "elevation.glsl", "bus.glsl", "coach_pose.glsl", "coach_light.glsl", "brine.glsl", "facade.glsl", "masonry.glsl", "park.glsl"})
                {
                    const std::string include = std::string("#include \"") + file + "\"";
                    if (auto at = code.find(include); at != std::string::npos)
                        code.replace(at, include.size(), load(file));
                }
            }
            auto str = code.c_str();
            ShaderSource(shader, 1, &str, nullptr);
            CompileShader(shader);
            GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
            if (!ok)
            {
                GetShaderInfoLog(shader, sizeof log, nullptr, log);
                throw std::runtime_error(name + " " + log);
            }
            AttachShader(id, shader);
            DeleteShader(shader);
        }
        LinkProgram(id);
        GetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            GetProgramInfoLog(id, sizeof log, nullptr, log);
            throw std::runtime_error(name + " " + log);
        }
    }
    void use()
    {
        UseProgram(id);
    }
    GLint loc(const char* n)
    {
        return GetUniformLocation(id, n);
    }
    void set(const char* n, const Mat& m)
    {
        UniformMatrix4fv(loc(n), 1, GL_TRUE, m.v);
    }
    void set(const char* n, V a)
    {
        Uniform3f(loc(n), a.x, a.y, a.z);
    }
    void set(const char* n, int a)
    {
        Uniform1i(loc(n), a);
    }
    void set(const char* n, double a)
    {
        Uniform1f(loc(n), a);
    }
};
struct Geometry
{
    GLuint vao = 0, buffers[2]{};
    int count = 0, casters = 0;
    Geometry() = default;
    Geometry(const Geometry&) = delete;
    ~Geometry()
    {
        if (vao)
        {
            DeleteVertexArrays(1, &vao);
            DeleteBuffers(2, buffers);
        }
    }
    void start()
    {
        GenVertexArrays(1, &vao);
        BindVertexArray(vao);
        GenBuffers(2, buffers);
        BindBuffer(GL_ARRAY_BUFFER, buffers[0]);
    }
    void attrib(int id, int n, size_t offset, int stride, int type = GL_FLOAT)
    {
        EnableVertexAttribArray(id);
        VertexAttribPointer(id, n, type, type == GL_UNSIGNED_BYTE, stride, reinterpret_cast<void*>(offset));
    }
    void load(Mesh& m, float east, float south, bool sortInlays = false)
    {
        if (m.indices.empty())
            return;
        for (auto& v : m.vertices)
        {
            v.p.x += east;
            v.p.z += south;
        }
        start();
        static_assert(sizeof(Vertex) == 24);
        BufferData(GL_ARRAY_BUFFER, m.vertices.size() * 24, m.vertices.data(), GL_STATIC_DRAW);
        attrib(0, 3, 0, 24);
        attrib(1, 2, 12, 24);
        attrib(2, 4, 20, 24, GL_UNSIGNED_BYTE);
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
        count = int(m.indices.size());
        casters = sortInlays ? int(m.orderCasters()) : count;
        BufferData(GL_ELEMENT_ARRAY_BUFFER, count * 4, m.indices.data(), GL_STATIC_DRAW);
        m = {};
    }
    void draw(bool shadow = false, int first = 0) const
    {
        int n = (shadow ? casters : count) - first;
        if (n > 0)
        {
            BindVertexArray(vao);
            glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_INT,
                           reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(first)));
        }
    }
};
inline void bind(int slot, GLuint id)
{
    ActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, id);
}
inline GLuint texture(int slot, int w, int h, GLint internal, const void* data = nullptr)
{
    GLuint id;
    glGenTextures(1, &id);
    bind(slot, id);
    bool depth = internal == GL_DEPTH_COMPONENT32F;
    glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0,
                 depth               ? GL_DEPTH_COMPONENT
                 : internal == GL_R8 ? GL_RED
                                     : GL_RGBA,
                 depth ? GL_FLOAT : GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, data ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, data ? GL_LINEAR : GL_NEAREST);
    if (data)
        GenerateMipmap(GL_TEXTURE_2D);
    else
        for (int target : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
            glTexParameteri(GL_TEXTURE_2D, target, GL_CLAMP_TO_EDGE);
    return id;
}
inline GLuint uploadAsset(int slot, const std::string& name, const std::vector<unsigned char>& buf,
                          bool grey = false)
{
    uint32_t dim[2];
    if (buf.size() < 8)
        throw std::runtime_error(name);
    std::memcpy(dim, buf.data(), 8);
    if (dim[0] > 8192 || dim[1] > 8192 || buf.size() != 8 + dim[0] * dim[1] * (grey ? 1 : 4))
        throw std::runtime_error(name);
    GLuint id = texture(slot, dim[0], dim[1], grey ? GL_R8 : GL_RGBA8, buf.data() + 8);
    if (!grey && SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic"))
        glTexParameterf(GL_TEXTURE_2D, 0x84FE, 4);
    return id;
}
inline GLuint asset(int slot, const std::string& name, bool grey = false)
{
    return uploadAsset(slot, name, bytes("Desktop/data/" + name + ".raw"), grey);
}
