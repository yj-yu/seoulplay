// Export the installed static interior in local inward/right/up metres.
// The moving wrist and both residents remain dynamic occluders.
#include "Haeon.h"
#include <fstream>
#include <iterator>
#include <stdexcept>

int main(int argc, char** argv)
{
    using namespace Metro;
    if (argc != 2)
        return 1;
    auto id = Haeon::block;
    std::ifstream in("Content/Seoul/Metro/" + filename(id), std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(in), {});
    Tile site;
    if (!site.read(id, data.data(), data.size()))
        throw std::runtime_error("Missing clinic tile");
    site.meshes[Solid] = {};
    StreetType::Collection labels;
    Haeon::install(site, labels);
    if (!site.clinic)
        throw std::runtime_error("Missing clinic frontage");
    std::ofstream out(argv[1], std::ios::binary);
    auto emit = [&](const Mesh& m, bool graphics) {
        for (size_t i = 0; i < m.indices.size(); i += 3)
        {
            auto& v = m.vertices[m.indices[i]];
            int32_t source = graphics                         ? int32_t(v.rgb >> 16)
                             : v.u >= -8.1f && v.u < -6.9f    ? -1
                             : v.u == float(Furniture::Paper) ? -2
                                                              : 0;
            for (int j = 0; j < 3; j++)
            {
                auto p = m.vertices[m.indices[i + j]].p;
                auto q = Haeon::local({double(site.east) + p.x, -double(site.south) - p.z});
                float vec[] = {float(q.y), float(q.x), p.h - Haeon::level};
                out.write(reinterpret_cast<char*>(vec), sizeof(vec));
            }
            out.write(reinterpret_cast<const char*>(&v.rgb), sizeof(v.rgb));
            out.write(reinterpret_cast<const char*>(&source), sizeof(source));
        }
    };
    emit(site.meshes[Solid], false);
    emit(labels.paint, true);
    out.close();
    return !out;
}
