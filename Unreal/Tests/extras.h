#pragma once
#include <fstream>
#include <vector>
#include <cstdlib>
#include "Metro.h"

inline int decorate(Metro::Tile& tile)
{
    auto read = [](std::string name) {
        std::ifstream f("Content/Seoul/Metro/" + name, std::ios::binary | std::ios::ate);
        std::vector<uint8_t> data;
        if (f)
        {
            data.resize(f.tellg());
            f.seekg(0);
            f.read(reinterpret_cast<char*>(data.data()), data.size());
            if (!f)
                std::abort();
        }
        return data;
    };
    static auto grid = read("trees.grid");
    if (grid.size() != 140420)
        std::abort();
    tile.greenery(grid.data(), grid.size());
    const auto [x, z] = tile.key;
    auto data = read("h_" + std::to_string(x) + "_" + std::to_string(z) + ".bin");
    if (data.empty())
        return 0;
    if (!tile.landmark(data.data(), data.size()))
        std::abort();
    return 1;
}
