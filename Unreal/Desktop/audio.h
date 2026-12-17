#pragma once
#include "city.h"
#include "Motor.h"
#include "kitchen_audio.h"
#include "recital_audio.h"
#include "night_audio.h"
#include "hand_audio.h"
#include "theatre_music.h"
// Phase-continuous synthesis, shared by the live mixer and offline captures.
struct Audio
{
    SDL_AudioDeviceID device = 0;
    Metro::Motor motor;
    KitchenAudio kitchen;
    TideAudio hydrophones;
    RecitalAudio installation;
    NightAudio night;
    HandAudio fingers;
    TheatreMusic river;
    // Stereo street noise follows camera yaw. Smooth all gains across queued buffers.
    double passing[2]{}, road[2]{}, air[2]{}, beat = 0, heel = 0, signal = 0, phase = 0, hz = 0;
    int lastStep = 0;
    double scrub = 0, sweep = 0, galleryClock = 0;
    Relay::Page relayPage = Relay::Idle;
    double relayClock = 0;
    void receiptTone(const Game& g, float* samples, int count)
    {
        if (relayPage != g.relay.page)
        {
            relayPage = g.relay.page;
            relayClock = 0;
        }
        if (relayPage == Relay::Idle || relayClock >= .68)
            return;
        auto delta = g.relay.goal() - g.sim.walker;
        double pan = Flow::dot(delta, right(g.look)) / std::max(1., delta.length());
        bool success = relayPage == Relay::Result;
        double frequency = success ? 523.25 : relayPage == Relay::Decide ? 392. : 329.63;
        for (int i = 0; i < count; i++)
        {
            double time = relayClock;
            relayClock += 1. / 48000.;
            if (g.mute || time >= .68)
                continue;
            auto bell = [](double t, double hz) {
                if (t < 0)
                    return 0.;
                return .072 * std::min(1., 120. * t) * std::exp(-10. * t) * std::sin(6.2831853 * t * hz);
            };
            double ping =
                bell(time, frequency) + bell(time - .12, frequency * (g.relay.returning() ? .75 : 1.5));
            if (success)
                ping += bell(time - .235, frequency * 2);
            samples[i * 2] += ping * (.8 - .2 * pan);
            samples[i * 2 + 1] += ping * (.8 + .2 * pan);
        }
    }
    double shutter = 1;
    void release(const Game& g, float* out, int count)
    {
        // Separate curtain clicks followed by a short, damped confirmation.
        for (int i = 0; i < count && shutter < .26; ++i, shutter += 1. / 48000.)
        {
            if (g.mute)
                continue;
            auto click = [](double t) {
                return t < 0 ? 0.
                             : .075 * std::exp(-112 * t) * (std::sin(t * 7561.) + .53 * std::sin(t * 19437.));
            };
            double tone = click(shutter) + click(shutter - .048) * .8;
            if (shutter > .079)
            {
                double t = shutter - .079;
                tone += .04 * std::min(1., 210 * t) * std::exp(-29 * t) * std::sin(t * 4926.);
            }
            out[i * 2] += tone;
            out[i * 2 + 1] += tone;
        }
    }
    bool arrived = false;
    double cuePan = 0, announced = -1;
    Request::Phase previous = Request::Idle;
    void ambience(const Game& g, float* out, int count)
    {
        bool quiet = g.mute || g.map || g.paused || g.flying;
        double gain[2]{};
        if (!quiet)
        {
            auto rightAxis = right(g.look);
            for (auto& c : g.vehicles())
            {
                if (g.night.isService(c))
                    continue;
                auto d = c.p - g.sim.player();
                double metres = std::hypot(d.length(), c.h - g.sim.playerZ());
                if (metres >= 72.)
                    continue;
                double pan = (rightAxis.x * d.x + rightAxis.y * d.y) / std::max(1., metres);
                double amp =
                    (c.bus ? .18 : .115) * std::min(1., .15 + c.speed * .064) / (1. + metres * metres * .015);
                gain[0] += amp * (1. - pan * .82);
                gain[1] += amp * (1. + pan * .82);
            }
        }
        auto& nav = g.dispatch.directions;
        // Distance remaining at the junction stays fixed while the car approaches.
        // A second nearby turn can start before the previous chime has faded.
        double mark = nav.left - nav.untilTurn;
        if (!nav.live() || !g.sim.driving || !nav.bend || nav.wrongWay)
            announced = -1;
        else if (!quiet && std::abs(mark - announced) > .5 &&
                 nav.untilTurn < std::clamp(2.6 * g.sim.velocity, 46., 145.))
        {
            announced = mark;
            cuePan = nav.bend > 0 ? .62 : -.62;
            hz = 587.;
            signal = .045;
        }
        if (g.arrived > 0 && !arrived)
        {
            cuePan = 0;
            hz = 784.;
            signal = .062;
        }
        if (previous != g.request.phase)
        {
            cuePan = 0;
            if (g.request.phase == Request::Collect)
            {
                hz = 659.;
                signal = .055;
            }
            if (g.request.phase == Request::Complete)
            {
                hz = 988.;
                signal = .091;
            }
            if (g.request.phase == Request::Late)
            {
                hz = 247.;
                signal = .07;
            }
        }
        arrived = g.arrived > 0;
        previous = g.request.phase;
        int stride = int(g.sim.stride / 3.14159265);
        if (!g.sim.driving && stride != lastStep)
            heel = .27;
        lastStep = stride;
        for (int i = 0; i < count; i++)
        {
            phase = std::fmod(phase + hz * .0001308996939, 12.566370614);
            beat = std::fmod(beat + .0104, 6.283185307);
            scrub += ((g.replay.playing ? 1. : 0.) - scrub) * .003;
            sweep = std::fmod(
                sweep + (180. +
                         650. * std::clamp((g.replay.start - g.race.elapsed) / RaceRewind::duration, 0., 1.)) *
                            .0001308996939,
                6.2831853);
            double cue = scrub * (.051 * std::sin(sweep) + .018 * std::sin(2 * sweep)) +
                         (std::sin(phase) + .33 * std::sin(phase * 1.5)) * signal;
            for (int j = 0; j < 2; j++)
            {
                passing[j] += (std::min(.26, gain[j]) - passing[j]) * .0008;
                double noise = motor.noise();
                road[j] += (noise - road[j]) * .028;
                air[j] += (noise - air[j]) * .32;
                double mix = passing[j] * (road[j] + air[j] * .26) + cue * (1. + (j ? cuePan : -cuePan)) +
                             heel * (air[j] + .36 * std::sin(beat));
                if (!quiet)
                    out[i * 2 + j] = float(std::clamp(out[i * 2 + j] + mix, -.96, .96));
            }
            heel *= .99885;
            signal *= .99977;
        }
    }
    // Keep oscillator time continuous between queued buffers. Re-sync after
    // a pause, a new take, or an audio underrun.
    double playhead = -1;
    int previousSource = -1;
    double clap = 0, clapAge = 1;
    int lastClap = -1;
    static double pluck(double hz, double age)
    {
        if (age < 0 || age >= 2 * Busking::beat)
            return 0;
        double w = 6.283185307 * hz * age;
        return std::min(1., age * 240) * std::exp(-5.2 * age) *
               (std::sin(w) + .32 * std::sin(2.002 * w) + .15 * std::sin(3.01 * w));
    }
    void music(const Game& g, float* out, int frames, double queued)
    {
        auto& b = g.gig;
        bool live = b.page == Busking::Live;
        int source = live ? 0 : g.paused || g.map || g.flying ? -1 : b.source(g.sim.player());
        if (source < 0 || g.mute || !g.song())
        {
            previousSource = -1;
            clapAge = 1;
            lastClap = -1;
            return;
        }
        double t = (live ? b.time : g.time + Busking::target(0)) + queued;
        if (previousSource != source || std::abs(t - playhead) > .06)
            playhead = t;
        previousSource = source;
        if (live && b.last >= 0 && b.last != lastClap && b.hit[b.last] > 0 && b.flash > .2)
        {
            lastClap = b.last;
            clapAge = 0;
        }
        double gain = 1., pan = 0.;
        if (!live)
        {
            Pos d = g.welcome.point(source) - g.sim.player();
            gain = .62 * (1. - d.length() / 26.);
            pan = .48 * Flow::dot(d, right(g.look)) / std::max(1., d.length());
        }
        constexpr double step = Busking::beat;
        const auto& melody = Busking::melody[g.song() - 1];
        bool radio = source == Busking::radio;
        for (int i = 0; i < frames; ++i, playhead += 1. / 48000)
        {
            int beat = int(playhead / step);
            double age = playhead - beat * step;
            int note = beat - 4;
            double signal = live ? .075 * pluck(beat % 4 ? 1050 : 1470, age * 5) : 0.;
            if (note >= 0 && (!live || note < Busking::notes))
            {
                int n = note % Busking::notes;
                double hz = 261.6256 * std::exp2(melody[n] / 12.);
                signal += .17 * pluck(hz, age) + .073 * pluck(hz * 1.5, age - .034);
                if (note)
                    signal += .17 * pluck(261.6256 * std::exp2(melody[(n + 15) % 16] / 12.), age + step);
                signal += .107 * pluck(65.4064 * std::exp2(melody[n - n % 4] / 12.), age);
                if (radio)
                    signal += .123 * pluck(2 * hz, age - step * .5) + .052 * pluck(hz * .5, age - step * .25);
            }
            if (live && clapAge < .16)
            {
                clap += (motor.noise() - clap) * .4;
                double envelope =
                    std::exp(-90 * clapAge) + (clapAge > .012 ? .65 * std::exp(-36 * (clapAge - .012)) : 0.);
                signal += .35 * clap * envelope;
                clapAge += 1. / 48000;
            }
            for (int ch : {0, 1})
            {
                auto& sample = out[2 * i + ch];
                sample = float(std::clamp(sample + gain * signal * (ch ? 1 + pan : 1 - pan), -.96, .96));
            }
        }
    }
    // Three arrangements for the receiver. Its clock also runs while reading a note.
    double receiverTime = 0;
    void receiver(const Game& g, float* samples, int frames)
    {
        int song = Room::variant(g.post, 2);
        if (!g.room.inside() || !g.room.playing || g.mute || song < 0)
        {
            receiverTime = 0;
            return;
        }
        constexpr int tunes[][8] = {
            {5, 9, 12, 9, 5, 9, 12, 9}, {7, 5, 2, 0, 4, 7, 5, 2}, {0, 7, 12, 9, 7, 4, 2, 7}};
        double period = song == 0 ? .38 : song == 1 ? .53 : .31;
        for (int i = 0; i < frames; i++, receiverTime += 1. / 48000)
        {
            int beat = int(receiverTime / period);
            double age = receiverTime - period * beat;
            auto tone = [&](int j, double t)
            {
                double f = 220 * std::exp2(tunes[song][j % 8] / 12.);
                return .123 * pluck(f, t) + .062 * pluck(f * .5, t) + .044 * pluck(f * 1.5, t - .075);
            };
            float wave = float(tone(beat, age) + tone(beat + 7, age + period));
            for (int channel : {0, 1})
                samples[2 * i + channel] += wave * (channel ? 1.f : .84f);
        }
    }
    double chirpAge = 0, chirpHz = 0;
    void beacon(const Game& g, float* samples, int frames)
    {
        if (g.freq.page != Frequency::Field || g.paused || g.mute)
        {
            chirpHz = 0;
            return;
        }
        Pos d = g.freq.goal() - g.sim.walker;
        double distance = d.length();
        double pan = .86 * Flow::dot(d, right(g.look)) / std::max(1., distance);
        double rangeRatio = std::min(1., distance / 48.);
        for (int i = 0; i < frames; ++i, chirpAge += 1. / 48000)
        {
            if (!chirpHz || chirpAge > .35 + .91 * rangeRatio)
            {
                chirpAge = 0;
                chirpHz = (g.freq.last() ? 930. : 735.) - 275. * rangeRatio;
            }
            if (chirpAge >= .23)
                continue;
            double pulse = .17 * pluck(chirpHz, chirpAge) * std::min(1., (.23 - chirpAge) * 40.);
            for (int ch : {0, 1})
            {
                auto& sample = samples[2 * i + ch];
                sample = float(std::clamp(sample + pulse * (ch ? 1. + pan : 1. - pan), -.96, .96));
            }
        }
    }
    double railPhase = 0, railNoise = 0;
    void carriage(const Game& g, float* out, int count)
    {
        if (g.mute || !g.rail.inside() || (g.paused && g.rail.page == Rail::Aisle))
            return;
        for (int i = 0; i < count; ++i)
        {
            railPhase = std::fmod(railPhase + 1. / 48000., 16.);
            double cycle = std::fmod(railPhase, .8);
            railNoise += .081 * (motor.noise() - railNoise);
            double bump = std::exp(-cycle * 52.) + .74 * std::exp(-std::abs(cycle - .138) * 64.);
            double tone =
                .023 * std::sin(6.2831853 * railPhase * 61.) + .009 * std::sin(6.2831853 * railPhase * 182.);
            double wheel = tone + (.085 + .46 * bump) * railNoise;
            double t = g.rail.age + i / 48000.;
            if (t < 1.4)
                wheel += .078 * std::sin(6.2831853 * t * (t < .33 ? 554. : 831.)) *
                         std::exp(-4. * (t < .33 ? t : t - .33));
            for (int k = 0; k < 2; k++)
                out[2 * i + k] = float(std::clamp(out[2 * i + k] + wheel, -.95, .95));
        }
    }
    double purrPhase = 0, breath = 0, purrLevel = 0;
    void purr(const Game& g, float* out, int count)
    {
        if (g.mute || !g.cat.open())
        {
            purrLevel = 0;
            return;
        }
        double tone = 24. + g.cat.id % 5;
        for (int i = 0; i < count; ++i)
        {
            breath = std::fmod(breath + .000076, 6.2831853);
            purrPhase = std::fmod(purrPhase + .000130899694 * (tone + 1.4 * std::sin(breath)), 6.2831853);
            purrLevel += (std::min(1., g.cat.purr * 3.) - purrLevel) * .001;
            double pulse = .5 + .5 * std::cos(purrPhase);
            double value =
                purrLevel * (.65 + .35 * std::sin(breath)) *
                (.12 * std::sin(3 * purrPhase) + .055 * std::sin(5 * purrPhase) + .011 * motor.noise()) *
                pulse;
            for (int j : {0, 1})
                out[2 * i + j] = float(std::clamp(out[2 * i + j] + value, -.96, .96));
        }
    }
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
    // Four bars of electric piano over the player's 8-step loop. The portable
    // copy contains only instruments, never the guest's spoken testimony.
    uint64_t airSample = 0;
    unsigned serial = 0;
    void playAirwave(const Game& g, float* samples, int frames)
    {
        auto& a = g.fm;
        int id = a.inside() ? a.id : a.listening;
        if (id < 0 || (!a.inside() && (!g.walkingFree() || g.paused || g.map)))
            return;
        if (serial != a.serial)
        {
            serial = a.serial;
            airSample = 0;
        }
        unsigned pattern = a.inside() ? a.draft : a.records[id];
        constexpr int span = int(Airwave::period * 48000);
        constexpr double key[] = {146.832, 164.814, 174.614, 195.998, 220., 246.942, 261.626, 293.665};
        constexpr double harmony[] = {1., .75, .83333333, .66666667};
        constexpr double tau = 6.283185307;
        double gain = a.inside() ? 1. : .64;
        for (int i = 0; i < frames; ++i, ++airSample)
        {
            if (g.mute)
                continue;
            int beat = int((airSample / span) % 32), slot = beat % 8;
            double t = double(airSample % span) / 48000., bar = t + slot * Airwave::period;
            double root = tau * key[id] * harmony[beat / 8];
            double sustain = .034 * std::min(1., bar * 40.) * std::min(1., (8 * Airwave::period - bar) * 6.) *
                             std::exp(-bar * .76);
            double left = sustain * (sin(root * bar) + .7 * sin(root * 1.5 * bar));
            double right = sustain * (sin(root * bar) + .5 * sin(root * 1.251 * bar + .28));
            double amp = std::min(1., t * 540.) * std::min(1., (Airwave::period - t) * 130.);
            if (pattern & (1u << slot))
            {
                double drum =
                    .142 * amp * std::exp(-15. * t) * sin(tau * (53. * t + 1.6 * (1. - std::exp(-46. * t))));
                left += drum;
                right += drum;
            }
            if (pattern & (256u << slot))
            {
                double hit = .058 * amp * std::exp(-28. * t) *
                             (sin(tau * 482 * t) + .54 * sin(tau * 1079 * t) + .22 * sin(tau * 2931 * t));
                left += hit;
                right += .52 * hit;
            }
            if (pattern & (65536u << slot))
            {
                double phase = root * t * (slot % 3 == 0 ? 3. : 2.);
                double bell = .073 * amp * std::exp(-6. * t) *
                              sin(phase + .57 * std::exp(-18. * t) * sin(phase * 3.004));
                left += .61 * bell;
                right += bell;
            }
            samples[i * 2] += gain * left;
            samples[i * 2 + 1] += gain * right;
        }
    }
    // The ready chime moves between the three pans, even on the slow setting.
    unsigned sizzle = 17;
    bool ringing[3]{};
    double bellAge[3]{}, lastNoise = 0;
    void panSound(const Game& g, float* samples, int count)
    {
        auto& s = g.stall;
        if (s.page != Hotteok::Grill)
        {
            for (auto& r : ringing)
                r = false;
            return;
        }
        int cooking = 0;
        for (int j = 0; j < 3; j++)
        {
            if (!ringing[j] && s.ready(j))
                bellAge[j] = 0.;
            ringing[j] = s.ready(j);
            cooking += s.cakes[j].side < 2;
        }
        if (g.mute)
            return;
        for (int i = 0; i < count; i++)
        {
            sizzle = sizzle * 1664525u + 1013904223u;
            double noise = double(sizzle >> 16) / 32768. - 1.;
            double fry = (noise - lastNoise) * .006 * cooking;
            lastNoise = noise;
            samples[i * 2] += fry;
            samples[i * 2 + 1] += fry * .83;
            for (int j = 0; j < 3; j++)
            {
                if (!ringing[j] || bellAge[j] > .5)
                    continue;
                double t = bellAge[j];
                bellAge[j] += 1. / 48000;
                double tone = .082 * std::min(1., t * 350.) * std::exp(-12. * t) *
                              std::sin(6.2831853 * (495. + j * 110.) * t);
                samples[2 * i] += tone * (1. - .36 * j);
                samples[2 * i + 1] += tone * (.28 + .36 * j);
            }
        }
    }
    void mix(const Game& g, int count, std::ostream* track = nullptr)
    {
        if (!device && !track)
            return;
        int buffered = 0;
        if (device)
        {
            buffered = int(SDL_GetQueuedAudioSize(device) / (2 * sizeof(float)));
            count = std::max(0, 3600 - buffered);
        }
        if (count <= 0)
            return;
        std::vector<float> buf(count * 2);
        motor.render(g.sim, g.race, g.weather == 2, g.brake, g.flash > .5,
                     g.paused || g.map || g.mute || g.flying || g.replay.busy(), buf.data(), count);
        ambience(g, buf.data(), count);
        music(g, buf.data(), count, buffered / 48000.);
        if (g.room.inside() || g.garden.inside() || g.rail.inside() || g.show.inside())
            for (auto& sample : buf)
                sample *= .12f;
        receiver(g, buf.data(), count);
        beacon(g, buf.data(), count);
        carriage(g, buf.data(), count);
        receiptTone(g, buf.data(), count);
        release(g, buf.data(), count);
        purr(g, buf.data(), count);
        // The opening turns the three prints into a quiet repeating chord.
        // Drive its phase from the queued sample clock, not the frame rate.
        if (g.show.inside() && g.show.policy && !g.mute)
        {
            for (int i = 0; i < count; i++)
            {
                double t = galleryClock;
                galleryClock += 1. / 48000.;
                for (int k = 0; k < 3; ++k)
                {
                    auto& print = g.show.mounted[k];
                    if (!print.present())
                        continue;
                    double dt = std::fmod(t + 8. - k * (g.show.policy == 1 ? 1.33 : 1.84), 8.);
                    constexpr double pitches[] = {196., 246.94, 293.66, 369.99};
                    double phase = 6.2831853 * pitches[print.tone] * dt;
                    double gain = .044 * std::min(1., dt * 14.) * std::exp(-dt * 1.31);
                    double tone = gain * (std::sin(phase) + .18 * std::sin(phase * 2.003));
                    buf[i * 2] += tone * (1. - k * .27);
                    buf[i * 2 + 1] += tone * (.46 + k * .27);
                }
            }
        }
        else
            galleryClock = 0;
        if (g.fm.inside())
            std::fill(buf.begin(), buf.end(), 0.f);
        playAirwave(g, buf.data(), count);
        panSound(g, buf.data(), count);
        kitchen.render(g.supper, g.weather == 2, g.mute, buf.data(), count);
        auto post = Soundings::dais - g.sim.player();
        double distance = post.length();
        bool indoors = g.map || g.paused || g.flying || g.room.inside() || g.show.inside() ||
                       g.garden.inside() || g.rail.inside() || g.fm.inside();
        double bearing = at(post).dot(g.camera.across) / std::max(1., distance);
        hydrophones.render(g.soundings, distance, bearing, g.mute || (!g.soundings.open() && indoors),
                           buf.data(), count);
        const auto& recital = g.recital;
        bool broadcast = g.rail.inside() && recital.release == Resonance::Relay;
        if (recital.inside())
            std::fill(buf.begin(), buf.end(), 0.f);
        double clock = broadcast ? g.rail.age : recital.clock;
        double head = track ? clock - count / 48000. : clock + buffered / 48000.;
        const bool pausedHall = g.paused && (recital.mobile() || g.rail.page == Rail::Aisle);
        installation.render(recital, broadcast, head, AfterRain::right(g.look), g.mute || pausedHall,
                            buf.data(), count);
        const auto& ride = g.night;
        V opening = at(AfterRain::right(ride.vehicle.yaw));
        if (ride.active() && !ride.inCabin())
            opening = (at(ride.vehicle.p, ride.vehicle.h + 1.1) - g.camera.eye).norm();
        night.render(ride, opening.dot(g.camera.across), g.weather == 2, g.mute || g.paused, buf.data(), count);
        auto console = at(Haeon::place(Haeon::spindle), Haeon::level + 1.37) - g.camera.eye;
        double range = std::sqrt(console.dot(console));
        double room = !ride.active() ? std::max(0., 1. - range / 10.) : 0.;
        fingers.render(g.hands, room, console.dot(g.camera.across) / std::max(.01, range),
                       g.mute || (g.paused && !g.hands.open()), buf.data(), count);
        const auto& play = g.theatre;
        V stage = at(HanStage::place(0., 16.), HanStage::level + 2.);
        auto to = stage - g.camera.eye;
        double distanceToStage = std::sqrt(to.dot(to));
        double audience = play.open() ? 1. : indoors ? 0. : HanStage::ease((64. - distanceToStage) / 46.);
        if (audience > 0. || river.gain > 0.)
        {
            auto now = play.clock(g.expressionTime);
            auto young = Passage::path(2, now);
            V crane = at(HanStage::place(young.x, young.y), young.z) - g.camera.eye;
            double flightPan = crane.norm().dot(g.camera.across);
            double speaker = play.open() ? 0. : to.norm().dot(g.camera.across);
            // The field recording may run in slow motion. Keep the
            // physical instrument on the uninterrupted live sound clock.
            double musicTime = play.taped() || play.inspecting() ? g.expressionTime + play.offset : now;
            river.render(play, musicTime + (track ? -count : buffered) / 48000., audience, speaker,
                         flightPan, g.mute || (g.paused && !play.open()), buf.data(), count);
        }
        if (track)
            track->write((char*)buf.data(), buf.size() * sizeof(float));
        if (device)
            SDL_QueueAudio(device, buf.data(), Uint32(buf.size() * sizeof(float)));
    }
};
