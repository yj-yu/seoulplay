#pragma once
#include "album.h"
#include "post.h"

// A portable room in the neighbourhood lodging network. The street simulation
// keeps its position while the player uses a separate local floor plan.
struct Room
{
    enum Page
    {
        Outside,
        Floor,
        Bed,
        Frame,
        Desk
    };
    Page page = Outside;
    static constexpr double height = 107.;
    bool playing = false;
    Pos feet{};
    double streetLook = 0, streetPitch = 0;
    int photo = -1, cursor = 0;
    static constexpr const char* skies[] = {"맑은 낮", "해 질 녘", "비 오는 날", "심야"};
    static constexpr const char* gifts[] = {"막차 모형", "왼손 문진", "탁상 라디오"};
    static constexpr const char* notes[][3] = {
        {"근무표 덕에 아버지 아침 약을 챙겨요. 못 탄 세 분 이름을 적어 보냈어요.",
         "놓친 버스를 기다리며 광수 씨와 아침을 먹었어요. 내일은 제가 살게요.",
         "신입 이름을 전화기에 넣었어요. 첫 당번인 제가 새벽 내내 깨어 있었죠."},
        {"기계가 고장을 먼저 알린 덕에 딸 운동회에 갔어요. 보험료는 또 올랐고요.",
         "규격이 안 맞는 손을 모아 문진을 부었어요. 이 무게가 다 기다린 시간이죠.",
         "야간 당번이던 나리 씨가 손을 고쳤고, 저는 그 집 아이 신발을 지었어요."},
        {"할머니가 제 목소리로 자장가를 만드셨어요. 제게도 파일을 달라고 했어요.",
         "보라 씨가 수요일마다 쉬어요. 그날은 제가 전화해서 다음 장을 읽어요.",
         "고모가 보낸 건 라디오예요. 다음엔 자기 이야기를 읽어 달라네요."}};
    static_assert(std::size(notes) == Post::count);
    bool inside() const
    {
        return page != Outside;
    }
    void enter(double yaw, double pitch)
    {
        playing = false;
        streetLook = yaw;
        streetPitch = pitch;
        feet = {0, -2.32};
        page = Floor;
    }
    static bool clear(Pos q)
    {
        // Allow the player to slide along furniture, keeping the near plane clear.
        if (std::abs(q.x) > 2.62 || std::abs(q.y) > 2.62)
            return false;
        for (auto box : {AfterRain::Box{-3, -.53, -.84, 2.89},
                         {.32, 1.64, 3, 3},
                         {2.13, -1.35, 3, 1.64},
                         {-3, -2.86, -2.01, -1.18},
                         {-3, -1.23, -2.02, -.48}})
            if (q.x > box.x0 && q.x < box.x1 && q.y > box.y0 && q.y < box.y1)
                return false;
        return true;
    }
    void step(AfterRain::Controls input, double dt)
    {
        Pos d = forward(input.view) * input.gas + right(input.view) * input.turn;
        d = d * (2.45 * dt / std::max(1., d.length()));
        if (clear({feet.x + d.x, feet.y}))
            feet.x += d.x;
        if (clear({feet.x, feet.y + d.y}))
            feet.y += d.y;
    }
    Page nearby() const
    {
        if (feet.y > .94 && feet.x > .12)
            return Desk;
        if (feet.x > 1.23 && feet.y > -1.19 && feet.y <= .94)
            return Frame;
        if (feet.x < -.22 && feet.y > -1.05)
            return Bed;
        return Floor;
    }
    static int variant(const Post& p, int i)
    {
        return p.progress[i] - Post::settled;
    }
    void select(int delta, const Album& a)
    {
        int count = page == Frame ? Album::count + 1 : page == Bed ? 4 : Post::count;
        do
        {
            cursor = (cursor + delta + count) % count;
        } while (page == Frame && cursor && a.shots[cursor - 1].empty());
    }
    void inspect(int weather, const Album& a, const Post& p)
    {
        page = nearby();
        cursor = 0;
        if (page == Bed)
            cursor = weather;
        if (page == Frame)
            cursor = photo + 1;
        if (page == Desk && p.total())
            while (variant(p, cursor) < 0)
                ++cursor;
        if (page == Frame && !cursor && a.total())
            select(1, a);
    }
    void restore(int slot, const Album& a)
    {
        *this = {};
        if (slot >= 1 && slot <= Album::count && !a.shots[slot - 1].empty())
            photo = slot - 1;
    }
};
