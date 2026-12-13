#pragma once
#include "encounters.h"

// The first interview determines which family print is on the light table.
// Strip offsets are temporary. Only a confirmed print and final decision persist.
struct Studio
{
    static constexpr int district = 16;
    static constexpr Pos door{1777, -316};
    static constexpr Pos table{1772.45, -316};
    enum Page
    {
        Closed,
        Align,
        Offer,
        Result
    };
    Page page = Closed;
    int stage = 0; // 0 waiting, 1 printed, 2 exhibition, 3 private
    int selected = 1;
    int offset[4]{};
    bool hint = false;
    bool open() const
    {
        return page != Closed;
    }
    bool done() const
    {
        return stage >= 2;
    }
    int reward() const
    {
        return stage == 2 ? 18000 : stage == 3 ? 12000 : 0;
    }
    void restore(int data, int photo)
    {
        *this = {};
        if (photo && data >= 0 && data <= 3)
            stage = data;
    }
    void begin(int photo)
    {
        if (!photo || stage || open())
            return;
        page = Align;
        selected = 1;
        hint = false;
        offset[1] = photo == 1 ? 1 : -2;
        offset[2] = photo == 1 ? -2 : 1;
        offset[3] = photo == 1 ? 2 : -1;
    }
    void adjust(int column, int shift)
    {
        if (page != Align)
            return;
        selected = 1 + (selected - 1 + column + 3) % 3;
        offset[selected] = std::clamp(offset[selected] + shift, -2, 2);
        hint = false;
    }
    int matches() const
    {
        return int(!offset[1]) + int(!offset[2]) + int(!offset[3]);
    }
    bool print()
    {
        if (page != Align || stage)
            return false;
        if (matches() != 3)
        {
            hint = true;
            return false;
        }
        stage = 1;
        page = Closed;
        return true;
    }
    int decide(int choice)
    {
        if (page != Offer || stage != 1 || (choice != 1 && choice != 2))
            return 0;
        stage = choice + 1;
        page = Result;
        return reward();
    }
    const char* goal() const
    {
        switch (stage)
        {
        case 1:
            return "인화한 사진을 은채에게 전달";
        case 2:
            return "골목 전시   /   초상 공개";
        case 3:
            return "가족 소장   /   풍경만 전시";
        default:
            return "오후사진관에서 사진 인화";
        }
    }
};
