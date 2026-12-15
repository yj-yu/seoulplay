// Diagnostic turntable using the game's actual GL 3.3 meshes and shaders.
// Usage: contact_sheet output.ppm tile_size columns azimuth_degrees expression id ...
#include "../../Desktop/portrait.h"

int main(int argc, char** argv)
{
    if (argc < 7)
        return 2;
    int tile = std::clamp(std::atoi(argv[2]), 128, 1024), columns = std::clamp(std::atoi(argv[3]), 1, 8);
    int rows = (argc - 6 + columns - 1) / columns;
    int width = tile * columns, height = tile * rows;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto window = SDL_CreateWindow("Contact sheet", 0, 0, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    auto context = SDL_GL_CreateContext(window);
    if (!context)
        throw std::runtime_error(SDL_GetError());
    initGL();
    {
        Portraits cast;
        glClearColor(.25f, .27f, .28f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        auto& p = cast.program;
        p.use();
        p.set("studio", 1);
        p.set("atlas", 0);
        p.set("shadow", 2);
        p.set("sun", V{.534, .3, .791});
        double angle = std::atof(argv[4]) * 3.14159265 / 180.;
        for (int i = 0; i < argc - 6; ++i)
        {
            glViewport(i % columns * tile, (rows - 1 - i / columns) * tile, tile, tile);
            unsigned id = unsigned(std::atoi(argv[i + 6]));
            double turn = angle;
            Camera c;
            V dir{std::cos(turn), std::sin(turn), .022};
            c.view(dir * 1.35 + V{0, 0, .032}, dir * (-1.), 1., 8.4);
            p.set("vp", c.vp);
            p.set("eye", c.eye);
            SeoulCast::Expression expr;
            int channel = std::atoi(argv[5]);
            if (channel >= 0 && channel < 5)
                expr.weight[channel] = 1.f;
            cast.draw(p, Mat::axes(), id, expr, true, false, false, {}, {});
        }
        std::vector<char> pixels(width * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("Contact sheet GL error");
        std::ofstream out(argv[1], std::ios::binary);
        out << "P6\n" << width << " " << height << "\n255\n";
        for (int y = height - 1; y >= 0; --y)
            out.write(pixels.data() + y * width * 3, width * 3);
        if (!out)
            return 1;
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
