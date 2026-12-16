#pragma once
#include "city.h"

// Lay out street names in the same projected frame as the actors. Each
// returned point is the tip of a marker above a person or entrance, never
// the centre of a text box over a face.
struct StreetLabels
{
    struct Bounds
    {
        double left, top, right, bottom;
        bool overlaps(Bounds b) const
        {
            return left < b.right && right > b.left && top < b.bottom && bottom > b.top;
        }
    };
    double w{}, h{};
    std::vector<Bounds> avoid;
    static Bounds extent(Pos p) { return {p.x - 81., p.y - 41., p.x + 81., p.y + 5.}; }

    void prepare(const Game& g, double width, double height)
    {
        w = width;
        h = height;
        avoid.clear();
        // Anchor the status and activity hints at the edges.
        avoid.push_back({0., 0., 355., 130.});
        if (g.fm.subtitle > 0 && g.fm.listening >= 0)
            avoid.push_back({0., 0., 850., 128.});
        if (g.post.routeFor(g.nearbyResident()) >= 0 || g.appeal.active())
            avoid.push_back({0., 118., 489., 225.});
        avoid.push_back({w - 342., 0., w, 170.});
        avoid.push_back({0., h - 258., 258., h});
        avoid.push_back({w - 318., h - 216., w, h});
        if (g.workshop.guide())
            avoid.push_back({0., h - 445., 318., h - 258.});
        const auto& c = g.camera;
        auto cover = [&](Pos position, double ground, unsigned seed) {
            double size = Encounters::scale(seed);
            V delta = at(position, ground + size * 1.60) - c.eye;
            double depth = delta.dot(c.front);
            if (depth < .24 || depth > 30.)
                return;
            double focal = h * .5 * c.scale / depth;
            double x = w * .5 + delta.dot(c.across) * focal;
            double y = h * .5 - delta.dot(c.up) * focal;
            double margin = focal * (size * .205 + .035) + 4.;
            if (x < -margin || x > w + margin)
                return;
            avoid.push_back({x - margin, y - margin, x + margin, y + 1.35 * margin});
        };
        if (!g.atEyeLevel())
            cover(g.sim.walker, g.sim.walkerZ, Encounters::walkerSeed);
        auto local = [&](Pos p, unsigned seed) { cover(p, g.city.world.elevation(p), seed); };
        int id = g.nearbyResident();
        if (id >= DistrictStart)
        {
            local(g.welcome.point(id), Encounters::seed(id));
            local(SeoulCast::FieldContact::mark(id), SeoulCast::FieldContact::at(id).seed());
        }
        if (g.localWalk())
            for (int i = 0; i < Shelter::Count; ++i)
                if (i != Shelter::Book)
                    local(g.shelter.point(i), Shelter::seeds[i]);
        auto people = [&](const Sidewalk::Resident& r) { cover(r.point, r.h, r.seed); };
        for (auto& r : g.street.people)
            people(r);
        for (auto& r : g.crossing)
            people(r);
        for (auto& r : g.footTraffic.paths)
            people(r.walker);
    }

    bool fits(Pos p) const
    {
        auto b = extent(p);
        if (b.left < 14. || b.right > w - 14. || b.top < 16. || b.bottom > h - 99.)
            return false;
        return std::none_of(avoid.begin(), avoid.end(), [&](Bounds obstacle) { return obstacle.overlaps(b); });
    }
    // Prefer a vertical move. If an optional name can't be placed close
    // to its subject, the interaction prompt and map still identify them.
    Pos place(Pos anchor, bool essential)
    {
        anchor.x = std::clamp(anchor.x, 96., w - 96.);
        anchor.y = std::clamp(anchor.y, 60., h - 109.);
        Pos candidate = anchor;
        // Clamp the tip to the next clear line, including space for the
        // chevron. Avoid small jumps when a face moves through the label.
        while (candidate.y >= 60. && candidate.y >= anchor.y - 165.)
        {
            double next = candidate.y;
            auto rect = extent(candidate);
            for (auto block : avoid)
                if (rect.overlaps(block))
                    next = std::min(next, block.top - 6.);
            if (next == candidate.y)
            {
                avoid.push_back(rect);
                return candidate;
            }
            candidate.y = next;
        }
        if (essential)
        {
            // At the edge of the screen find a free row above the radar.
            double side = anchor.x < w * .5 ? 96. : w - 96.;
            for (double y = h * .44; y > 178.; y -= 49.)
            {
                Pos p{side, y};
                if (fits(p))
                {
                    avoid.push_back(extent(p));
                    return p;
                }
            }
        }
        return {};
    }
};
