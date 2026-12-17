#pragma once
#include "gl.h"
#include "StationShelter.h"
#include "TidalBench.h"

// Baked in local east/south/up metres, with three independently sampled
// layers. In a single draw, active sampler2D and sampler3D uniforms cannot
// share a unit. The fine hair pass needs depth at 4, the city needs prints
// at 11. The 3D bindings persist independently of the usual 2D textures.
struct ConcourseLight
{
    static constexpr int Width = 176, Length = 92, Height = 28, Unit = 4, HairUnit = 11;
    static constexpr int ClinicHeight = 52, StageHeight = 36;
    static constexpr int Depth = (Height + ClinicHeight + StageHeight) * 3;
    GLuint volume = 0;
    V door{}, bench{}, clinic{}, stage{};

    ConcourseLight()
    {
        auto data = bytes("Desktop/Concourse.vol");
        if (data.size() != 4 + Width * Length * Height * 3 * 4 || std::memcmp(data.data(), "SPL1", 4))
            throw std::runtime_error("Invalid Gangnam light field");
        const auto field = bytes("Desktop/Haeon.vol");
        if (field.size() != 4 + Width * Length * ClinicHeight * 3 * 4 || std::memcmp(field.data(), "HCL1", 4))
            throw std::runtime_error("Invalid Haeon Clinic light field");
        data.insert(data.end(), field.begin() + 4, field.end());
        const auto canopy = bytes("Desktop/HanStage.vol");
        if (canopy.size() != 4 + Width * Length * StageHeight * 3 * 4 ||
            std::memcmp(canopy.data(), "HST1", 4))
            throw std::runtime_error("Invalid Hannam theatre light field");
        data.insert(data.end(), canopy.begin() + 4, canopy.end());
        glGenTextures(1, &volume);
        ActiveTexture(GL_TEXTURE0 + HairUnit);
        glBindTexture(GL_TEXTURE_3D, volume);
        ActiveTexture(GL_TEXTURE0 + Unit);
        glBindTexture(GL_TEXTURE_3D, volume);
        TexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, Width, Length, Depth, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   data.data() + 4);
        for (int param : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER})
            glTexParameteri(GL_TEXTURE_3D, param, GL_LINEAR);
        for (int axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R})
            glTexParameteri(GL_TEXTURE_3D, axis, GL_CLAMP_TO_EDGE);
    }
    ~ConcourseLight() { glDeleteTextures(1, &volume); }
    ConcourseLight(const ConcourseLight&) = delete;
    ConcourseLight& operator=(const ConcourseLight&) = delete;

    void locate(const Surface& world, bool outside)
    {
        door = bench = clinic = stage = {};
        if (!outside)
            return;
        if (const auto* block = world.find(Metro::HanStage::stage); block && block->promenade)
            stage = at(Metro::HanStage::origin, Metro::HanStage::level);
        if (const auto* block = world.find(Metro::Haeon::block); block && block->clinic)
            clinic = at(Metro::Haeon::door, Metro::Haeon::level);
        if (const auto* tile = world.find(tileOf(ShelterDoor)))
        {
            auto height = tile->sample(float(ShelterDoor.x - tile->east), float(-ShelterDoor.y - tile->south));
            door = at(ShelterDoor, height);
            bench = at(TidalBench::location, world.elevation(TidalBench::location));
        }
    }
    void apply(Program& p, bool portrait) const
    {
        p.set("concourse", portrait ? HairUnit : Unit);
        p.set("concourseDoor", door);
        p.set("benchOrigin", bench);
        p.set("clinicOrigin", clinic);
        p.set("hanOrigin", stage);
    }
};
