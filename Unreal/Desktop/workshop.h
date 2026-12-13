#pragma once
#include "encounters.h"

// Unlocks depend on conversations, never on recordings collected from the car.
struct Workshop
{
    enum Outfit
    {
        Everyday,
        Trail,
        Guide,
        Quilt,
        Count
    };
    static constexpr int hiker = 29, porter = 14, cutter = 21, mender = 32;
    static constexpr int cost[] = {0, 3000, 3000, 6000};
    static constexpr const char* names[] = {"평상복", "북한산 산행복", "용산 길잡이 조끼", "다시 잇는 서울"};
    int equipped = Everyday, cursor = Everyday;
    unsigned owned = 1;
    bool open = false, confirm = false, changed = false;
    double rotation = 0;
    bool has(int id) const
    {
        return owned & (1u << id);
    }
    bool quick() const
    {
        return equipped == Trail || equipped == Quilt;
    }
    bool guide() const
    {
        return equipped == Guide || equipped == Quilt;
    }
    int nextContact(const Encounters& people) const
    {
        if (has(cursor))
            return -1;
        if (cursor == Trail && !people.answer(hiker))
            return hiker;
        if (cursor == Guide && !people.answer(porter))
            return porter;
        if (cursor == Quilt)
        {
            if (!people.answer(cutter))
                return cutter;
            if (!people.answer(mender))
                return mender;
            if (people.count() < 5)
                for (int i = DistrictStart; i < SiteCount; ++i)
                    if (!people.answer(i))
                        return i;
        }
        return -1;
    }
    void show()
    {
        open = true;
        cursor = equipped;
        confirm = changed = false;
        rotation = .38;
    }
    void select(int step)
    {
        cursor = (cursor + step + Count) % Count;
        confirm = changed = false;
    }
    bool apply(const Encounters& people, int64_t& balance)
    {
        if (!open || nextContact(people) >= 0 || cursor == equipped)
            return false;
        if (!has(cursor))
        {
            if (balance < cost[cursor])
                return false;
            if (!confirm)
            {
                confirm = true;
                return false;
            }
            balance -= cost[cursor];
            owned |= 1u << cursor;
        }
        equipped = cursor;
        changed = true;
        confirm = false;
        return true;
    }
    int save() const
    {
        return int(owned) | (equipped << 4);
    }
    void restore(int state, const Encounters& people)
    {
        *this = {};
        if (state < 1 || state >= 64 || !(state & 1))
            return;
        for (cursor = 1; cursor < Count; ++cursor)
            if ((state & (1 << cursor)) && nextContact(people) < 0)
                owned |= 1u << cursor;
        equipped = has(state >> 4) ? state >> 4 : Everyday;
        cursor = equipped;
    }
};
