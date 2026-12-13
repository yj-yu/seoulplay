#include "Metro.h"
#include "extras.h"
#include "road_plan.h"
#include <fstream>
#include <filesystem>
#include <cstdio>
// Export the exact portable mesh buffers for render checks, without an editor.
using namespace Metro;
int main(int argc, char** argv)
{
    if (argc != 5)
        return 1;
    int x0 = std::atoi(argv[1]), z0 = std::atoi(argv[2]), r = std::atoi(argv[3]);
    std::map<std::string, std::vector<uint8_t>> packs;
    std::ofstream out(argv[4], std::ios::binary);
    for (int i = -r; i <= r; i++)
        for (int j = -r; j <= r; j++)
        {
            Key k{x0 + i, z0 + j};
            auto& buf = packs[filename(k)];
            if (buf.empty())
            {
                std::ifstream file("Content/Seoul/Metro/" + filename(k), std::ios::binary | std::ios::ate);
                if (!file)
                    continue;
                buf.resize(file.tellg());
                file.seekg(0);
                file.read((char*)buf.data(), buf.size());
            }
            Tile t;
            if (!t.read(k, buf.data(), buf.size(), roadPlan()))
                continue;
            decorate(t);
            for (int l = 0; l < Count; l++)
            {
                auto& m = t.meshes[l];
                if (m.indices.empty())
                    continue;
                for (auto& v : m.vertices)
                {
                    v.p.x += t.east;
                    v.p.z += t.south;
                }
                const uint32_t hdr[] = {unsigned(l), unsigned(m.vertices.size()), unsigned(m.indices.size())};
                out.write((const char*)hdr, sizeof(hdr));
                out.write((const char*)m.vertices.data(), 24 * hdr[1]);
                out.write((const char*)m.indices.data(), 4 * hdr[2]);
            }
        }
    return !out.good();
}
