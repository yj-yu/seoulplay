#pragma once
#include "CityLife.h"
#include "Dispatch.h"
#include <cstdint>

namespace Phone
{
using AfterRain::Pos;
enum class Page
{
    Road,
    Menu,
    Map,
    Cup,
    Garage
};
enum class Act
{
    Idle,
    Orbit,
    Stick,
    Gas,
    Reverse,
    Drift,
    Turbo,
    Interact,
    View,
    Sky,
    Pause,
    Resume,
    Garage,
    Map,
    Flight,
    Lower,
    Higher,
    ReturnCar,
    Delivery,
    Cup,
    Sound,
    District,
    Next,
    Previous,
    Travel,
    Paint,
    Buy,
    Race,
    Continue,
    Navigation
};
struct Button
{
    Act action = Act::Idle;
    int value = 0;
    bool operator==(const Button&) const = default;
};
struct Rect
{
    double x, y, w, h;
    bool contains(Pos p) const
    {
        return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h;
    }
    Pos middle() const
    {
        return {x + w * .5, y + h * .5};
    }
};
struct Hit
{
    Rect area;
    Button key;
};
struct Touch
{
    Pos at;
    bool down = false;
};
using Fingers = std::array<Touch, 10>;

struct Frame
{
    AfterRain::Controls input;
    Button tap;
    Pos drag;
    double altitude = 0;
};
struct Pad
{
    struct Finger
    {
        Pos origin, at;
        Button key;
        bool down = false;
    };
    std::array<Finger, 10> fingers{};
    std::vector<Hit> hits;
    Page page = Page::Road;
    Pos thumb, stick;
    double w = 844, h = 390, scale = 1, edge = 52;
    int district = 3, tab = 0, paint = 0;
    bool muted = false;
    double notice = 0;
    int message = 0;
    void flash(int id)
    {
        message = id;
        notice = 2.2;
    }
    void open(Page p)
    {
        page = p;
        thumb = {};
        hits.clear();
        // Keep contacts captured until lifted. A finger on a pedal must not
        // trigger a new button behind it when the screen changes.
        for (auto& f : fingers)
            f.key = {};
    }
    void resize(int width, int height)
    {
        if (width <= 0 || height <= 0)
            return;
        double ratio = std::min(width / 724., height / 374.);
        if (std::abs(ratio - scale) > .0001 || std::abs(w - width / ratio) > .1 ||
            std::abs(h - height / ratio) > .1)
            open(page);
        scale = ratio;
        w = width / ratio;
        h = height / ratio;
        edge = w / h > 1.95 ? 57. : 32.;
        stick = {edge + 76, h - 102};
    }
    bool held(Act a) const
    {
        for (auto& f : fingers)
            if (f.down && f.key.action == a)
                return true;
        return false;
    }
    Button hit(Pos at) const
    {
        for (auto i = hits.rbegin(); i != hits.rend(); ++i)
            if (i->area.contains(at))
                return i->key;
        if (page != Page::Road)
            return {};
        if (at.x < edge + 178 && at.y > h - 192)
            return {Act::Stick};
        return {Act::Orbit};
    }
    Frame step(const Fingers& sample, bool drive, double speed, double dt)
    {
        Frame result{};
        notice = std::max(0., notice - dt);
        thumb = {};
        for (size_t i = 0; i < fingers.size(); ++i)
        {
            auto& f = fingers[i];
            auto& s = sample[i];
            if (!s.down)
            {
                if (f.down && f.key.action != Act::Idle && hit(f.at) == f.key &&
                    (f.at - f.origin).length() < 19)
                {
                    switch (f.key.action)
                    {
                    case Act::Gas:
                    case Act::Reverse:
                    case Act::Drift:
                    case Act::Stick:
                    case Act::Orbit:
                    case Act::Turbo:
                    case Act::Lower:
                    case Act::Higher:
                        break;
                    default:
                        if (result.tap.action == Act::Idle)
                            result.tap = f.key;
                        break;
                    }
                }
                f = {};
                continue;
            }
            auto p = s.at * (1. / scale);
            if (!f.down)
            {
                auto k = hit(p);
                if ((k.action == Act::Orbit || k.action == Act::Stick) && held(k.action))
                    k = {};
                f = {p, p, k, true};
            }
            Pos delta = p - f.at;
            f.at = p;
            switch (f.key.action)
            {
            case Act::Orbit:
                result.drag = delta;
                break;
            case Act::Stick: {
                auto v = p - stick;
                if (drive)
                    v.y = 0;
                double r = v.length();
                double magnitude = std::clamp((r - 5.) / 43., 0., 1.);
                thumb = v * (magnitude / std::max(.001, r));
                result.input.turn = thumb.x * (drive ? .48 + .52 * std::abs(thumb.x) : 1.);
                if (drive)
                    result.input.turn *= 1. - .21 * std::clamp(speed / 46., 0., 1.);
                else
                    result.input.gas = -thumb.y;
                break;
            }
            case Act::Gas:
                result.input.gas = 1;
                result.input.boost |= f.origin.y - p.y > 36;
                break;
            case Act::Drift:
                result.input.brake = true;
                break;
            case Act::Turbo:
                result.input.boost = true;
                break;
            case Act::Lower:
                result.altitude = -1;
                break;
            case Act::Higher:
                result.altitude = 1;
                break;
            default:
                break;
            }
        }
        if (held(Act::Reverse))
        {
            result.input.gas = -1;
            result.input.boost = false;
        }
        return result;
    }
};
struct Garage
{
    static constexpr uint32_t colors[] = {0x275bdeff, 0xff5328ff, 0xeae8deff,
                                          0x253044ff, 0xaf1236ff, 0x14b09fff};
    static constexpr int prices[] = {0, 15000, 25000, 40000, 60000, 90000};
    int selected = 0, owned = 1, medals = 0;
    bool has(int id) const
    {
        return id >= 0 && id < 6 && (owned & (1 << id));
    }
    bool equip(int id, Metro::Dispatch& job)
    {
        if (id < 0 || id >= 6)
            return false;
        if (!has(id))
        {
            if (job.balance < prices[id])
                return false;
            job.balance -= prices[id];
            owned |= 1 << id;
        }
        selected = id;
        return true;
    }
    int award(const Metro::Sprint& race, Metro::Dispatch& job)
    {
        if (!race.finished || race.id < 0 || race.id >= Metro::TotalEvents)
            return 0;
        int credit = 0;
        int completion = race.id == Metro::Neon::id ? 256 : 1 << race.id,
            gold = race.id == Metro::Neon::id ? 512 : completion << 4;
        if (!(medals & completion))
        {
            medals |= completion;
            credit += 15000;
        }
        if (!race.assisted && race.elapsed <= race.route().gold && !(medals & gold))
        {
            medals |= gold;
            credit += 25000;
        }
        job.balance += credit;
        return credit;
    }
};
} // namespace Phone
