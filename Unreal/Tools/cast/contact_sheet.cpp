// Diagnostic turntable using the game's actual GL 3.3 meshes and shaders.
// Usage: contact_sheet output.ppm tile_size columns azimuth_degrees expression id ...
#include "../../Desktop/portrait.h"
#include "../../Desktop/outfits.h"
#include "../../Desktop/concourse.h"
#include "CastEmotion.h"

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
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    auto window = SDL_CreateWindow("Contact sheet", 0, 0, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    auto context = SDL_GL_CreateContext(window);
    if (!context)
        throw std::runtime_error(SDL_GetError());
    initGL();
    {
        Portraits cast;
        int channel = std::atoi(argv[5]);
        bool body = channel >= 5 && channel < 17;
        bool moving = channel == 13 || channel == 14;
        auto clothes = body ? std::make_unique<Outfits>() : nullptr;
        glClearColor(.25f, .27f, .28f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        auto& p = cast.program;
        p.use();
        p.set("studio", 1);
        p.set("atlas", 0);
        p.set("pores", 9);
        p.set("epidermis", 3);
        p.set("shadow", 2);
        // Even when unlit in the studio the 3D sampler must not alias the 2D atlas.
        p.set("concourse", ConcourseLight::HairUnit);
        p.set("sun", V{.534, .3, .791});
        double angle = std::atof(argv[4]) * 3.14159265 / 180.;
        for (int i = 0; i < argc - 6; ++i)
        {
            glViewport(i % columns * tile, (rows - 1 - i / columns) * tile, tile, tile);
            unsigned id = unsigned(std::atoi(argv[i + 6]));
            if (id < 9 || id > SeoulCast::Last || id == SeoulCast::Robot)
                throw std::runtime_error("No human rig at this key");
            double turn = angle;
            Camera c;
            V dir{std::cos(turn), std::sin(turn), .022};
            if (body)
                c.view(dir * 3.2 + V{0, 0, channel == 5 || moving ? .866 : 1.368}, dir * (-1.), 1.,
                       channel == 5 || moving ? 3.28 : 7.0);
            else
                c.view(dir * 1.35 + V{0, 0, .032}, dir * (-1.), 1., 8.4);
            if (channel == 15 || channel == 16)
                c.view(dir * 1.12 + V{0, -.21, .923}, dir * (-1.), 1., 3.23);
            p.set("vp", c.vp);
            p.set("eye", c.eye);
            SeoulCast::Expression expr;
            if (channel >= 0 && channel < 5)
                expr.weight[channel] = 1.f;
            if (channel == 17)
                expr.weight[SeoulCast::Expression::Press] = 1.f;
            if (channel >= 19 && channel <= 24)
            {
                // 19–23 isolate the additional face actions. 24 prints
                // repeated IDs as neutral / five targets, one row per face.
                int choice = channel == 24 ? i % 6 - 1 : channel - 19;
                if (choice >= 0)
                    expr.accents[choice] = 1.f;
            }
            if (channel == 25 || channel == 26)
            {
                using namespace SeoulCast;
                Acting::Reading key = Acting::Reading(i % 8);
                Speech::Pose speech;
                speech.duration = 5;
                speech.cue.carry = .89;
                speech.cue.accent = .59;
                if (channel == 26)
                    expr.weight[Expression::Blink] = 1.f;
                Acting::ReadingPair{key, key}.play(expr, id, 1., speech);
            }
            auto pivot = SeoulCast::headPivot;
            auto head = body ? Mat::rotate(0., {pivot.x, pivot.y, pivot.z}) : Mat::axes();
            auto asMat = [](const SeoulCast::Transform& a) {
                auto pt = [](SeoulCast::Point x) { return V{x.x, x.y, x.z}; };
                return Mat::axes(pt(a.axisX), pt(a.axisY), pt(a.axisZ), pt(a.offset));
            };
            double stride = 6.2831853 * i / (argc - 6);
            double speed = channel == 14 ? 6.6 : 1.45, cadence = channel == 14 ? 2.85 : 5.14;
            auto motion = SeoulCast::Motion::sample(stride, 1., speed, cadence, 1., i * .13,
                                                     SeoulCast::outfitFor(id));
            if (moving || channel == 18)
                expr.hair = SeoulCast::HairMotion::sample(i * .13, id, stride, 1., speed, cadence);
            auto sample = SeoulCast::pose(motion);
            if (moving)
                head = asMat(sample[1]) * head * Mat::rotate(motion.headPitch);
            if (moving)
                SeoulCast::bindCollar(expr, motion.headPitch, 0.);
            auto kit = channel > 6 && channel <= 12 ? SeoulCast::Kit(channel - 6) : SeoulCast::serviceFor(id);
            auto collar = clothes
                              ? clothes->collar(cast.art.cast[id].look.cut, SeoulCast::outfitFor(id), kit, id)
                              : nullptr;
            cast.draw(p, head, id, expr, true, false, false, {}, {}, collar);
            if (body)
            {
                auto& w = clothes->cloth;
                w.use();
                w.set("vp", c.vp);
                w.set("eye", c.eye);
                w.set("sun", V{.534, .3, .791});
                w.set("studio", 1);
                w.set("fabric", 1);
                w.set("relief", 6);
                w.set("shadow", 2);
                w.set("concourse", ConcourseLight::Unit);
                Outfits::Matrices pose;
                pose.fill(Mat::axes());
                if (moving)
                    for (unsigned j = 0; j < pose.size(); ++j)
                        pose[j] = asMat(sample[j]);
                V tone = Portraits::linear(cast.art.cast[id].look.complexion);
                constexpr V palette[] = {
                    {.05, .078, .098}, {.16, .28, .22}, {.31, .073, .035}, {.11, .17, .24}};
                clothes->draw(p, SeoulCast::outfitFor(id), pose, palette[i % 4], tone, 0,
                              (channel >= 15 || id == SeoulCast::Client + 7) ? 4 : 0, true,
                              kit,
                              channel == 16 ? .95 : .17, .17, id);
            }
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
