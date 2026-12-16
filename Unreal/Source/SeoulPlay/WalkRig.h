#pragma once
#include "StreetSim.h"

namespace AfterRain::Walking
{
inline double ease(double x)
{
    x = std::clamp(x, 0., 1.);
    return x * x * (3. - 2. * x);
}

// Only a known resident close to the player's line of sight can affect
// the shoulder. A pedestrian walking through the shot cannot take it over.
struct Subject
{
    double weight = 0., depth = 4., across = 0., rise = 0.;
    double approach = 0.;
    bool left = false;
    void consider(const Surface& world, Pos walker, double ground, double heading, Pos person)
    {
        const auto ray = person - walker;
        const double range = ray.length();
        if (range > 13. || range < .65)
            return;
        const Pos aim = forward(heading);
        const double ahead = aim.x * ray.x + aim.y * ray.y;
        const double side = aim.y * ray.x - aim.x * ray.y;
        const double view = ease((ahead / range - .855) / .122);
        const double strength = view * ease((8.8 - range) / 5.2) * ease((ahead - .54) / 1.);
        const double preview = view * ease((13. - range) / 3.65) * ease((ahead - .49) / .86);
        if (preview <= 0.)
            return;
        const double delta = world.elevation(person) - ground;
        const double heightFit = ease((1.37 - std::abs(delta)) / .83);
        const double confidence = preview * heightFit;
        if (confidence <= 0. || confidence / std::max(1., ahead) <= approach / std::max(1., depth))
            return;
        const int count = int(std::ceil(range / .26));
        for (int i = 1; i < count; ++i)
            if (!world.clear(walker + ray * (double(i) / count), .11, true))
                return;
        // Check the upcoming sight lines along this approach, rather
        // than jumping shoulders as a single trunk crosses the face.
        const Pos toward = ray * (-1. / range), lateral{-toward.y, toward.x};
        auto risk = [&](double sideSign) {
            double result = 0.;
            for (double distance : {4.2, 6.5, 8.5, 10.8})
            {
                const double offset = distance < 7. ? 1.28 : .92;
                Pos eye = person + toward * distance + lateral * (offset * sideSign);
                result += world.obstruction(eye, person, ground, .34);
            }
            return result;
        };
        const double rightRisk = risk(1.);
        const bool preferLeft = rightRisk > .28 && rightRisk > risk(-1.) + .28;
        *this = {strength * heightFit, ahead, side, delta, confidence, preferLeft};
    }
};

struct Shot
{
    Pos eye;
    double height, yaw, down, lens;
};

// The boom is swept diagonally in world metres. Leave aiming, walking
// and action tests in the unmodified control frame. Only the lens moves.
struct Rig
{
    bool active = false, close = false;
    double last = -1., pace = 0., reach = 0., shoulder = 0.;
    Pos origin{};
    double bearing = 0.;
    double engaged = 0., crossing = 0., convergence = 0., lift = 0., focus = 5.36;
    Shot frame(const Surface& city, Pos p, double floor, double angle, double pitch, double ratio, double lobby,
               double speed, double clock, Subject subject = {})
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

        // Compress the last few walking metres into a shoulder two-shot.
        // Ease back out before an overtake, a sprint or a deliberate look up.
        const double intent =
            subject.weight * ease((.59 - std::abs(pitch - .142)) / .36) * ease((5.32 - speed) / 2.78);
        engaged = release(engaged, intent, 6.45);
        const double boom = 2.86 + .55 * pace - 1.045 * engaged;
        const double scale = 2.14 - .21 * pace + .47 * engaged;
        const double preference = subject.left ? subject.approach : 0.;
        crossing = release(crossing, std::max(ease(lobby), preference), 4.32);
        const double sign = 1. - 2. * crossing;
        const double cross = std::clamp(-subject.across * sign, 0., .7);
        const double side = ((.837 - 1.67 * crossing) + sign * (.45 * engaged + .28 * cross * intent)) *
                            std::min(1., ratio * .68);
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
        // Score a few nearby offsets only if a real trunk is in the way.
        // Start on the selected shoulder and prefer a small correction.
        const Pos other = p + forward(angle) * subject.depth + rightward * subject.across;
        const auto obstruction = [&](double shift) {
            const Pos from = p + back * boom + rightward * shift;
            double player = city.obstruction(from, p, floor, .235);
            double contact = city.obstruction(from, other, floor, .31);
            return (player + contact) * ease(intent * 4.);
        };
        // Keep the normal walking shoulder stable outside a conversation approach.
        double best = intent > 0. ? obstruction(side) : 0.;
        double offsetGoal = side;
        if (best > .006)
        {
            for (int step = 1; step <= 10; ++step)
            {
                for (double direction : {-1., 1.})
                {
                    const double probe = side + sign * direction * step * .105;
                    if (probe * sign < .21 || std::abs(probe) > 1.52 * std::min(1., ratio * .68))
                        continue;
                    const double score = .014 * step + obstruction(probe);
                    if (score < best && sweep(probe) >= boom)
                    {
                        offsetGoal = probe;
                        best = score;
                    }
                }
                if (best <= .014 * step)
                    break;
            }
        }
        double lateral = release(shoulder, offsetGoal, 11.);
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

        const double relative = reach / boom;
        const double outer = ease((relative - .18) / .715);
        close = reach < (cut || !close ? 1.10 : 1.27);
        const double distance = reach * ease((reach - .57) / .86);
        const double offset = lateral * distance / boom;
        const Pos eye = p + back * distance + rightward * offset;
        // Once the camera reaches the pavement, continue tilting the lens
        // instead of cancelling the player's upward input with ground lift.
        const double upward = ease((-pitch - .05) / .36);
        const double z = floor + 1.67 - (.643 - .315 * engaged) * outer +
                         distance * std::sin(pitch) * (1. - .88 * upward);
        const double height = std::max(z, city.heightAt(eye, floor) + .43);
        // Re-centre the ray at the other actor's plane. Orbiting the stick
        // still changes the control yaw directly, with no lock or snap.
        const double wall = ease((relative - .45) / .45);
        const double pan = std::atan2(offset, boom + std::max(1., subject.depth * .84));
        convergence = release(convergence, intent * std::clamp(pan, -.355, .355), 9.5);
        lift = release(lift, intent * std::clamp(subject.rise / (boom + subject.depth), -.14, .14), 8.);
        const double tilt = pitch - .13 + (.136 - .057 * engaged) * outer - lift * wall;
        const double slope = distance > .24 ? (height - z) * (1. - upward) / distance : 0.;
        const double down = std::atan2(std::sin(tilt) + slope, std::cos(tilt));
        const double lens = 1.73 + (scale - 1.73) * outer;
        const double depth = std::hypot(distance + subject.depth, subject.across - offset);
        const double street = 5.36 + 2.55 * pace;
        focus = release(focus, street + (std::max(3., depth + .45) - street) * intent * wall, 7.);
        return {eye, height, angle - convergence * wall, down, lens};
    }
};
} // namespace AfterRain::Walking
