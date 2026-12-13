#pragma once
#include "encounters.h"

// The interview chooses the song. Only the best take and licence survive a trip.
struct Busking
{
    static constexpr int club = 17, radio = 28, notes = 16, pass = 10;
    static constexpr double beat = .56, window = .205;
    static constexpr int melody[2][notes] = {{0, 4, 7, 9, 7, 4, 2, 0, 5, 9, 12, 9, 7, 4, 2, 0},
                                             {9, 7, 4, 2, 0, 2, 4, 7, 5, 4, 0, -3, -1, 2, 4, 9}};
    static constexpr const char* pattern[2] = {"LLRRLRRLRLRRLLRL", "RLRLLLRRLRLLRRLR"};
    static const char* title(int song)
    {
        return song == 1 ? "건널목의 여름" : "막차가 지난 뒤";
    }
    enum Page
    {
        Closed,
        Ready,
        Live,
        Break,
        Retry,
        Offer,
        Result
    };
    Page page = Closed;
    int best = 0, licence = 0;
    int score = 0, streak = 0, high = 0, last = -1;
    int hit[notes]{};
    double time = 0, flash = 0;
    bool open() const
    {
        return page != Closed;
    }
    bool pending() const
    {
        return best >= pass && !licence;
    }
    int pay() const
    {
        return licence == 1 ? 16000 : licence == 2 ? 10000 : 0;
    }
    int save() const
    {
        return licence * 32 + best;
    }
    void restore(int value, int song)
    {
        *this = {};
        if (!song || value < 0 || value / 32 > 2 || value % 32 > notes || (value >= 32 && value % 32 < pass))
            return;
        best = value % 32;
        licence = value / 32;
    }
    void begin()
    {
        page = pending() ? Offer : licence ? Result : Ready;
    }
    void start()
    {
        page = Live;
        time = flash = 0;
        score = streak = high = 0;
        last = -1;
        for (int& i : hit)
            i = 0;
    }
    static double target(int i)
    {
        return (i + 4) * beat;
    }
    void mark(int i, bool success)
    {
        last = i;
        hit[i] = success ? 1 : -1;
        flash = .36;
        score += success;
        streak = success ? streak + 1 : 0;
        high = std::max(streak, high);
    }
    void tap(int song, bool right)
    {
        if (page != Live || song < 1 || song > 2)
            return;
        int i = int(std::round(time / beat)) - 4;
        if (i >= 0 && i < notes && !hit[i] && std::abs(time - target(i)) <= window)
            mark(i, (pattern[song - 1][i] == 'R') == right);
    }
    bool advance(double dt)
    {
        if (page != Live)
            return false;
        time += dt;
        flash = std::max(0., flash - dt);
        for (int i = 0; i < notes; ++i)
            if (!hit[i] && time > target(i) + window)
                mark(i, false);
        if (time < target(notes) + .32)
            return false;
        best = std::max(best, score);
        page = pending() ? Offer : licence ? Result : Retry;
        return true;
    }
    int decide(int choice)
    {
        if (page != Offer || !pending() || (choice != 1 && choice != 2))
            return 0;
        licence = choice;
        page = Result;
        return pay();
    }
    // A radio edit travels to Yangcheon. The live-only set stays in Mapo.
    int source(Pos p) const
    {
        if (!licence)
            return -1;
        int id = licence == 1 ? radio : club;
        return (p - Encounters::spot(id).resident).length() < 26 ? id : -1;
    }
};
