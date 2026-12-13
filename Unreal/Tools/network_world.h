#pragma once
#include "../Tests/road_plan.h"
#include <filesystem>
#include <set>
// Only retain road geometry, terrain and collision footprints during offline processing.
inline void loadNetworkWorld(Metro::Surface& city)
{
    namespace fs = std::filesystem;
    std::set<fs::path> files;
    for (auto& e : fs::directory_iterator("Content/Seoul/Metro"))
        if (e.path().filename().string().starts_with("m_") && e.path().extension() == ".bin")
            files.insert(e.path());
    for (auto& path : files)
    {
        int a, b;
        if (sscanf(path.filename().string().c_str(), "m_%d_%d.bin", &a, &b) != 2)
            std::abort();
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        std::vector<uint8_t> bytes(size_t(f.tellg()));
        f.seekg(0);
        f.read((char*)bytes.data(), bytes.size());
        if (!f)
            std::abort();
        for (int i = 0; i < 64; i++)
        {
            Metro::Key k{8 * a + i % 8, 8 * b + i / 8};
            auto tile = std::make_shared<Metro::Tile>();
            if (!tile->read(k, bytes.data(), bytes.size(), roadPlan()))
                continue;
            for (auto& m : tile->meshes)
                m = Metro::Mesh{};
            city.tiles[k] = tile;
        }
    }
    if (files.size() != 68 || city.tiles.size() < 2000)
        std::abort();
}
