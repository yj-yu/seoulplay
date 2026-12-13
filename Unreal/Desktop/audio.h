#pragma once
#include "city.h"
// Phase-continuous synthesis, shared by the live mixer and offline captures.
struct Audio
{
    SDL_AudioDeviceID device = 0;
    double phase = 0, freq = 36, level = 0, wind = 0, tone = 0, pulse = 0, impact = 0, tire = 0, hum = 0,
           last = 0;
    uint32_t seed = 122;
    int gates = 0, beeps = 0;
    bool bump = false;
    void open()
    {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            return;
        SDL_AudioSpec format{};
        format.channels = 2;
        format.freq = 48000;
        format.format = AUDIO_F32SYS;
        format.samples = 512;
        device = SDL_OpenAudioDevice(nullptr, 0, &format, nullptr, 0);
        if (device)
            SDL_PauseAudioDevice(device, 0);
    }
    ~Audio()
    {
        if (device)
            SDL_CloseAudioDevice(device);
    }
    double noise()
    {
        seed = 1664525u * seed + 1013904223u;
        return (seed >> 8) * (2. / 16777216) - 1;
    }
    void mix(const Game& g, int count, std::ostream* track = nullptr)
    {
        if (!device && !track)
            return;
        auto& s = g.sim;
        int beep = g.race.active ? int(std::ceil(-std::min(g.race.elapsed, 0.))) : 0;
        if (g.race.passed > gates || beep != beeps)
        {
            pulse = 1;
            tone = g.race.finished ? 990. : beep > 0 ? 460. : 760.;
        }
        gates = g.race.passed;
        beeps = beep;
        if (g.flash > .5 && !bump)
            impact = 1;
        bump = g.flash > .5;
        if (device)
        {
            int buffered = int(SDL_GetQueuedAudioSize(device) / (2 * sizeof(float)));
            count = std::max(0, 3600 - buffered);
        }
        if (count <= 0)
            return;
        double speed = std::abs(s.velocity);
        double rpm = 32 + std::min(97., speed * 9.) + std::fmod(speed, 9.4) * 6.2 + (s.boosting ? 26 : 0);
        double target = (s.driving ? 1. : .23) * (.045 + .085 * std::min(1., speed / 26.));
        double volume = g.paused || g.map || g.mute || g.flying ? 0. : 1.;
        std::vector<float> buf(count * 2);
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
            tire += tau * (1090 + wind * 64) / 48000;
            double skid = std::min(1., std::max(0., std::abs(s.slip) * .13 - .35)) * (g.brake ? .084 : .031);
            double mono =
                engine * level + volume * (wind * speed * .004 + hum * impact * 3 + skid * std::sin(tire));
            last += tau * tone / 48000.;
            mono += volume * pulse * (std::sin(last) + .57 * std::sin(last * 1.5)) * .104;
            impact *= .99961;
            pulse *= g.race.finished ? .99992 : .99967;
            for (int j = 0; j < 2; j++)
                buf[i * 2 + j] =
                    float(std::clamp(mono + (g.weather == 2 ? .039 : .002) * noise() * volume, -.89, .89));
        }
        if (track)
            track->write((char*)buf.data(), buf.size() * sizeof(float));
        if (device)
            SDL_QueueAudio(device, buf.data(), Uint32(buf.size() * sizeof(float)));
    }
};
