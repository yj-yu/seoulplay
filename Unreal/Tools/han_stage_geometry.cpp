// Export just the installed stage in its own walking frame. Keep batches
// of both triangles of an emitter together for the area calculation.
#include "HanStage.h"
#include <fstream>
#include <stdexcept>
int main(int argc, char** argv)
{
    using namespace Metro;
    if (argc != 2)
        return 1;
    Tile tile;
    tile.key = HanStage::stage;
    StreetType::Collection signs;
    HanStage::Design::Site stage(tile, signs);
    stage.path();
    stage.theatre();
    auto& m = stage.mesh;
    std::ofstream out(argv[1], std::ios::binary);
    for (size_t i = 0; i < m.indices.size(); i += 3)
    {
        auto& v = m.vertices[m.indices[i]];
        if (std::abs(v.p.x) > 33.)
            continue;
        int32_t light = v.u >= -8.1f && v.u < -6.9f ? -1 : 0;
        for (int j = 0; j < 3; j++)
        {
            auto p = m.vertices[m.indices[i + j]].p;
            float q[] = {p.x, -p.z, p.h};
            out.write(reinterpret_cast<const char*>(q), sizeof(q));
        }
        out.write(reinterpret_cast<const char*>(&v.rgb), sizeof(v.rgb));
        out.write(reinterpret_cast<const char*>(&light), sizeof(light));
    }
    out.close();
    return !out;
}
