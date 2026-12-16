#pragma once
#include "city.h"
#include "MetroVista.h"

// A second depth range for the skyline. Survey geometry goes straight
// into the scene's HDR colour buffer, then yields depth to real streets.
// No additional per-pixel buffers, collision shapes or streaming jobs.
struct Horizon
{
    Program shader{"horizon"};
    Geometry land, houses;
    static constexpr int Unit = 18;
    GLuint map = 0;
    ~Horizon()
    {
        if (map)
            glDeleteTextures(1, &map);
    }
    std::vector<Vista::Part> parts;
    Vista::Hills hills;

    static Vista::City survey()
    {
        Vista::City view;
        const std::string base = "Content/Seoul/Metro/";
        std::set<std::string> directory;
        for (const auto& entry : fs::directory_iterator(base))
            directory.insert(entry.path().filename().string());
        RoadPlan plan;
        auto road = bytes(base + "roadwork.bin");
        if (!plan.read(road.data(), road.size()) || !view.load(plan, [&](const std::string& name) {
                return directory.count(name) ? bytes(base + name) : std::vector<uint8_t>{};
            }))
            throw std::runtime_error("Invalid Seoul horizon data");
        return view;
    }

    void upload(Vista::City view)
    {
        land.load(view.land, 0, 0);
        parts = std::move(view.parts);
        hills = std::move(view.hills);
        using Grid = Vista::LandUse;
        GLint limit = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
        if (limit >= std::max(Grid::Width, Grid::Height))
        {
            map = texture(Unit, Grid::Width, Grid::Height, GL_RGBA8, view.ground.image.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        houses.start();
        BufferData(GL_ARRAY_BUFFER, view.houses.size() * sizeof(Vista::Building), view.houses.data(),
                   GL_STATIC_DRAW);
        for (auto i : {3, 4})
        {
            EnableVertexAttribArray(i);
            VertexAttribDivisor(i, 1);
        }
    }

    struct Range
    {
        int first, end;
    };
    std::vector<Range> landscape, blocks, outside;
    static void span(std::vector<Range>& runs, int first, int end)
    {
        if (end <= first)
            return;
        if (!runs.empty() && runs.back().end == first)
            runs.back().end = end;
        else
            runs.push_back({first, end});
    }

    void select(const Camera& cam, const CityStream& city, int weather)
    {
        landscape.clear();
        blocks.clear();
        outside.clear();
        V eye = cam.eye;
        double extent = weather == 2 ? 13800. : weather == 3 ? 21800. : 32700.;
        for (auto& range : hills.patches)
        {
            V p{range.east, range.south, 250.};
            V d = p - eye;
            double reach = extent + range.radius;
            if (d.dot(d) < reach * reach && cam.visible(p, range.radius))
                span(outside, range.first, range.end);
        }
        for (auto& part : parts)
        {
            auto [east, south] = part.key;
            V center{east * Size + 250., south * Size + 250., .5 * (part.minHeight + part.maxHeight)};
            double x = center.x - eye.x, y = center.y - eye.y;
            double r = std::sqrt(x * x + y * y);
            if (r > extent || !cam.visible(center, 430. + .5 * (part.maxHeight - part.minHeight)))
                continue;
            // Keep the low-detail tile behind any gap while an asynchronous
            // pedestrian block is still en route. Never overdraw its roofs.
            if (auto it = city.resident.find(part.key);
                it != city.resident.end() && cam.visible(it->second->center, 490))
                continue;
            span(landscape, part.first, part.end);
            int count = r < 4350. ? 5 : r < 6450. ? 4 : r < 9350. ? 3 : r < 12500. ? 2 : r < 17100. ? 1 : 0;
            if (count)
                span(blocks, part.start, part.stop[count - 1]);
        }
    }
    void draw(const Camera& cam, const CityStream& city, int weather)
    {
        select(cam, city, weather);
        shader.set("districtMap", Unit);
        shader.set("hasDistricts", map ? 1 : 0);
        shader.set("tower", 0);
        BindVertexArray(land.vao);
        shader.set("fringe", 1);
        for (auto r : outside)
            glDrawElements(GL_TRIANGLES, r.end - r.first, GL_UNSIGNED_INT,
                           reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(r.first)));
        shader.set("fringe", 0);
        for (auto r : landscape)
            glDrawElements(GL_TRIANGLES, r.end - r.first, GL_UNSIGNED_INT,
                           reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(r.first)));
        shader.set("tower", 1);
        BindVertexArray(houses.vao);
        BindBuffer(GL_ARRAY_BUFFER, houses.buffers[0]);
        for (auto r : blocks)
        {
            static_assert(sizeof(Vista::Building) == 8 * sizeof(float));
            auto offset = sizeof(Vista::Building) * size_t(r.first);
            for (int i = 0; i < 2; ++i)
                VertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(Vista::Building),
                                    reinterpret_cast<const void*>(offset + sizeof(float) * 4 * i));
            DrawArraysInstanced(GL_TRIANGLES, 0, 18, r.end - r.first);
        }
        glClear(GL_DEPTH_BUFFER_BIT);
    }
};
