#pragma once
#include "CityLife.h"
namespace Metro
{
// Interleaved stereo, 48 kHz. Keep oscillator and transient state across buffer boundaries.
struct Motor
{
    double phase = 0, freq = 36, level = 0, wind = 0, tone = 0, pulse = 0, impact = 0, tire = 0, hum = 0,
           last = 0;
    uint32_t seed = 122;
    int gates = 0, beeps = 0;
    bool bump = false;
    double noise()
    {
        seed = 1664525u * seed + 1013904223u;
        return (seed >> 8) * (2. / 16777216) - 1;
    }
    void render(const AfterRain::Run& s, const Sprint& race, bool rain, bool brake, bool collision, bool quiet,
                float* buf, int count)
    {
        int beep = race.active ? int(std::ceil(-std::min(race.elapsed, 0.))) : 0;
        if (race.passed > gates || beep != beeps)
        {
            pulse = 1;
            tone = race.finished ? 990. : beep > 0 ? 460. : 760.;
        }
        gates = race.passed;
        beeps = beep;
        if (collision && !bump)
            impact = 1;
        bump = collision;
        if (count <= 0)
            return;
        double speed = std::abs(s.velocity);
        double rpm = 32 + std::min(97., speed * 9.) + std::fmod(speed, 9.4) * 6.2 + (s.boosting ? 26 : 0);
        double target = (s.driving ? 1. : .23) * (.045 + .085 * std::min(1., speed / 26.));
        double volume = quiet ? 0. : 1.;

        for (int i = 0; i < count; i++)
        {
            constexpr double tau = 6.283185307;
            freq += (rpm - freq) * .00056;
            phase = std::fmod(phase + tau * freq / 48000, tau * 2);
            level += (target * volume - level) * .001;
            double engine = std::sin(phase) + .47 * std::sin(phase * 2 + .5) + .28 * std::sin(phase * 3) +
                            .34 * std::sin(phase * .5);
            double grain = noise();
            wind += (grain - wind) * .12;
            hum += (grain - hum) * .017;
            tire = std::fmod(tire + tau * (1090 + wind * 64) / 48000, tau);
            double skid = std::min(1., std::max(0., std::abs(s.slip) * .13 - .35)) * (brake ? .084 : .031);
            double mono =
                engine * level + volume * (wind * speed * .004 + hum * impact * 3 + skid * std::sin(tire));
            last = std::fmod(last + tau * tone / 48000., tau * 2);
            mono += volume * pulse * (std::sin(last) + .57 * std::sin(last * 1.5)) * .104;
            impact *= .99961;
            pulse *= race.finished ? .99992 : .99967;
            for (int j = 0; j < 2; j++)
                buf[i * 2 + j] = float(std::clamp(mono + (rain ? .039 : .002) * noise() * volume, -.89, .89));
        }
    }
};
} // namespace Metro
