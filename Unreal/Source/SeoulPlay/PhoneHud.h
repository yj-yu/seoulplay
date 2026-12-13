#pragma once
#include "PhoneControls.h"
#include <string>
#include <string_view>
#include <cstdio>
namespace Phone
{
using Ink = uint32_t;
using Text = std::u16string;
constexpr Ink white = 0xffffffff, dark = 0x08111cf1, shade = 0x0b1422bb, fog = 0xafc2d7ff, lime = 0xc3fa41ff,
              amber = 0xffb348ff, steel = 0x233449fa, petrol = 0x112031ff, black = 0x0b151fff;
constexpr const char16_t* stations[] = {
    u"광화문",   u"을지로 3가", u"한남대교", u"강남역", u"여의도", u"홍대입구", u"잠실역",
    u"성수",     u"동대문",     u"관악구",   u"강남구", u"서초구", u"송파구",   u"영등포구",
    u"용산구",   u"종로구",     u"중구",     u"마포구", u"성동구", u"동작구",   u"광진구",
    u"동대문구", u"노원구",     u"서대문구", u"성북구", u"강서구", u"구로구",   u"금천구",
    u"양천구",   u"은평구",     u"강북구",   u"도봉구", u"중랑구", u"강동구"};
static_assert(std::size(stations) == Metro::SiteCount);
constexpr const char16_t* weatherNames[] = {u"맑음", u"노을", u"비", u"심야"};
constexpr const char16_t* finishes[] = {u"한강 블루", u"한라봉", u"진주빛", u"먹빛", u"동백", u"청자"};
struct Glyph
{
    unsigned code;
    int width;
};
#include "PhoneGlyphs.inl"
inline Text number(int64_t v, int digits = 0, bool grouping = false)
{
    Text out;
    do
    {
        if (grouping && !out.empty() && out.size() % 4 == 3)
            out.insert(out.begin(), u',');
        out.insert(out.begin(), char16_t(u'0' + v % 10));
        v /= 10;
    } while (v > 0 || int(out.size()) < digits);
    return out;
}
inline Text won(int64_t n)
{
    return number(n, 0, true) + u"원";
}
inline Text timer(double seconds)
{
    int centis = int(std::min(86399., std::max(0., seconds)) * 100);
    return number(centis / 6000, 2) + u":" + number(centis / 100 % 60, 2) + u"." + number(centis % 100, 2);
}
struct Quad
{
    Rect box, uv;
    Ink ink;
    double angle;
    bool map;
};
struct State
{
    const AfterRain::Run& sim;
    const Metro::Surface& world;
    const Metro::Sprint& race;
    const Metro::Dispatch& job;
    const Garage& garage;
    int site, weather;
    bool flight;
    Pos origin;
    double yaw;
    int credit = 0;
};
struct Hud
{
    std::vector<Quad> list;
    static constexpr double cell = 80;
    // First row of the atlas contains masks, the remaining cells hold Korean and Latin glyphs.
    void image(Rect b, int item, Ink c, double angle = 0)
    {
        double x = (item % 25) * cell, y = (item / 25) * cell;
        list.push_back(
            {b, {(x + .5) / 2048, (y + .5) / 2048, (cell - 1) / 2048, (cell - 1) / 2048}, c, angle, false});
    }
    void box(Rect b, Ink c)
    {
        image(b, 0, c);
    }
    void disc(Pos p, double r, Ink c)
    {
        image({p.x - r, p.y - r, 2 * r, 2 * r}, 1, c);
    }
    void ring(Pos p, double r, Ink c)
    {
        image({p.x - r, p.y - r, 2 * r, 2 * r}, 2, c);
    }
    void line(Pos a, Pos b, double width, Ink color)
    {
        Pos d = b - a, mid = (a + b) * .5;
        double len = d.length();
        if (len > .01)
            image({mid.x - len * .5, mid.y - width * .5, len, width}, 0, color,
                  std::atan2(d.y, d.x) * 57.29577951);
    }
    void panel(Rect b, Ink c, double radius = 8)
    {
        double r = std::min({b.w * .5, b.h * .5, radius});
        if (r < 1)
        {
            box(b, c);
            return;
        }
        double x = b.x, y = b.y, w = b.w, h = b.h;
        box({x + r, y, w - 2 * r, h}, c);
        for (int i = 0; i < 2; i++)
        {
            double side = x + (w - r) * i;
            box({side, y + r, r, h - 2 * r}, c);
            for (int j = 0; j < 2; j++)
                list.push_back({{side, y + (h - r) * j, r, r},
                                {(80.5 + 39.5 * i) / 2048, (.5 + 39.5 * j) / 2048, 39.5 / 2048, 39.5 / 2048},
                                c,
                                0,
                                false});
        }
    }
    static int glyph(char16_t ch)
    {
        auto it = std::lower_bound(std::begin(glyphs), std::end(glyphs), unsigned(ch),
                                   [](auto a, unsigned c) { return a.code < c; });
        return it != std::end(glyphs) && it->code == unsigned(ch) ? int(it - std::begin(glyphs)) : 0;
    }
    static double length(std::u16string_view str, double size)
    {
        double total = 0;
        for (auto c : str)
            total += glyphs[glyph(c)].width;
        return total * size / 56.;
    }
    void label(std::u16string_view str, Pos p, double size, Ink c = white, double align = .5,
               double maxWidth = 2000)
    {
        double width = length(str, size);
        size *= std::min(1., maxWidth / std::max(1., width));
        double x = p.x - length(str, size) * align;
        for (auto ch : str)
        {
            int idx = glyph(ch);
            double step = glyphs[idx].width * size / 56., dim = cell * size / 56.;
            if (ch != u' ')
                image({x + (step - dim) * .5, p.y - dim * .5, dim, dim}, 25 + idx, c);
            x += step;
        }
    }
    void logo(Pos p, double k = 1)
    {
        for (int i = 0; i < 3; i++)
            line({p.x + i * 5 * k, p.y + 6 * k}, {p.x + (i * 5 + 5) * k, p.y - 6 * k}, 3.2 * k,
                 i == 2 ? white : lime);
        label(u"SEOULPLAY", {p.x + 22 * k, p.y}, 15 * k, white, 0);
    }
    void paint(Pad& pad, const State& s)
    {
        pad.hits.clear();
        list.clear();
        const double w = pad.w, h = pad.h, edge = pad.edge, mid = w * .5;
        auto hit = [&](Rect r, Act a, int value = 0) { pad.hits.push_back({r, {a, value}}); };
        auto button = [&](Rect r, Act a, Text title, bool lit = false, int value = 0) {
            hit(r, a, value);
            panel(r, lit ? lime : steel);
            label(title, r.middle(), 15, lit ? black : white, .5, r.w - 12);
        };
        auto circle = [&](Pos p, double r, Act a, int icon, bool hot = false) {
            hit({p.x - r, p.y - r, 2 * r, 2 * r}, a);
            bool selected = pad.held(a);
            disc(p, r, selected ? white : hot ? lime : dark);
            if (!selected && !hot)
                ring(p, r, 0xdceaf04d);
            image({p.x - .56 * r, p.y - .56 * r, 1.12 * r, 1.12 * r}, icon, (hot || selected) ? black : white);
        };
        const auto& race = s.race;
        const auto& job = s.job;
        const auto& car = s.sim;
        auto& g = s.garage;
        if (pad.page != Page::Road)
        {
            box({0, 0, w, h}, 0x030912bb);
            double size = std::min(676., w - 2 * edge), x = mid - size * .5, y = h * .5 - 163,
                   right = x + size - 20;
            panel({x, y, size, 326}, dark, 17);
            x += 20;
            const double area = right - x;
            logo({x + 3, y + 32}, 1.12);
            label(won(job.balance), {right - 62, y + 32}, 16, lime, 1, 192);
            circle({right - 20, y + 32}, 22, pad.page == Page::Menu ? Act::Resume : Act::Pause, 3);
            if (pad.page == Page::Menu)
            {
                auto col = (area - 20) / 3;
                label(Text(stations[s.site]) + u"   /   " + weatherNames[s.weather], {x, y + 76}, 20, white, 0);
                label(u"필름 배달   " + number(job.count()) + u" / 34", {right, y + 76}, 14, fog, 1);
                button({x, y + 100, col, 51}, Act::Delivery, job.active ? u"배달 취소" : u"필름 배달");
                button({x + col + 10, y + 100, col, 51}, Act::Cup, u"스프린트");
                button({x + 2 * col + 20, y + 100, col, 51}, Act::Map, u"서울 지도");
                button({x, y + 160, col, 48}, Act::Garage, u"차고");
                button({x + col + 10, y + 160, col, 48}, Act::Sky, Text(u"날씨   ") + weatherNames[s.weather]);
                button({x + 2 * col + 20, y + 160, col, 48}, Act::Sound,
                       pad.muted ? u"소리 켜기" : u"소리 끄기");
                button({x, y + 217, col, 45}, Act::ReturnCar, u"출발지 복귀");
                if (!race.active && !job.active)
                    button({x + col + 10, y + 217, col, 45}, Act::Flight,
                           s.flight ? u"지상 복귀" : u"항공 카메라");
                else
                    button({x + col + 10, y + 217, col, 45}, Act::View, u"시점 변경");
                button({x + 2 * col + 20, y + 217, col, 45}, Act::Resume, u"계속하기", true);
                label(u"가속을 누른 채 위로 밀면 부스트   /   빈 화면을 밀면 시선 조절", {mid, y + 292}, 13,
                      fog);
            }
            else if (pad.page == Page::Map)
            {
                double mapSize = 224, cx = x + mapSize + 18, cw = right - cx;
                list.push_back({{x, y + 65, mapSize, mapSize}, {0, 0, 1, 1}, white, 0, true});
                auto pin = [&](Pos pos) {
                    return Pos{x + mapSize * (.5 + pos.x / 40000), y + 65 + mapSize * (.5 - pos.y / 40000)};
                };
                auto& v = Metro::sites[pad.district];
                auto loc = pin(Metro::position(v.lat, v.lon));
                disc(pin(s.origin), 4, white);
                ring(loc, 8, lime);
                disc(loc, 4, lime);
                label(u"서울   /   " + Text(stations[pad.district]), {cx, y + 76}, 18, white, 0);
                double bw = (cw - 16) / 3.;
                for (int i = 0; i < 9; i++)
                {
                    int id = pad.tab * 9 + i;
                    if (id >= Metro::SiteCount)
                        continue;
                    button({cx + (bw + 8) * (i % 3), y + 96 + (i / 3) * 49., bw, 44}, Act::District,
                           stations[id], id == pad.district, id);
                }
                button({cx, y + 249, 46, 46}, Act::Previous, u"이전");
                label(number(pad.tab + 1) + u"/4", {cx + 73, y + 272}, 14);
                button({cx + 100, y + 249, 46, 46}, Act::Next, u"다음");
                button({cx + 155, y + 249, cw - 155, 46}, Act::Travel, u"이동", true);
                label(u"이동하면 진행 중인 임무가 종료됩니다", {mid, y + 311}, 12, fog);
            }
            else if (pad.page == Page::Cup)
            {
                label(u"스프린트", {x, y + 77}, 19, white, 0);
                label(u"첫 완주 15,000원   /   첫 골드 추가 25,000원", {right, y + 77}, 13, fog, 1);
                for (int i = 0; i < Metro::Events; i++)
                {
                    auto& route = Metro::course(i);
                    double top = y + 98 + 54 * i;
                    panel({x, top, area, 48}, steel);
                    hit({x, top, area, 48}, Act::Race, i);
                    label(number(i + 1, 2), {x + 14, top + 24}, 15, lime, 0);
                    label(stations[route.site], {x + 56, top + 24}, 16, white, 0);
                    label((g.medals & (16 << i)) ? u"골드 달성" : u"골드  " + timer(route.gold),
                          {x + 180, top + 24}, 13, amber, 0);
                    label(race.best[i] > 0 ? timer(race.best[i]) : u"기록 없음", {right - 98, top + 24}, 14,
                          fog, 1);
                    label(u"출발", {right - 44, top + 24}, 16, lime);
                }
            }
            else
            {
                label(u"차고   /   도색", {x, y + 79}, 20, white, 0);
                double cellWidth = area / 6;
                for (int i = 0; i < 6; i++)
                {
                    Pos p{x + cellWidth * (i + .5), y + 143};
                    disc(p, 26, Garage::colors[i]);
                    ring(p, 31, i == pad.paint ? lime : steel);
                    hit({p.x - cellWidth * .5, p.y - 35, cellWidth, 104}, Act::Paint, i);
                    label(finishes[i], {p.x, y + 193}, 13, white, .5, cellWidth - 5);
                    label(i == g.selected ? u"장착 중"
                          : g.has(i)      ? u"보유"
                                          : won(Garage::prices[i]),
                          {p.x, y + 216}, 12, i == g.selected ? lime : fog);
                }
                label(pad.notice > 0 && pad.message == 2 ? u"잔액이 부족합니다"
                                                         : u"배달과 레이스로 도색 비용을 모으세요",
                      {x, y + 275}, 14, fog, 0);
                button({right - 190, y + 250, 190, 51}, Act::Buy, g.has(pad.paint) ? u"적용" : u"구매 후 적용",
                       true);
            }
            return;
        }
        double l = edge, r = w - edge;
        panel({l, 12, 114, 108}, dark, 13);
        hit({l, 12, 114, 108}, Act::Map);
        Pos center{l + 57, 66};
        auto radar = [&](Pos p) {
            auto d = p - s.origin;
            auto side = AfterRain::right(s.yaw), fwd = AfterRain::forward(s.yaw);
            return Pos{Metro::Flow::dot(d, side), -Metro::Flow::dot(d, fwd)} * .32;
        };
        s.world.nearby(s.origin, 240, [&](const auto& tile, float, float) {
            for (auto& road : tile.roads)
            {
                auto a = radar({tile.east + road.a.x, -tile.south - road.a.z});
                if (std::abs(a.x) > 49 || std::abs(a.y) > 46)
                    continue;
                auto b = radar({tile.east + road.b.x, -tile.south - road.b.z});
                line(center + a, center + b, std::clamp(road.half * .55, 1., 6.),
                     road.kind > 2 && road.kind < 16 ? 0x27374cff : 0x44576eff);
            }
        });
        for (auto& traffic : s.world.traffic)
        {
            auto at = radar(traffic.p);
            if (std::abs(at.x) < 48 && std::abs(at.y) < 44)
                disc(center + at, 1.35, white);
        }
        if (job.active)
        {
            Pos prev{};
            for (auto p : job.job().guide)
            {
                auto pt = radar(p);
                if (pt.length() < 49 && prev.length() < 49)
                    line(center + prev, center + pt, 2.6, amber);
                prev = pt;
            }
        }
        if (race.active || job.active || (!car.driving && !s.flight))
        {
            auto target = race.active ? race.goal().p : job.active ? job.target(car) : car.car;
            auto dir = radar(target);
            auto q = center + dir * std::min(1., 44. / std::max(.01, dir.length()));
            disc(q, 4, race.active ? lime : amber);
            ring(q, 7, white);
        }
        image({center.x - 9, center.y - 9, 18, 18}, 4, lime);
        panel({l + 121, 12, 113, 47}, shade);
        logo({l + 131, 26}, .87);
        label(stations[s.site], {l + 131, 45}, 13, white, 0, 69);
        label(weatherNames[s.weather], {l + 225, 45}, 12, fog, 1);
        circle({r - 22, 36}, 23, Act::Pause, 5);
        circle({r - 78, 36}, 23, Act::View, 6);
        if (!race.active && !job.active && !s.flight)
        {
            button({r - 91, 71, 91, 44}, Act::Delivery, u"배달");
            button({r - 190, 71, 91, 44}, Act::Cup, u"스프린트");
        }
        if (job.active || race.active || race.finished || job.delivered)
        {
            Text headline, detail;
            Ink accent = lime;
            if (race.active)
            {
                int next = race.passed + 1;
                headline = number(next, 2) + u" / " + number(race.route().gates.size(), 2) + u"    " +
                           timer(race.elapsed);
                detail = number(int((race.goal().p - car.car).length())) + u" m";
                if (race.elapsed < 0)
                    detail = number(int(std::ceil(-race.elapsed)));
                else if (race.pulse > 0)
                    detail = u"체크포인트";
            }
            else if (job.active)
            {
                accent = amber;
                headline = u"필름 배달   " + number(int(job.remaining(car))) + u" m";
                detail = job.ready(car) ? u"전달 버튼을 누르세요"
                         : car.driving
                             ? (job.remaining(car) < 20 ? u"정차 후 하차" : u"주황색 경로를 따라 이동")
                             : u"수령처까지 걸어가세요";
            }
            else if (job.delivered)
            {
                headline = u"배달 완료   +" + won(job.fee);
                detail = number(job.count()) + u" / 34";
            }
            else
            {
                headline = (race.record ? u"신기록   " : u"완주   ") + timer(race.elapsed);
                detail = s.credit ? u"+" + won(s.credit) : u"최고   " + timer(race.best[race.id]);
            }
            double anchor = std::max(mid, l + 342);
            panel({anchor - 99, 12, 198, 54}, dark);
            label(headline, {anchor, 29}, 16, accent, .5, 182);
            label(detail, {anchor, 51}, 13, white, .5, 182);
        }
        auto stick = pad.stick;
        disc(stick, 65, 0x09131f8a);
        ring(stick, 65, 0xffffff73);
        disc(stick, 46, 0x101b2d6a);
        ring(stick, 46, 0xffffff47);
        if (car.driving && !s.flight)
            line({stick.x - 48, stick.y}, {stick.x + 48, stick.y}, 2, 0xffffff78);
        disc(stick + pad.thumb * 42, 23, pad.held(Act::Stick) ? lime : 0xe2eaf2ee);
        image({stick.x - 12 + pad.thumb.x * 42, stick.y - 12 + pad.thumb.y * 42, 24, 24}, 7, black);
        if (s.flight)
        {
            circle({r - 43, h - 83}, 39, Act::Higher, 8, true);
            circle({r - 132, h - 83}, 34, Act::Lower, 9);
            button({r - 128, h - 185, 116, 44}, Act::Flight, u"지상 복귀");
        }
        else if (car.driving)
        {
            Pos pedal{r - 49, h - 88};
            hit({pedal.x - 43, pedal.y - 61, 86, 122}, Act::Gas);
            panel({pedal.x - 41, pedal.y - 60, 82, 120}, pad.held(Act::Gas) ? white : lime, 31);
            image({pedal.x - 21, pedal.y - 39, 42, 46}, 10, black);
            label(car.boosting ? u"부스트" : u"가속", {pedal.x, pedal.y + 26}, 16, black);
            circle({r - 145, h - 71}, 37, Act::Reverse, 11);
            label(u"제동", {r - 145, h - 71 + 21}, 11);
            circle({r - 143, h - 153}, 32, Act::Drift, 12);
            if (!race.active)
                button({r - 93, h - 205, 87, 44}, Act::Interact, u"하차");
            panel({mid - 80, h - 89, 160, 62}, dark, 16);
            label(number(int(std::round(std::abs(car.velocity) * 3.6)), 3), {mid + 8, h - 65}, 36, white, 1);
            label(u"KM/H", {mid + 18, h - 59}, 12, fog, 0);
            box({mid - 62, h - 43, 124, 4}, steel);
            if (car.energy > .001)
                box({mid - 62, h - 43, 124 * car.energy, 4}, car.boosting ? amber : lime);
        }
        else
        {
            circle({r - 43, h - 83}, 38, Act::Turbo, 10, true);
            button({r - 181, h - 105, 90, 49}, Act::Interact, job.ready(car) ? u"전달" : u"탑승",
                   job.ready(car));
        }
        if (pad.notice > 0 && pad.message != 2)
        {
            panel({mid - 118, h - 136, 236, 38}, dark);
            label(pad.message == 1   ? u"정차한 후 하차하세요"
                  : pad.message == 3 ? u"차량 옆으로 이동하세요"
                                     : u"여기서는 내릴 수 없습니다",
                  {mid, h - 117}, 14, white);
        }
    }
};
} // namespace Phone
