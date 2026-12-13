#pragma once
#include "city.h"
#include "Motor.h"
// Phase-continuous synthesis, shared by the live mixer and offline captures.
struct Audio
{
    SDL_AudioDeviceID device = 0;
    Metro::Motor motor;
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
    void mix(const Game& g, int count, std::ostream* track = nullptr)
    {
        if (!device && !track)
            return;
        if (device)
        {
            int buffered = int(SDL_GetQueuedAudioSize(device) / (2 * sizeof(float)));
            count = std::max(0, 3600 - buffered);
        }
        if (count <= 0)
            return;
        std::vector<float> buf(count * 2);
        motor.render(g.sim, g.race, g.weather == 2, g.brake, g.flash > .5,
                     g.paused || g.map || g.mute || g.flying, buf.data(), count);
        if (track)
            track->write((char*)buf.data(), buf.size() * sizeof(float));
        if (device)
            SDL_QueueAudio(device, buf.data(), Uint32(buf.size() * sizeof(float)));
    }
};
