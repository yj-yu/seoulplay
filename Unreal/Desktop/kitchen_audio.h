#pragma once
#include "supper.h"

// A small, tiled room heard over the counter. All timing is in the
// mixer's 48 kHz sample domain, including the tails between UI pages.
struct KitchenAudio
{
    static constexpr double rate = 48000., tau = 6.283185307179586;
    struct Resonance
    {
        double x{}, y{}, c{}, s{};
        void strike(double frequency, double duration, double amplitude)
        {
            double fall = std::exp(-1. / (duration * rate));
            c = std::cos(frequency * tau / rate) * fall;
            s = std::sin(frequency * tau / rate) * fall;
            y += amplitude;
        }
        double tick()
        {
            double a = c * x - s * y;
            y = s * x + c * y;
            x = a;
            return a;
        }
    };
    struct Air
    {
        double bass{}, rumble{}, room{}, hiss{};
        double sample(double n, double wet)
        {
            // Passing buses reach the counter through the glass. The
            // split above the doorway admits the hiss of rain on stone.
            bass += .004 * (n - bass);
            rumble += .024 * (bass - rumble);
            room += .116 * (n - room);
            hiss += .51 * (n - hiss);
            return .195 * (bass - .6 * rumble) + .022 * (room - bass) + .027 * wet * (hiss - room);
        }
    };
    Air left, right;
    Resonance cup, rim, foot, cutlery, bubble, board, hollow, floor, edge, glaze;
    uint32_t seed = 0xa4667d29;
    int simmer = 0, echo = 106193, stage = 0, tap = -1;
    Supper::Page previous = Supper::Closed;
    double wetness = 0., room = 0., flame = 0., pour = 0., last = 0., spray = 0., tapGain = 0., scrape = 0.;
    // Short, unequal reflection paths from the two tiled walls.
    std::array<float, 997> returnLeft{};
    std::array<float, 683> returnRight{};
    unsigned a = 0, b = 0;
    double random()
    {
        seed = 1664525u * seed + 1013904223u;
        return double(seed >> 8) / 16777216.;
    }
    void porcelain(double gain)
    {
        // The wood takes most of the impact. The rim and its split modes
        // ring very briefly above it, damped by the soup in the bowl.
        double pitch = 1. + .063 * (random() - .5);
        hollow.strike(164. * pitch, .031, .109 * gain);
        floor.strike(91., .048, .073 * gain);
        edge.strike(1657. * pitch, .045, .022 * gain);
        glaze.strike(2549. * pitch, .053, .020 * gain);
        foot.strike(712. * pitch, .022, .065 * gain);
        cup.strike(1368. * pitch, .038, .031 * gain);
        rim.strike(2513. * pitch, .052, .020 * gain);
        cutlery.strike(4385. * pitch, .024, .013 * gain);
        board.strike(296. * pitch, .028, .087 * gain);
        scrape = gain;
    }
    void events(const Supper& meal)
    {
        if (meal.page != previous)
        {
            if (meal.page == Supper::Welcome)
                porcelain(.73);
            if (meal.page == Supper::Memory && previous == Supper::Bill)
                board.strike(512., .053, .041);
        }
        if (meal.step != stage && meal.seated() && meal.step && meal.age[meal.step - 1] < .21)
        {
            // Stock, skimmer, garnish. The second bowl lands slightly
            // later. The timing game remains silent between attempts.
            if (meal.step == 1)
                pour = 1.;
            else if (meal.step == 2)
            {
                cutlery.strike(3212., .052, .033);
                edge.strike(2171., .087, .022);
                cup.strike(1518., .046, .024);
                scrape = .81;
                pour = .72;
            }
            else
                porcelain(1.);
            tap = meal.step == 3 ? 6240 : 4810;
            tapGain = meal.step == 3 ? .66 : .31;
        }
        if (meal.page == Supper::Cooking && meal.missed > last)
            board.strike(218., .038, .064);
        previous = meal.page;
        last = meal.missed;
        stage = meal.seated() ? meal.step : 0;
    }
    void render(const Supper& meal, bool rain, bool muted, float* out, int frames)
    {
        if (!meal.open() || muted)
        {
            if (previous != Supper::Closed)
                *this = {};
            return;
        }
        events(meal);
        const double heat = meal.page == Supper::Cooking ? 1. : .34;
        for (int i = 0; i < frames; ++i)
        {
            room += .001 * (1. - room);
            wetness += .00017 * (double(rain) - wetness);
            flame += .0004 * (heat - flame);
            if (tap >= 0 && --tap < 0)
                porcelain(tapGain);
            if (--simmer <= 0)
            {
                simmer = int((.008 + .13 * random()) * rate / (.51 + flame + pour));
                bubble.strike(320. + random() * 1047., .003 + .0076 * random(),
                              (.009 + .029 * random()) * (.47 * flame + 1.13 * pour));
            }
            if (--echo <= 0)
            {
                echo = int((2.2 + 5.8 * random()) * rate);
                cutlery.strike(3117. + 900. * random(), .079, .009);
            }
            double u = 2. * random() - 1., v = 2. * random() - 1.;
            spray += .34 * (v - spray);
            double water = (v - spray) * (.005 * flame + .022 * pour) + bubble.tick();
            pour *= .99991;
            double plate = .77 * (cup.tick() + rim.tick() + board.tick() + foot.tick() + hollow.tick() +
                                  floor.tick() + edge.tick() + glaze.tick()) +
                           .074 * u * scrape;
            scrape *= .9973;
            double steel = cutlery.tick();
            double l = left.sample(u, .57 * wetness) + .69 * plate + steel + .48 * water;
            double r = right.sample(.82 * v + .18 * u, wetness) + plate + .48 * steel + water;
            double bounceL = returnLeft[a], bounceR = returnRight[b];
            returnLeft[a] = float(r + .18 * bounceR);
            returnRight[b] = float(l + .22 * bounceL);
            a = (a + 1) % returnLeft.size();
            b = (b + 1) % returnRight.size();
            out[2 * i] += float(room * (l + .23 * bounceL));
            out[2 * i + 1] += float(room * (r + .28 * bounceR));
        }
    }
};
