#pragma once
#include "gl.h"

// The short walking lens follows a raised shoulder and keeps the person
// ahead clear of the player's silhouette. All coordinates are metres.
struct WalkCamera
{
    bool active = false, close = false;
    double last = -1., pace = 0., reach = 0., shoulder = 0.;
    Pos origin{};
    double bearing = 0.;

    static double ease(double t)
    {
        t = std::clamp(t, 0., 1.);
        return t * t * (3. - 2. * t);
    }

    void frame(Camera& camera, const AfterRain::Surface& city, Pos p, double floor, double angle, double pitch,
               double ratio, double lobby, double speed, double clock)
    {
        const double dt = clock - last;
        const bool cut = last < 0. || dt < 0. || dt > .45 || (origin - p).length() > 3. ||
                         std::abs(std::remainder(angle - bearing, 6.283185307)) > 1.15;
        const auto release = [cut, dt](double before, double after, double rate) {
            return cut ? after : dt == 0. ? before : after + (before - after) * std::exp(-rate * dt);
        };
        active = true;
        origin = p;
        bearing = angle;
        last = clock;
        pace = release(pace, ease((speed - 1.6) / 5.), 5.);
        const double boom = 2.86 + .55 * pace;
        const double scale = 2.14 - .21 * pace;
        const double side = (.837 - 1.67 * ease(lobby)) * std::min(1., ratio * .68);
        const Pos back = forward(angle) * (-std::cos(pitch)), rightward = right(angle);
        // Sweep from the player along the actual diagonal. If a side wall
        // clips that ray, slide inwards before bringing the camera forward.
        // Retraction is immediate, but recovery takes a fraction of a second.
        const auto sweep = [&](double sideOffset) {
            const Pos line = back * boom + rightward * sideOffset;
            const int steps = int(std::ceil(line.length() / .23));
            for (int i = 1; i <= steps; ++i)
            {
                double hi = double(i) / steps;
                if (city.clear(p + line * hi, .265, true))
                    continue;
                double lo = double(i - 1) / steps;
                for (int j = 0; j < 4; ++j)
                {
                    double mid = (lo + hi) * .5;
                    if (city.clear(p + line * mid, .265, true))
                        lo = mid;
                    else
                        hi = mid;
                }
                return boom * lo;
            }
            return boom;
        };
        double lateral = release(shoulder, side, 11.);
        double limit = sweep(lateral);
        if (limit < boom && std::abs(lateral) > .02)
        {
            double centered = sweep(0.);
            if (centered > limit)
            {
                double lo = 0., hi = 1.;
                for (int j = 0; j < 5; ++j)
                {
                    double mid = (lo + hi) * .5;
                    if (sweep(mid * lateral) >= centered)
                        lo = mid;
                    else
                        hi = mid;
                }
                lateral *= lo;
                limit = centered;
            }
        }
        shoulder = lateral;
        reach = std::min(limit, release(reach, limit, 7.8));
        const double weight = ease((reach - .48) / 2.08);
        // When a wall is directly behind the walker, continue to the eye
        // line without changing the selected user view or moving the body.
        close = reach < (cut || !close ? 1.10 : 1.27);
        const double distance = reach * ease((reach - .57) / .86);
        const double outer = weight;
        const Pos eye = p + back * distance + rightward * (lateral * distance / boom);
        const double z = floor + 1.67 - .643 * outer + distance * std::sin(pitch);
        const double height = std::max(z, city.heightAt(eye, floor) + .43);
        const double tilt = pitch - .13 + .136 * outer;
        V ray = at(forward(angle)) * std::cos(tilt) - Up * std::sin(tilt);
        if (height > z && distance > .24)
            ray = ray - Up * ((height - z) / distance);
        camera.view(at(eye, height), ray, ratio, 1.73 + (scale - 1.73) * outer);
    }
};
