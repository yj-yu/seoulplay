// Export the exact triangles under the Gangnam canopy for the desktop light bake.
// Run from Unreal via Tools/pavilion_light.py. No UE headers required.
#include "StationShelter.h"
#include "StationKitchen.h"
#include <fstream>
#include <iterator>
#include <stdexcept>

int main(int argc, char** argv)
{
    using namespace Metro;
    Tile tile;
    auto id = tileOf(ShelterDoor);
    std::ifstream in("Content/Seoul/Metro/" + filename(id), std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(in), {});
    if (!tile.read(id, data.data(), data.size()))
        throw std::runtime_error("Missing shelter tile");
    float x = float(ShelterDoor.x - tile.east), z = float(-ShelterDoor.y - tile.south);
    float h = tile.sample(x, z);
    tile.meshes[Solid] = {};
    Mesh boards, leaves;
    pavilion(tile, boards, leaves);
    if (tileOf(KitchenDoor) != id)
        throw std::runtime_error("Kitchen moved to another tile");
    stationKitchen(tile, boards, true);
    if (argc != 2)
        return 1;
    std::ofstream out(argv[1], std::ios::binary);
    auto emit = [&](const Mesh& mesh, bool screens) {
        for (size_t i = 0; i < mesh.indices.size(); i += 3)
        {
            const auto& a = mesh.vertices[mesh.indices[i]];
            // The food is served during play. Keep its shadow off the
            // empty bowls and allow the strips of fresh noodles to move.
            if (!screens && a.u >= float(Furniture::Broth) && a.u < float(Furniture::Garnish) + 2.f)
                continue;
            if ((a.rgb & 0xff000000u) == Mesh::Inlay)
                continue;
            const auto& b = mesh.vertices[mesh.indices[i + 1]];
            const auto& c = mesh.vertices[mesh.indices[i + 2]];
            if (std::abs(a.p.x - x) > 36 || std::abs(a.p.z - z) > 25)
                continue;
            bool lit = (a.u >= -8.1f && a.u < -6.9f) || a.u == float(Furniture::Paper);
            int32_t source = screens ? int32_t(a.u) : (lit ? -1 : 0);
            for (auto* v : {&a, &b, &c})
            {
                float p[3] = {v->p.x - x, v->p.z - z, v->p.h - h};
                out.write(reinterpret_cast<char*>(p), sizeof(p));
            }
            out.write(reinterpret_cast<const char*>(&a.rgb), sizeof(a.rgb));
            out.write(reinterpret_cast<const char*>(&source), sizeof(source));
        }
    };
    emit(tile.meshes[Ground], false);
    emit(tile.meshes[Solid], false);
    emit(boards, true);
    out.close();
    return !out;
}
