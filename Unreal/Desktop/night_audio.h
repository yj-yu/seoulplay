#pragma once
#include "night_ride.h"
#include <array>

// Render the motor, roadway, pneumatic door and stop notices from the
// motion of this coach. No sample files or external service are needed.
// All envelopes and delays are measured on the stereo sample clock.
struct NightAudio
{
    using B = NightRide;
    static constexpr double rate = 48000., tau = 6.283185307179586;
    struct Ear
    {
        double road = 0., rotor = 0., low = 0., hiss = 0.;
        std::array<float, 1423> early{};
    };
    Ear ear[2];
    uint32_t seed = 0x75de125u;
    B::Page page = B::Away;
    int bulb = 0, mark = 0;
    unsigned cursor = 0;
    double clock = 0., roll = 0., motor = 0., whirr = 0., tread = 0., pull = 0., age = 0., lamp = 0.,
           speed = 0., glass = 0., inside = 0.;

    double air()
    {
        seed = seed * 1664525u + 1013904223u;
        return double(seed >> 8) * (1. / 8388608.) - 1.;
    }
    static double note(double age, double hz, double tail = 5.1)
    {
        if (age < 0. || age > 1.8)
            return 0.;
        double t = tau * hz * age;
        double fade = std::min(1., age * 312.) * std::exp(-age * tail);
        return fade * (std::sin(t) + .264 * std::sin(2.002 * t) + .071 * std::sin(4.074 * t));
    }
    static double ping(B::Page page, double t)
    {
        // Two rising tones on entry and the same interval in reverse
        // before the exit closes. Give the final stop a distinct third.
        switch (page)
        {
        case B::Doors:
        case B::Arrive:
        case B::Collect:
            return .071 * note(t, 554.365) + .06 * note(t - .238, 830.609) +
                   (page == B::Arrive ? .065 * note(t - .454, 1108.73) : 0.);
        case B::Closing:
        case B::Leaving:
            return .056 * (note(t, 830.609, 8.) + note(t - .174, 554.365, 8.));
        case B::Check:
            return .044 * (note(t, 440.) + note(t - .26, 493.883));
        case B::Board:
        case B::Letter:
            return .042 * note(t, 622.254, 10.);
        case B::Calling:
            return .047 * (note(t, 698.46, 10.) + note(t - .14, 932.33, 9.));
        default:
            return 0.;
        }
    }
    void render(const B& q, double pan, bool rainy, bool mute, float* buf, int count)
    {
        if (!q.open())
        {
            if (page != B::Away)
                *this = {};
            return;
        }
        bool sliding = q.page == B::Doors || q.page == B::Closing || q.page == B::Collect ||
                       q.page == B::Leaving || q.page == B::Arrive;
        if (page != q.page)
        {
            page = q.page;
            age = 0.;
            mark = q.seen;
            bulb = q.focus;
            lamp = 1.;
        }
        else if (mark != q.seen || bulb != q.focus)
        {
            mark = q.seen;
            bulb = q.focus;
            lamp = 0.;
        }
        bool open = q.page == B::Doors || q.page == B::Collect || q.page == B::Arrive;
        const double speedGoal = q.active() ? q.path.speed : 0.;
        const double driveGoal = q.paused() ? 0. : q.path.decel;
        double through = q.inCabin() ? 1. - .62 * q.door() : 0.;
        double target = q.paused()   ? .27
                        : q.aboard() ? 1.
                        : q.active() ? std::clamp(1. - .048 * (q.center() - q.origin).length(), .11, .84)
                                     : 0.;
        // Differences of two low-pass filters approximate the motor-air
        // resonance near each wheel well. A short stereo return couples
        // the entry chime and step impact to the two glass walls.
        for (int i = 0; i < count; ++i)
        {
            double t = age;
            age += 1. / rate;
            clock += 1. / rate;
            inside += (through - inside) * .0021;
            glass += (target - glass) * .0012;
            speed += (speedGoal - speed) * .0014;
            pull += (driveGoal - pull) * .0007;
            double rpm = speed / 13.45;
            double load = .17 + .6 * std::abs(pull) + .28 * rpm;
            auto run = [](double& u, double hz) {
                u += hz / rate;
                if (u >= 1.)
                    u -= 1.;
                return tau * u;
            };
            double motorPhase = run(motor, 142. + 43.89 * speed);
            double sub = run(whirr, 71. + 21.945 * speed);
            double hubPhase = run(tread, 28. + speed * 2.14);
            double tire = run(roll, 1.4 * speed / 2.8274);
            double pwm = .011 * std::sin(motorPhase) + .004 * std::sin(2. * motorPhase) + .006 * std::sin(sub);
            double traction = load * (.026 * std::sin(hubPhase) + .009 * std::sin(hubPhase * 2.) +
                                      std::min(1., speed * .38) * pwm);
            double cabin = .0044 * std::sin(tau * 60. * clock) + .0028 * std::sin(tau * 120.3 * clock);
            double chime = ping(page, t);
            if (lamp < .37)
            {
                chime += .035 * note(lamp, mark & (1 << bulb) ? 1108.73 : 659.255, 17.);
                lamp += 1. / rate;
            }
            double click = 0., press = 0., turn = 0.;
            if (sliding && t < 1.14)
            {
                double x = std::min(1., t / .82);
                double movement = std::sin(tau * .5 * x);
                turn = .009 * movement * std::sin(tau * (open ? 265. + 58. * t : 313. - 74. * t) * t);
                press = (open ? .086 : .059) * std::min(1., t * 42.) * std::exp(-t * 6.3) + .012 * movement;
                click = .071 * note(t - .021, 106., 32.) + .055 * note(t - .793, 78., 34.) +
                        .032 * note(t - .831, 158., 41.);
            }
            if (page == B::Collect && t > 1.11 && t < 5.8)
            {
                double phase = std::fmod(t - 1.11, .533);
                click += .039 * note(phase, 82., 34.) + .017 * note(phase - .09, 147., 48.);
            }
            double road = .098 * rpm * (.84 + .16 * std::sin(tire));
            for (int e = 0; e < 2; e++)
            {
                auto& a = ear[e];
                double noise = air();
                a.rotor += (noise - a.rotor) * .081;
                a.low += (a.rotor - a.low) * .012;
                a.hiss += (noise - a.hiss) * .47;
                double side = std::clamp(pan, -1., 1.) * (e ? 1. : -1.);
                double transfer = .81 + .47 * side;
                double city = buf[i * 2 + e];
                a.road += (city - a.road) * .076;
                double outside = city + (a.road * .32 - city) * inside;
                double asphalt = road * (a.low + .46 * (a.rotor - a.low)) +
                                 (rainy ? .017 * rpm : .004 * rpm) * (a.hiss - a.rotor);
                double door = (press * (a.hiss - a.rotor) + turn + click) * transfer;
                double dry = chime * (.91 + .172 * side) + glass * (door + traction + asphalt + inside * cabin);
                unsigned at = cursor % (e ? 1423u : 1103u);
                double reflected = a.early[at];
                a.early[at] = float(dry + .319 * reflected);
                buf[i * 2 + e] = mute ? 0.f : float(outside + dry + .088 * reflected);
            }
            ++cursor;
        }
    }
};
