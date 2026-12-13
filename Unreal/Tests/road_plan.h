#pragma once
#include "Metro.h"
#include <fstream>
#include <cstdlib>
inline const Metro::RoadPlan& roadPlan()
{
    static const auto plan = []() {
        std::ifstream input("Content/Seoul/Metro/roadwork.bin", std::ios::binary | std::ios::ate);
        if (!input)
            std::abort();
        std::vector<uint8_t> buf(size_t(input.tellg()));
        input.seekg(0);
        input.read((char*)buf.data(), buf.size());
        Metro::RoadPlan result;
        if (!input || !result.read(buf.data(), buf.size()))
            std::abort();
        return result;
    }();
    return plan;
}
