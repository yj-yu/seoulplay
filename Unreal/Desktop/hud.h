#pragma once
#include "city.h"
#include "street_labels.h"
#include <cstdio>
#include <string>
#include <string_view>
struct HUD
{
    using U = uint32_t;
    static constexpr U white = 0xffffffff, lime = 0xc8ff3aff, dark = 0x09111ce8, muted = 0xb9c6d3ff,
                       amber = 0xffb351ff;
    static constexpr const char* names[] = {
        "광화문", "을지로 3가", "한남대교", "강남역",   "여의도",   "홍대입구", "잠실역", "성수",   "동대문",
        "관악구", "강남구",     "서초구",   "송파구",   "영등포구", "용산구",   "종로구", "중구",   "마포구",
        "성동구", "동작구",     "광진구",   "동대문구", "노원구",   "서대문구", "성북구", "강서구", "구로구",
        "금천구", "양천구",     "은평구",   "강북구",   "도봉구",   "중랑구",   "강동구"};
    struct Pixel
    {
        float x, y, u, v;
        uint8_t r, g, b, a;
    };
    struct Glyph
    {
        int index, width;
    };
    Program program{"ui", false};
    Geometry buffer;
    std::vector<Pixel> vertices;
    std::map<U, Glyph> glyphs;
    double width = 1440, height = 810, rows;
    HUD()
    {
        auto buf = bytes("Desktop/data/glyphs.bin");
        Reader r{buf.data(), buf.size()};
        int i = 0;
        while (r.i < r.n)
        {
            U c = r.dword();
            glyphs[c] = {i++, int(r.dword())};
        }
        rows = std::ceil(i / 32.);
        buffer.start();
        buffer.attrib(0, 2, 0, 20);
        buffer.attrib(1, 2, 8, 20);
        buffer.attrib(2, 4, 16, 20, GL_UNSIGNED_BYTE);
    }
    void screen(int w, int h)
    {
        double k = std::min(h / 810., w / 1200.);
        width = w / k;
        height = h / k;
    }
    void flush(int atlas = 8)
    {
        program.use();
        program.set("textAtlas", atlas);
        program.set("city", 9);
        program.set("prints", 15);
        program.set("portraits", 11);
        Uniform2f(program.loc("canvas"), width, height);
        BindVertexArray(buffer.vao);
        BindBuffer(GL_ARRAY_BUFFER, buffer.buffers[0]);
        BufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Pixel), vertices.data(), GL_STREAM_DRAW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_TRIANGLES, 0, int(vertices.size()));
        glDisable(GL_BLEND);
        vertices.clear();
    }
    void vertex(double x, double y, U color, double u = -1, double v = 0)
    {
        vertices.push_back({float(x), float(y), float(u), float(v), uint8_t(color >> 24), uint8_t(color >> 16),
                            uint8_t(color >> 8), uint8_t(color)});
    }
    void box(double x, double y, double w, double h, U color, double skew = 0, double u = -1, double v = 0,
             double du = 0, double dv = 0)
    {
        for (int i : {0, 1, 2, 0, 2, 3})
        {
            int j = i == 1 || i == 2, k = i >= 2;
            vertex(x + j * w + (1 - k) * skew, y + k * h, color, u + du * j, v + dv * k);
        }
    }
    void line(Pos a, Pos b, double w, U color)
    {
        Pos d = b - a, side = Pos{d.y, -d.x} * (.5 * w / std::max(.001, d.length()));
        for (Pos p : {a - side, a + side, b + side, b + side, b - side, a - side})
            vertex(p.x, p.y, color);
    }
    void disk(Pos center, double radius, U color, int count = 40)
    {
        for (int i = 0; i < count; i++)
        {
            vertex(center.x, center.y, color);
            for (int j : {i, i + 1})
            {
                Pos p = center + forward(6.2831853 * j / count) * radius;
                vertex(p.x, p.y, color);
            }
        }
    }
    static U alpha(U c, double a)
    {
        return (c & 0xffffff00) | U(255 * std::clamp(a, 0., 1.));
    }
    void text(std::string_view str, double x, double y, double size, U color = white, double align = 0,
              double slant = 0, double spacing = 0)
    {
        std::vector<Glyph> list;
        double k = size / 54., w = 0;
        U code = 0;
        for (size_t i = 0; i < str.size(); i++)
        {
            uint8_t c = str[i];
            code = c < 128    ? c
                   : c >= 240 ? c & 7
                   : c >= 224 ? c & 15
                   : c >= 192 ? c & 31
                              : (code << 6) + (c & 63);
            if (i + 1 < str.size() && (str[i + 1] & 192) == 128)
                continue;
            // Old installations can have an earlier font alongside a new
            // executable. One missing character must not end a street visit.
            auto found = glyphs.find(code);
            if (found == glyphs.end())
                found = glyphs.find('?');
            if (found == glyphs.end())
                continue;
            auto g = found->second;
            list.push_back(g);
            w += g.width * k + spacing;
        }
        x -= align * w;
        // A blank cell at the edge of the font texture can pick up
        // a neighbour through mip filtering. Advance without drawing it.
        for (auto g : list)
        {
            if (g.index != 0)
                box(x + (g.width - 64) * .5 * k, y - 5 * k, 64 * k, 64 * k, color, slant * size,
                    (g.index % 32) / 32., (g.index / 32) / rows, 1 / 32., 1 / rows);
            x += g.width * k + spacing;
        }
    }
    template <class... Args> static std::string print(const char* format, Args... args)
    {
        char out[256];
        std::snprintf(out, sizeof out, format, args...);
        return out;
    }
    void shadow(std::string_view s, double x, double y, double size, U color = white, double align = 0,
                double skew = 0)
    {
        text(s, x + 1.6, y + 2, size, 0x000000a0, align, skew);
        text(s, x, y, size, color, align, skew);
    }
    void badge(double x, double y)
    {
        for (int i = 0; i < 3; i++)
            box(x + i * 10, y, 6, 21, i == 2 ? white : lime, 9);
        text("SEOULPLAY", x + 42, y - 2, 21, white, 0, .075, 1);
        text("2035", x + 181, y + 1, 15, muted);
    }
    static constexpr U cyan = 0x49e6ffff;
    static std::string kilometres(double d)
    {
        return d >= 1000 ? print("%.1f km", d / 1000) : print("%.0f m", d);
    }
    void routeMap(const Directions& route, Pos car, double x, double y, double size)
    {
        if (!route.live())
            return;
        auto point = [&](Pos p) { return Pos{x + size * (.5 + p.x / 40000), y + size * (.5 - p.y / 40000)}; };
        for (int pass : {0, 1})
        {
            Pos last = point(car);
            for (size_t i = route.at; i <= route.path.size(); i++)
            {
                auto p = point(i < route.path.size() ? route.path[i].p : route.destination);
                if ((p - last).length() < 1 && i < route.path.size())
                    continue;
                line(last, p, pass ? 3.5 : 6., pass ? cyan : dark);
                last = p;
            }
        }
        disk(point(car), 9, dark);
        disk(point(car), 6, white);
        disk(point(route.destination), 8, dark);
        disk(point(route.destination), 5, cyan);
    }
    double mapSize() const
    {
        return std::min(height * .96, width - 540.);
    }
    Pos mapPoint(double x, double y) const
    {
        return Pos{(x - .5) * width, (.5 - y) * height} * (40000. / mapSize());
    }
    bool onMap(double x, double y) const
    {
        Pos p = mapPoint(x, y);
        return std::abs(p.x) < 20000 && std::abs(p.y) < 20000;
    }
    int nearest(double x, double y) const
    {
        Pos p = mapPoint(x, y);
        int best = DistrictStart;
        for (int i = best + 1; i < SiteCount; ++i)
            if ((DistrictJournal::stop(i) - p).length() < (DistrictJournal::stop(best) - p).length())
                best = i;
        return best;
    }
    int gridHit(double x, double y) const
    {
        double u = x * width - (width - mapSize()) * .5 + 246;
        double v = y * height - height * .5 + 370 - 197;
        if (u < 0 || u >= 220 || v < 0 || v >= 190 || std::fmod(u, 44.) >= 41 || std::fmod(v, 38.) >= 32)
            return -1;
        return DistrictStart + int(u / 44) + int(v / 38) * 5;
    }
    bool pierHit(double x, double y) const
    {
        double dx = (x - .5) * width, dy = y * height - (height - mapSize()) * .5 - 18;
        return std::abs(dx) < 197 && dy > 0 && dy < 58;
    }
    bool railHit(double x, double y) const
    {
        double u = x * width - (width + mapSize()) * .5 - 24;
        double v = y * height - height * .5 + 370 - 666;
        return u >= 0 && u < 210 && v >= 0 && v < 34;
    }
    bool visitHit(double x, double y) const
    {
        double u = x * width - (width + mapSize()) * .5 - 24;
        double v = y * height - height * .5 + 370 - 608;
        return u >= 0 && u < 216 && v >= 0 && v < 48;
    }
    void mapView(const Game& g)
    {
        double size = mapSize(), x = (width - size) * .5, y = (height - size) * .5;
        double l = x - 246, r = x + size + 24, base = height * .5 - 370;
        const auto& journal = g.journal;
        const int site = g.hover;
        const auto& entry = DistrictJournal::entry(site);
        bool walking = !g.sim.driving && !g.flying;
        bool unlocked = journal.owns(site);
        bool preview = g.districtRoute.live();
        const auto& route = preview ? g.districtRoute : g.dispatch.directions;
        box(0, 0, width, height, 0x09151eff);
        box(x, y, size, size, white, 0, 2, 0, 1, 1);
        badge(l, base + 8);
        text("서울의 목소리", l, base + 90, 31);
        text(print("수집    %02d   /   25", journal.total()), l, base + 147, 20, cyan);
        for (int i = 0; i < DistrictJournal::count; ++i)
        {
            int id = DistrictStart + i;
            double bx = l + i % 5 * 44, by = base + 197 + i / 5 * 38;
            box(bx, by, 38, 32, id == site ? lime : journal.owns(id) ? 0x157e87ff : 0x192e3eff, 3);
            if (walking && g.visits.answer(id))
                disk({bx + 35, by + 4}, 4, amber);
            if (g.notebookAvailable() && g.rail.policy(id))
                disk({bx + 4, by + 4}, 3.5, g.rail.policy(id) == 1 ? cyan : amber);
            if (walking && g.friendWalk.policy(id))
                box(bx + 4, by + 28, 30, 3, g.friendWalk.policy(id) == 1 ? cyan : amber);
            text(print("%02d", i + 1), bx + 20, by + 7, 15,
                 id == site         ? dark
                 : journal.owns(id) ? white
                                    : muted,
                 .5);
        }
        if (g.friendWalk.active())
        {
            auto& trip = g.friendWalk;
            text("나란히    /    동행 지도", l, base + 420, 19, amber);
            text(print("%s 님과 걷는 중", Encounters::story(trip.guest).name), l, base + 466, 18);
            if (!trip.policy(trip.guest))
            {
                text("만나러 갈 이웃", l, base + 530, 16, muted);
                text(print("%s    /    %s", names[trip.host()], Encounters::story(trip.host()).name), l,
                     base + 561, 21, cyan);
            }
        }
        else
        {
            text(walking ? "동네에서 주민을 만나" : "각 구의 기록 지점까지", l, base + 420, 18);
            text(walking ? "대답을 골라 보세요." : "직접 운전해 정차하세요.", l, base + 451, 18);
            if (walking)
                text(g.stall.policy(site) == 1   ? "호떡    /    AI 예약함"
                     : g.stall.policy(site) == 2 ? "호떡    /    현장 줄"
                                                 : "온기상회    /    호떡 굽기",
                     l, base + 480, 16, cyan);
            if (walking)
                text(print("만난 주민    %02d / 25", g.visits.count()), l, base + 571, 17, cyan);
            if (walking)
                text(g.garden.policy(site) == 1   ? "온실    /    AI 배송"
                     : g.garden.policy(site) == 2 ? "온실    /    나눔대"
                                                  : "새싹 표식    /    옥상 온실",
                     l, base + 599, 16, amber);
            if (g.walkingFree())
            {
                if (!g.home.active())
                    text("H / LS   하루방", l, base + 387, 14, cyan);
                text("D / RS   두 그릇", l + 112, base + 387, 14, amber);
            }
            text("첫 기록    +3,000 KRW", l, base + 505, 17, amber);
            text("전 구 완성    +25,000 KRW", l, base + 536, 16, amber);
        }
        if (g.notebookAvailable())
        {
            text("방향키   지역", l, base + 632, 15);
            text("K / LT   우리 사이", l + 104, base + 632, 15, lime);
        }
        else
            text("방향키    지역 선택", l, base + 631, 17);
        text(walking ? "SPACE / A    도보 탐방" : "SPACE / A    빠른 이동", l, base + 668, 17,
             walking ? lime : muted);
        text(g.walkingFree() && !g.friendWalk.active() ? "L / LB    사진첩     M / B    닫기"
                                                       : "M / B    닫기",
             l, base + 705, 15, muted);
        if (!walking)
            routeMap(route, g.sim.car, x, y, size);
        auto project = [&](Pos p) {
            return Pos{width * .5 + p.x * size / 40000., height * .5 - p.y * size / 40000.};
        };
        for (int i = DistrictStart; i < SiteCount; ++i)
        {
            auto pos = project(DistrictJournal::stop(i));
            disk(pos, 7, dark);
            disk(pos, 4.5, journal.owns(i) ? cyan : muted);
        }
        auto active = project(DistrictJournal::stop(site));
        disk(active, 13, lime);
        disk(active, 10, dark);
        disk(active, 5, lime);
        if (g.notebookAvailable())
        {
            int policy = g.cat.policy(site);
            double a = width * .5 - 215, h = y + size - 64;
            box(a, h, 430, 47, dark, 4);
            paw({a + 29, h + 25}, policy == 1 ? cyan : amber);
            text(print("%s    /    %s", AlleyCat::stories[site - DistrictStart].name,
                       policy == 1   ? "AI 돌봄표"
                       : policy == 2 ? "이웃 순번제"
                                     : "골목 고양이"),
                 a + 54, h + 12, 17);
            text(print("%02d / 25", std::popcount(g.cat.friends)), a + 403, h + 13, 16, amber, 1);
        }
        if (g.canVisitPier())
        {
            Pos point = project(HanStage::origin);
            disk(point, 8, dark);
            disk(point, 5, amber);
            double a = width * .5 - 197, top = y + 18;
            box(a, top, 394, 58, 0x071b26f7, 6);
            box(a + 8, top + 9, 3, 40, amber);
            text("한남 수변극장", a + 25, top + 15, 21, white);
            text("3 / Y   산책로 입구로", a + 368, top + 18, 17, amber, 1.);
        }
        auto here = project(g.positionNow());
        disk(here, 9, dark);
        disk(here, 6, white);
        text(print("SEOUL   /   %02d", site - DistrictStart + 1), r, base + 9, 17, lime);
        text(names[site], r, base + 59, 36);
        text(entry.title, r, base + 124, 23, white);
        box(r, base + 176, 214, 2, 0x344b5aff);
        text("도시 AI    /    한", r, base + 205, 16, cyan);
        text(entry.benefit, r, base + 242, 16);
        if (walking && g.friendWalk.policy(site))
            text(g.friendWalk.policy(site) == 1 ? "나란히   /   AI 배정" : "나란히   /   직접 약속", r,
                 base + 274, 15, cyan);
        text(walking    ? print("%s    /    %s", Encounters::story(site).name, entry.speaker)
             : unlocked ? entry.speaker
                        : "주민 기록    /    미수집",
             r, base + 310, 16, amber);
        text(unlocked  ? entry.line1
             : walking ? "주민을 만나 대답하면"
                       : "도착하면 주민의 이야기를",
             r, base + 347, 16);
        text(unlocked ? entry.line2 : walking ? "기록이 남습니다." : "읽을 수 있습니다.", r, base + 376, 16);
        box(r, base + 450, 214, 2, 0x344b5aff);
        if (walking)
        {
            int choice = g.visits.answer(site);
            int lights = g.home.policy(site);
            if (choice)
                text(lights == 1             ? "귀갓길   /   맞춤등"
                     : lights == 2           ? "귀갓길   /   상시등"
                     : g.supper.shared(site) ? "귀갓길 동행 가능"
                                             : "두 그릇 초대 가능",
                     r, base + 412, 15, lime);
            text(choice ? print("내가 건넨 말    ·    마중 %d m", g.greetingRange(site)) : "주민과의 만남", r,
                 base + 472, 16, cyan);
            text(choice ? Encounters::story(site).answer[choice - 1] : "하늘색 표식에서 E / LB", r, base + 512,
                 15);
            text(site == Busking::club ? (g.gig.pending() ? "공연 결정 대기" : "거리 합주   /   시온")
                 : site == Busking::radio && g.gig.licence ? "유경의 공연 소식"
                 : site == Studio::district && choice
                     ? (g.studio.done() ? "두 번째 인화 완료" : "사진관 후속 의뢰")
                 : choice ? "다시 대화할 수 있어요"
                          : "결정은 바로 저장됩니다",
                 r, base + 548, 15, muted);
            if (choice)
                text(g.freq.policy(site) == 1   ? "모아   /   원본 전송"
                     : g.freq.policy(site) == 2 ? "모아   /   현장 삭제"
                                                : "골목의 주파수   /   의뢰 가능",
                     r, base + 576, 15, amber);
            box(r, base + 608, 210, 48, lime, 6);
            text("SPACE / A    도보 탐방", r + 108, base + 621, 16, dark, .5);
            if (g.friendWalk.active())
            {
                text("함께 이동합니다", r, base + 670, 16, cyan);
                return;
            }
            if (g.notebookAvailable())
            {
                int exit = g.rail.policy(site);
                box(r, base + 666, 210, 34, 0x224741ff, 4);
                text(exit == 1   ? "J / RT    사잇선 · 맞춤"
                     : exit == 2 ? "J / RT    사잇선 · 광장"
                                 : "J / RT    사잇선 탑승",
                     r + 105, base + 673, 16, 0x82edd0ff, .5);
            }
            else
                text(!g.canRoute()               ? "이동 시 임무 종료"
                     : !unlocked && g.nearStop() ? "차량 안내는 300 m 밖에서"
                                                 : "ENTER / X    차량 안내",
                     r, base + 670, 15, muted);
            text(g.dispatch.directions.live() ? "BACKSPACE / Y   안내 취소"
                 : g.workshop.guide() && g.walkingFree() && g.visits.count() < DistrictJournal::count
                     ? "TAB / RB   새 주민 찾기"
                     : "지도 클릭    도보 탐방",
                 r, base + 706, 15, muted);
            return;
        }
        if (route.live())
        {
            text(preview ? "경로 미리보기" : "안내 중인 경로", r, base + 474, 17, muted);
            text(kilometres(route.left), r, base + 509, 28, cyan);
            if (preview)
                text(print("회전   %d회", int(route.turns.size())), r, base + 557, 17, muted);
        }
        bool tooClose = !unlocked && g.nearStop();
        if (g.canRoute())
        {
            if (journal.target == site)
                text("안내 중    /    M 복귀", r, base + 615, 16, cyan);
            else if (g.planned == site && !preview)
                text("경로를 찾지 못했습니다", r, base + 615, 16, amber);
            else if (!tooClose)
            {
                box(r, base + 608, 210, 48, lime, 6);
                text("ENTER / X    직접 주행", r + 108, base + 620, 17, dark, .5);
            }
            else
                text("300 m 밖에서 출발하세요", r, base + 615, 16, amber);
            text("우클릭    자유 목적지", r, base + 673, 16, muted);
            if (g.dispatch.directions.live())
                text("BACKSPACE / Y   안내 취소", r, base + 706, 15, muted);
        }
        else
            text("자유 주행 중 선택 가능", r, base + 615, 16, muted);
    }
    void radar(const Game& g)
    {
        Pos center{139, height - 141}, here = g.positionNow();
        if (tileOf(g.sim.car) == Neon::key)
        {
            auto pin = [&](Pos q) {
                return center + Pos{q.x - Neon::origin - 250, -q.y - Neon::origin - 250} * .38;
            };
            box(28, height - 250, 222, 222, dark, 9);
            auto& path = Neon::road();
            Pos prev = pin(Neon::world(path.back().p));
            for (auto& a : path)
            {
                auto p = pin(Neon::world(a.p));
                line(prev, p, 4, 0x9ca9cfff);
                prev = p;
            }
            if (g.race.active)
            {
                disk(pin(g.race.goal().p), 6, lime);
                disk(pin(g.rival.car.car), 6, amber);
            }
            Pos p = pin(g.sim.car);
            disk(p, 9, dark);
            disk(p, 6, cyan);
            line(p, p + Pos{std::sin(g.sim.yaw), -std::cos(g.sim.yaw)} * 13, 3, cyan);
            return;
        }
        double scale = g.flying ? .155 : !g.sim.driving ? 1.8 : .55;
        auto project = [&](Pos p) {
            auto q = p - here;
            return center + Pos{Flow::dot(q, right(g.look)), -Flow::dot(q, forward(g.look))} * scale;
        };
        auto clip = [&](Pos a, Pos b, double w, U color) {
            Pos f = b - a;
            double len = f.length();
            if (len < .001)
                return;
            f = f * (1. / len);
            double mid = Flow::dot(center - a, f), d = (a + f * mid - center).length();
            if (d >= 99)
                return;
            double ext = std::sqrt(99 * 99 - d * d), lo = std::max(0., mid - ext),
                   hi = std::min(len, mid + ext);
            if (lo < hi)
                line(a + f * lo, a + f * hi, w, color);
        };
        disk(center, 106, 0xffffff70, 80);
        disk(center, 104, 0x0b1725ef, 80);
        g.city.world.nearby(here, 107 / scale, [&](const Tile& t, float x, float z) {
            for (auto& s : t.roads)
            {
                if (std::abs(s.a.x - x) * scale > 111 || std::abs(s.a.z - z) * scale > 111)
                    continue;
                Pos a = project({t.east + s.a.x, -t.south - s.a.z}),
                    b = project({t.east + s.b.x, -t.south - s.b.z});
                clip(a, b, std::clamp(1.7 * s.half * scale, 1.3, 9.),
                     s.kind <= 2 || s.kind >= 16 ? 0x657785ff : 0x334554ff);
            }
        });
        if (!g.sim.driving && !g.flying && !g.dispatch.active && !g.dispatch.directions.live())
        {
            for (const auto& person : g.street.people)
            {
                auto pin = project(person.point);
                if ((pin - center).length() < 95)
                {
                    int missing = Game::evidence(Request::identity(person.seed)) & ~g.receipts;
                    bool available = g.canPhotograph() && !g.relay.known(Request::identity(person.seed));
                    disk(pin, missing || available ? 4. : 2.5, missing ? lime : available ? amber : cyan, 8);
                }
            }
        }
        if (g.relay.active())
        {
            auto delta = project(g.relay.goal()) - center;
            Pos pin = center + delta * std::min(1., 91. / std::max(1., delta.length()));
            line(center, pin, 2, amber);
            disk(pin, 8, dark);
            disk(pin, 5, amber);
        }
        if (int id = g.nearbyResident(); id >= 0 && id != g.friendWalk.guest)
        {
            auto delta = project(!g.friendWalk.active() && id == Studio::district && g.visits.answer(id) &&
                                         !g.studio.stage && g.welcome.id != id
                                     ? Studio::table
                                     : g.welcome.point(id)) -
                         center;
            Pos pin = center + delta * std::min(1., 91. / std::max(1., delta.length()));
            disk(pin, 9, dark);
            disk(pin, 6, cyan);
        }
        if (g.localWalk())
            for (int i = 0; i < Shelter::Count; ++i)
            {
                auto offset = project(g.shelter.point(i)) - center;
                Pos pin = center + offset * std::min(1., 91. / std::max(1., offset.length()));
                disk(pin, 7, dark);
                disk(pin, 5, g.shelter.marked(i) ? amber : muted);
            }
        for (auto& c : g.flow.cars)
        {
            auto p = project(c.p);
            if ((p - center).length() < 96)
                disk(p, 2.6, c.bus ? amber : white, 8);
        }
        if (g.dispatch.directions.live())
        {
            const auto& nav = g.dispatch.directions;
            Pos prev = project(g.sim.car);
            for (size_t i = nav.at; i < nav.path.size() && nav.remaining[nav.at] - nav.remaining[i] < 350; i++)
            {
                Pos next = project(nav.path[i].p);
                clip(prev, next, 5, cyan);
                prev = next;
            }
            Pos pin = project(nav.destination);
            if ((pin - center).length() < 97)
                disk(pin, 7, cyan);
        }
        else if (g.dispatch.active)
        {
            auto& job = g.dispatch;
            auto& road = job.job().guide;
            Pos prev = here;
            if (g.sim.driving && job.remaining(g.sim) > 48)
                for (size_t i = job.waypoint + 1; i < road.size(); ++i)
                {
                    clip(project(prev), project(road[i]), 3.5, amber);
                    prev = road[i];
                }
            clip(project(prev), project(job.job().door), 3.5, amber);
            if (job.scanning())
            {
                Pos focus = project(job.marker()) - center;
                disk(center + focus * std::min(1., 94. / std::max(1., focus.length())), 8, lime);
            }
            Pos q = project(job.target(g.sim)) - center;
            disk(center + q * std::min(1., 94. / std::max(1., q.length())), 5.4, amber);
        }
        if (!g.sim.driving && !g.flying)
        {
            auto delta = project(g.sim.car) - center;
            auto parked = center + delta * std::min(1., 92. / std::max(.1, delta.length()));
            disk(parked, 9, dark);
            text("P", parked.x, parked.y - 8, 14, lime, .5);
        }
        if (g.ghost.current)
        {
            auto p = project(g.ghost.current->p);
            if ((p - center).length() < 96)
                disk(p, 5, 0x36deffff);
        }
        if (g.race.active)
        {
            Pos rival = project(g.rival.car.car) - center;
            auto spot = center + rival * std::min(1., 93. / std::max(.01, rival.length()));
            disk(spot, 8, dark);
            disk(spot, 6, amber);
            Pos from = here;
            for (size_t i = g.race.passed; i < g.race.route().gates.size(); ++i)
            {
                auto dest = g.race.route().gates[i].p;
                clip(project(from), project(dest), 3.6, lime);
                from = dest;
            }
            auto delta = project(g.race.goal().p) - center;
            disk(center + delta * std::min(1., 95. / std::max(.01, delta.length())), 5.3, lime);
        }
        auto n = center + Pos{-std::sin(g.look), -std::cos(g.look)} * 103;
        if (g.freq.page == Frequency::Field)
        {
            Pos mark = project(g.freq.goal()) - center;
            clip(center, center + mark, 3, amber);
            Pos pin = center + mark * std::min(1., 93. / std::max(1., mark.length()));
            disk(pin, 9, dark);
            disk(pin, 6, amber);
        }
        if (g.friendWalk.page == Companion::Walk)
        {
            auto q = project(g.friendWalk.point) - center;
            auto pin = center + q * std::min(1., 91. / std::max(.01, q.length()));
            if (q.length() > 12)
                disk(pin, 6, amber);
        }
        disk(n, 11, dark);
        text("N", n.x, n.y - 7, 15, white, .5);
        auto face = project(here + forward(g.flying        ? g.look
                                           : g.sim.driving ? g.sim.yaw
                                                           : g.sim.heading)) -
                    center;
        face = face * (1 / scale);
        Pos side{face.y, -face.x};
        disk(center, 14, 0x00000086);
        for (double sign : {-1., 1.})
            for (Pos p : {center + face * 13, center + side * (sign * 8) - face * 8, center - face * 4})
                vertex(p.x, p.y, lime);
    }
    void fieldNotes(const Game& g, double x, double y)
    {
        int id = g.nearbyResident();
        if (id >= 0)
        {
            auto& entry = DistrictJournal::entry(id);
            auto& story = Encounters::story(id);
            int answer = g.visits.answer(id);
            text(entry.title, x + 36, y + 114, 27);
            text(print("%s   /   %s", names[id], story.name), x + 506, y + 124, 17, cyan, 1);
            box(x + 36, y + 166, 487, 148, 0x192734ff);
            text(entry.speaker, x + 52, y + 181, 18, amber);
            text(answer ? entry.line1 : "하늘색 표식을 따라가세요.", x + 52, y + 226, 19);
            text(answer ? entry.line2 : "가까이 다가가 E 또는 LB로 대화를 시작하세요.", x + 52, y + 261, 18);
            box(x + 36, y + 326, 487, 75, 0x112131ff);
            text(answer ? "내가 건넨 말" : "서울의 목소리", x + 52, y + 335, 17, cyan);
            text(answer ? story.answer[answer - 1] : entry.benefit, x + 52, y + 365, 19);
            text(id == Studio::district && answer ? g.studio.goal()
                                                  : print("만난 주민    %02d / 25", g.visits.count()),
                 x + 52, y + 435, 19, lime);
        }
        else
        {
            auto& q = g.shelter;
            text("한 자리의 밤", x + 36, y + 114, 28);
            text("강남역   /   야간 쉼터", x + 506, y + 124, 17, amber, 1);
            box(x + 36, y + 166, 487, 76, 0x192734ff);
            text(q.goal(), x + 52, y + 175, 20, lime);
            text(q.ending ? print("선택    %s", Shelter::results[q.ending])
                          : "광장으로 돌아가기    /    메뉴를 닫고 4",
                 x + 52, y + 210, 16, muted);
            const char* notes[] = {"막차에 탄 손님의 자리가 남아 있다.",
                                   "주소가 없어서 대기 명단에 오르지 못했다.",
                                   "대기실을 열면 위치가 일 년간 저장된다."};
            for (int id = Shelter::Robot; id <= Shelter::Book; ++id)
            {
                double top = y + 253 + (id - 1) * 78;
                box(x + 36, top, 487, 71, 0x112131ff);
                text(Shelter::names[id], x + 52, top + 9, 18, q.heard(id) ? cyan : muted);
                text(q.heard(id) ? notes[id - 1] : "아직 기록 없음", x + 52, top + 37, 17,
                     q.heard(id) ? white : muted);
            }
        }
        const char* keys[] = {"WASD    이동     SHIFT    달리기",
                              "E / LB    대화 및 조사",
                              "ENTER / A    기록",
                              "1 · 2 · 3 / A · X · Y    결정",
                              "ESC / B    대화 중단",
                              "B    사건 기록",
                              "M    서울 지도",
                              "F    승하차     C    시점",
                              "T    날씨       N    소리",
                              "I / RB    동네 공방"};
        for (int i = 0; i < int(std::size(keys)); ++i)
            text(keys[i], x + 566, y + 170 + i * 31, 18);
    }
    void controls(const Game& g)
    {
        box(0, 0, width, height, 0x020912b9);
        double x = width / 2 - 469, y = height / 2 - 284;
        box(x, y, 938, 568, 0x09131df6);
        box(x, y, 938, 4, lime);
        badge(x + 36, y + 38);
        text(print("주민 의뢰    %d건 완료",
                   g.helped + int(g.shelter.reported) + int(g.studio.done()) + int(g.gig.licence != 0)),
             x + 505, y + 42, 17, cyan, 1);
        text("일시정지", x + 905, y + 37, 23, lime, 1);
        text("조작", x + 566, y + 114, 28);
        bool walking = !g.sim.driving && !g.flying;
        if (walking)
            fieldNotes(g, x, y);
        else
        {
            text("도심 스프린트", x + 36, y + 114, 28);
            for (int i = 0; i < TotalEvents; ++i)
            {
                double top = y + 166 + i * 65;
                box(x + 36, top, 487, 59, 0x192734ff);
                text(print("F%d", i + 1), x + 50, top + 19, 25, lime);
                text(i == Neon::id ? "강남 스카이라인" : names[course(i).site], x + 125, top + 9, 21);
                text(course(i).title, x + 125, top + 38, 13, muted);
                auto best = g.race.best[i];
                text(best ? print("%.2f s", best) : "--", x + 500, top + 22, 20,
                     best && best <= course(i).gold ? amber : white, 1);
            }
            int lineNo = 0;
            for (auto s :
                 {"W A S D    운전 / 이동", "SHIFT    부스트 / 달리기", "SPACE    핸드브레이크",
                  "F    승하차     C    시점", "T    날씨       G    차고     P    도색",
                  "V    비행       Q / E    높이", "M    지도       1 - 9    이동", "R    복귀       J    도전",
                  "H    화면 표시     N    소리", "F11    전체 화면", "Z    경기 되감기   /   2회"})
            {
                text(s, x + 566, y + 170 + lineNo++ * 31, 19);
            }
        }
        text("ESC   계속", x + 36, y + 511, 20, lime);
        if (walking)
            text(print("B   사건 기록     /     %lld KRW", (long long)g.dispatch.balance), x + 232, y + 511, 19,
                 amber);
        else
            text(print("K   필름 배달    %d/34    %lld KRW", g.dispatch.count(), (long long)g.dispatch.balance),
                 x + 232, y + 511, 19, amber);
        text("X   게임 종료", x + 903, y + 511, 20, white, 1);
    }
    void sprint(const Game& g)
    {
        const auto& r = g.race;
        double mid = width * .5;
        if (r.finished)
        {
            box(mid - 262, 38, 524, 179, dark, 16);
            auto place = g.rival.ahead(r, g.sim) ? 2 : 1;
            text(print("%d / 2", place), mid - 222, 55, 21, place == 1 ? lime : amber);
            text(r.assisted ? "보조" : r.elapsed <= r.route().gold ? "GOLD" : "", mid + 227, 55, 21, amber, 1);
            text(print("PERFECT   %d / %d       +%d KRW", r.perfect, int(r.route().gates.size()), g.prize), mid,
                 177, 19, amber, .5);
            text(r.record ? "개인 최고 기록" : "완주", mid + 7, 52, 23, lime, .5);
            text(print("%.2f s", r.elapsed), mid, 80, 43,
                 !r.assisted && r.elapsed <= r.route().gold ? amber : white, .5, .14);
            text(r.assisted ? "되감기 사용   /   기록 제외     J   다음 코스"
                            : print("BEST  %.2f     /     J   다음 코스", r.best[r.id]),
                 mid, 139, 18, white, .5);
            return;
        }
        if (r.id == Neon::id)
        {
            auto n = r.route().gates.size() / Neon::laps;
            box(31, 116, 249, 37, dark, 7);
            text(print("SKYLINE     LAP   %d / 2", int(1 + r.passed / n)), 53, 124, 18, cyan);
        }
        const auto& replay = g.replay;
        const double top = r.id == Neon::id ? 159. : 116.;
        const bool charged = replay.available(r);
        box(31, top, 249, 37, dark, 7);
        text("Z   /   RB     되감기", 52, top + 8, 17, charged ? white : muted);
        for (int i = 0; i < RaceRewind::charges; ++i)
            box(210 + 24 * i, top + 12, 17, 12,
                i < RaceRewind::charges - replay.used ? (charged ? cyan : muted) : 0x344456ff, 2);
        if (replay.busy())
        {
            const double y0 = height - 157;
            const double seconds = std::max(0., replay.start - r.elapsed);
            const double fraction = seconds / RaceRewind::duration;
            box(mid - 244, y0, 488, 115, 0x07121ef2, 10);
            for (int i = 0; i < 2; i++)
                for (double j : {-1., 1.})
                    line({mid - 217 + i * 12, y0 + 32}, {mid - 206 + i * 12, y0 + 32 + j * 10}, 4, cyan);
            text(replay.playing ? "되감는 중" : "주행 재개", mid - 174, y0 + 18, 22, white);
            text(print("-%.2f s", seconds), mid + 213, y0 + 14, 28, cyan, 1);
            box(mid - 214, y0 + 59, 428, 4, 0x3f596fff);
            double pointer = mid + 214 - 428 * fraction;
            box(pointer, y0 + 59, 428 * fraction, 4, cyan);
            for (int i = 0; i <= 32; ++i)
                box(mid - 214 + 428 * i / 32., y0 + 56, 1, i % 8 ? 8 : 14, muted);
            box(pointer - 2, y0 + 51, 4, 18, white);
            text(replay.playing ? "Z / RB   여기서 재개" : "조향과 가속을 준비하세요", mid - 214, y0 + 78, 16,
                 white);
            text("개인 기록 제외", mid + 214, y0 + 78, 16, muted, 1);
            if (!replay.playing)
                box(mid - 223, y0 + 111, 446 * (1. - replay.ready / RaceRewind::settle), 3, lime);
        }
        if (!replay.busy() && r.id == Neon::id && g.sim.velocity > r.limit() + 1.5)
        {
            box(mid - 111, height - 111, 222, 42, dark, 6);
            text(print("감속    %.0f KM/H", r.limit() * 3.6), mid, height - 101, 19, amber, .5);
        }
        bool behind = g.rival.ahead(r, g.sim);
        box(width - 279, 32, 237, 78, dark, 9);
        text(behind ? "2" : "1", width - 253, 40, 46, behind ? white : lime, 0, .12);
        text("/ 2", width - 207, 60, 19, muted);
        text("라이벌", width - 62, 42, 17, amber, 1);
        text(g.rival.clock.finished ? "FINISH"
             : g.rival.comparison   ? print("%+.2f s", g.rival.split)
                                    : print("%.0f m", (g.rival.car.car - g.sim.car).length()),
             width - 62, 71, 20, white, 1);
        const bool ring = r.id == Neon::id;
        auto& gate = r.goal();
        Pos target = gate.p, delta = target - g.sim.car;
        auto& c = g.camera;
        V d = at(target, g.city.world.elevation(target) + 3) - c.eye;
        double dist = c.front.dot(d);
        double k = height * .5 * c.scale / std::max(.5, dist);
        double x = mid + c.across.dot(d) * k, y = height * .5 - c.up.dot(d) * k;
        if (dist <= 1 || x < 56 || x > width - 56)
        {
            double dir = c.across.dot(d) < 0 ? -1 : 1;
            x = mid + dir * (mid - 56);
            y = height * .48;
            for (double j : {-1., 1.})
                line({x - dir * 13, y + 14 * j}, {x, y}, 6, lime);
        }
        else if (ring && r.passed % 5 != 4)
        {
            // Leave most of the view clear between sector timing lines.
            for (double side : {-1., 1.})
            {
                double px = x + side * std::min(9.6 * k, mid * .9);
                double py = y + 2.32 * k;
                line({px, py}, {px - side * 12, py - 9}, 4, cyan);
                line({px, py}, {px - side * 12, py + 9}, 4, cyan);
            }
        }
        else
        {
            y = std::clamp(y, 192., height - 131);
            double radius = std::min(gate.radius * k, mid * .91);
            for (double j : {-1., 1.})
            {
                double side = x + radius * j;
                double base = y + 3 * k;
                for (int i = 0; i < 9; i++)
                {
                    double l = std::max(6., k * .79);
                    box(side - 3, base - (i + 1) * l, 6, l + 1, alpha(lime, .9 - i * .099));
                }
                line({x, y - 11}, {x + j * 15, y - 22}, 6, lime);
            }
            double floor = y + 3 * k;
            line({x - radius, floor}, {x + radius, floor}, 3, 0xbdff4c99);
            line({x - radius * .58, floor}, {x + radius * .58, floor}, 6, lime);
            if (radius > 43.)
                for (double j : {-1., 1.})
                    for (int n = 0; n < 3; n++)
                    {
                        double edge = x + j * (radius - 9. - n * 10.);
                        line({edge, floor - 17}, {edge - j * 6, floor - 24}, 3, lime);
                        line({edge, floor - 31}, {edge - j * 6, floor - 24}, 3, lime);
                    }
        }
        if (r.elapsed >= .65 && (!ring || r.passed % 5 == 4))
        {
            box(x - 43, y - 61, 86, 28, dark, 4);
            text(print("%.0f m", delta.length()), x, y - 56, 18, lime, .5);
        }
        box(mid - 178, 29, 356, 70, dark, 10);
        text(print("%02d   /   %02d", r.passed + 1, int(r.route().gates.size())), mid - 145, 48, 25, lime);
        text(print("%05.2f", std::max(0., r.elapsed)), mid + 144, 42, 38, white, 1, .14);
        double section = 356. / r.route().gates.size();
        for (size_t i = 0; i < r.route().gates.size(); i++)
            box(mid - 178 + i * section, 99, section - 2, 5, int(i) <= r.passed ? lime : muted);
        if (replay.busy())
            return;
        if (r.elapsed < .65)
        {
            shadow(r.elapsed < 0 ? print("%d", int(std::ceil(-r.elapsed))) : "GO", mid, 128, 74, lime, .5, .12);
        }
        else if (r.pulse > 0 && (!ring || r.passed % 5 == 0))
        {
            shadow(r.streak ? print("PERFECT   x%d   /   BOOST", r.streak) : "CHECKPOINT", mid, 117, 23,
                   alpha(r.streak ? lime : white, r.pulse / .55), .5, .12);
            if (g.ghost.hasSplit)
                shadow(print("PB    %+.2f s", g.ghost.split), mid, 148, 17,
                       alpha(g.ghost.split > 0 ? amber : lime, r.pulse / .55), .5);
        }
    }
    void dossier(const Game& g)
    {
        auto& job = g.dispatch;
        auto& b = job.book;
        int i = b.index();
        double x = width * .5 - 562, y = height * .5 - 319;
        box(0, 0, width, height, 0x040b14d9);
        box(x, y, 1124, 638, 0x0a1420ff);
        box(x, y, 1124, 4, lime);
        badge(x + 34, y + 30);
        if (g.echo.open)
        {
            auto p = g.echo.page();
            text("서진    /    기억 복원 서비스", x + 1086, y + 27, 20, muted, 1);
            text("개인 수신함     /     06:00", x + 60, y + 91, 17, cyan);
            text("아버지는 아직 살아 있다", x + 60, y + 129, 34, white);
            text(p.sender, x + 60, y + 207, 18, amber);
            text(p.first, x + 60, y + 247, 21);
            text(p.second, x + 60, y + 283, 21);
            box(x + 60, y + 343, 998, 105, 0x142638ff, 9);
            text(p.reply ? "기억 복원 서비스    /    통화 기록" : "기억 복원 서비스    /    계약 종료", x + 83,
                 y + 360, 16, cyan);
            text(p.reply ? p.reply : "남아 있는 통화 기록이 없습니다.", x + 83, y + 397, 20);
            if (p.left)
            {
                text(print("1    %s", p.left), x + 64, y + 491, 20, lime);
                text(print("2    %s", p.right), x + 570, y + 491, 20, lime);
            }
            else
                text(g.echo.pending() ? "새 주민과 대화하거나 의뢰 또는 경기를 마치면 답장이 도착합니다."
                                      : "대화가 끝났습니다.",
                     x + 64, y + 491, 19, muted);
            text("TAB    사건 기록으로", x + 64, y + 574, 17, muted);
            if (p.left)
                text("선택 즉시 저장됩니다", x + 1056, y + 574, 17, amber, 1);
            return;
        }
        if (g.linked())
        {
            text("03:17   /   청람회 서버", x + 285, y + 15, 17, amber);
            text("청람회가 서킷 전력 사용량을 뺀 뒤, 같은 건물의 주거 기록도 지웠다.", x + 285, y + 42, 16,
                 white);
        }
        else
        {
            text("03:17   /   연두색 제보자와 서킷 기록 대조", x + 285, y + 15, 16, muted);
            text("두리 수령증", x + 285, y + 42, 17, g.receipts & 1 ? lime : muted);
            text("연우 의수 기록", x + 420, y + 42, 17, g.receipts & 2 ? lime : muted);
            text("F5   완주 기록", x + 580, y + 42, 17, (g.garage.medals & 256) ? lime : muted);
        }
        text("서울 전역   /   사건 기록", x + 1086, y + 27, 21, muted, 1);
        box(x + 22, y + 86, 530, 530, white, 0, 2, 0, 1, 1);
        auto pin = [&](int n) {
            auto p = assignment(leads[n].site).door;
            return Pos{x + 287 + p.x * 530 / 40000., y + 351 - p.y * 530 / 40000.};
        };
        for (int j = 1; j < b.done; j++)
            line(pin(j - 1), pin(j), 2, 0xc8ff3aaa);
        for (int j = 0; j < 25; j++)
        {
            auto p = pin(j);
            disk(p, 7, dark);
            disk(p, 4, j < b.done ? lime : muted);
        }
        Pos p = pin(i);
        disk(p, 15, amber);
        disk(p, 11, dark);
        disk(p, 6, amber);
        auto& nav = job.inbound() ? job.directions : g.preview;
        if (nav.live())
        {
            routeMap(nav, g.sim.car, x + 22, y + 86, 530);
            box(x + 38, y + 101, 170, 37, dark, 5);
            text(print("주행   %s", kilometres(nav.left).c_str()), x + 52, y + 109, 18, cyan);
        }
        double l = x + 581;
        text(print("CASE   01      /      CHAPTER   %02d", i / 5 + 1), l, y + 98, 16, lime);
        text(b.ended() ? "서울, 그다음 날" : chapters[i / 5], l, y + 135, 37);
        for (int n = 0; n < 25; n++)
            box(l + n * 20, y + 202, 16, 5, n < b.done ? lime : n == i ? amber : 0x344656ff);
        text(print("증거   %02d / 25       보도   %d       증인 보호   %d", b.done, b.publicity(),
                   b.choices - b.publicity()),
             l, y + 226, 18, muted);
        text(b.ended() ? "사건 종결" : print("%s    /    %s", names[b.lead().site], b.lead().title), l, y + 287,
             25, amber);
        std::string note = b.ended() ? b.ending() : b.lead().note;
        size_t cut = note.rfind(' ', note.size() * 57 / 100);
        if (cut == std::string::npos)
            cut = note.size();
        text(note.substr(0, cut), l, y + 335, 19);
        if (cut < note.size())
            text(note.substr(cut + 1), l, y + 366, 19);
        if (b.decide())
        {
            text("이번 장의 증거를 누구에게 맡길까?", l, y + 422, 20, white);
            text("1    언론에 공개     /     이후 취재비 상승", l, y + 487, 19, lime);
            text("2    주민 상담소     /     제보자 신원 보호", l, y + 523, 19, lime);
        }
        else if (!b.ended())
        {
            text(job.stop()   ? "두 지점에서 1초씩 정차해 녹음을 확보하세요."
                 : job.slow() ? "두 지점을 시속 40km 이하로 통과해 촬영하세요."
                              : "두 현장 표식을 지나 필름을 수집하세요.",
                 l, y + 416, 18);
            text("마지막 목적지에서 내려 F로 증언을 기록하세요.", l, y + 447, 18, muted);
            bool ongoing = job.story && job.active;
            box(l, y + 500, 280, 51, lime, 6);
            text(ongoing ? "ENTER    계속" : "ENTER    직접 주행", l + 140, y + 514, 19, 0x09131dff, .5);
            if (!ongoing || job.inbound())
            {
                box(l + 289, y + 500, 211, 51, 0x23374bff, 6);
                text("SPACE    빠른 이동", l + 395, y + 514, 18, white, .5);
            }
        }
        if (job.delivered && job.story)
            text(print("증거 확보   +%d KRW", job.fee), l + 116, y + 580, 15, lime);
        text("B    닫기", l, y + 580, 17, muted);
        box(x + 32, y + 558, 510, 49, dark, 6);
        text("TAB   /   아버지는 아직 살아 있다", x + 46, y + 572, 18, white);
        text(g.echo.pending()    ? "답장 대기"
             : g.echo.state >= 5 ? "보관함"
                                 : "새 메시지",
             x + 521, y + 572, 17, cyan, 1);

        text(print("%lld KRW", (long long)job.balance), x + 1080, y + 580, 18, amber, 1);
    }
    void navigate(const Game& g)
    {
        const auto& nav = g.dispatch.directions;
        auto& s = g.sim;
        double x = width - 342;
        box(x, 32, 300, 99, dark, 10);
        const auto cue = nav.advice(s.velocity, g.stopping());
        bool slow = s.driving && cue.slow;
        U tone = slow ? amber : cyan;
        box(x, 128, 300, 3, tone);
        text(g.request.active()      ? print("의뢰   /   %s", names[g.request.site])
             : g.dispatch.inbound()  ? print("사건   /   %s", names[g.dispatch.site])
             : g.journal.target >= 0 ? print("기록   /   %s", names[g.journal.target])
                                     : "지정한 목적지",
             x + 26, 45, 17, muted);
        text(kilometres(nav.left), x + 282, 45, 18, cyan, 1);
        bool back = std::abs(nav.bend) > 2.29;
        bool straight = std::abs(nav.bend) < .7;
        auto dir = !s.driving     ? "차량 복귀"
                   : nav.wrongWay ? "역방향"
                   : back         ? "유턴"
                   : straight     ? "직진"
                   : nav.bend > 0 ? "우회전"
                                  : "좌회전";
        double sign = nav.bend < 0 ? -1. : 1.;
        Pos a{x + 45, 99}, v = straight || !s.driving ? Pos{0, -1} : Pos{sign, 0}, n{-v.y, v.x};
        Pos end = a + v * 16;
        if (!straight && s.driving)
        {
            line(a - v * 14 + Pos{0, 15}, a - v * 14, 5, tone);
            if (back)
            {
                line(end, end + Pos{0, 15}, 5, tone);
                line(a - v * 14, end, 5, tone);
                end = end + Pos{0, 15};
                v = {0, 1};
                n = {1, 0};
            }
        }
        if (!back || !s.driving)
            line(a - v * 16, end, 5, tone);
        for (double k : {-1., 1.})
            line(end, end - v * 10 + n * (k * 10), 4, tone);
        text(dir, x + 85, 80, 26, white);
        if (!s.driving)
            text(kilometres((s.car - s.walker).length()), x + 280, 85, 20, tone, 1);
        else if (!straight && !nav.wrongWay)
            text(kilometres(nav.untilTurn), x + 280, 85, 20, tone, 1);
        if (s.driving && !nav.wrongWay && (cue.kmh || cue.stop))
        {
            bool combo = nav.following != 0 && nav.untilTurn < 100;
            box(x, 134, 300, combo ? 84 : 45, dark, 7);
            text(cue.stop ? "목적지 정차" : slow ? "감속" : "권장 속도", x + 25, 145, 18, tone);
            text(cue.stop ? kilometres(nav.left) : print("%d KM/H", cue.kmh), x + 280, 143, 21, tone, 1);
            if (combo)
            {
                text(print("이후   %.0f m", nav.interval), x + 25, 185, 17, muted);
                text(std::abs(nav.following) > 2.29 ? "유턴"
                     : nav.following > 0            ? "우회전"
                                                    : "좌회전",
                     x + 280, 184, 18, white, 1);
            }
        }
        if (g.journal.target >= 0 && s.driving && nav.left < 65)
        {
            box(width * .5 - 188, 32, 376, 54, dark, 8);
            text("하늘색 원 안에서 정차하세요", width * .5, 46, 20, cyan, .5);
        }
        else if (g.request.active())
        {
            const auto& r = g.request;
            double mid = width * .5;
            box(mid - 184, 32, 368, 93, dark, 7);
            text(r.note().title, mid - 156, 45, 21, white);
            int t = int(std::ceil(r.left));
            text(print("%02d:%02d", t / 60, t % 60), mid + 153, 43, 25, t <= 15 ? amber : lime, 1);
            text(!s.driving         ? "차량으로 돌아가세요"
                 : nav.left < 40    ? "목적지에서 완전히 정차하세요"
                 : nav.rerouted > 0 ? "경로 재탐색"
                 : r.clean          ? "무충돌 보너스    +5,000 KRW"
                                    : "제한 시간 안에 도착하세요",
                 mid, 83, 18, cyan, .5);
            box(mid - 184, 122, 368 * r.left / r.budget, 3, t <= 15 ? amber : lime);
        }
        else if (nav.rerouted > 0)
        {
            box(width * .5 - 100, 43, 200, 36, dark, 5);
            text("경로 재탐색", width * .5, 51, 18, cyan, .5);
        }
    }
    void delivery(const Game& g)
    {
        auto& task = g.dispatch;
        auto& s = g.sim;
        double mid = width * .5;
        if (task.story && task.delivered)
        {
            box(mid - 201, 38, 402, 68, dark, 9);
            text(print("증거 확보   +%d KRW", task.fee), mid, 57, 24, lime, .5);
            return;
        }
        if (task.delivered)
        {
            box(mid - 213, 40, 426, 103, dark, 8);
            text(print("필름 전달 완료    +%d KRW", task.fee), mid, 58, 23, amber, .5);
            text(print("%d / 34    |    %lld KRW", task.count(), (long long)task.balance), mid, 101, 18, white,
                 .5);
            return;
        }
        double left = task.remaining(s);
        box(width - 373, 32, 331, 91, dark, 9);
        text(task.story
                 ? print("현장   %d / 2      %.0f m", task.scans,
                         task.scanning() ? (task.marker() - s.player()).length() : left)
                 : print("필름 배달     %.0f m     %02d:%02d", left, int(task.time) / 60, int(task.time) % 60),
             width - 344, 47, 19, amber);
        const char* hint = task.ready(s) ? "F    필름 전달"
                           : !s.driving  ? "걸어서 수령처까지 이동"
                           : left < 31   ? "정차 후 F 키로 내리기"
                                         : "주황색 경로를 따라 이동";
        if (task.story)
        {
            if (task.scanning())
                hint = !s.driving    ? "F    차량 탑승"
                       : task.stop() ? "표식에서 1초 정차"
                       : task.slow() ? "시속 40km 이하로 통과"
                                     : "현장 표식 통과";
            else if (task.ready(s))
                hint = g.nearbySource() >= 0 ? "E / LB   대화     F / Y   증언 기록" : "F / Y    증언 기록";
            else if (!s.driving)
                hint = "걸어서 제보자에게 이동";
            box(mid - 173, 32, 346, 46, dark, 6);
            text(print("B    %s    /    %s", names[task.site], task.book.lead().title), mid, 43, 20, lime, .5);
        }
        text(hint, width - 348, 84, 19);
        if (task.scanning())
        {
            double dist = (task.marker() - s.car).length();
            if (dist < 105 && s.driving)
            {
                auto center = task.marker();
                auto project = [&](double angle) {
                    auto pos = center + forward(angle) * 12.9;
                    V relative = at(pos, s.map.height(pos, s.carZ) + .14) - g.camera.eye;
                    double front = g.camera.front.dot(relative);
                    double scale = height * .5 * g.camera.scale / std::max(1., front);
                    return V{mid + g.camera.across.dot(relative) * scale,
                             height * .5 - g.camera.up.dot(relative) * scale, front};
                };
                for (int i = 0; i < 64; i++)
                {
                    auto a = project(i * .09817477), b = project((i + .84) * .09817477);
                    if (a.z > 1 && b.z > 1)
                        line({a.x, a.y}, {b.x, b.y}, 4, dist < 13 ? lime : amber);
                }
                if (task.stop() && dist < 13)
                {
                    box(mid - 119, height - 104, 238, 40, dark, 6);
                    text(task.dwell > 0 ? "녹음 중" : "정차하세요", mid, height - 96, 18, lime, .5);
                    box(mid - 119, height - 64, 238 * task.dwell, 5, lime);
                }
            }
        }
        Pos point = task.target(s);
        V d = at(point, g.city.world.elevation(point) + (task.story ? 2.35 : 1.55)) - g.camera.eye;
        double z = g.camera.front.dot(d);
        double k = height * .5 * g.camera.scale / std::max(1., z);
        double x = std::clamp(mid + g.camera.across.dot(d) * k, 52., width - 52.);
        double y = std::clamp(height * .5 - g.camera.up.dot(d) * k, 175., height - 110.);
        disk({x, y}, 20, dark);
        if (z < 1 || x <= 52 || x >= width - 52)
        {
            double side = g.camera.across.dot(d) > 0 ? 1 : -1;
            for (double j : {-1., 1.})
                line({x + side * 5, y}, {x - side * 4, y + 9 * j}, 4, amber);
        }
        else
            for (double j : {-1., 1.})
                line({x, y + 6}, {x + j * 10, y - 4}, 5, amber);
    }
    void garage(Game& g, int w, int h)
    {
        auto& panel = g.touch;
        panel.resize(w, h);
        width = panel.w;
        height = panel.h;
        g.overlay.paint(panel, {g.sim, g.city.world, g.race, g.dispatch, g.garage, g.site, g.weather, g.flying,
                                g.positionNow(), g.look, g.prize});
        for (const auto& q : g.overlay.list)
        {
            auto p = q.box.middle();
            double a = q.angle * .01745329252, c = std::cos(a), s = std::sin(a);
            for (int i : {0, 1, 2, 0, 2, 3})
            {
                int j = i == 1 || i == 2, k = i >= 2;
                double dx = (j - .5) * q.box.w, dy = (k - .5) * q.box.h;
                vertex(p.x + dx * c - dy * s, p.y + dx * s + dy * c, q.ink,
                       q.uv.x + j * q.uv.w + (q.map ? 2 : 0), q.uv.y + k * q.uv.h);
            }
        }
        flush(14);
    }
    // A continuous lower scrim keeps text readable over windows and dark
    // streets while leaving shoulders, tools and gestures in the shot.
    static constexpr U dialogueGold = 0xffca7dff, dialogueFog = 0xd7dfe3ff;
    void dialogueShade(double y)
    {
        auto gradient = [&](double top, double bottom, U a, U b) {
            for (int i : {0, 1, 2, 0, 2, 3})
                vertex(i == 1 || i == 2 ? width : 0., i >= 2 ? bottom : top, i >= 2 ? b : a);
        };
        gradient(y - 140, y - 76, 0x060a1000, 0x060a102a);
        gradient(y - 76, y + 15, 0x060a102a, 0x060a109d);
        gradient(y + 15, y + 100, 0x060a109d, 0x060a10cb);
        gradient(y + 100, height, 0x060a10cb, 0x060a10f6);
    }
    void subtitle(std::string_view message, double x, double y, double size = 23, U tint = white,
                  double align = 0)
    {
        text(message, x + 1., y + 1.6, size, 0x01040be0, align);
        text(message, x, y, size, tint, align);
    }
    void speaker(double x, double y, double span, const char* name, const char* role, std::string_view topic)
    {
        dialogueShade(y);
        box(x, y + 5, 3, 21, dialogueGold);
        subtitle(name, x + 15, y, 24, dialogueGold);
        subtitle(role, x + 149, y + 5, 17, dialogueFog);
        subtitle(topic, x + span, y + 5, 17, dialogueFog, 1.);
    }
    void response(double x, double y, double span, const char* binding, const char* answer)
    {
        box(x, y, span, 48, 0x101a24bb);
        box(x, y, span, 1, 0xdde9ef56);
        box(x + 72, y + 12, 1, 24, 0xdde9ef44);
        text(binding, x + 36, y + 13, 18, dialogueGold, .5);
        text(answer, x + 90, y + 12, 20, white);
    }
    void conversation(const Game& g)
    {
        auto& q = g.shelter;
        double x = width * .5 - 452, y = height - (q.choice() ? 241. : 187.);
        speaker(x, y, 904, Shelter::names[q.speaker], Shelter::roles[q.speaker], "한 자리의 밤    /    강남역");
        auto lines = q.lines();
        subtitle(lines.first, x, y + 42);
        subtitle(lines.second, x, y + 78);
        if (q.choice())
        {
            response(x, y + 127, 288, "1 / A", "예약 유지");
            response(x + 301, y + 127, 288, "2 / X", "재호에게 배정");
            if (q.extra())
                response(x + 602, y + 127, 302, "3 / Y", "실명으로 당직 서기");
            text("선택은 바로 저장됩니다", x, height - 47, 16, muted);
        }
        else
        {
            const char* action = !q.accepted && q.speaker == Shelter::Host ? "돕겠다고 한다"
                                 : q.ending && !q.reported && q.speaker == q.follow()
                                     ? "결과 확인   +12,000 KRW"
                                 : !q.heard(q.speaker) && q.speaker != Shelter::Host ? "기록하기"
                                                                                     : "대화 마치기";
            box(x, y + 125, 904, 1, 0xffffff50);
            text(print("ENTER / A     %s", action), x, height - 48, 18, dialogueGold);
        }
        if (g.appealContact() >= 0)
            text("G / VIEW    0번 대기표", x + 452, height - 46, 17, 0xa1dfcaff, .5);
        text("ESC / B    돌아가기", x + 904, height - 46, 16, dialogueFog, 1);
    }
    void lightTable(const Game& g)
    {
        auto& s = g.studio;
        int photo = g.visits.answer(Studio::district);
        double x = width * .5 - 550, y = height * .5 - 321;
        box(0, 0, width, height, 0x030b10d4);
        box(x, y, 1100, 642, 0x101d26fc);
        box(x, y, 1100, 4, amber);
        text("오후사진관", x + 34, y + 23, 26);
        text("중구    /    두 번째 인화", x + 213, y + 31, 17, amber);
        text(photo == 1 ? "01    AI 복원본" : "02    필름 원본", x + 1063, y + 27, 20, cyan, 1);
        double w = 171, h = 456;
        box(x + 31, y + 85, 708, h, 0x071017ff);
        for (int i = 0; i < 4; ++i)
        {
            double col = x + 40 + 173 * i;
            int shift = s.offset[i];
            double trim = std::abs(shift) * .09;
            box(col, y + 85 + std::max(shift, 0) * .09 * h, w, h * (1 - trim), white, 0,
                4. + (photo + i * .25 + .0005) / 4., .001 + std::max(-shift, 0) * .09, .249 / 4., .998 - trim);
            U tint = i == s.selected ? amber : !shift ? cyan : muted;
            box(col, y + 548, w, 4, tint);
            text(i ? print("%02d", i) : "기준", col + w * .5, y + 562, 17, tint, .5);
            if (i == s.selected)
                for (double edge : {col, col + w - 3})
                    box(edge, y + 85, 3, h, amber);
        }
        x += 778;
        text("필름 조각 맞추기", x, y + 95, 24);
        text("첫 조각은 고정돼 있어요.", x, y + 149, 18, muted);
        text("다리와 강의 높이를 맞추세요.", x, y + 182, 18, muted);
        text("왼쪽 / 오른쪽     조각 선택", x, y + 249, 18);
        text("위 / 아래           높이 조절", x, y + 286, 18);
        text("방향키 또는 패드 십자키", x, y + 323, 16, muted);
        text(print("정렬    %d / 3", s.matches()), x, y + 398, 22, cyan);
        bool ready = s.matches() == 3;
        box(x, y + 460, 284, 55, ready ? lime : 0x263b47ff, 5);
        text("ENTER / A    인화하기", x + 142, y + 476, 19, ready ? dark : muted, .5);
        if (s.hint)
            text("어긋난 조각을 먼저 맞추세요.", x, y + 530, 17, amber);
        text("ESC / B    그만두기", x, y + 585, 17, muted);
    }
    void exhibition(const Game& g)
    {
        const auto& s = g.studio;
        bool restored = g.visits.answer(Studio::district) == 1;
        double x = width * .5 - 474, y = height - (s.done() ? 250 : 322);
        box(x, y, 948, height - y - 33, 0x07151ff9, 7);
        box(x + 7, y, 948, 3, amber);
        text("은채", x + 34, y + 19, 25);
        text(restored ? "AI 복원본" : "필름 원본", x + 154, y + 25, 17, cyan);
        text("두 번째 인화    /    중구", x + 912, y + 23, 18, amber, 1);
        if (!s.done())
        {
            text("동생이랑 얘기했어요. 청람문화재단 골목전에 이 사진을 내 볼까 해요.", x + 34, y + 65, 20);
            text("전시료로 이웃 사진도 복원해 줄 수 있어요. 대신 재단에 얼굴이 10년간 남아요.", x + 34, y + 98,
                 20);
            text(restored ? "엄마가 짓지 않은 미소가 엄마 얼굴로 기억될 수도 있겠죠."
                          : "흐린 원본을 그대로 걸자고 했어요. 재단은 보관용으로 얼굴을 복원한대요.",
                 x + 34, y + 131, 20);
            text("1 / A    골목전 출품     18,000원", x + 34, y + 195, 19, lime);
            text("2 / X    가족만 소장     12,000원", x + 490, y + 195, 19, lime);
            text("결정과 사례비는 바로 저장됩니다", x + 34, y + 244, 16, muted);
            text("ESC / B    결정 미루기", x + 912, y + 244, 16, muted, 1);
        }
        else
        {
            if (s.stage == 2)
            {
                text("가게 오른쪽에 걸었어요. 옆집 할머니 결혼사진도 이제 고칠 수 있어요.", x + 34, y + 67, 21);
                text(restored ? "누가 엄마 웃는 모습이 나랑 닮았대요. 그 표정은 기계가 만든 건데."
                              : "전시된 사진은 그대로예요. 그런데 재단 검색창엔 선명한 얼굴이 떠요.",
                     x + 34, y + 105, 21);
            }
            else
            {
                text("가게에는 그날의 풍경만 걸었어요. 옆집 사진은 돈이 모이면 고쳐 드리려고요.", x + 34,
                     y + 67, 21);
                text(restored ? "동생은 웃는 사진을 침대 옆에 뒀어요. 가족끼리만 아는 표정으로 남겠죠."
                              : "동생이 돋보기를 가져왔어요. 엄마 코트의 단추를 같이 세어 봤어요.",
                     x + 34, y + 105, 21);
            }
            text("ENTER / A    대화 마치기", x + 34, y + 163, 18, lime);
            text(print("지급 완료    %d원", s.reward()), x + 912, y + 163, 17, amber, 1);
        }
    }
    void concert(const Game& g)
    {
        auto& b = g.gig;
        double x = width * .5 - 495, y = height - 284;
        bool first = g.song() == 1;
        box(x, y, 990, 247, 0x081520f6, 7);
        box(x + 7, y, 990, 3, amber);
        text("시온    /    마포구 거리 합주", x + 32, y + 19, 19, amber);
        text(Busking::title(g.song()), x + 495, y + 16, 24, white, .5);
        text(print("최고 기록   %02d / 16", b.best), x + 958, y + 22, 17, cyan, 1);
        if (b.page == Busking::Live)
        {
            double target = x + 215, row = y + 114, spacing = 119;
            double zone = spacing * Busking::window / Busking::beat;
            box(x + 32, row - 39, 926, 78, 0x1b2c39ff);
            box(target - zone, row - 39, 2 * zone, 78, 0x8fc96855);
            box(target - 2, row - 42, 4, 84, lime);
            for (int i = 0; i < Busking::notes; ++i)
            {
                double cx = target + (Busking::target(i) - b.time) * spacing / Busking::beat;
                if (cx < x + 57 || cx > x + 931)
                    continue;
                int sign = Busking::pattern[g.song() - 1][i] == 'L' ? -1 : 1;
                U tone = b.hit[i] > 0 ? lime : b.hit[i] < 0 ? 0xff7766ff : sign < 0 ? cyan : amber;
                disk({cx, row}, 26, tone);
                line({cx - 13 * sign, row}, {cx + 12 * sign, row}, 5, dark);
                for (int d : {-1, 1})
                    line({cx + 13 * sign, row}, {cx + 2 * sign, row + d * 12}, 5, dark);
            }
            if (b.time < 3.5 * Busking::beat)
                text(print("%d", 4 - int(b.time / Busking::beat)), target - 64, row - 23, 33, white, .5);
            text(print("%02d / 16    연속 %02d", b.score, b.streak), x + 36, y + 180, 22,
                 b.score >= 10 ? lime : white);
            text(b.flash > 0 ? (b.hit[b.last] > 0 ? "성공" : "놓침") : "연두색 선에서 좌우 방향키", x + 495,
                 y + 182, 19, b.flash > 0 ? (b.hit[b.last] > 0 ? lime : amber) : muted, .5);
            text("ESC / B    일시정지", x + 954, y + 184, 17, muted, 1);
            box(x + 34, y + 225, 922, 4, 0x293c47ff);
            box(x + 34, y + 225, 922 * b.time / (Busking::target(16) + .32), 4, cyan);
            return;
        }
        if (b.page == Busking::Offer)
        {
            text("새결FM이 우리 합주를 버스에서 틀겠대요. 대신 AI가 승객 취향에 맞춰 곡을 바꾼대요.", x + 32,
                 y + 67, 20);
            text("어디를 자를지는 우리가 못 정해요. 녹음을 지우고 여기서만 계속 연주할 수도 있어요.", x + 32,
                 y + 103, 20);
            text("1 / A    AI 편곡 허용    16,000원", x + 34, y + 159, 21, lime);
            text("2 / X    현장 공연만    10,000원", x + 520, y + 159, 21, cyan);
            text("결정은 저장됩니다     ESC / B    나중에 결정", x + 34, y + 207, 16, muted);
            return;
        }
        if (b.page == Busking::Result)
        {
            text(b.licence == 1 ? "양천구에서 유경 씨가 틀어 줬대요. 밤 근무 마친 분들이 제목을 묻더래요."
                                : "녹음은 지웠어요. 여기 오면 매번 조금씩 다르게 들릴 거예요.",
                 x + 32, y + 71, 21);
            text(b.licence == 1
                     ? (first ? "후렴이 세 번이나 나와요. 첫 소절에 넣은 동생 이름은 빠졌고요."
                              : "막차를 놓치는 곡인데, 버스가 도착할 때마다 해피엔딩으로 바뀌어요.")
                     : (first ? "같이 부르는 목소리가 늘었어요. 지방에 내려간 단골은 못 듣게 됐지만요."
                              : "가사를 적던 분이 또 왔어요. 이번엔 버스를 놓칠까 봐 2절 전에 가셨어요."),
                 x + 32, y + 109, 21);
            text(b.last < 0 ? print("지급 완료   %d원     /     양천구 유경에게 공연 소식 듣기", b.pay())
                            : print("지급 완료   %d원     /     이번 기록   %02d     /     최장 연속   %02d",
                                    b.pay(), b.score, b.high),
                 x + 34, y + 160, 18, amber);
            text("SPACE / Y    다시 연주", x + 34, y + 205, 18, cyan);
            text("M / X    양천구 유경 찾아가기", x + 495, y + 205, 18, white, .5);
            text("ENTER / A    마치기", x + 954, y + 205, 18, lime, 1);
            return;
        }
        bool rest = b.page == Busking::Break;
        text(rest ? "잠시 멈췄어요. 박자를 이어 갈까요?"
             : b.page == Busking::Retry
                 ? print("이번엔 %d개 맞았어요. 제가 다시 네 박자 셀게요. 한 번 더 해 볼까요?", b.score)
             : first ? "후렴은 다들 알아요. 기타는 제가 칠게요. 손뼉으로 박자를 잡아 주실래요?"
                     : "아직 제목도 안 붙인 곡이었는데, 버스를 놓친 날 이름이 떠올랐어요. 같이 해 봐요.",
             x + 32, y + 71, 21);
        text("화살표가 연두색 선을 지날 때 같은 쪽 방향키를 한 번씩 누르세요.", x + 32, y + 111, 20);
        text("좌우 방향키 / 십자키     16개 중 10개 성공", x + 32, y + 149, 18, cyan);
        text(rest ? "ENTER / A    이어서 연주" : "ENTER / A    네 박자 뒤 시작", x + 32, y + 201, 19, lime);
        text("ESC / B    돌아가기", x + 954, y + 202, 18, muted, 1);
    }
    void guestBook(const Game& g)
    {
        const auto& q = g.supper;
        const int id = q.guest, answer = g.visits.answer(id);
        const bool memory = q.shared(id), walked = g.home.policy(id);
        constexpr U paper = 0xffefcfff, gold = 0xffce86ff, ink = 0x231c19ff;
        const double x = std::clamp(width * .044, 46., 104.);
        const double y = height * .5 - 351;
        constexpr double span = 590;
        const double edge = x + span;
        // Hold the names on a dark gradient. Leave the entire portrait
        // to the diner camera, including the empty seat for a stranger.
        auto wash = [&](double l, double t, double w, double h, U a, U b, bool vertical) {
            for (int i : {0, 1, 2, 0, 2, 3})
            {
                const bool right = i == 1 || i == 2, lower = i >= 2;
                vertex(l + w * right, t + h * lower, (vertical ? lower : right) ? b : a);
            }
        };
        wash(0, 0, edge + 20, height, 0x0d1217ff, 0x101718db, false);
        wash(edge + 20, 0, 224, height, 0x101718db, 0x10171800, false);
        wash(0, height - 381, width, 305, 0x0c111700, 0x0c1117df, true);
        wash(0, height - 76, width, 76, 0x0c1117df, 0x0c1117fa, true);
        // The enamel mark on the menu is a bowl under rising steam.
        const Pos bowl{x + 25, y + 65};
        for (int i = 0; i < 24; ++i)
        {
            auto point = [&](int j) {
                return bowl + Pos{23 * std::cos(3.14159 * j / 24), 17 * std::sin(3.14159 * j / 24)};
            };
            line(point(i), point(i + 1), 3, gold);
        }
        line(bowl + Pos{-26, 0}, bowl + Pos{26, 0}, 3, gold);
        line(bowl + Pos{-10, 21}, bowl + Pos{10, 21}, 3, gold);
        for (int k = -1; k <= 1; ++k)
            for (int i = 0; i < 10; ++i)
            {
                auto curl = [&](int j) {
                    return bowl + Pos{k * 10. + 1.7 * std::sin(j * .59), -7. - j * (k ? 1.5 : 2.)};
                };
                line(curl(i), curl(i + 1), 2, paper);
            }
        text("강남역    /    심야 국수", x, y, 17, gold);
        text("두 그릇", x + 67, y + 34, 49, paper);
        text(print("함께 식사한 주민     %02d / 25", q.total()), edge, y + 59, 17, paper, 1);
        box(x, y + 110, span, 1, 0xffebc563);
        text("누구와 먹을까요?", x, y + 134, 24);
        text("방향키    /    선택", edge, y + 141, 16, muted, 1);

        for (int i = 0; i < 25; ++i)
        {
            const int site = DistrictStart + i;
            const bool chosen = site == id, met = g.visits.answer(site) != 0;
            const double l = x + i % 5 * 120, t = y + 191 + i / 5 * 81;
            if (chosen)
                box(l, t, 110, 72, paper);
            else
                box(l, t, 110, 72, met ? 0xf3e1c417 : 0x02070955);
            text(names[site], l + 12, t + 9, 16, chosen ? ink : met ? gold : 0x949da3ff);
            text(Encounters::story(site).name, l + 12, t + 33, 24, chosen ? ink : met ? white : 0xa2adb3ff);
            if (q.shared(site))
            {
                U tone = chosen ? ink : g.home.policy(site) ? cyan : gold;
                line({l + 82, t + 47}, {l + 87, t + 52}, 2.6, tone);
                line({l + 86, t + 52}, {l + 97, t + 39}, 2.6, tone);
            }
        }
        box(x, y + 618, span, 1, 0xffebc563);
        text(!answer  ? "먼저 주민과 대화하세요"
             : memory ? "ENTER / A    추억 보기"
                      : "ENTER / A    초대하기",
             x, y + 647, 20, answer ? gold : muted);
        text("M / Y    동네 지도", x + 249, y + 650, 17, paper);
        text("ESC / B    나가기", edge, y + 650, 17, muted, 1);

        const double right = width - x, bottom = height - 66;
        const auto& story = Encounters::story(id);
        shadow(print("%s      /      %s", names[id], DistrictJournal::entry(id).speaker), right, bottom - 148,
               19, gold, 1);
        shadow(story.name, right, bottom - 115, 51, paper, 1);
        shadow(!answer  ? print("먼저 %s에서 만나 대답해 보세요.", names[id])
               : memory ? (walked ? "귀갓길 동행 완료" : "추억을 열고 TAB / RB로 귀갓길 동행")
                        : print("내가 건넨 말     /     %s", story.answer[answer - 1]),
               right, bottom - 41, 20, white, 1);
        shadow(memory ? ((q.passes & DistrictJournal::bit(id)) ? "온기패스   ·   식사 기록 공유"
                                                               : "식사 기록 비공개")
                      : print("잔액    %lld원", (long long)g.dispatch.balance),
               right, bottom, 17, muted, 1);
    }

    void supperView(const Game& g)
    {
        const auto& q = g.supper;
        const int id = q.guest;
        double mid = width * .5;
        auto person = Encounters::story(id).name;
        if (q.conversation())
        {
            const bool pay = q.page == Supper::Bill, memory = q.page == Supper::Memory;
            const double x = mid - 452, y = height - (pay ? 224 : 158);
            const char* chapter = (q.passes & DistrictJournal::bit(id))
                                      ? "며칠 뒤    /    온기패스   ·   식사 기록 공유"
                                      : "며칠 뒤    /    식사 기록 비공개";
            speaker(x, y, 904, person, DistrictJournal::entry(id).speaker,
                    memory ? chapter : print("%s    /    강남역   두 그릇", names[id]));
            subtitle(q.line(g.visits), x, y + 43);
            if (pay)
            {
                response(x, y + 101, 444, "1 / A", "온기패스 식권   ·   0원");
                const bool covered = g.appeal.benefit(id, 2), donated = g.garden.policy(id) == 2;
                response(x + 460, y + 101, 444, "2 / X",
                         covered                        ? "쉼터 지원   ·   비공개 0원"
                         : donated                      ? "나눔대 지원   ·   비공개 0원"
                         : g.dispatch.balance < q.price ? "현금 부족   ·   2,000원 필요"
                                                        : "현금 2,000원   ·   기록 비공개");
                text(print("결제하면 선택이 저장됩니다     /     잔액   %lld원", (long long)g.dispatch.balance),
                     x, height - 46, 17, dialogueFog);
            }
            else
                text(memory ? (g.home.policy(id)
                                   ? "ENTER / A    초대 명단      M / Y    조명 보러 가기"
                                   : "TAB / RB    귀갓길 동행      M / Y    지도      ENTER / A    명단")
                            : "ENTER / A    같이 국수 만들기",
                     x, height - 48, 19, dialogueGold);
            text("ESC / B    돌아가기", x + 904, height - 46, 17, dialogueFog, 1);
            return;
        }
        if (q.page == Supper::Guests)
        {
            guestBook(g);
            return;
        }
        box(38, 32, 310, 73, 0x101c24f6, 6);
        box(38, 32, 5, 73, amber);
        text("두 그릇", 59, 46, 28);
        text("강남역   /   심야 국수", 178, 55, 16, amber);
        box(width - 319, 32, 278, 73, 0x101c24f6, 6);
        text(print("식사한 주민    %02d / 25", q.total()), width - 292, 43, 17, cyan);
        text(print("%lld KRW", (long long)g.dispatch.balance), width - 292, 72, 18, white);
        if (q.page == Supper::Plating)
            return;
        const double x = mid - 452, y = height - 178;
        dialogueShade(y);
        const char* stage[] = {"육수 불 끄기", "면 건지기", "고명 올리기"};
        subtitle(print("%d / 3     %s", q.step + 1, stage[q.step]), x, y, 23, dialogueGold);
        subtitle(q.missed > 0 ? "조금 빗나갔어요. 한 번 더!" : "표시가 연두색 안에 올 때 누르세요", x + 904,
                 y + 6, 18, q.missed > 0 ? amber : dialogueFog, 1);
        box(x, y + 66, 904, 18, 0x324651ff);
        box(x + 904 * (q.center() - q.tolerance), y + 66, 1808 * q.tolerance, 18, lime);
        box(x - 3 + 904 * q.cursor(), y + 54, 6, 42, white);
        text("ENTER / A    맞추기", x, height - 48, 20, dialogueGold);
        text("ESC / B    돌아가기", x + 904, height - 46, 17, dialogueFog, 1);
    }

    void interview(const Game& g)
    {
        int id = g.visits.speaker, answer = g.visits.answer(id);
        auto& story = Encounters::story(id);
        auto& entry = DistrictJournal::entry(id);
        bool dj = id == Busking::radio && g.gig.licence && answer;
        double x = width * .5 - 452, y = height - (answer ? (dj ? 229 : 187) : 241);
        if (answer && g.stall.policy(id))
            y -= 40;
        speaker(x, y, 904, story.name, entry.speaker, print("%s    /    %s", names[id], entry.title));
        if (!answer)
        {
            subtitle(print("%s  %s", entry.line1, entry.line2), x, y + 42);
            subtitle(story.question, x, y + 78);
            for (int i = 0; i < 2; ++i)
                response(x + i * 460, y + 127, 444, i ? "2 / X" : "1 / A", story.answer[i]);
            text("대답하면 선택이 저장됩니다", x, height - 46, 16, muted);
            text("ESC / B    돌아가기", x + 904, height - 46, 16, dialogueFog, 1);
        }
        else
        {
            subtitle(print("내가 건넨 말    /    %s", story.answer[answer - 1]), x, y + 43, 17, muted);
            subtitle(story.response[answer - 1], x, y + 77, 22);
            if (dj)
            {
                y += 42;
                text(g.gig.licence == 1
                         ? (answer == 1 ? "시온 씨 노래도 편곡이라고 밝혔어요. 안내가 길어서 전주가 잘렸죠."
                                        : "시온 씨가 버스마다 다른 곡을 녹음했냐고 편지가 왔어요.")
                         : (answer == 1 ? "제가 직접 홍대까지 걸어가 들었어요. 방송에선 공연 날짜만 읽었죠."
                                        : "신청곡이 또 왔어요. 틀어 드릴 수가 없어서 약도를 부쳤어요."),
                     x, y + 77, 20, amber);
            }
            if (g.stall.policy(id))
            {
                y += 40;
                text(print("호떡 수레   /   %s", g.stall.reply(id)), x, y + 77, 17, amber);
            }
            box(x, y + 125, 904, 1, 0xffffff50);
            text(id == Busking::club
                     ? (g.gig.pending() ? "SPACE / Y    공연 결정 이어가기     ENTER / A    마치기"
                                        : "SPACE / Y    거리 합주     ENTER / A    마치기")
                 : id == Studio::district ? "ENTER / A    옆 사진관에서 한 장 더 인화하기"
                                          : "ENTER / A    대화 마치기",
                 x, y + 139, 18, dialogueGold);
            if (g.appealContact() >= 0)
                text("G / VIEW    0번 대기표", x + 453, y + 140, 17, 0xa1dfcaff);
            text("L / LB    인물 촬영", x + 904, y + 140, 17, dialogueFog, 1);
        }
    }
#include "streethud.inl"
    Pos meetingGuide(const Game& g, int id)
    {
        auto& entry = DistrictJournal::entry(id);
        Pos p = g.welcome.point(id);
        const bool met = g.visits.answer(id);
        bool studio = id == Studio::district && met;
        bool work = studio && !g.studio.stage;
        bool inside = g.sim.walker.x < Studio::door.x && std::abs(g.sim.walker.y - Studio::door.y) < 4.9 &&
                      g.sim.walker.x > Studio::door.x - 6;
        if (work && g.welcome.id != id)
            p = inside ? Studio::table : Studio::door;
        else if (studio && inside && g.studio.stage == 1)
            p = Studio::door;
        streetHeading(studio ? "두 번째 인화" : entry.title, seaGlass);
        bool playing = g.gig.source(g.sim.walker) == id;
        shadow(playing                      ? Busking::title(g.song())
               : id == Busking::club && met ? (g.gig.pending() ? "시온과 공연 결정하기" : "시온과 거리 합주")
               : id == Busking::radio && g.gig.licence ? "유경의 공연 소식"
               : studio                                ? g.studio.goal()
               : g.lens.policy(id) == 1                ? "물결 기록실   /   AI 길 안내"
               : g.lens.policy(id) == 2                ? "물결 기록실   /   위치 비공개"
               : met                                   ? "대화 기록 저장됨"
                                                       : print("%s 만나기", entry.speaker),
               width - 36, 60, 23, ivory, 1);
        shadow(playing ? (id == Busking::radio ? "새결FM   /   AI 편곡 방송" : "시온   /   현장 공연")
               : work  ? "사진관 안 작업대에서 E / LB"
                       : print("만난 주민  %02d / 25      M  서울 지도", g.visits.count()),
               width - 36, 96, 16, ivory, 1);
        auto& c = g.camera;
        V d = at(p, g.city.world.elevation(p) + 2.12) - c.eye;
        double depth = c.front.dot(d), k = height * .5 * c.scale / std::max(.5, depth), dx = c.across.dot(d);
        double px =
            depth < .5 ? (dx > 0 ? width - 106. : 106.) : std::clamp(width * .5 + dx * k, 106., width - 106.);
        double py = depth < .5 ? height * .55 : height * .5 - c.up.dot(d) * k;
        bool atShop = work && g.welcome.id != id;
        U color = (atShop ? g.atTable() : g.canSpeak(id)) ? lime : seaGlass;
        Pos marker = tags.place({px, py}, true);
        streetTag(marker,
                  print("%s    %.0f m",
                        atShop                                    ? (inside ? "작업대" : "사진관")
                        : studio && inside && g.studio.stage == 1 ? "출구"
                                                                  : Encounters::story(id).name,
                        (p - g.sim.walker).length()),
                  color);
        return marker;
    }
    void walkingTogether(const Game& g)
    {
        auto& w = g.home;
        double mid = width * .5;
        auto name = Encounters::story(w.id).name;
        bool done = w.page == HomeWalk::Result;
        bool vote = w.page == HomeWalk::Vote;
        if (w.open())
        {
            double x = mid - 477, y = height - (done ? 215 : 310);
            box(x, y, 954, height - y - 32, 0x0b1b24fa, 7);
            box(x + 7, y, 954, 3, amber);
            text(name, x + 33, y + 18, 26);
            text(print("%s    /    귀갓길 동행", names[w.id]), x + 139, y + 25, 18, cyan);
            text(done   ? "시범 운영 확정"
                 : vote ? "두루보행 조합    /    최종 투표"
                        : "두루보행 조합    /    조명 시연",
                 x + 920, y + 26, 17, amber, 1);
            if (done)
            {
                text(w.outcome(w.id), x + 33, y + 66, 21);
                text(print("%s    /    조사비  +5,000원", w.policy(w.id) == 1 ? "맞춤등" : "상시등"), x + 33,
                     y + 125, 20, lime);
                text("ENTER / A    걷기", x + 919, y + 126, 18, white, 1);
                return;
            }
            bool linked = g.supper.passes & DistrictJournal::bit(w.id);
            text(vote ? (w.preview == 1
                             ? (linked ? "식권에 귀갓길 기록을 잇겠대요. 편하긴 한데, 밥 먹은 곳까지 보이겠죠?"
                                       : "밥 먹을 땐 기록을 안 남겼죠. 이 불을 쓰면 집에 가는 시간은 남아요.")
                             : "뒤에 오는 사람도 잘 보이겠죠. 저 창문까지 빛이 닿네요.")
                      : HomeWalk::stories[w.id - DistrictStart].question,
                 x + 33, y + 66, 21);
            for (int i = 0; i < 2; i++)
            {
                double l = x + 33 + i * 451;
                box(l, y + 113, 435, 90, 0x1d323dff, 4);
                text(i ? "2 / X    상시등" : "1 / A    AI 맞춤등", l + 19, y + 127, 21, i ? amber : cyan);
                text(i ? "누구나 이용   ·   밤새 창가에 빛이 남음" : "등록자 주변만 점등   ·   이동 시간 기록",
                     l + 19, y + 167, 17);
            }
            text(vote ? "이 동네에 남길 조명을 고르세요. 선택은 저장됩니다."
                      : "다음 구간에서 시험할 조명을 고르세요. 끝에서 바꿀 수 있어요.",
                 x + 33, y + 227, 17, lime);
            text("ESC / B    돌아가기", x + 918, y + 226, 17, muted, 1);
            return;
        }
        double x = width - 406;
        auto delta = w.point() - g.sim.walker;
        double gap = delta.length();
        bool ready = g.besideFriend();
        box(x, 32, 367, 166, dark, 7);
        box(x, 32, 4, 166, amber);
        text("귀갓길 동행", x + 23, 47, 23);
        text(names[w.id], x + 343, 52, 17, amber, 1);
        text(!w.preview       ? "첫 구간    /    중간 지점까지"
             : w.preview == 1 ? "시연    /    AI 맞춤등"
                              : "시연    /    상시등",
             x + 23, 88, 18, cyan);
        box(x + 24, 126, 315, 5, 0x405161ff);
        box(x + 24, 126, 315 * w.distance / w.span().length(), 5, amber);
        text("BACKSPACE / B    동행 마치기", x + 23, 150, 16, muted);
        if (!ready)
        {
            auto& c = g.camera;
            V d = at(w.point(), g.city.world.elevation(w.point()) + 2.1) - c.eye;
            double depth = c.front.dot(d), dx = c.across.dot(d),
                   scale = height * .5 * c.scale / std::max(.5, depth);
            double px =
                depth < .5 ? (dx > 0 ? width - 119. : 119.) : std::clamp(mid + dx * scale, 119., width - 119.);
            double py =
                depth < .5 ? height * .5 : std::clamp(height * .5 - c.up.dot(d) * scale, 233., height - 208.);
            box(px - 87, py - 30, 174, 34, dark, 4);
            text(print("%s    %.1f m", name, gap), px, py - 24, 17, cyan, .5);
        }
        box(mid - 306, height - 88, 612, 50, dark, 6);
        text(ready         ? (w.preview ? "E / LB    조명 결정하기" : "E / LB    함께 멈춰 이야기하기")
             : gap >= 5.5  ? "동행이 기다리고 있어요. 가까이 다가가세요."
             : w.waiting() ? "동행 옆으로 다가가세요."
             : w.preview   ? "E / LB    조명 바꿔 보기"
                           : "바닥등을 따라 나란히 걸어보세요.",
             mid, height - 75, 20, ready ? lime : white, .5);
    }
    void directionArrow(Pos c, Pos d, double look, U color)
    {
        double angle = std::atan2(d.x, d.y) - look;
        Pos dir{std::sin(angle), -std::cos(angle)}, side{dir.y, -dir.x};
        line(c - dir * 12, c + dir * 13, 3, color);
        for (int sign : {-1, 1})
            line(c + dir * 13, c + dir * 4 + side * (sign * 9), 3, color);
    }
    void paw(Pos p, U color)
    {
        disk(p, 6.5, color);
        disk({p.x - 5, p.y + 2}, 4., color);
        disk({p.x + 5, p.y + 2}, 4., color);
        for (int i : {-3, -1, 1, 3})
            disk({p.x + i * 3., p.y - 11. + std::abs(i) * 1.8}, 2.7, color);
    }
    void catView(const Game& g)
    {
        auto& c = g.cat;
        auto& story = c.story();
        double mid = width * .5, x = mid - 462, y = height - 231;
        constexpr U ink = 0x102020f5, honey = 0xffc880ff, mint = 0x85e7c0ff;
        box(34, 31, 285, 88, ink, 4);
        paw({65, 75}, honey);
        text(print("%s    /    %s", names[c.id], story.name), 91, 44, 21);
        text(print("골목 친구    %02d / 25", std::popcount(c.friends)), 91, 81, 16, honey);
        box(width - 236, 33, 201, 46, ink, 4);
        text("ESC / B    거리로", width - 135, 45, 17, white, .5);
        box(x, y, 924, 201, ink, 6);
        box(x + 6, y, 924, 3, honey);
        if (c.page == AlleyCat::Observe)
        {
            int cue = c.signal();
            text(c.recoil > 0 ? "조금 놀랐어요. 다시 천천히 다가가세요." : story.habit, x + 30, y + 19, 19,
                 c.recoil > 0 ? honey : white);
            for (int i = 0; i < 3; ++i)
                paw({x + 794 + i * 40, y + 34}, c.progress > i ? mint : 0x526362ff);
            text(cue == 1   ? "천천히 눈을 감았다 떠요."
                 : cue == 2 ? "코를 내밀어 냄새를 맡으려 해요."
                            : "귀를 뒤로 눕히고 몸을 움츠려요.",
                 x + 30, y + 67, 22, honey);
            text("몸짓에 맞춰 세 번 인사하세요", x + 889, y + 71, 16, muted, 1);
            const char* moves[] = {"1 / A    눈인사", "2 / X    손 내밀기", "3 / Y    한 발 물러서기"};
            for (int j = 0; j < 3; j++)
            {
                box(x + 29 + 291 * j, y + 125, 278, 49, 0x27403fff, 4);
                text(moves[j], x + 168 + 291 * j, y + 138, 18, white, .5);
            }
        }
        else if (c.page == AlleyCat::Care)
        {
            text("이웃 돌봄회    /    골목 동물을 살피는 법", x + 32, y + 20, 20, honey);
            text("AI는 움직임이 줄면 알림을 보내요. 밥을 주는 사람의 동선도 짐작할 수 있어요.", x + 32,
                 y + 64, 19);
            text("이웃이 직접 살피면 위치는 남지 않지만, 아픈 걸 늦게 발견할 수 있어요.", x + 32, y + 98, 18,
                 muted);
            text("1 / A    AI 돌봄표    ·    마중 11 m", x + 32, y + 150, 19, mint);
            text("2 / X    이웃 순번제    ·    마중 4 m", x + 890, y + 150, 19, honey, 1);
            text("선택은 저장됩니다", x + 890, y + 24, 16, muted, 1);
        }
        else
        {
            bool ai = c.policy(c.id) == 1;
            text(ai ? "AI 돌봄표    /    마중 11 m" : "이웃 순번제    /    마중 4 m", x + 32, y + 19, 20,
                 ai ? mint : honey);
            text(ai ? story.tag : story.neighbours, x + 32, y + 67, 20);
            text(c.purr > 0 ? "가만히 눈을 감고 가르랑거려요." : "ENTER / A    쓰다듬기", x + 32, y + 144, 19,
                 mint);
            text("다음에 오면 이 골목에서 함께 걸어요.", x + 890, y + 145, 17, muted, 1);
        }
    }
    void foot(const Game& g)
    {
        if (g.home.active())
            return walkingTogether(g);
        if (g.nearTheatre())
            return theatreNearby(g);
        auto& q = g.shelter;
        double mid = width * .5;
        int nearId = g.neighbour();
        int id = g.nearbyResident();
        if (id >= 0)
        {
            meetingGuide(g, id);
            if (!g.atCart(id))
                streetClient(g);
            int row = 0;
            if (g.canPhotograph() && g.welcome.state == Welcome::Idle)
            {
                auto delta = Hotteok::point(id) - g.sim.walker;
                if (delta.length() < 18.)
                    nearbyActivity(g, delta, row++,
                                   print("%s 호떡", Hotteok::notes[id - DistrictStart].filling),
                                   g.atCart(id) ? lime : honeyLight, g.atCart(id));
            }
            auto lift = Greenhouse::entrance(id);
            auto gap = (lift - g.sim.walker).length();
            if (gap < 25. && g.welcome.state == Welcome::Idle && g.walkingFree())
            {
                nearbyActivity(g, lift - g.sim.walker, row++, "새싹 표식  ·  옥상 온실",
                               g.atLift(id) ? lime : ivory, g.atLift(id));
            }
            if (g.onCatPath() && (g.cat.point() - g.sim.walker).length() < 22.)
            {
                auto d = g.cat.point() - g.sim.walker;
                U color = g.cat.policy(id) == 1 ? seaGlass : honeyLight;
                nearbyActivity(g, d, row++, print("골목 고양이 · %s", g.cat.story().name), color, g.nearCat(),
                               true);
            }
            int range = g.greetingRange(id);
            auto& w = g.welcome;
            if (range && w.state == Welcome::Idle)
            {
                bool ready = g.canWave(id);
                shadow(ready ? "Q / LT    손 흔들어 부르기" : print("마중    /    보행로 %d m 안에서", range),
                       width - 36, 124, 16, ready ? lime : seaGlass, 1);
            }
            if (w.id == id && w.state != Welcome::Returning && w.wait < 6.)
            {
                box(mid - 409, height - 184, 818, 85, 0x0b1924f5, 6);
                text(print("%s     /     %s", Encounters::story(id).name,
                           g.bonds.policy(id) == 2        ? "둘만의 약속을 한 사이"
                           : g.bonds.policy(id) == 1      ? "서로 일정을 나눈 사이"
                           : g.friendWalk.policy(id) == 1 ? "이음 AI로 약속을 잡은 사이"
                           : range == 24                  ? "귀갓길을 함께 걸은 사이"
                           : range == 18                  ? "한 끼를 나눈 사이"
                                                          : "안부를 나눈 사이"),
                     mid - 384, height - 172, 16, amber);
                text(g.canSpeak(id) ? "E / LB    대화" : "마중 나오는 중", mid + 384, height - 172, 16, lime,
                     1);
                text(Welcome::lines[id - DistrictStart][g.visits.answer(id) - 1], mid - 384, height - 139,
                     19);
            }
        }
        auto help = g.clinicUse();
        auto goal = g.hands.next();
        bool visiting = g.inClinicQuarter() && (g.sim.walker - Haeon::door).length() < 25.;
        if (visiting && goal != HandStory::None)
        {
            bool inside = Haeon::local(g.sim.walker).y >= 4.4;
            bool waitingHere = goal == HandStory::Platform && !g.hands.reached() &&
                               (HandStory::reader() - g.sim.walker).length() < 2.49;
            auto name = waitingHere ? "차윤을 기다리기"
                      : goal == HandStory::Platform ? (g.hands.reached() ? "정류장 · 신호 시험" : "차윤 따라가기")
                      : !inside ? "해온의원 · 손의 주인"
                      : goal == HandStory::Cha ? (g.hands.delivered ? "차윤 · 뒷이야기" : "야간 청소 · 차윤")
                      : goal == HandStory::Suan ? "야간 병동 · 수안" : "의수 시험대";
            auto point = g.hands.guide(g.sim.walker, goal);
            nearbyActivity(g, point - g.sim.walker, 0, name, seaGlass, goal == help);
        }
        int station = RiverStops::closest(g.sim.walker, 49.);
        bool service = station >= 0 && !g.friendWalk.active() && !g.freq.outside() &&
                       !g.home.active() && g.walkingFree() && g.bonds.page == Bonds::Closed;
        if (service)
        {
            auto& stop = RiverStops::stops[station];
            bool route = !g.night.policy && station == 0 && !g.hands.verified;
            nearbyActivity(g, stop.kiosk() - g.sim.walker, g.localWalk() ? 3 : visiting && goal ? 1 : 0,
                           g.hands.verified && !g.hands.delivered && station == 0 ? "N42  ·  손의 주인" :
                           route ? "N42  ·  접수 0명" : g.night.policy && !g.night.answered ? "N42  ·  새 답장"
                           : stop.terminal() ? "N42  ·  종점" : "N42  ·  심야버스",
                           honeyLight, g.nightStop() >= 0);
        }
        if (g.localWalk())
        {
            streetHeading(q.reported ? Shelter::results[q.ending] : "한 자리의 밤", honeyLight);
            auto delta = Supper::door - g.sim.walker;
            if (delta.length() < 38.)
                nearbyActivity(g, delta, 0, "두 그릇  ·  심야 국수", honeyLight, g.atDiner());
            bool meetMother = g.soundings.published != Soundings::None && !g.soundings.pattern;
            auto post = (meetMother ? Soundings::place() : Soundings::artist) - g.sim.walker;
            if (post.length() < 44. && !g.home.active() && !g.friendWalk.active() && !g.freq.outside())
                nearbyActivity(g, post, delta.length() < 38. ? 1 : 0,
                               meetMother ? "진동 의자 · 선영" : "일곱 초의 바다 · 이경", seaGlass,
                               meetMother ? g.atListeningSeat() : g.atListeningPost());
            auto lobby = ListeningArcade::threshold - g.sim.walker;
            if (lobby.length() < 36. && !g.home.active() && !g.friendWalk.active() && !g.freq.outside())
                nearbyActivity(g, lobby, int(delta.length() < 38.) + int(post.length() < 44.),
                               "해류 청음관  ·  발밑의 서울", seaGlass, g.atRecital());
            shadow(q.goal(), width - 36, 60, 23, ivory, 1);
            shadow(q.reported    ? "M / VIEW    다른 동네 주민 만나기"
                   : !q.accepted ? "WASD 이동    M / VIEW 지도·사잇선"
                   : q.ending    ? "결과를 확인하면 의뢰 완료"
                   : q.extra()   ? "수기 장부 확보"
                                 : "선택 조사   /   쉼터 안 장부",
                   width - 36, 96, 16, ivory, 1);
            for (int i = 0; i < Shelter::Count; ++i)
            {
                Pos p = q.point(i);
                double dist = (p - g.sim.walker).length();
                if (i != nearId && !q.marked(i) &&
                    !(g.appeal.active() && (Appeal::roles[g.appeal.next()] == i ||
                                            (i == Shelter::Robot && !g.appeal.knows(Appeal::Maru)))))
                    continue;
                auto& c = g.camera;
                V d = at(p, g.city.world.elevation(p) + (i == Shelter::Book ? 1.56 : 2.2)) - c.eye;
                double z = c.front.dot(d), k = height * .5 * c.scale / std::max(.5, z);
                double dx = c.across.dot(d);
                double px = std::clamp(mid + dx * k, 100., width - 100.);
                double py = std::clamp(height * .5 - c.up.dot(d) * k, 201., height - 204.);
                if (z < .5)
                {
                    px = dx > 0 ? width - 100. : 100.;
                    py = height * .55;
                }
                U tone = i == nearId ? lime : honeyLight;
                streetTag(tags.place({px, py}, true), print("%s   %.0f m", Shelter::names[i], dist), tone);
            }
        }
        if (id == Studio::district && g.album.featured >= 0 && (g.sim.walker - Studio::door).length() < 15)
        {
            int site = DistrictStart + g.album.featured;
            const auto& e = DistrictJournal::entry(site);
            box(mid - 262, 32, 524, 88, dark, 6);
            text(print("오후사진관    /    %s    %s    ·    %s", names[site], Encounters::story(site).name,
                       g.album.automatic ? "도시 AI 설명" : "주민의 말"),
                 mid, 46, 16, amber, .5);
            text(g.album.automatic ? e.benefit : Album::inscription(site, g.visits), mid, 76, 20, white, .5);
        }
        if (g.communityNotice > 0)
        {
            box(mid - 196, 69, 392, 53, dark, 6);
            text("한 자리의 밤 완료    +12,000 KRW", mid, 83, 20, amber, .5);
        }
        if (!g.dispatch.active && !g.dispatch.directions.live() && g.request.phase == Request::Idle)
        {
            int source = g.nearbySource();
            shadow(g.welcome.id >= 0 && !g.canSpeak(id) && g.welcome.state != Welcome::Returning
                       ? "잠시 기다리거나 마주 걸어가세요"
                   : help == HandStory::Cha ? "E / LB    차윤과 대화"
                   : help == HandStory::Suan ? "E / LB    수안과 대화"
                   : help == HandStory::Platform ? "E / LB    차윤과 정차 신호 시험"
                   : visiting && g.hands.waiting() && (HandStory::reader() - g.sim.walker).length() < 2.49 ?
                       "차윤이 도착하면 함께 신호를 시험하세요"
                   : help == HandStory::Bench && g.hands.waiting() ? "차윤을 따라 나가기    ·    E / LB    기록 보기"
                   : help == HandStory::Bench ? "E / LB    의수 시험대    ·    손의 주인"
                   : g.nightStop() >= 0 ? "E / LB    N42 심야버스   ·   승차 단말기"
                   : visiting && g.hands.waiting() ? "차윤을 따라 정류장으로 가세요"
                   : visiting && goal && Haeon::local(g.sim.walker).y < 4.42 ? "정류장 뒤 해온의원으로 걸어가세요"
                   : visiting && goal && !g.hands.outside() ? "차윤과 수안 사이에 의수 시험대가 있어요"
                   : g.atRecital() ? "E / LB    해류 청음관    ·    지하 전시실"
                   : g.atListeningSeat() ? "E / LB    선영 옆에 앉기   ·   손끝의 답장"
                   : g.atListeningPost() ? "E / LB    이경과 대화   ·   일곱 초의 바다"
                   : g.atDiner() ? "E / LB    두 그릇   ·   주민 초대하기"
                   : (Supper::door - g.sim.walker).length() < 7 && g.walkingFree()
                       ? "두 그릇    /    열린 입구로 걸어가세요"
                   : id == Busking::club && g.song() && g.canSpeak(id) ? "E / LB    시온과 대화 및 합주"
                   : g.atTable()                                       ? "E / LB    작업대에서 사진 인화"
                   : g.canSpeak(id) ? print("E / LB    %s   대화", Encounters::story(id).name)
                   : nearId >= 0    ? print("E / LB    %s   %s", Shelter::names[nearId],
                                            nearId == Shelter::Book ? "조사" : "대화")
                   : g.atLift(id)   ? "E / LB    옥상 온실로 올라가기"
                   : g.atCart(id)   ? "E / LB    온기상회   ·   호떡 굽기"
                   : g.nearCat()    ? print("E / LB    고양이 %s 만나기", g.cat.story().name)
                   : source >= 0    ? print("E / LB    %s   ·   현장 이야기", Testimony::at(source).name)
                   : id == Studio::district && g.visits.answer(id) && !g.studio.done()
                       ? "하늘색 표식으로 걸어가세요"
                   : id >= 0 && !g.visits.answer(id) ? "하늘색 표식으로 걸어가세요"
                   : g.contact()                     ? "E / LB    주민과 대화"
                   : g.localWalk()
                       ? (q.reported ? "B    사건 기록     M    서울 지도" : "주황색 표식으로 걸어가세요")
                       : "M / VIEW    동네 탐방    4    강남역",
                   mid, height - 58, 20,
                   nearId >= 0 || source >= 0 || g.canSpeak(id) || g.atTable() || g.atListeningSeat() ||
                           g.atListeningPost() || g.atRecital() || g.nightStop() >= 0 || help
                       ? seaGlass : ivory, .5);
        }
    }
    void griddleView(const Game& g)
    {
        auto& s = g.stall;
        int policy = s.policy(s.id);
        constexpr U brown = 0x261918f7, gold = 0xffbe6bff, cream = 0xffeed2ff, jade = 0x89e6ccff;
        double mid = width * .5;
        box(32, 30, 390, 92, brown, 9);
        box(32, 30, 5, 92, gold);
        text(print("%s   /   %s 호떡", names[s.id], Hotteok::notes[s.id - DistrictStart].filling), 56, 44, 23,
             cream);
        text(print("온기상회    ·    영업 %d / 25     첫판 성공 %d", std::popcount(s.done),
                   std::popcount(s.clean)),
             56, 86, 16, gold);
        if (s.page == Hotteok::Grill || s.page == Hotteok::Break)
        {
            box(width - 394, 30, 360, 92, brown, 9);
            text(s.slow ? "약불    /    절반 속도" : "중불    /    기본 속도", width - 369, 46, 19, gold);
            text(print("TAB / Y   불 조절     다시 구운 수   %d", s.misses), width - 369, 85, 16, cream);
            for (int i = 0; i < 3; i++)
            {
                auto& c = s.cakes[i];
                bool off = c.side == 2, ready = s.ready(i), late = s.burnt(i);
                U accent = late ? 0xff805cff : ready ? jade : gold;
                double x = mid - 496 + i * 334, y = height - 185;
                bool active = s.slot == i;
                if (active)
                    box(x - 3, y - 3, 326, 107, cream, 9);
                box(x, y, 320, 101, brown, 7);
                text(print("%d    %s", i + 1,
                           off      ? "포장 완료"
                           : c.side ? "뒷면"
                                    : "앞면"),
                     x + 19, y + 16, 19, off ? jade : cream);
                text(off     ? "완료"
                     : late  ? "탔어요 · 재시작"
                     : ready ? (c.side ? "꺼내기" : "뒤집기")
                             : "굽는 중",
                     x + 301, y + 16, 18, accent, 1);
                double span = s.target(i) + s.margin(), goal = s.target(i) / span;
                box(x + 21, y + 63, 278, 11, 0x745449ff, 2);
                box(x + 21 + 278 * goal, y + 63, 278 * (1. - goal), 11, 0x358874ff);
                box(x + 21, y + 63, 278 * (off ? 1. : std::min(1., c.heat / span)), 11, off ? jade : accent,
                    2);
                box(x + 20 + 278 * goal, y + 55, 3, 27, cream);
            }
            box(mid - 501, height - 66, 1002, 47, brown, 7);
            text(
                "초록 구간에서  ENTER / A     ·     좌우   선택     ·     1 / 2 / 3   바로 조리     ·     ESC / B   멈춤",
                mid, height - 53, 17, cream, .5);
            if (s.page == Hotteok::Break)
            {
                box(mid - 300, height * .5 - 72, 600, 144, brown, 9);
                text("불을 잠시 껐습니다", mid, height * .5 - 43, 24, cream, .5);
                text("ENTER / A   계속하기     BACKSPACE / X   그만두기", mid, height * .5 + 19, 18, gold,
                     .5);
            }
            return;
        }
        double x = mid - 492, y = height - 232;
        box(x, y, 984, 201, brown, 10);
        box(x + 6, y, 972, 3, gold);
        if (s.page == Hotteok::Offer)
        {
            text(policy ? "온기상회   /   다시 굽기" : "온기상회   /   오늘의 일손", x + 30, y + 19, 23,
                 gold);
            text(print("예약 노하우   +%.2f초     단골 수당   +%d원", s.margin() - 1.8, s.tip()), x + 952,
                 y + 24, 16, jade, 1);
            text("세 장을 한꺼번에 구워요. 초록 구간에서 한 번 뒤집고, 다시 익으면 꺼내세요.", x + 30, y + 66,
                 20, cream);
            text(
                policy
                    ? s.reply(s.id)
                    : "처음 구우면 6,000원과 단골 수당    ·    태우지 않고 세 장을 완성하면 한 번 더 2,000원",
                x + 30, y + 104, 17, muted);
            text("ENTER / A    시작", x + 30, y + 154, 19, jade);
            text(s.slow ? "TAB / Y    약불 켜짐" : "TAB / Y    약불로 천천히", mid, y + 154, 18, cream, .5);
            text("ESC / B    나가기", x + 952, y + 154, 17, muted, 1);
        }
        else if (s.page == Hotteok::Share && !policy)
        {
            text("마지막 세 장, 누구에게 건넬까요?", x + 30, y + 19, 22, cream);
            text("한 번 선택하면 이 동네 수레에 남습니다", x + 950, y + 23, 16, muted, 1);
            for (int i = 0; i < 2; i++)
            {
                double left = x + 27 + i * 474;
                box(left, y + 62, 455, 114, 0x40302aff, 6);
                text(i ? "2 / X    현장 줄에 내놓기" : "1 / A    AI 예약함에 넣기", left + 16, y + 72, 20,
                     i ? gold : jade);
                text(i ? "이름 없이 받지만 기다리기 힘든 분도 있어요."
                       : "교대에 맞춰 받아요. 근무표가 필요해요.",
                     left + 16, y + 111, 17, cream);
                text(i ? "이후 첫 영업 수당 +300원   ·   최대 1,500원"
                       : "이후 조리 여유 +0.18초   ·   최대 0.9초",
                     left + 16, y + 145, 15, muted);
            }
        }
        else
        {
            bool served = s.page == Hotteok::Receipt;
            text(print("%s    /    %s", Encounters::story(s.id).name, policy == 1 ? "AI 예약함" : "현장 줄"),
                 x + 30, y + 22, 21, jade);
            text(served ? (s.earned ? print("정산    +%d원", s.earned) : "연습 완료")
                        : "다시 굽기   /   기존 방식 유지",
                 x + 949, y + 24, 19, gold, 1);
            text(s.reply(s.id), x + 30, y + 78, 21, cream);
            text(served ? "ENTER / A    거리로" : "ENTER / A    건네기", x + 950, y + 151, 18, cream, 1);
            text(served ? "우리 사이    /    호떡 수레에 기록했어요." : "기존 정산은 다시 지급되지 않습니다.",
                 x + 30, y + 151, 17, muted);
        }
    }
    void radioView(const Game& g)
    {
        const auto& a = g.fm;
        const auto& ep = Airwave::shows[a.id];
        const auto who = Request::notes[a.id].from;
        constexpr U deep = 0x0b1c24f6, sea = 0x89e7d1ff, cream = 0xffecd3ff, flame = 0xffa560ff;
        double mid = width * .5;
        if (a.page == Airwave::Floor)
        {
            box(32, 30, 380, 98, deep, 8);
            box(32, 30, 4, 98, flame);
            text(print("새벽주파수   /   %02d   %s", a.id + 1, ep.title), 53, 46, 20, cream);
            text(print("%s     ·     녹음  %d / 8", who, a.total()), 53, 89, 16, sea);
            box(width - 246, 30, 214, 48, deep, 7);
            text("ESC / B    거리로", width - 139, 43, 17, white, .5);
            bool action = a.nearGuest() || (a.nearDesk() && a.briefed);
            box(mid - 324, height - 94, 648, 57, deep, 7);
            text(action         ? a.recorded()    ? "E / A    방송 후 소식 듣기"
                                  : a.nearGuest() ? "E / A    사연 듣기"
                                                  : "E / A    리듬 편집"
                 : a.recorded() ? "내가 만든 곡 재생 중    ·    마이크로 다가가세요"
                 : a.briefed    ? "오른쪽 믹싱 콘솔로 걸어가세요"
                                : "왼쪽 마이크 앞의 손님에게 다가가세요",
                 mid, height - 77, 19, action ? sea : cream, .5);
            return;
        }
        if (a.page == Airwave::Edit)
        {
            double x = mid - 434, y = height - 376;
            box(x, y, 868, 340, deep, 12);
            text(print("새벽주파수    /    %s", ep.title), x + 30, y + 22, 22, cream);
            text(g.mute ? "N    소리 켜기" : "96 BPM   /   8 STEP", x + 835, y + 25, 17, sea, 1);
            constexpr const char* instruments[] = {"큰북", "나무", "종"};
            constexpr U colours[] = {flame, sea, 0xb2b5ffff};
            unsigned needs = Airwave::required(a.id);
            for (int j = 0; j < 8; ++j)
            {
                double l = x + 137 + j * 87;
                bool beat = int(a.age / Airwave::period) % 8 == j;
                text(print("%d", j + 1), l + 39, y + 67, 15, beat ? flame : muted, .5);
                box(l, y + 89, 77, 3, beat ? flame : 0x28424bff);
                for (int i = 0; i < 3; ++i)
                {
                    double top = y + 103 + i * 51;
                    if (!j)
                        text(instruments[i], x + 33, top + 10, 18, colours[i]);
                    unsigned bit = 1u << (8 * i + j);
                    if (i == a.row && j == a.col)
                        box(l - 3, top - 3, 83, 47, white, 6);
                    box(l, top, 77, 41, (a.draft & bit) ? colours[i] : 0x263c47ff, 4);
                    if (needs & bit)
                        box(l + 30, top + 12, 17, 17, a.draft & bit ? deep : flame, 8);
                }
            }
            text(print("주황색 점 세 곳을 켜세요    %d / 3    ·    나머지는 자유롭게",
                       std::popcount(needs & a.draft)),
                 x + 31, y + 266, 16, cream);
            text("방향키    이동     SPACE / X    켜기 · 끄기     ESC / B    일어서기", x + 31, y + 305, 16,
                 muted);
            text(a.ready() ? "ENTER / A    녹음 완료" : "편집 중", x + 834, y + 299, 18,
                 a.ready() ? sea : muted, 1);
            return;
        }
        double x = mid - 515, y = height - 232;
        box(x, y, 1030, 199, deep, 9);
        box(x + 8, y, 1014, 3, flame);
        bool review = a.page == Airwave::Encore, consent = a.page == Airwave::Consent;
        text(who, x + 34, y + 22, 21, sea);
        text(print("%s   /   %s", ep.title,
                   review    ? (a.records[a.id] & Airwave::local ? "현장 청취" : "AI 자막 송출")
                   : consent ? "동의 범위"
                             : "그날 이후"),
             x + 994, y + 24, 18, flame, 1);
        text(review    ? (a.records[a.id] & Airwave::local ? ep.room : ep.caption)
             : consent ? "AI 자막으로 내보내면 검색 기록이 남아요. 여기서만 들으면 못 오는 분들이 있고요."
                       : (g.relay.paper & (1u << a.id) ? ep.privateSlip : ep.linked),
             x + 34, y + 73, 21, white);
        if (consent)
        {
            text("1 / A    AI 자막 송출       2 / X    현장 청취만       ESC / B    다시 편집", x + 34,
                 y + 143, 18, sea);
            text("제작비  9,000원   ·   한 번만 선택", x + 994, y + 145, 16, flame, 1);
        }
        else
        {
            text(review ? "인계 장부에서 반주를 다시 들을 수 있습니다."
                        : "이 사연에 어울리는 반주를 만들어 주세요.",
                 x + 34, y + 143, 17, muted);
            text(review ? "ENTER / A    일어서기" : "ENTER / A    믹싱 콘솔로", x + 994, y + 142, 18, sea, 1);
        }
    }
    void relayLedger(const Game& g)
    {
        auto& r = g.relay;
        auto& a = g.fm;
        constexpr U paper = 0xf4eedfff, ink = 0x1b333aff, secondary = 0x42616aff, sienna = 0xa34420ff,
                    jade = 0x00635aff;
        double x = width * .5 - 535, y = (height - 612) * .5;
        box(x - 6, y - 6, 1082, 624, 0x0b161cee, 8);
        box(x, y, 1070, 612, paper);
        box(x, y, 1070, 86, ink);
        text("골목이음   /   인계 장부", x + 29, y + 17, 25, white);
        text("서울 보행 물류 협동조합    ·    2035", x + 29, y + 53, 15, muted);
        text(print("접수 %d / 8     ·     누적 사례비 %d원", std::popcount(r.done),
                   std::popcount(r.paper) * Relay::fee(true) +
                       std::popcount(r.done & ~r.paper) * Relay::fee(false)),
             x + 1040, y + 32, 19, amber, 1);
        for (int i = 0; i < 8; ++i)
        {
            double top = y + 96 + i * 57;
            auto& note = Request::notes[i];
            bool seen = r.known(i), manual = r.paper & (1u << i);
            U accent = seen ? (manual ? sienna : jade) : secondary;
            if (i == a.id)
                box(x + 10, top, 1050, 55, 0xffe2b3ff);
            text(print("%02d", i + 1), x + 27, top + 17, 17, accent);
            text(note.title, x + 72, top + 6, 18, ink);
            text(note.from, x + 72, top + 31, 14, secondary);
            if (a.records[i])
                text(a.listening == i ? "재생" : (a.records[i] & Airwave::local ? "현장" : "송출"), x + 286,
                     top + 30, 14, jade, 1);
            box(x + 305, top + 12, 89, 31, seen ? accent : 0xd8d7caff, 4);
            text(!seen    ? "미접수"
                 : manual ? "종이표"
                          : "AI 접수",
                 x + 351, top + 18, 15, seen ? white : ink, .5);
            text(seen ? r.reply(i) : note.line, x + 417, top + 17, 16, seen ? ink : secondary);
            box(x + 23, top + 55, 1024, 1, 0xc8c9beff);
        }
        text(!r.known(a.id) ? "위아래로 선택   ·   도보 의뢰를 마치면 새벽주파수에 초대됩니다."
             : a.recorded() ? (a.listening == a.id
                                   ? "위아래로 선택     SPACE / X   방송실     R / LB   반주 끄기"
                                   : "위아래로 선택     SPACE / X   방송실     R / LB   산책하며 반주 듣기")
                            : "위아래로 선택     SPACE / X   새벽주파수 방송실로",
             x + 28, y + 572, 16, ink);
        text("ESC / B    의뢰로 돌아가기", x + 1040, y + 572, 16, ink, 1);
    }
    void relayGuide(const Game& g)
    {
        const auto& r = g.relay;
        auto& note = Request::notes[r.kind];
        double mid = width * .5;
        constexpr U panel = 0x09191df5, mint = 0x95e1ccff, honey = 0xffbd69ff;
        if (r.modal())
        {
            bool result = r.page == Relay::Result;
            double x = mid - 452, y = height - (result ? 173 : 238);
            dialogueShade(y);
            box(x, y + 5, 3, 21, dialogueGold);
            subtitle(result ? note.from : "이음 08    /    골목이음 협동조합", x + 15, y, 22, dialogueGold);
            subtitle(print("%s    /    %d · 8", note.title, std::popcount(r.done)), x + 904, y + 4, 17,
                     dialogueFog, 1.);
            subtitle(result ? r.reply() : r.story().question, x, y + 43, 22);
            if (result)
            {
                box(x, y + 90, 904, 1, 0xdde9ef56);
                text(print("%s    +%d원", r.returning() ? "종이표 회신" : "AI 자동 접수",
                           Relay::fee(r.returning())),
                     x, y + 109, 19, dialogueGold);
                text("SPACE / X    방송실 초대", mid, y + 109, 18, mint, .5);
                text("ENTER / A    마치기", x + 904, y + 109, 18, white, 1);
            }
            else
            {
                for (int i : {0, 1})
                {
                    double l = x + 458 * i;
                    box(l, y + 93, 446, 74, 0x101a24bc);
                    box(l, y + 93, 446, 1, 0xdde9ef56);
                    subtitle(i ? "2 / X    종이표를 직접 돌려주기" : "1 / A    AI에 접수 맡기기",
                             l + 17, y + 102, 19, dialogueGold);
                    text(i ? "의뢰인에게 돌아가면 7,500원" : "기록 전송 후 바로 정산   ·   5,000원", l + 17,
                         y + 135, 16, white);
                }
                text("선택은 한 번만 할 수 있어요.", x, y + 187, 16, dialogueFog);
                text("ESC / B    나중에", x + 904, y + 187, 16, white, 1);
            }
            return;
        }
        if (g.paused)
        {
            box(mid - 279, height * .5 - 59, 558, 118, panel, 9);
            text("골목이음   /   잠시 멈춤", mid, height * .5 - 38, 22, honey, .5);
            text("ESC / START    계속      BACKSPACE / B    의뢰 중단", mid, height * .5 + 8, 17, white, .5);
            return;
        }
        if (g.hide)
            return;
        bool back = r.returning(), ready = g.atRelay();
        Pos delta = r.goal() - g.sim.walker;
        box(34, 32, 365, 143, panel, 9);
        box(34, 32, 4, 143, honey);
        text(print("골목이음    /    %s", r.story().parcel), 55, 50, 21, white);
        directionArrow({70, 108}, delta, g.look, honey);
        text(back ? "종이표를 의뢰인에게" : "이음 08에 전달하기", 103, 95, 18, mint);
        text(print("%.0f m", delta.length()), 376, 95, 18, honey, 1);
        double off = (g.sim.walker - r.origin).length();
        if (off > 55.)
            text(print("의뢰 범위 이탈까지   %.0f m", 80. - off), 56, 141, 16, honey);
        else
            text("시간 제한 없음      BACKSPACE / B   중단", 56, 141, 15, muted);
        auto& c = g.camera;
        V d = at(r.goal(), g.city.world.elevation(r.goal()) + (back ? 2.13 : 1.65)) - c.eye;
        double depth = c.front.dot(d), k = height * .5 * c.scale / std::max(.5, depth);
        if (depth > .5 && std::abs(c.across.dot(d) * k) < mid - 94)
        {
            double x = mid + c.across.dot(d) * k,
                   y = std::clamp(height * .5 - c.up.dot(d) * k, 220., height - 177.);
            box(x - 80, y - 37, 160, 32, panel, 5);
            text(print("%s   %.0f m", back ? "의뢰인" : "이음 08", delta.length()), x, y - 31, 16, honey, .5);
            for (double side : {-1., 1.})
                line({x, y + 10}, {x + side * 8, y + 3}, 3, honey);
        }
        box(mid - 274, height - 83, 548, 48, panel, 8);
        text(ready  ? (back ? "E / LB    종이표 건네기" : "E / LB    수령 방식 정하기")
             : back ? note.from
                    : "주황색 화살표를 따라 보도를 걸어가세요.",
             mid, height - 71, 19, ready ? lime : white, .5);
        radar(g);
    }
    void streetClient(const Game& g)
    {
        if (!g.canPhotograph() || g.welcome.id >= 0 || g.canSpeak(g.nearbyResident()) || g.neighbour() >= 0)
            return;
        const auto& c = g.camera;
        double mid = width * .5;
        // During the first few metres, identify the case contact instead
        // of stacking another marker on top of the ambient client label.
        int id = g.nearbyResident();
        if (id >= DistrictStart && !g.friendWalk.active() && !g.freq.outside())
        {
            auto pos = SeoulCast::FieldContact::mark(id);
            auto dist = (pos - g.sim.walker).length();
            V d = at(pos, g.city.world.elevation(pos) + 2.17) - c.eye;
            double depth = d.dot(c.front);
            if (depth > 1. && dist < 12. && g.inReach(pos, 12.))
            {
                double k = height * .5 * c.scale / depth;
                Pos p{mid + c.across.dot(d) * k, height * .5 - c.up.dot(d) * k};
                if (p.x > 90. && p.x < width - 90. && p.y > 45. && p.y < height - 115.)
                {
                    Pos tip = tags.place(p, false);
                    if (tip.x > 0.)
                    {
                        streetTag(tip, print("%s   ·   %.0f m", Testimony::at(id).name, dist), honeyLight);
                        return;
                    }
                }
            }
        }
        const Sidewalk::Resident* best = nullptr;
        double distance = 26.;
        Pos label{};
        for (const auto& person : g.street.people)
        {
            double gap = (person.point - g.sim.walker).length();
            if (gap >= distance || g.relay.known(Request::identity(person.seed)))
                continue;
            V d = at(person.point, person.h + 2.19) - c.eye;
            double depth = c.front.dot(d);
            if (depth < 1.)
                continue;
            double k = height * .5 * c.scale / depth;
            Pos p = {mid + c.across.dot(d) * k, height * .5 - c.up.dot(d) * k};
            if (!tags.fits(p))
                continue;
            if (!g.inReach(person.point, 26.))
                continue;
            distance = gap;
            label = p;
            best = &person;
        }
        if (best)
            streetTag(tags.place(label, false), print("골목이음    %.0f m", distance), honeyLight);
    }
    void galleryView(const Game& g)
    {
        auto& s = g.show;
        constexpr const char* chapters[] = {"도착", "머무름", "귀가"};
        constexpr U gold = 0xffcf8aff, teal = 0x91e0d4ff, night = 0x111c22f2;
        double mid = width * .5;
        box(34, 30, 325, 83, night);
        box(34, 30, 4, 83, gold);
        text("세 장의 서울", 56, 44, 23, white);
        text(print("물결 전시관     /     전시 %d   ·   소장 %d", s.total(), int(s.files.size())), 56, 82, 16,
             gold);
        if (s.page == Exhibition::Floor)
        {
            int k = s.nearby();
            box(width - 344, 30, 310, 48, night);
            text("WASD / L스틱    이동     ESC / B    거리", width - 189, 45, 16, white, .5);
            const char* hint = s.files.empty() ? "거리에서 F6 / RT로 사진을 찍어 오세요."
                               : s.total() < 3 ? "정면 액자 세 곳에 서로 다른 사진을 걸어 주세요."
                               : !s.policy     ? "입구 오른쪽 데스크의 은채와 개막 준비를 마치세요."
                               : s.policy == 1 ? "개막   /   AI 색채 목록     ·     청자 필름 보유"
                                               : "개막   /   이웃의 목소리     ·     살구 필름 보유";
            box(mid - 350, height - 101, 700, 66, night);
            text(k >= 4
                     ? print("E / A    관람객   ·   %s", Encounters::story(Exhibition::districts[k - 4]).name)
                 : k == 3 ? "E / A    은채와 이야기"
                 : k >= 0 ? print("E / A    0%d   %s    ·    사진 고르기", k + 1, chapters[k])
                          : "세 장의 서울    /    2035",
                 mid, height - 91, 18, teal, .5);
            text(hint, mid, height - 63, 16, white, .5);
            return;
        }
        if (s.page == Exhibition::Pick)
        {
            double x = mid - 480, y = height - 179;
            box(x, y, 960, 151, night);
            box(x, y, 960, 3, gold);
            text(print("0%d    /    %s", s.slot + 1, chapters[s.slot]), x + 28, y + 18, 22, gold);
            text(s.selection ? print("%d  /  %d", s.selection, int(s.files.size())) : "빈 액자", x + 930,
                 y + 20, 18, teal, 1);
            const char* note = s.error         ? "이 사진을 읽지 못했어요. 다른 사진을 골라 주세요."
                               : s.duplicate() ? "다른 액자에 걸린 사진입니다. 그 액자에서 먼저 내려 주세요."
                               : s.files.empty() ? "거리에서 사진을 찍으면 여기에서 고를 수 있어요."
                               : !s.selection    ? "액자에서만 내립니다. 원본 사진은 PC에 남습니다."
                               : s.policy        ? Exhibition::caption(s.policy, s.slot, s.preview.tone)
                                                 : "왼쪽과 오른쪽은 한 장씩, 위아래는 다섯 장씩 이동합니다.";
            text(note, x + 28, y + 61, 18, s.error || s.duplicate() ? gold : white);
            text("방향키 / 십자키    사진 변경", x + 28, y + 111, 16, muted);
            if (!s.error && !s.duplicate())
                text(s.selection ? "ENTER / A    걸기" : "ENTER / A    비우기", mid, y + 107, 20, teal, .5);
            text("ESC / B    취소", x + 930, y + 111, 16, white, 1);
            return;
        }
        double x = mid - 492, y = height - 309;
        box(x, y, 984, 278, night);
        box(x, y, 984, 4, gold);
        if (s.page == Exhibition::Conversation)
        {
            int id = Exhibition::districts[s.speaker];
            text(print("%s    /    %s", Encounters::story(id).name, names[id]), x + 32, y + 22, 23, gold);
            text(s.memory(g.visits.answer(id)), x + 32, y + 77, 19, white);
            text(s.comment(), x + 32, y + 122, 19, white);
            text(s.policy == 1 ? "관람객의 말    /    AI 색채 목록" : "관람객의 말    /    이웃의 기억",
                 x + 32, y + 225, 17, teal);
            text("ENTER / A    전시장으로", x + 949, y + 225, 18, white, 1);
            return;
        }
        text("은채    /    오후사진관", x + 32, y + 22, 23, gold);
        if (s.page == Exhibition::Review)
        {
            bool ai = s.policy == 1;
            text(ai ? "동생이 혼자서도 색을 확인하네요. 그런데 계절로는 찾을 수 없대요."
                    : "동생은 빵집 얘기를 세 번 읽었어요. 정작 사진이 무슨 색인지는 저한테 묻더군요.",
                 x + 32, y + 77, 19, white);
            text(ai ? "청자 필름이 열렸어요. 푸른빛이 도는 차분한 필름이에요."
                    : "살구 필름이 열렸어요. 따뜻한 색에 고운 입자가 남아요.",
                 x + 32, y + 120, 18, teal);
            text("개막 기획비 12,000원 지급 완료    ·    사진은 언제든 바꿀 수 있어요.", x + 32, y + 171, 17,
                 muted);
            text("ENTER / A    전시장으로", x + 949, y + 225, 18, white, 1);
            return;
        }
        text("시력이 약한 동생이 사진을 색으로 찾아요. 그런데 제 사진은 늘 그날 냄새부터 물어요.", x + 32,
             y + 72, 19, white);
        text("AI는 곧바로 색을 분류해요. 이웃은 기억을 들려주지만, 사진과 다른 날일 수도 있죠.", x + 32,
             y + 112, 18, white);
        if (s.total() < 3)
        {
            text(print("아직 액자 %d개가 비었어요. 사진 세 장을 걸고 다시 만나요.", 3 - s.total()), x + 32,
                 y + 175, 19, teal);
            text("ENTER / A    전시장으로", x + 949, y + 226, 18, white, 1);
        }
        else
        {
            for (int i : {0, 1})
            {
                box(x + 32 + i * 472, y + 161, 443, 49, 0x233942ff);
                text(i ? "2 / X    이웃의 기억과 살구 필름" : "1 / A    AI 색채 목록과 청자 필름",
                     x + 52 + i * 472, y + 174, 19, teal);
            }
            text("해설 방식은 한 번만 정합니다.    /    기획비 12,000원", x + 32, y + 230, 16, muted);
            text("ESC / B    나중에", x + 948, y + 230, 16, white, 1);
        }
    }
    void panoramaHud(const Game& g, bool high, bool supported)
    {
        auto& p = g.panorama;
        auto& l = g.lens;
        double mid = width * .5;
        const auto& shot = p.view();
        const int answer = g.visits.answer(shot.resident);
        if (l.guides)
        {
            // Keep the middle clear and the cutout free of text. The
            // shutter reads the resolved scene before any overlay.
            box(38, 32, 278, 85, 0x06101bdc);
            box(38, 32, 4, 85, dialogueGold);
            text(print("서울의 창     /     %02d  /  %02d", p.index + 1, Panorama::count), 60, 45, 16,
                 dialogueGold);
            text(shot.name, 59, 70, 26, white);
            for (int j = 0; j < Panorama::count; ++j)
                box(38 + j * 35., 122, 33, 3, j == p.index ? dialogueGold : 0xe5eaf255);
            const char* films[] = {"자연색", "흑백", "온기", "은염", "청자", "살구"};
            const char* quality = !supported ? "1x" : high ? "4x SSAA" : "FXAA";
            box(width - 402, 32, 364, 75, 0x06101bdc);
            text(print("%d mm    %+.1f EV    %s    %s", StreetLens::focal[l.zoom], l.ev * .5, films[l.film],
                       l.focus ? print("%d m", StreetLens::planes[l.focus]).c_str() : "무한대"),
                 width - 55, 43, 18, white, 1);
            text(print("%s      /      R · RS   %s", quality, p.still ? "시점 이동" : "시점 고정"), width - 55,
                 75, 16, cyan, 1);
            box(mid - 527, height - 185, 1054, 64, 0x07121edf);
            box(mid - 527, height - 185, 4, 64, dialogueGold);
            text(answer ? Encounters::story(shot.resident).name : "서울 시민", mid - 499, height - 166, 19,
                 dialogueGold);
            text(shot.note[answer], mid - 373, height - 165, 18, white);
            box(mid - 527, height - 113, 1054, 85, 0x07121ee8);
            text("Q E / LT RT   장소     위아래   줌     좌우   노출     T / X   필름     F / Y   배경 흐림    "
                 " G / VIEW   전시관",
                 mid, height - 102, 16, dialogueFog, .5);
            text("SPACE / LB    안내 숨기기", mid - 500, height - 63, 17, cyan);
            text("ENTER / A    촬영", mid, height - 68, 21, white, .5);
            text("ESC / B    거리로", mid + 500, height - 63, 17, cyan, 1);
        }
        if (l.notice > 0.)
        {
            box(mid - 194, 43, 388, 43, dark);
            text(l.failed ? "저장 실패    /    저장 공간 확인" : "StreetPhotos    /    사진 저장됨", mid, 54,
                 17, l.failed ? amber : cyan, .5);
        }
        flush();
    }
    void streetLens(const Game& g, bool high, bool supported)
    {
        if (g.panorama.active())
            return panoramaHud(g, high, supported);
        const auto& l = g.lens;
        double mid = width * .5;
        if (l.page == StreetLens::Finder)
        {
            if (l.guides)
            {
                for (int i : {1, 2})
                {
                    box(width * i / 3., 0, 1, height, 0xffffff32);
                    box(0, height * i / 3., width, 1, 0xffffff32);
                }
                constexpr const char* films[] = {"자연색", "흑백", "온기", "은염", "청자", "살구"};
                box(34, 32, 342, 82, 0x07131eef);
                box(34, 32, 5, 82, amber);
                text("빛의 주소    /    SEOUL  2035", 54, 45, 19, white);
                text(print("%s     ·     %02d / 25", l.id < 0 ? "자유 촬영" : names[l.id],
                           std::popcount(l.done)),
                     54, 79, 16, amber);
                box(34, 119, 342, 39, 0x07131eef);
                text("G / VIEW    물결 전시관 입장", 54, 129, 17, cyan);
                box(34, 163, 342, 39, 0x07131eef);
                text("V / LS    서울의 창    ·    전망 촬영", 54, 173, 17, dialogueGold);
                box(width - 416, 32, 382, 53, 0x07131eef);
                text(print("%d mm    %+.1f EV    %s    %s", StreetLens::focal[l.zoom], l.ev * .5,
                           films[l.film],
                           l.focus ? print("%d m", StreetLens::planes[l.focus]).c_str() : "무한대"),
                     width - 56, 47, 19, white, 1);
                box(width - 309, 90, 275, 37, 0x07131eef);
                text(!supported ? "원본 해상도"
                     : high     ? "F7 / RB    4x SSAA"
                                : "F7 / RB    FXAA",
                     width - 56, 99, 16, high ? cyan : muted, 1);
                Pos uv;
                double z;
                bool ready = g.framed(uv, z);
                if (ready)
                {
                    double x = uv.x * width, y = uv.y * height;
                    double r = std::clamp(height * .10 * g.camera.scale / z, 19., 110.);
                    for (int a : {-1, 1})
                        for (int b : {-1, 1})
                        {
                            box(x + a * r, y + b * r, -a * 14, 2, cyan);
                            box(x + a * r, y + b * r, 2, -b * 14, cyan);
                        }
                }
                const char* message = l.id < 0         ? "이 거리에서 마음에 드는 장면을 찍어 보세요."
                                      : l.policy(l.id) ? l.caption(l.id)
                                      : !g.visits.answer(l.id)
                                          ? "주민과 첫 대화를 마치면 기록실 의뢰가 열립니다."
                                      : ready ? "주민과 거리를 함께 담으세요."
                                              : "주민 얼굴을 화면 안에 두고 가까이 가거나 확대하세요.";
                box(mid - 416, height - 181, 832, 43, dark);
                text(message, mid, height - 170, 17, ready ? cyan : white, .5);
                box(mid - 553, height - 127, 1106, 97, 0x07131ef2);
                text(
                    "마우스 / R스틱    시점      위아래    줌      좌우    노출      T / X    필름      F / Y    배경 흐림",
                    mid, height - 111, 18, white, .5);
                text("SPACE / LB    안내 숨기기", mid - 526, height - 68, 16, muted);
                text("ENTER / A    촬영", mid, height - 73, 21, lime, .5);
                text("ESC / B    닫기", mid + 526, height - 68, 16, muted, 1);
            }
            if (l.notice > 0)
            {
                box(mid - 312, 44, 624, 44, dark);
                text(l.failed       ? "저장 실패   /   저장 공간과 쓰기 권한을 확인하세요."
                     : l.obstructed ? "사진 저장됨   /   얼굴 앞을 가린 물체가 있어요."
                                    : "StreetPhotos 폴더에 원본을 저장했습니다.",
                     mid, 55, 17, l.failed ? amber : lime, .5);
            }
        }
        else
        {
            bool credit = l.page == StreetLens::Credit;
            bool ai = l.policy(l.id) == 1;
            double x = mid - 470, y = height - 298;
            box(x, y, 940, 265, 0x07131efa);
            box(x, y, 940, 4, amber);
            text(print("물결 기록실    /    %s    ·    %s", names[l.id], Encounters::story(l.id).name),
                 x + 30, y + 23, 23, white);
            text(print("원본 저장됨    ·    %02d / 25", std::popcount(l.done)), x + 910, y + 27, 17, amber,
                 1);
            text(Album::inscription(l.id, g.visits), x + 30, y + 69, 19, cyan);
            text(credit ? "여기까지 길을 열어 둘까요? 누구든 사진 속 장소를 찾아올 수 있을 텐데."
                        : l.caption(l.id),
                 x + 30, y + 104, 19, white);
            if (credit)
            {
                box(x + 29, y + 150, 431, 52, 0x163442ff);
                box(x + 478, y + 150, 431, 52, 0x163442ff);
                text("1 / A    AI 지도 등록    ·    길 안내와 마중", x + 47, y + 166, 18, lime);
                text("2 / X    위치 제외    ·    은염 필름", x + 497, y + 166, 18, lime);
                text("구마다 한 번 선택   /   기록비 4,000원", x + 30, y + 222, 16, muted);
                text("ESC / B    사진만 보관", x + 909, y + 222, 16, white, 1);
            }
            else
            {
                text(ai ? "보도에 길 안내가 켜졌습니다. 24 m 안에서 손을 흔들어 보세요."
                        : "모든 동네에서 T / X로 은염 필름을 쓸 수 있습니다.",
                     x + 30, y + 163, 19, lime);
                text("+4,000 KRW", x + 30, y + 219, 18, amber);
                text("ENTER / A    카메라로", x + 909, y + 219, 18, white, 1);
            }
        }
        flush();
    }
    void pairLens(const Game& g, double k)
    {
        auto& t = g.together;
        auto& a = t.photos;
        double mid = width * .5, l = mid - 1.5 * k, r = width - l, top = height * .5 - k, b = height - top;
        constexpr U ink = 0x0b1a1ef6, cream = 0xfff4dcff, mint = 0x8ef7ccff;
        box(0, 0, width, top, ink);
        box(0, b, width, top, ink);
        box(0, top, l, 2 * k, 0x071013b0);
        box(r, top, l, 2 * k, 0x071013b0);
        for (double x : {l, r})
            for (double y : {top, b})
            {
                box(x, y, x == l ? 36 : -36, 3, cream);
                box(x, y, 3, y == top ? 36 : -36, cream);
            }
        const char* films[] = {"자연색", "흑백", "온기", "은염"};
        text(print("둘의 한 장    /    %s", Encounters::story(a.district()).name), l, top - 53, 22, cream);
        text(print("<    %s    >", Together::poses[t.pose]), mid, top - 53, 22, mint, .5);
        text(print("T / X    %s      줌 %d", films[a.film], a.zoom + 1), r, top - 50, 18, cream, 1);
        if (t.blocked)
        {
            box(mid - 279, b - 77, 558, 54, ink);
            text("얼굴이 가렸어요. 카메라를 돌려 보세요.", mid, b - 64, 20, amber, .5);
        }
        text("좌우   포즈    ·    위아래   줌", l, b + 13, 18, cream);
        text("A D / LB RB    배경 돌리기", l, b + 43, 16, muted);
        text("ENTER / A    촬영", mid, b + 24, 21, mint, .5);
        text("ESC / B    다시 걷기", r, b + 25, 18, cream, 1);
        flush();
    }
    void pairPrint(const Game& g)
    {
        auto& a = g.together.photos;
        bool review = a.page == Album::Review;
        double mid = width * .5, top = height * .5 - 376;
        constexpr U paper = 0xfff4dbff, ink = 0x142b2aff;
        box(0, 0, width, height, 0x08181aff);
        box(mid - 454, top, 908, 689, paper);
        box(mid - 438, top + 16, 876, 584, white, 0, 6, 1, 1, -1);
        auto id = a.district();
        text(Encounters::story(id).name, mid - 429, top + 616, 23, ink);
        text(review ? a.error              ? "저장하지 못했어요. 저장 폴더와 여유 공간을 확인하세요."
                      : g.together.has(id) ? "저장하면 이 친구와 찍은 이전 사진을 교체합니다."
                                           : "이 사진은 내 PC에만 저장됩니다."
                    : g.together.note(g.visits),
             mid - 326, top + 619, 18, a.error ? 0xb62e22ff : ink);
        text(print("SEOUL    /    2035      +      %02d", a.selected + 1), mid + 431, top + 658, 13, ink, 1);
        text(review ? "ESC / B    다시 찍기" : print("둘의 한 장    /    %02d 장", a.total()), mid - 452,
             top + 715, 19, muted);
        text(review                        ? "ENTER / A    사진 저장"
             : g.bonds.page == Bonds::Book ? "ENTER / A    수첩으로"
                                           : "ENTER / A    다시 걷기",
             mid + 452, top + 715, 19, lime, 1);
        flush();
    }
    void lens(const Game& g, double k)
    {
        auto& a = g.album;
        double l = width * .5 - 1.5 * k, r = width - l, t = height * .5 - k, b = height - t;
        box(0, 0, width, t, dark);
        box(0, b, width, t, dark);
        box(0, t, l, 2 * k, 0x06111bba);
        box(r, t, l, 2 * k, 0x06111bba);
        for (int i : {1, 2})
        {
            box(l + i * k, t, 1, 2 * k, 0xffffff45);
            box(l, t + i * k * 2 / 3, k * 3, 1, 0xffffff45);
        }
        for (double x : {l, r})
            for (double y : {t, b})
            {
                box(x, y, x == l ? 31 : -31, 3, white);
                box(x, y, 3, y == t ? 31 : -31, white);
            }
        const char* films[] = {"자연색", "흑백", "온기"};
        text(print("%s    /    %s", names[a.district()], Encounters::story(a.district()).name), l, t - 54, 22,
             white);
        text(print("T / X    %s     ·     줌 %d", films[a.film], a.zoom + 1), r, t - 51, 19, amber, 1);
        text("방향키    좌우 구도    위아래 줌", l, b + 25, 18);
        text("ENTER / A    촬영", width * .5, b + 23, 21, lime, .5);
        text("ESC / B    사진첩", r, b + 25, 18, muted, 1);
        flush();
    }
    void portrait(int slot, double x, double y, double w)
    {
        double u = (slot % 5 + .002) / 5., v = (slot / 5 + .998) / 6.;
        box(x, y, w, w * 2 / 3, white, 0, 6 + u, v, .996 / 5., -.996 / 6.);
    }
    void book(const Game& g)
    {
        auto& a = g.album;
        int id = a.district();
        auto& person = Encounters::story(id);
        auto& entry = DistrictJournal::entry(id);
        double mid = width * .5, top = height * .5 - 360, x = mid - 557;
        box(0, 0, width, height, 0x09131cff);
        if (a.page == Album::Review)
        {
            text(print("%s    /    %s", names[id], person.name), mid - 420, top, 25);
            text("인화 전 확인", mid + 420, top + 4, 20, amber, 1);
            box(mid - 430, top + 51, 860, 580, 0xfff2dcff);
            portrait(Album::count, mid - 420, top + 61, 840);
            text(a.error                        ? "저장 실패    저장 폴더와 여유 공간을 확인하세요."
                 : a.featured == a.selected     ? "교체하면 이전 사진은 전시에서 내려갑니다"
                 : !a.shots[a.selected].empty() ? "기존 사진 한 장을 교체합니다"
                                                : "내 PC에만 저장합니다",
                 mid, top + 646, 18, amber, .5);
            text("ESC / B    다시 찍기", mid - 420, top + 690, 20, muted);
            text("ENTER / A    사진 저장", mid + 420, top + 690, 20, lime, 1);
            flush();
            return;
        }
        text("스물다섯 얼굴", x, top, 36);
        text(print("%02d / 25", a.total()), x + 474, top + 9, 25, amber, 1);
        text("오후사진관    /    서울 주민 사진첩", x, top + 62, 18, muted);
        for (int i = 0; i < Album::count; ++i)
        {
            double l = x + i % 5 * 97, y = top + 123 + i / 5 * 81;
            bool chosen = i == a.selected;
            if (chosen)
                box(l - 4, y - 4, 95, 66, lime);
            if (a.shots[i].empty())
            {
                bool met = g.visits.answer(i + DistrictStart);
                box(l, y, 87, 58, met ? 0x183942ff : 0x142331ff);
                text(print("%02d", i + 1), l + 43, y + 17, 18, met ? cyan : muted, .5);
            }
            else
                portrait(i, l, y, 87);
            if (i == a.featured)
                disk({l + 78, y + 8}, 6, amber);
        }
        text("방향키    사진 선택      하늘색    대화 완료", x, top + 536, 17, muted);
        text("중구 오후사진관    /    왼쪽 쇼윈도", x, top + 604, 19, amber);
        if (a.page == Album::Book && a.featured >= 0)
            text("G / RB    지도", x + 474, top + 606, 16, cyan, 1);
        if (a.featured >= 0)
        {
            int site = a.featured + DistrictStart;
            text(print("%s    ·    %s", Encounters::story(site).name,
                       a.automatic ? "도시 AI 설명" : "주민이 남긴 말"),
                 x, top + 644, 19);
            text(a.automatic ? DistrictJournal::entry(site).benefit : Album::inscription(site, g.visits), x,
                 top + 684, 17, muted);
        }
        else
            text("사진을 고르고 SPACE / X로 전시하세요.", x, top + 650, 17, muted);
        x = mid - 43;
        text(print("%02d    %s    /    %s", a.selected + 1, names[id], person.name), x, top + 5, 25);
        text(entry.speaker, x + 600, top + 13, 17, cyan, 1);
        bool taken = !a.shots[a.selected].empty();
        box(x - 8, top + 64, 616, 416, taken ? 0xfff2dcff : 0x1b303cff);
        if (taken)
            portrait(a.selected, x, top + 72, 600);
        else
        {
            box(x, top + 72, 600, 400, 0x101f2cff);
            text(entry.title, x + 300, top + 220, 29, white, .5);
            text(g.canPose()           ? "ENTER / A    인물 촬영"
                 : g.visits.answer(id) ? "주민 가까이에서 촬영할 수 있어요"
                                       : "먼저 주민을 만나 대답해 주세요",
                 x + 300, top + 296, 18, cyan, .5);
        }
        if (a.page == Album::Exhibit)
        {
            text("전시할 사진에 어떤 말을 붙일까요?", x, top + 502, 23);
            text(print("1 / A    도시 AI 설명    ·    %s", entry.benefit), x, top + 551, 18, cyan);
            text(print("2 / X    주민의 말    ·    %s", Album::inscription(id, g.visits)), x, top + 593, 18,
                 amber);
            text("AI 설명은 기술의 효과를, 주민의 말은 각자의 경험을 전합니다.", x, top + 640, 16, muted);
            text(a.featured == a.selected ? "BACKSPACE / Y    전시 내리기"
                                          : "선택하면 쇼윈도 한 장을 교체합니다",
                 x, top + 687, 17);
        }
        else
        {
            text(taken                 ? "사진 뒷면에 남긴 말"
                 : g.visits.answer(id) ? entry.line1
                                       : "M / Y    주민의 동네를 지도에서 찾기",
                 x, top + 504, 21);
            text(taken                 ? Album::inscription(id, g.visits)
                 : g.visits.answer(id) ? entry.line2
                                       : "도착 후 하늘색 표식을 따라 걸어가세요.",
                 x, top + 539, 21);
            text(a.award            ? print("사진첩 완성 보상    +%d원", a.award)
                 : !(a.rewards & 1) ? "다섯 동네 기록    +15,000원"
                 : !(a.rewards & 2) ? "스물다섯 동네 기록    +50,000원"
                                    : "서울 25개 구 기록 완료",
                 x, top + 593, 17, amber);
            if (g.canPose())
                text(taken ? "ENTER / A    다시 찍기" : "ENTER / A    촬영", x, top + 641, 18, lime);
            if (taken)
                text("SPACE / X    전시 설정", x + 600, top + 641, 18, lime, 1);
            text("M / Y    이 동네 지도", x, top + 687, 17, cyan);
        }
        text("ESC / B    돌아가기", x + 600, top + 687, 17, muted, 1);
        flush();
    }
    void mirrorView(const Game& g)
    {
        auto& m = g.mirror;
        constexpr U brass = 0xf0bb7aff, paper = 0xf3eadcff, mint = 0x9ce3cbff, ink = 0x101c23ff;
        double x = width * .51, y = height * .5 - 370, l = x + 38, w = width - l - 50, mid = x * .5;
        box(0, 0, width, height, ink);
        // Studio sweep, interpolated across a single quad to avoid banding.
        for (int i : {0, 1, 2, 0, 2, 3})
        {
            bool east = i == 1 || i == 2;
            vertex(east ? x : 0., i >= 2 ? height : 0., i >= 2 ? 0x1d333eff : east ? 0x426069ff : 0x80968bff);
        }
        for (int i = 0; i < 56; i++)
            disk({mid, height * .43}, (x * .49) * (1. - i / 65.), 0x97e1d503, 96);
        for (int i = -5; i <= 5; i++)
        {
            double yy = height * .5 + i * 52;
            for (int side : {-1, 1})
                box(mid + side * (x * .43) - 10, yy, 20, i == 0 ? 2 : 1, 0xeff5dc66);
        }
        if (m.frame == Mirror::Full)
        {
            for (int j = 0; j < 18; ++j)
            {
                double r = 124 - 5 * j;
                for (int k = 0; k < 40; ++k)
                {
                    vertex(mid, height * .814, 0x03101913);
                    for (int z : {k, k + 1})
                    {
                        double a = z * .15707963;
                        vertex(mid + r * std::cos(a), height * .814 + r * .146 * std::sin(a), 0x03101913);
                    }
                }
            }
        }
        box(0, 0, x, 54, 0x152728be);
        text("SEOUL    /    2035", 34, 16, 16, paper);
        text(m.frame == Mirror::Face   ? "얼굴"
             : m.frame == Mirror::Full ? "전신"
                                       : "가방",
             x - 32, 15, 17, paper, 1);
        box(0, height - 54, x, 54, 0x152728be);
        text("Q · E / LB · RB    회전", 34, height - 39, 16, paper);
        text("SPACE / Y    확대 전환", x - 32, height - 39, 16, paper, 1);
        text("공방 거울", l, y + 3, 32, paper);
        text(print("%s    /    무료", Workshop::names[g.workshop.equipped]), l + w, y + 15, 17, mint, 1);
        text("위아래    항목 선택", l, y + 69, 16, muted);
        text("좌우    모양 바꾸기", l + w, y + 69, 16, muted, 1);
        int charm = m.draft[Mirror::Charm];
        bool allowed = g.ownsCharm(charm);
        for (int i = 0; i < Mirror::Count; i++)
        {
            int value = m.draft[i], palette = Mirror::palette(i);
            bool selected = m.field == i;
            U fg = selected ? mint : paper;
            double t = y + 107 + i * 59;
            box(l, t, w, 53, selected ? 0x254749ff : 0x172932ff);
            if (selected)
                box(l, t, 4, 53, mint);
            text(Mirror::labels[i], l + 19, t + 14, 18, selected ? mint : muted);
            if (palette >= 0)
            {
                for (int j = 0; j < Mirror::sizes[i]; ++j)
                {
                    Pos center{l + 141 + j * 23., t + 26};
                    if (j == value)
                        disk(center, 11, fg);
                    disk(center, 9, ink);
                    disk(center, 8, (Mirror::pigments[palette][j] << 8) | 255);
                    if (i == Mirror::Jacket && !j)
                        line(center + Pos{-5, 5}, center + Pos{5, -5}, 1, paper);
                }
            }
            else if (i != Mirror::Charm)
                text(print("%02d / %02d", value + 1, Mirror::sizes[i]), l + 136, t + 16, 15, muted);
            else
                text(allowed ? "착용 가능" : "미리 보기", l + 136, t + 16, 15, allowed ? mint : brass);
            text(Mirror::names[i][value], l + w - 22, t + 14, 18, fg, 1);
        }
        text(!allowed ? "아직 받지 못한 기념품"
             : charm  ? "동네에서 받은 기념품"
                      : "나의 옷장",
             l, y + 542, 17, brass);
        text(allowed ? Mirror::stories[charm] : Mirror::hints[charm], l, y + 578, 17, paper);
        box(l, y + 634, w, 53, allowed ? mint : 0x334047ff);
        text(allowed ? "ENTER / A    이 모습으로 저장" : "장식을 바꿔야 저장할 수 있어요", l + w * .5,
             y + 648, 19, allowed ? ink : paper, .5);
        text("ESC / B    변경 취소", l + w, y + 709, 16, muted, 1);
        flush();
    }
    void fitting(const Game& g)
    {
        if (g.mirror.open)
            return mirrorView(g);
        const auto& w = g.workshop;
        auto& people = g.visits;
        int id = w.cursor, next = w.nextContact(people);
        double mid = width * .255, x = width * .51, y = height * .5 - 369, panel = width - x - 52;
        box(0, 0, width, height, 0x09121dff);
        // A graduated background keeps the model readable even in dark alleys.
        for (int i = 0; i < 84; i++)
        {
            double r = height * (.55 - .0058 * i);
            disk({mid, height * .46}, r, 0x69a6a604, 96);
        }
        for (int i = -3; i <= 3; ++i)
            box(mid - 225, height * .5 + i * 81, 450, 1, 0x90b5c51a);
        for (int side : {-1, 1})
            for (int i = -15; i <= 15; ++i)
                box(mid + side * 222 - (side == 1 && i % 5 == 0 ? 12 : 0), height * .5 + i * 16.2,
                    i % 5 ? 5 : 17, 1, 0xa9c4cb6a);
        for (int i = 0; i < 20; i++)
        {
            double radius = 133 - 5 * i;
            for (int j = 0; j < 36; ++j)
            {
                auto pt = [&](int k) {
                    double angle = k * 6.2831853 / 36;
                    return Pos{mid + radius * std::cos(angle), height * .861 + radius * .166 * std::sin(angle)};
                };
                vertex(mid, height * .861, 0x01061217);
                for (int k : {j, j + 1})
                    vertex(pt(k).x, pt(k).y, 0x01061217);
            }
        }
        badge(48, y + 10);
        text("좌우    둘러보기", mid, height - 60, 18, muted, .5);
        box(x - 30, y, 1, 730, 0x31414fff);
        text("동네 공방", x, y + 4, 34);
        text(print("%lld KRW", (long long)g.dispatch.balance), x + panel, y + 16, 21, lime, 1);
        text(print("서울에서 만난 주민    %02d / 25", people.count()), x, y + 66, 18, cyan);
        text("위아래    옷 선택", x + panel, y + 66, 16, muted, 1);
        constexpr U colors[] = {0x37465fff, 0xe6703dff, 0x61aaadff, 0xe3b974ff};
        for (int i = 0; i < Workshop::Count; ++i)
        {
            double top = y + 115 + i * 67;
            bool chosen = id == i;
            box(x, top, panel, 58, chosen ? 0x224051ff : 0x101e2aff, 4);
            box(x, top, 5, 58, chosen ? lime : 0x1a2d39ff, 4);
            disk({x + 38, top + 29}, 10, colors[i]);
            text(Workshop::names[i], x + 69, top + 15, 21, chosen ? white : muted);
            text(i == w.equipped ? "착용 중"
                 : w.has(i)      ? "보유"
                                 : print("%d KRW", Workshop::cost[i]),
                 x + panel - 22, top + 18, 17, i == w.equipped ? lime : muted, 1);
        }
        const char* benefits[] = {"일상복    /    기본 이동", "경량 배낭    /    달리기 속도 +20%",
                                  "길잡이    /    45 m 안의 의뢰인 안내",
                                  "달리기 속도 +20%    /    의뢰인 안내"};
        text(benefits[id], x, y + 412, 22, amber);
        const char* story = "강남역에서 처음 걸친 재킷과 낡은 가방.";
        if (id == Workshop::Trail)
            story = !people.answer(Workshop::hiker) ? "은평구 산호가 등산 장비를 손보고 있어요."
                    : people.answer(Workshop::hiker) == 1
                        ? "산호가 일행과 내려오며 짐을 줄인 방법을 알려 줬어요."
                        : "산호가 혼자 기다리며 고쳐 놓은 배낭이에요.";
        if (id == Workshop::Guide)
            story = !people.answer(Workshop::porter)       ? "용산구 도윤에게 짐 보관소 이야기를 들어 보세요."
                    : people.answer(Workshop::porter) == 1 ? "도윤이 역의 AI 안내망에 동네 의뢰를 연결했어요."
                                                           : "도윤이 직접 모은 이웃들의 부탁이 표시돼요.";
        if (id == Workshop::Quilt)
            story = next < 0 ? "순영이 천을 모으고 해진이 재킷으로 완성했어요."
                             : "동대문구 순영과 중랑구 해진을 포함해 5명을 만나세요.";
        text(story, x, y + 469, 18);
        if (next >= 0)
            text(print("다음 만남    /    %s    %s", names[next], Encounters::story(next).name), x, y + 517, 18,
                 cyan);
        else if (id == Workshop::Quilt)
            text(print("%s    ·    %s", people.answer(Workshop::cutter) == 2 ? "헌 교복 조각" : "수업용 조각천",
                       people.answer(Workshop::mender) == 2 ? "물려받은 단추" : "새 안감"),
                 x, y + 517, 18, cyan);
        else if (id == Workshop::Guide)
            text("도보 지도에서 TAB / RB로 아직 안 만난 주민을 찾으세요.", x, y + 517, 16, muted);
        bool shortfall = !w.has(id) && g.dispatch.balance < Workshop::cost[id];
        bool disabled = id == w.equipped || (next < 0 && shortfall);
        box(x, y + 583, panel, 59, disabled ? 0x20313eff : w.confirm ? amber : lime, 4);
        text(next >= 0          ? "M / Y    지도에서 만나러 가기"
             : id == w.equipped ? (w.changed ? "착용 완료    ·    저장됨" : "현재 착용 중")
             : shortfall        ? "잔액이 부족합니다"
             : w.has(id)        ? "ENTER / A    갈아입기"
             : w.confirm        ? print("ENTER / A    %d원 결제하고 착용", Workshop::cost[id])
                                : "ENTER / A    제작 비용 확인",
             x + panel * .5, y + 599, 20, disabled ? muted : dark, .5);
        if (!w.confirm)
            text("TAB / X    공방 거울   ·   내 모습 바꾸기", x, y + 686, 17, cyan);
        text(w.confirm ? "ESC / B    취소" : "ESC / B    돌아가기", x + panel, y + 686, 17, muted, 1);
        flush();
    }
    void guide(const Game& g)
    {
        if (!g.workshop.guide() || !g.walkingFree())
            return;
        auto nearby = g.guideList();
        if (!nearby[0])
            return;
        double top = height - 389.;
        scrim(0., height - 439., 392., 241., .86, .71);
        for (auto person : nearby)
        {
            if (!person)
                break;
            auto d = person->point - g.sim.walker;
            auto angle = std::remainder(std::atan2(d.x, d.y) - g.look, 6.283185307);
            const char* direction = std::abs(angle) < .49    ? "앞"
                                    : std::abs(angle) > 2.65 ? "뒤"
                                    : angle < 0              ? "왼쪽"
                                                             : "오른쪽";
            auto& note = Request::notes[Request::identity(person->seed)];
            shadow(note.from, 35, top, 16, ivory);
            shadow(note.title, 35, top + 21, 15, ivory);
            shadow(print("%s  %.0f m", direction, d.length()), 290, top + 10, 16, seaGlass, 1);
            top += 49.;
        }
    }
    static constexpr U inks[] = {0x72dfcfff, 0xffbb59ff, 0xfda7aeff};
    // Miniature postage designs for the bus, repair co-op and sound archive.
    void stamp(int route, double x, double y)
    {
        constexpr U paper = 0xfff5dfff, navy = 0x133041ff;
        box(x, y, 95, 100, paper);
        for (int i = 0; i < 10; i++)
            for (double side : {0., 1.})
            {
                disk({x + i * 10 + 2, y + 100 * side}, 2.2, navy, 8);
                disk({x + 95 * side, y + i * 10 + 5}, 2.2, navy, 8);
            }
        box(x + 6, y + 6, 83, 88, inks[route]);
        if (route == 0)
        {
            disk({x + 61, y + 29}, 15, paper);
            for (int i = 0; i < 4; ++i)
                box(x + 10 + 9 * i, y + 34 - (i % 3) * 8, 8, 32 + (i % 3) * 8, 0x2f8583ff);
            box(x + 16, y + 42, 62, 29, navy);
            for (int i = 0; i < 5; i++)
                box(x + 20 + 11 * i, y + 46, 9, 12, paper);
            for (int i : {28, 65})
                disk({x + i, y + 70}, 6, navy);
        }
        else if (route == 1)
        {
            for (int i = 0; i < 12; i++)
                line(Pos{x + 48, y + 43} + forward(i * .523599) * 19,
                     Pos{x + 48, y + 43} + forward(i * .523599) * 31, 8, navy);
            disk({x + 48, y + 43}, 24, navy);
            disk({x + 48, y + 43}, 14, paper);
            disk({x + 48, y + 43}, 7, inks[route]);
        }
        else
        {
            for (int i = 0; i < 15; ++i)
            {
                int h = 6 + (i * 11) % 25;
                box(x + 11 + i * 5, y + 42 - h, 3, h * 2, navy);
            }
        }
        text(print("SEOUL  0%d", route + 1), x + 47, y + 78, 11, navy, .5);
    }
    void postView(const Game& g)
    {
        auto& p = g.post;
        auto& l = p.letter();
        auto id = p.target();
        auto tone = inks[p.selected];
        const bool done = p.stage() >= Post::settled;
        double mid = width * .5;
        if (p.page != Post::Book)
        {
            bool vote = p.stage() == 2;
            double x = mid - 495, y = height - (vote ? 391 : 284);
            box(x, y, 990, height - y - 32, 0x081721fa, 6);
            box(x + 6, y, 990, 4, tone);
            text(print("새벽우편     /     %s", l.title), x + 35, y + 24, 18, tone);
            text(print("%s   ·   %s", names[id], Encounters::story(id).name), x + 955, y + 20, 23, white, 1);
            text(p.line(g.visits), x + 35, y + 70, 22);
            if (vote)
            {
                for (int i = 0; i < 2; ++i)
                {
                    double left = x + 35 + 466 * i;
                    box(left, y + 124, 453, 99, 0x1d3442ff);
                    text(print("%s    %s", i ? "2 / X" : "1 / A", l.options[i]), left + 18, y + 137, 21, tone);
                    text(l.cost[i], left + 18, y + 183, 16);
                }
                bool trusted = g.supper.shared(l.stops[1]);
                box(x + 35, y + 232, 919, 55, 0x1d3442ff);
                text(trusted ? print("3 / Y    %s", l.options[2]) : "3 / Y    이웃의 제안", x + 53, y + 247, 19,
                     trusted ? lime : muted);
                text(trusted ? l.cost[2]
                             : print("‘두 그릇’에서 %s 초대 후 열립니다.", Encounters::story(l.stops[1]).name),
                     x + 338, y + 249, 16, trusted ? white : muted);
                text("선택하면 답장이 저장됩니다", x + 35, y + 303, 18, muted);
            }
            else
            {
                text(done            ? l.echo[p.choice() - 1]
                     : p.stage() < 2 ? l.subject
                                     : print("내가 전한 결정    /    %s", l.options[p.choice() - 1]),
                     x + 35, y + 117, 20, tone);
                text(done             ? "ENTER / A    수첩으로     +12,000원   ·   우편 가방 핀 획득"
                     : p.stage() == 0 ? "ENTER / A    편지 받기"
                     : p.stage() == 1 ? "ENTER / A    증언 기록하기"
                                      : "ENTER / A    전달 완료하기",
                     x + 35, y + 185, 19, lime);
            }
            text("ESC / B    대화로", x + 955, height - 96, 17, muted, 1);
            return;
        }
        const U paper = 0xf8efdbff, navy = 0x112737ff;
        double x = mid - 559, y = height * .5 - 342;
        box(0, 0, width, height, 0x041019df);
        box(x, y, 1118, 684, 0x0b1d29ff);
        box(x, y, 1118, 5, tone);
        text("새벽우편", x + 31, y + 25, 37);
        text("서울    /    주민 배달 수첩", x + 224, y + 40, 17, muted);
        text("G / VIEW    0번 대기표", x + 526, y + 38, 19, lime);
        text(print("전달 완료     %d / 3", p.total()), x + 1086, y + 33, 21, tone, 1);
        for (int i = 0; i < Post::count; i++)
        {
            auto& item = Post::letters[i];
            double top = y + 100 + i * 150;
            bool active = i == p.selected;
            box(x + 30, top, 375, 137, active ? 0x244052ff : 0x142a39ff);
            if (active)
                box(x + 30, top, 5, 137, inks[i]);
            stamp(i, x + 51, top + 18);
            text(item.group, x + 167, top + 18, 15, inks[i]);
            text(item.title, x + 167, top + 50, 21);
            text(p.progress[i] >= Post::settled ? "전달 완료"
                 : p.progress[i] >= 3           ? "답장 도착"
                 : p.progress[i]                ? "배달 중"
                                                : "새 편지",
                 x + 167, top + 94, 16, active ? white : muted);
        }
        double r = x + 430, t = y + 100;
        box(r, t, 658, 437, paper);
        text(l.title, r + 25, t + 19, 28, navy);
        text(print("SEOUL  /  0%d", p.selected + 1), r + 630, t + 28, 16, navy, 1);
        text(l.subject, r + 25, t + 69, 19, navy);
        for (int i = 0; i < 49; ++i)
            box(r + 24 + 12.5 * i, t + 107, 6, 1, 0x988f7fff);
        // Use the same world-to-map transform as the main map, zoomed around this letter.
        Pos center{};
        for (int site : l.stops)
            center = center + Encounters::spot(site).resident * (1. / 3);
        double extent = 4500.;
        for (int site : l.stops)
        {
            auto d = Encounters::spot(site).resident - center;
            extent = std::max({extent, std::abs(d.x) * 1.21, std::abs(d.y) * 1.21});
        }
        double range = extent * 2;
        center.x = std::clamp(center.x, extent - 20000., 20000. - extent);
        center.y = std::clamp(center.y, extent - 20000., 20000. - extent);
        box(r + 24, t + 128, 284, 284, white, 0, 2.5 + (center.x - extent) / 40000.,
            .5 - (center.y + extent) / 40000., range / 40000., range / 40000.);
        Pos points[3];
        for (int i = 0; i < 3; i++)
        {
            auto d = Encounters::spot(l.stops[i]).resident - center;
            points[i] = {r + 166 + d.x * 284 / range, t + 270 - d.y * 284 / range};
            if (i)
                line(points[i - 1], points[i], 4, tone);
        }
        if (p.stage() >= 3)
            line(points[2], points[0], 3, tone);
        for (int i = 0; i < 3; i++)
        {
            int site = l.stops[i];
            bool here = id == site;
            disk(points[i], 15, navy);
            disk(points[i], 12, here ? tone : paper);
            text(std::to_string(i + 1), points[i].x, points[i].y - 9, 16, navy, .5);
            double a = r + 334, b = t + 134 + 72 * i;
            if (here)
                box(a - 7, b - 5, 309, 63, 0xddd5c1ff);
            text(print("0%d   %s     %s", i + 1, names[site], Encounters::story(site).name), a + 5, b + 1, 19,
                 navy);
            text(i == 0 ? "의뢰인" : i == 1 ? "참고인" : "결정 담당자", a + 5, b + 32, 15, 0x4b5d65ff);
            text(here ? p.task() : p.stage() > i ? "확인" : "방문 전", a + 291, b + 32, 15, navy, 1);
        }
        text(p.choice() ? "나의 결정" : "사례비", r + 339, t + 360, 15, 0x4b5d65ff);
        text(p.choice() ? l.options[p.choice() - 1] : "12,000원   +   우편 가방 핀", r + 339, t + 384, 18,
             navy);
        bool atAddress = g.nearbyResident() == id && g.canSpeak(id);
        text(done ? l.echo[p.choice() - 1]
                  : print("다음   /   %s   %s    ·    %s", names[id], Encounters::story(id).name, p.task()),
             x + 32, y + 561, 19, tone);
        text("방향키    편지 선택", x + 32, y + 627, 17, muted);
        if (p.total())
            text(p.bag ? "SPACE / X    평상복 가방 끄기" : "SPACE / X    평상복 가방 켜기", x + 229, y + 627,
                 17, white);
        text("ESC / B    닫기", x + 596, y + 627, 17, muted);
        box(x + 778, y + 606, 309, 57, tone, 5);
        text(atAddress ? "ENTER / A    말 걸기" : print("ENTER / A    %s 이동", names[id]), x + 934, y + 623, 19,
             navy, .5);
    }
    void greenhouseView(const Game& g)
    {
        auto& p = g.garden;
        int id = p.id, choice = p.policy(id);
        auto& letter = Greenhouse::letters[id - DistrictStart];
        double m = width * .5;
        constexpr U mint = 0x9decb9ff, ink = 0x0b1f20f5;
        box(36, 32, 302, 86, ink, 5);
        box(36, 32, 4, 86, mint);
        text(print("한뼘온실    /    %s", names[id]), 57, 44, 22);
        text(print("옥상 농부 조합    ·    수확 %02d / 25", std::popcount(p.finished)), 57, 83, 16, mint);
        box(width - 234, 32, 198, 47, ink, 4);
        text(p.page == Greenhouse::Aisle ? "ESC / B    거리로" : "ESC / B    돌아가기", width - 135, 44, 17,
             white, .5);
        if (p.page == Greenhouse::Aisle)
        {
            int bed = p.bed();
            box(m - 377, height - 100, 754, 66, ink, 4);
            text(p.atDesk() && p.ready()
                     ? choice ? "E / A    주민의 쪽지 읽기" : "E / A    포장대에서 수확물 나누기"
                 : p.ready() ? "재배대 사이로 걸어가 창가의 포장대를 확인하세요"
                 : bed >= 0  ? print("E / A    %s 앞에서 물길 조절", Greenhouse::crops[bed])
                             : "세 재배대 중 하나에 다가가 물길을 맞추세요",
                 m, height - 80, 20, mint, .5);
            if (p.ready() && !p.atDesk())
                directionArrow({m - 333, height - 67}, p.waypoint() - p.feet, g.look, amber);
            return;
        }
        if (p.page == Greenhouse::Valves)
        {
            double x = m - 453, y = height - 242;
            box(x, y, 906, 209, ink, 5);
            text("물 아홉 칸    /    오른쪽으로 한 칸씩 옮겨 목표량을 맞추세요", x + 26, y + 16, 19);
            for (int i = 0; i < 3; ++i)
            {
                double a = x + 24 + i * 290;
                bool on = p.cursor == i, matched = p.water[i] == p.goal[i];
                box(a, y + 57, 278, 83, on ? 0x27504cff : 0x162f31ff, 3);
                if (on)
                    box(a, y + 57, 278, 3, amber);
                text(p.crops[i], a + 13, y + 70, 18, on ? amber : white);
                text(print("%d   /   목표 %d", p.water[i], p.goal[i]), a + 263, y + 71, 17,
                     matched ? mint : white, 1);
                for (int j = 0; j < 9; ++j)
                    box(a + 14 + 28 * j, y + 108, 23, 14,
                        j < p.water[i] ? (matched ? mint : cyan) : 0x375958ff);
            }
            text("좌우   선택", x + 26, y + 163, 16, muted);
            text(print("ENTER / A    %s  >  %s", p.crops[p.cursor], p.crops[(p.cursor + 1) % 3]), m, y + 160,
                 19, amber, .5);
            text("SPACE / X   되돌리기", x + 880, y + 163, 16, p.history.empty() ? muted : white, 1);
            return;
        }
        double x = m - 461, y = height - 256;
        box(x, y, 922, 222, ink, 5);
        box(x + 4, y, 922, 3, mint);
        text(print("%s    /    %s", Encounters::story(id).name, DistrictJournal::entry(id).speaker), x + 29,
             y + 19, 20, mint);
        text(choice ? choice == 1 ? letter.delivery : letter.shelf : letter.request, x + 29, y + 64, 21);
        if (choice)
        {
            text(choice == 1 ? "AI 배송    ·    정산 6,000원" : "동네 나눔대    ·    정산 4,000원", x + 29,
                 y + 111, 18, amber);
            text("공방 거울    /    옥상 새싹", x + 890, y + 163, 17, mint, 1);
            text("ENTER / A    온실 둘러보기", x + 29, y + 163, 18, white);
        }
        else
        {
            text("AI는 등록한 가구에 맞춰 배달해요. 나눔대는 이름을 묻지 않지만 먼저 온 사람이 가져가요.",
                 x + 29, y + 110, 17, muted);
            text("1 / A    AI 배송    6,000원", x + 29, y + 164, 19, mint);
            text(g.supper.shared(id) ? "2 / X    나눔대    4,000원   ·   식사 완료"
                                     : "2 / X    나눔대    4,000원 + 이웃과 무료 식사",
                 x + 889, y + 164, 19, amber, 1);
            text("결정은 바로 저장됩니다", x + 889, y + 22, 16, muted, 1);
        }
    }
    void roomView(const Game& g)
    {
        auto& r = g.room;
        double m = width * .5;
        U tea = 0xffcf89ff, paper = 0xffefd4ff;
        box(36, 34, 290, 88, dark, 5);
        box(36, 34, 5, 88, tea);
        text("하루방    /    서울  2035", 60, 49, 21, paper);
        text(print("창밖   %s      기념품   %d / 3", Room::skies[g.weather], g.post.total()), 60, 87, 16,
             muted);
        if (r.page == Room::Floor)
        {
            box(width - 233, 34, 197, 48, dark, 5);
            text("ESC / B    거리로", width - 135, 47, 17, white, .5);
            auto target = r.nearby();
            box(m - 358, height - 89, 716, 55, dark, 6);
            text(target == Room::Bed     ? "E / A    침대에서 쉬기"
                 : target == Room::Desk  ? "E / A    새벽우편 기념품 살펴보기"
                 : target == Room::Frame ? "E / A    내 사진 걸기"
                                         : "침대는 왼쪽   ·   기념품은 창가   ·   사진은 오른쪽 벽에 있어요",
                 m, height - 73, 19, tea, .5);
            return;
        }
        double x = m - 488, y = height - 194;
        box(x, y, 976, 169, 0x0c1924f5, 5);
        box(x, y, 976, 3, tea);
        int k = r.cursor;
        if (r.page == Room::Desk)
        {
            auto& l = Post::letters[k];
            int variant = Room::variant(g.post, k);
            text(print("%02d   /   %s      ·      %s", k + 1, Room::gifts[k], l.title), x + 28, y + 21, 21,
                 tea);
            text(variant >= 0 ? print("%s의 쪽지", Encounters::story(l.stops[0]).name) : "빈 자리", x + 943,
                 y + 23, 18, muted, 1);
            if (k == 2 && variant >= 0)
                text(r.playing ? "SPACE / X   음악 끄기" : "SPACE / X   음악 켜기", m + 101, y + 23, 17, lime,
                     .5);
            text(variant >= 0 ? Room::notes[k][variant]
                              : "거리에서 U / B로 새벽우편을 열고 이 편지의 답장을 전해 보세요.",
                 x + 28, y + 68, 20, paper);
        }
        if (r.page == Room::Bed)
        {
            text("일어나면 어떤 서울을 보고 싶어요?", x + 28, y + 21, 21, tea);
            for (int i = 0; i < 4; ++i)
            {
                box(x + 28 + i * 232, y + 61, 219, 44, i == k ? tea : 0x273847ff, 4);
                text(Room::skies[i], x + 136 + i * 232, y + 72, 18, i == k ? dark : white, .5);
            }
        }
        if (r.page == Room::Frame)
        {
            int id = k - 1 + DistrictStart;
            text(k ? print("비공개 액자     /     %s     %s", names[id], Encounters::story(id).name)
                   : "기본 그림     /     인왕산의 달",
                 x + 28, y + 21, 21, tea);
            text(k                 ? Album::inscription(id, g.visits)
                 : g.album.total() ? "기본 그림으로 돌아갑니다. 사진첩의 원본은 남아요."
                                   : "주민에게 대답한 뒤 L / LB로 사진을 찍고 저장해 보세요.",
                 x + 28, y + 68, 20, paper);
        }
        text("좌우    선택", x + 28, y + 126, 17, muted);
        text(r.page == Room::Bed    ? "ENTER / A    쉬기"
             : r.page == Room::Desk ? "ENTER / A    닫기"
                                    : "ENTER / A    걸기",
             m, y + 126, 17, tea, .5);
        text("ESC / B    돌아가기", x + 943, y + 126, 17, white, 1);
    }
    void signalGuide(const Game& g)
    {
        auto& f = g.freq;
        auto d = f.goal() - g.sim.walker;
        double range = d.length(), mid = width * .5;
        bool reached = g.atRobot();
        double pulse = .5 + .5 * std::sin(g.time * 6.);
        radar(g);
        box(32, 32, 306, 97, dark, 5);
        text(print("%s    /    %s", names[f.site], Frequency::tapes[f.site - DistrictStart].title), 52, 46,
             18, amber);
        text("골목의 주파수", 52, 82, 22);
        for (size_t j = 0; j < f.path(f.site).size(); ++j)
            disk({248. + j * 20., 97}, 5, j < f.leg ? cyan : j == f.leg && !f.toStart ? amber : 0x546374ff);
        box(width - 238, 32, 205, 44, dark, 4);
        text("BACKSPACE / B    중단", width - 136, 43, 16, muted, .5);
        if (!reached)
        {
            V v = at(f.goal(), g.city.world.elevation(f.goal()) + (f.last() ? 1.92 : 1.04)) - g.camera.eye;
            double front = g.camera.front.dot(v), k = .5 * height * g.camera.scale / std::max(1., front);
            double x = mid + k * g.camera.across.dot(v), y = .5 * height - k * g.camera.up.dot(v);
            if (front > 0 && x > 50 && x < width - 50 && y > 144 && y < height - 160)
            {
                disk({x, y}, 19 + 9 * pulse, alpha(amber, .2));
                disk({x, y}, 17, dark);
                line({x - 8, y - 3}, {x, y + 5}, 3, amber);
                line({x, y + 5}, {x + 8, y - 3}, 3, amber);
            }
        }
        double y = height - 132;
        box(mid - 205, y, 410, 91, 0x07141efa, 6);
        Pos c{mid - 154, y + 45};
        disk(c, 33, alpha(amber, .29 + .37 * pulse));
        disk(c, 30, 0x0b1d28ff);
        Pos dir{Flow::dot(d, right(g.look)), -Flow::dot(d, forward(g.look))};
        dir = dir * (1. / std::max(.01, range));
        Pos side{dir.y, -dir.x};
        if (reached)
            disk(c, 12, cyan);
        else
        {
            line(c - dir * 15, c + dir * 17, 4, amber);
            for (int sign : {-1, 1})
                line(c + dir * 17, c + dir * 4 + side * (sign * 12), 4, amber);
        }
        text(f.toStart  ? "출발 지점"
             : f.last() ? "기록 로봇   /   모아"
                        : "다음 신호",
             mid - 98, y + 13, 17, cyan);
        text(reached ? "E / LB    녹음 확인" : print("%.1f m", range), mid - 98, y + 40, 25);
        for (int i = 0; i < 12; ++i)
        {
            double h = 4 + (.5 + .5 * std::sin(i * 1.7 - g.time * 8.)) * (12 + 22 / (1. + range * .08));
            box(mid + 107 + i * 6, y + 46 - h * .5, 3, h, amber);
        }
    }
    void frequencyView(const Game& g)
    {
        auto& f = g.freq;
        int id = f.site;
        auto& tape = Frequency::tapes[id - DistrictStart];
        double x = width * .5 - 452, y = height - (f.page == Frequency::Choice ? 243. : 223.);
        dialogueShade(y);
        box(x, y + 5, 3, 21, dialogueGold);
        subtitle(print("골목의 주파수    /    %s    /    %s", names[id], Encounters::story(id).name),
                 x + 15, y, 19, dialogueGold);
        subtitle(print("소리이음 협동조합     %02d / 25", std::popcount(f.done)), x + 904, y + 1, 17,
                 dialogueFog, 1.);
        subtitle(tape.title, x, y + 35, 24);
        if (f.page == Frequency::Brief)
        {
            subtitle("골목에서 녹음하던 모아가 멈췄어요. 신호를 따라가서 녹음 좀 확인해 줄래요?",
                     x, y + 80, 20);
            subtitle("화살표가 가리키는 표식을 차례로 지나세요. 신호가 가까울수록 소리가 빨라집니다.",
                     x, y + 119, 17, dialogueFog);
            text("ENTER / A    걸어서 찾기", x, y + 169, 19, lime);
            text("ESC / B    다음에", x + 904, y + 169, 17, dialogueFog, 1);
        }
        else if (f.page == Frequency::Choice)
        {
            subtitle("ESC / B    돌아가기", x + 904, y + 42, 16, dialogueFog, 1);
            subtitle(tape.recording, x, y + 77, 22);
            subtitle("AI가 이상 징후를 찾으려면 주변 목소리도 보관합니다. 결정은 저장됩니다.",
                     x, y + 118, 17, dialogueFog);
            response(x, y + 165, 445, "1 / A", "조합 AI에 원본 전송");
            response(x + 459, y + 165, 445, "2 / X", "현장에서 녹음 삭제");
        }
        else
        {
            int policy = f.policy(id);
            subtitle(policy == 1 ? tape.sent : tape.erased, x, y + 80, 20);
            subtitle(policy == 1 ? "원본 전송    /    모아 비행 재개" : "현장 삭제    /    모아 운행 정지",
                     x, y + 122, 18, dialogueFog);
            if (f.page == Frequency::Result)
                text("의뢰비    +6,000 원", x + 904, y + 122, 18, dialogueGold, 1);
            text(policy == 1 ? "공방 거울    /    작은 모아" : "공방 거울    /    빈 릴", x + 904, y + 169,
                 17, dialogueGold, 1);
            text(f.page == Frequency::Result ? "ENTER / A    계속 걷기" : "ENTER / A    대화로 돌아가기",
                 x, y + 169, 18, lime);
        }
    }
    void bondView(const Game& g)
    {
        auto& b = g.bonds;
        int id = b.id, choice = b.policy(id);
        auto& story = Bonds::stories[id - DistrictStart];
        auto name = Encounters::story(id).name;
        double mid = width * .5, x = mid - 562, y = height * .5 - 352;
        constexpr U paper = 0xf5eedbff, ink = 0x112124ff, teal = 0x146356ff, mint = 0x89e4caff;
        if (b.page == Bonds::Book)
        {
            box(0, 0, width, height, 0x07191cda);
            box(x, y, 1124, 704, ink);
            box(x + 565, y, 559, 704, paper);
            box(x + 565, y, 7, 704, 0xddcfb4ff);
            text("우리 사이", x + 31, y + 24, 34, paper);
            text(print("약속    %02d / 25", std::popcount(b.finished)), x + 529, y + 38, 18, mint, 1);
            for (int i = 0; i < 25; i++)
            {
                int who = DistrictStart + i;
                auto events = g.memories(who);
                double a = x + 31 + 101 * (i % 5), h = y + 98 + 102 * (i / 5);
                bool selected = who == id, met = events[0];
                U fg = selected ? ink : met ? paper : 0x9eafb2ff;
                box(a, h, 94, 94, selected ? mint : met ? 0x284140ff : 0x1c2d30ff);
                text(names[who], a + 10, h + 10, 15, fg);
                text(Encounters::story(who).name, a + 10, h + 35, 21, fg);
                for (int j = 0; j < int(events.size()); j++)
                    box(a + 7 + 8 * j, h + 75, 6, 5, events[j] ? selected ? ink : mint : 0x60808070);
                if (b.policy(who))
                    disk({a + 79, h + 48}, 6, selected ? teal : amber);
                else if (g.canInvite(who))
                    box(a + 73, h + 46, 12, 3, selected ? teal : mint);
            }
            text("방향키    /    이웃 선택", x + 31, y + 643, 17, muted);
            text("ESC / B    지도로", x + 529, y + 643, 17, muted, 1);
            double a = x + 605;
            auto events = g.memories(id);
            bool ready = g.canInvite(id);
            text(print("%s    /    %s", names[id], DistrictJournal::entry(id).speaker), a, y + 32, 18, teal);
            text(name, a, y + 71, 37, ink);
            text(choice      ? "약속한 사이"
                 : ready     ? "산책 초대장"
                 : events[0] ? "알아 가는 중"
                 : events[7] ? "열차에서 만난 사이"
                             : "첫 만남 전",
                 a, y + 139, 21, teal);
            if (events[4])
                portrait(id - DistrictStart, a + 280, y + 29, 198);
            else
            {
                // District number printed in a circular postmark until a portrait is taken.
                Pos c{a + 413, y + 95};
                disk(c, 63, teal);
                disk(c, 60, paper);
                disk(c, 55, teal);
                disk(c, 53, paper);
                text("SEOUL", c.x, c.y - 37, 14, teal, .5);
                text(print("%02d", id - DistrictStart + 1), c.x, c.y - 17, 33, teal, .5);
                text("2035", c.x, c.y + 22, 12, teal, .5);
            }
            box(a, y + 184, 480, 2, teal);
            const char* labels[] = {"첫 대답", "온실", "식사",   "귀갓길", "사진",
                                    "모아",    "소개", "사잇선", "호떡",   "둘이"};
            static_assert(std::size(labels) == std::tuple_size_v<decltype(events)>);
            for (int j = 0; j < int(events.size()); j++)
            {
                double cx = a + 24 + 48 * j;
                disk({cx, y + 225}, 12, teal);
                if (!events[j])
                    disk({cx, y + 225}, 10, paper);
                else
                {
                    line({cx - 6, y + 225}, {cx - 1, y + 230}, 2, paper);
                    line({cx - 1, y + 230}, {cx + 7, y + 220}, 2, paper);
                }
                text(labels[j], cx, y + 249, 15, ink, .5);
            }
            text("처음 건넨 말", a, y + 306, 16, teal);
            if (g.together.has(id))
                text("L / RB    둘의 한 장 보기", a + 480, y + 302, 18, teal, 1);
            text(events[0]   ? Encounters::story(id).answer[g.visits.answer(id) - 1]
                 : events[7] ? "동네에서 다시 만나 인사해 보세요."
                             : "아직 만나지 않았어요.",
                 a, y + 339, 22, ink);
            box(a, y + 396, 480, 1, 0xc5beabff);
            text(choice  ? choice == 1 ? "이음 AI    /    일정 공유" : "직접 약속    /    비공개"
                 : ready ? "같이 걸어요"
                         : "산책을 열려면",
                 a, y + 425, 18, teal);
            text(choice                    ? choice == 1 ? "약속 장소에서 바로 만날 수 있어요."
                                                         : "동네에 도착하면 손을 흔들어 불러요."
                 : ready                   ? "두 번에 걸쳐 8 m씩 나란히 걸어 보세요."
                 : g.appeal.benefit(id, 3) ? "야간 당번표   /   다른 활동 한 가지를 마치세요."
                                           : "첫 대답과 다른 활동 두 가지를 마치세요.",
                 a, y + 461, 20, ink);
            text(choice       ? "Y    산책 다시 보기"
                 : ready      ? "마지막 약속은 한 번만 정할 수 있어요."
                 : !events[0] ? "하늘색 표식까지 걸어가 E / LB로 인사하세요."
                 : !events[1] ? "새싹 표식에서 E / LB로 온실에 올라가세요."
                              : "주민과 대화 중 O / 십자키 위로 모아를 찾으세요.",
                 a, y + 507, 17, teal);
            box(a, y + 571, 480, 58, ready ? teal : 0xded7c4ff);
            text(choice  ? "ENTER / A    만나러 가기"
                 : ready ? "ENTER / A    둘만의 산책"
                         : "산책 초대 대기 중",
                 a + 240, y + 587, 19, ready ? white : ink, .5);
            text("SPACE / X    동네 입구로", a + 240, y + 652, 18, teal, .5);
            return;
        }
        if (b.page == Bonds::Walk)
        {
            radar(g);
            box(36, 34, 342, 95, ink, 4);
            text(print("둘만의 산책    /    %s", name), 55, 47, 21, mint);
            text(print("%s    ·    %d / 2", names[id], b.leg + 1), 55, 90, 17, paper);
            box(width - 287, 34, 251, 45, ink, 4);
            text(g.paused ? "BACKSPACE    헤어지기" : "BACKSPACE / B    헤어지기", width - 162, 44, 16, paper,
                 .5);
            if (!g.paused && g.sideBySide())
                text("L / RB    함께 찍기", mid, 42, 19, mint, .5);
            box(mid - 319, height - 117, 638, 85, ink, 6);
            text(g.paused                     ? "ESC / START    산책 계속하기"
                 : !g.sideBySide()            ? print("%s 님이 따라오도록 기다려 주세요", name)
                 : b.walked >= Bonds::stretch ? "E / A    멈춰서 이야기하기"
                                              : print("함께 걷기    %.1f / 8 m", b.walked),
                 mid, height - 102, 20, paper, .5);
            box(mid - 270, height - 59, 540, 6, 0x324e50ff);
            box(mid - 270, height - 59, 540 * b.walked / Bonds::stretch, 6, mint);
            return;
        }
        bool question = b.page == Bonds::Question, decision = b.page == Bonds::Choice;
        double l = mid - 461, t = height - 252;
        box(l, t, 922, 222, 0x0b1f20f7, 5);
        box(l + 6, t, 922, 3, mint);
        text(print("%s    /    %s", name, names[id]), l + 31, t + 17, 19, mint);
        text(question              ? "둘만의 산책    01"
             : decision && !choice ? "결정은 바로 저장됩니다"
                                   : "우리 사이    /    약속",
             l + 892, t + 19, 16, muted, 1);
        if (question)
            text(print("내가 건넨 말    /    %s", Encounters::story(id).answer[g.visits.answer(id) - 1]),
                 l + 31, t + 61, 18, muted);
        else
            text(decision      ? story.confidence
                 : choice == 1 ? story.shared
                               : story.privateLine,
                 l + 31, t + 61, 22);
        if (decision && choice)
        {
            text(choice == 1 ? "이음 AI에 일정을 공유했다." : "둘이 직접 만나기로 했다.", l + 31, t + 108, 18,
                 muted);
            text("ENTER / A    약속 돌아보기", l + 31, t + 166, 18, mint);
        }
        else if (decision)
        {
            text("이음 AI가 두 사람의 일정을 읽고 만날 시각을 정할까요?", l + 31, t + 108, 18, muted);
            text("1 / A    일정 공유   ·   바로 만나기", l + 31, t + 164, 19, mint);
            text("2 / X    직접 약속   ·   마중 24 m", l + 890, t + 164, 19, amber, 1);
        }
        else
        {
            if (question)
                text(story.opening[g.visits.answer(id) - 1], l + 31, t + 107, 21, paper);
            else
                text(choice == 1 ? "우리 사이   /   다음 약속부터 만날 장소로 바로 이동해요."
                                 : "우리 사이   /   다음엔 입구에서 손을 흔들면 마중 나와요.",
                     l + 31, t + 107, 18, mint);
            if (!question)
                text("공방 거울    /    매듭 한 쌍", l + 890, t + 166, 17, amber, 1);
            text(question ? "ENTER / A    계속 걷기" : "ENTER / A    인사하고 헤어지기", l + 31, t + 166, 18,
                 mint);
        }
    }
    void companionView(const Game& g)
    {
        auto& trip = g.friendWalk;
        auto& link = trip.link();
        int id = trip.guest, host = trip.host(), choice = trip.policy(id);
        auto guest = Encounters::story(id).name, local = Encounters::story(host).name;
        double mid = width * .5;
        if (g.map)
            return mapView(g);
        if (trip.page == Companion::Walk)
        {
            if (g.paused)
            {
                box(mid - 262, height * .5 - 64, 524, 128, dark, 6);
                text("나란히    /    일시 정지", mid, height * .5 - 40, 23, cyan, .5);
                text("ESC / B    계속 걷기       BACKSPACE    헤어지기", mid, height * .5 + 8, 17, white, .5);
                return;
            }
            if (g.hide)
                return;
            radar(g);
            box(32, 32, 343, 101, dark, 5);
            text(print("나란히    /    %s", guest), 53, 46, 20, amber);
            text(choice ? "M / VIEW    함께 갈 동네 선택"
                        : print("M / VIEW    %s   %s 만나기", names[host], local),
                 53, 91, 17);
            box(width - 278, 32, 238, 48, dark, 4);
            text("BACKSPACE / B    헤어지기", width - 159, 44, 16, muted, .5);
            box(width - 278, 84, 238, 48, dark, 4);
            text(g.sideBySide() ? "L / RB    함께 찍기" : "친구 곁에서 함께 찍기", width - 159, 96, 17,
                 g.sideBySide() ? cyan : muted, .5);
            if (!choice && g.nearbyResident() == host)
            {
                auto d = Encounters::spot(host).resident - g.sim.walker;
                auto gap = d.length();
                bool ready = g.canIntroduce();
                box(mid - 242, height - 108, 484, 64, dark, 5);
                text(ready              ? "E / LB    두 사람 소개하기"
                     : g.canSpeak(host) ? "친구가 올 때까지 잠시 기다려 주세요"
                                        : print("%s    /    %.1f m", local, gap),
                     mid, height - 90, 21, ready ? lime : cyan, .5);
                if (!g.canSpeak(host))
                {
                    Pos a{Flow::dot(d, right(g.look)), -Flow::dot(d, forward(g.look))};
                    a = a * (1. / std::max(.01, gap));
                    Pos c{mid - 194, height - 76}, b{a.y, -a.x};
                    line(c - a * 14, c + a * 14, 3, cyan);
                    for (int i : {-1, 1})
                        line(c + a * 14, c + a * 3 + b * (i * 10), 3, cyan);
                }
            }
            return;
        }
        double x = mid - 466, y = height - 277;
        box(x, y, 932, 248, 0x07151ff8, 7);
        box(x + 7, y, 932, 3, cyan);
        text(print("나란히    /    %s", link.title), x + 31, y + 18, 23, white);
        text(print("이웃 연결    %02d / 25", std::popcount(trip.done)), x + 897, y + 23, 17, muted, 1);
        if (trip.pair())
        {
            for (int i : {0, 1})
            {
                double px = mid + (i ? 1 : -1) * height * .31;
                box(px - 89, 36, 178, 43, dark, 3);
                text(print("%s   /   %s", names[i ? host : id], i ? local : guest), px, 46, 17,
                     i ? cyan : amber, .5);
            }
        }
        if (choice)
        {
            text(choice == 1 ? link.scheduled : link.direct, x + 31, y + 78, 21);
            text(choice == 1 ? print("이음 AI    /    %s 마중 거리 24 m", guest)
                             : "직접 약속    /    모임비 2,000원 포함",
                 x + 31, y + 127, 17, cyan);
            if (trip.pair())
            {
                text(choice == 1 ? "+4,000원" : "+6,000원", x + 894, y + 124, 18, amber, 1);
                text(print("ENTER / A    %s 님과 대화", local), x + 32, y + 191, 18, lime);
                text("ESC / B    헤어지기", x + 894, y + 191, 17, muted, 1);
                return;
            }
        }
        else
        {
            text(guest, x + 32, y + 66, 18, amber);
            text(link.request, x + 119, y + 65, 20);
            if (trip.pair())
            {
                text(local, x + 32, y + 106, 18, cyan);
                text(link.reply, x + 119, y + 105, 20);
                text("이음 AI에 두 사람의 일정과 활동 기록을 맡길까요?    /    결정은 저장됩니다.", x + 32,
                     y + 148, 16, muted);
                for (int i : {0, 1})
                {
                    double left = x + 31 + 443 * i;
                    box(left, y + 184, 423, 44, 0x1a3442ff, 4);
                    text(i ? "2 / X    직접 약속   ·   총 6,000원"
                           : "1 / A    AI 배정   ·   마중 24 m + 4,000원",
                         left + 17, y + 194, 18, i ? amber : cyan);
                }
                return;
            }
            text(print("함께 걸을까요? 지도에서 %s로 가서 %s 님을 만나고 싶어요.", names[host], local),
                 x + 32, y + 120, 19, cyan);
        }
        text("ENTER / A    같이 걷기", x + 32, y + 191, 18, lime);
        text("ESC / B    돌아가기", x + 894, y + 191, 17, muted, 1);
    }
    void railView(const Game& g)
    {
        auto& r = g.rail;
        auto& person = Encounters::story(r.id);
        auto& line = r.story();
        int policy = r.policy(r.id);
        double mid = width * .5;
        constexpr U ink = 0x091e23f6, sea = 0x89eed2ff, ochre = 0xffca80ff;
        box(34, 32, 338, 91, ink, 6);
        disk({82, 78}, 29, sea);
        text(print("%02d", r.id - DistrictStart + 1), 82, 63, 23, ink, .5);
        text(print("사잇선    /    %s행", names[r.id]), 129, 45, 21);
        text(print("출구 기록   %02d / 25", std::popcount(r.done)), 128, 85, 16, sea);
        if (r.page == Rail::Aisle)
        {
            box(width - 252, 32, 218, 45, ink, 5);
            text("ESC / B    승차 취소", width - 144, 43, 17, white, .5);
            if (g.recital.release == Resonance::Relay)
            {
                box(34, 127, 338, 39, ink, 4);
                text("발밑의 서울", 53, 136, 16, sea);
                for (int i = 0; i < 3; ++i)
                    if (g.recital.saved & (1 << i))
                    {
                        double pulse = std::exp(-9. * std::fmod(r.age + 1. - .17 * i, 1.));
                        disk({154. + 17. * i, 146.}, 3. + 4. * pulse, ochre, 16);
                    }
                text(g.recital.tactile ? "TAB / Y   진동 끄기" : "TAB / Y   진동 켜기", 354, 137, 15, white, 1.);
            }
            bool panel = r.heard || policy;
            Pos delta = (panel ? Rail::terminal : Rail::rider) - r.feet;
            bool ready = panel ? r.atPanel() : r.atRider();
            double y = height - 124;
            box(mid - 334, y, 668, 94, ink, 6);
            directionArrow({mid - 293, y + 47}, delta, g.look, sea);
            text(panel ? "객실 앞쪽 단말기" : print("오른쪽 출입문 옆    /    %s", person.name), mid - 251,
                 y + 14, 20, sea);
            text(print("%.1f m", delta.length()), mid + 302, y + 14, 19, white, 1);
            text(ready         ? (panel ? (policy ? "E / A    저장한 출구 확인" : "E / A    출구 선택")
                                        : "E / A    이야기 듣기")
                 : r.atRider() ? "E / A    다시 듣기    ·    단말기로 계속 걸어도 됩니다"
                 : panel       ? "바닥 화살표를 따라 맨 앞 단말기까지 걸어가세요."
                               : "통로를 따라 걸으며 서 있는 승객을 찾아보세요.",
                 mid - 251, y + 52, 18);
            return;
        }
        double x = mid - 466, y = height - 224;
        box(x, y, 932, 194, ink, 5);
        box(x + 5, y, 932, 3, sea);
        if (r.page == Rail::Listen)
        {
            text(print("%s    /    %s", person.name, DistrictJournal::entry(r.id).speaker), x + 31, y + 19,
                 21, sea);
            text((g.visits.answer(r.id) || policy) ? "또 만났네요." : "같이 내리실래요?", x + 899, y + 22, 17,
                 muted, 1);
            text(policy == 1 ? line.express : policy == 2 ? line.square : line.request, x + 31, y + 72, 21);
            text("ENTER / A    대화를 마치고 통로로", x + 31, y + 145, 18, ochre);
        }
        else if (r.page == Rail::Ballot)
        {
            text("사잇선 이용자 조합    /    함께 내릴 출구를 정하세요", x + 31, y + 17, 21, sea);
            text("ESC / B    통로로", x + 900, y + 20, 16, white, 1);
            text("1 / A    AI 맞춤 출구", x + 31, y + 67, 19, sea);
            text("주민 곁으로 바로 갑니다. 목적지와 이동 시각이 남습니다.", x + 275, y + 67, 18);
            text("2 / X    공동 광장", x + 31, y + 106, 19, ochre);
            text("옥상 온실 입구에 내립니다. 기록 없이 더 걸어갑니다.", x + 275, y + 106, 18);
            text("구마다 한 번만 결정합니다. 선택 즉시 저장    ·    참여비 3,000원", x + 31, y + 153, 16,
                 muted);
        }
        else
        {
            text(print("%s    /    %s", names[r.id], policy == 1 ? "AI 맞춤 출구" : "공동 광장"), x + 31,
                 y + 18, 21, sea);
            text(r.first ? "참여비   +3,000원" : "지난 승차 기록", x + 900, y + 22, 17, ochre, 1);
            text(print("%s    “%s”", person.name, policy == 1 ? line.express : line.square), x + 31, y + 71,
                 20);
            text(policy == 1 ? "ENTER / A    주민 곁에서 하차" : "ENTER / A    온실 입구에서 하차", x + 31,
                 y + 143, 18, sea);
        }
    }
    void appealView(const Game& g)
    {
        const auto& a = g.appeal;
        const U paper = 0xf6eedbff, ink = 0x142f38ff, green = 0x176457ff, mint = 0xa1dfcaff,
                clay = 0xad472aff;
        double x = width * .5 - 532, y = height * .5 - 311;
        if (a.page == Appeal::File || a.page == Appeal::Ledger)
        {
            bool book = a.page == Appeal::Ledger;
            box(0, 0, width, height, 0x02101bc8);
            box(x, y, 1064, 622, ink);
            box(x, y, 1064, 5, mint);
            text("0번 대기표", x + 35, y + 26, 35, paper);
            text(book ? "강남역   /   수기 장부" : "서울   /   현장 수첩", x + 258, y + 42, 17, mint);
            text("G-07     /     FRI     /     2035", x + 1028, y + 40, 18, muted, 1);
            box(x + 24, y + 98, 618, 422, paper);
            for (int i = 0; i < 14; i++)
                disk({x + 642, y + 111 + i * 30}, 5, ink);
            if (book)
            {
                text("접수 번호", x + 59, y + 122, 18, green);
                text("하차 시각", x + 238, y + 122, 18, green);
                text("표 모서리", x + 451, y + 122, 18, green);
                for (int i = 0; i < Appeal::rows; i++)
                {
                    auto& r = Appeal::log[i];
                    double t = y + 164 + i * 74;
                    box(x + 44, t, 576, 1, 0xc8c7b6ff);
                    if (i == a.row)
                        box(x + 44, t, 576, 72, mint);
                    text(print("No.   %d", r.ticket), x + 58, t + 19, 25, ink);
                    text(print("02 : %02d", r.minute), x + 238, t + 19, 25, ink);
                    if (r.punched)
                        disk({x + 435, t + 36}, 9, ink);
                    text(r.punched ? "천공" : "온전함", x + 457, t + 21, 21, ink);
                }
                text("청람개발    /    네 건 모두 처리 완료", x + 58, y + 472, 18, clay);
                text("한 사람이 입실하지 못했다", x + 681, y + 119, 23, paper);
                text("수안    /    막차에서 내린 시간", x + 681, y + 194, 17, muted);
                text("새벽 02시 17분", x + 681, y + 226, 24, mint);
                text("광수    /    임시 접수 표시", x + 681, y + 293, 17, muted);
                text("모서리에 뚫린 구멍", x + 681, y + 325, 24, mint);
                text(a.wrong ? "증언과 달라요. 다시 확인하세요." : "두 증언에 모두 맞는 표를 고르세요.",
                     x + 681, y + 435, 18, amber);
            }
            else
            {
                for (int i = 0; i < Appeal::Count; i++)
                {
                    double t = y + 112 + i * 79;
                    bool done = i == Appeal::Sora ? a.started : i == Appeal::Desk ? a.checked : a.knows(i);
                    if (i == a.cursor)
                        box(x + 43, t, 578, 77, mint);
                    disk({x + 75, t + 39}, 13, done ? green : ink);
                    if (!done)
                        disk({x + 75, t + 39}, 9, i == a.cursor ? mint : paper);
                    else
                    {
                        line({x + 68, t + 39}, {x + 73, t + 44}, 2, paper);
                        line({x + 73, t + 44}, {x + 82, t + 33}, 2, paper);
                    }
                    text(Appeal::names[i], x + 105, t + 9, 22, ink);
                    text(Appeal::places[i], x + 105, t + 43, 16, green);
                    text(i == Appeal::Sora && a.checked ? (a.ending ? "결정 완료" : "결정하기")
                                                        : Appeal::tasks[i],
                         x + 594, t + 26, 18, ink, 1);
                }
                text(a.ending    ? "기록 완료"
                     : a.checked ? "43번   /   입실 누락"
                                 : "네 장의 표와 세 벌의 침구",
                     x + 682, y + 128, 24, paper);
                text(a.ending    ? Appeal::decisions[a.ending - 1]
                     : a.checked ? "소라에게 새 접수 방식을 전하세요."
                     : a.ready() ? "쉼터 안쪽에서 장부를 대조하세요."
                     : a.started ? "두 증언은 어느 쪽부터 들어도 됩니다."
                                 : "입구에서 소라에게 말을 걸어 보세요.",
                     x + 682, y + 179, 18, mint);
                box(x + 682, y + 230, 346, 1, 0x416067ff);
                text(a.knows(Appeal::Suan) ? "수안     하차  02:17" : "수안     하차 시각 미확인", x + 682,
                     y + 257, 18, a.knows(Appeal::Suan) ? paper : muted);
                text(a.knows(Appeal::Gwangsu) ? "광수     모서리에 천공" : "광수     접수 표시 미확인",
                     x + 682, y + 302, 18, a.knows(Appeal::Gwangsu) ? paper : muted);
                text(a.knows(Appeal::Maru) ? "마루     야간 당번표 제안" : "마루     선택 증언", x + 682,
                     y + 347, 18, a.knows(Appeal::Maru) ? paper : muted);
                text(a.ending ? "다시 만나 그 뒤의 이야기를 들어 보세요."
                              : "E / LB    대화 후 G / VIEW    조사",
                     x + 682, y + 431, 18, amber);
                text("도보 중 U / B    새벽우편에서 G / VIEW", x + 682, y + 467, 16, muted);
            }
            text("방향키    선택", x + 45, y + 558, 18, paper);
            text(book                                     ? "ENTER / A    대조하기"
                 : !a.started && a.cursor != Appeal::Sora ? "먼저 소라에게 의뢰를 받으세요."
                                                          : "ENTER / A    근처로 이동",
                 x + 267, y + 558, 19, mint);
            text(book ? "ESC / B    대화로" : "ESC / B    거리로", x + 1021, y + 558, 17, muted, 1);
            return;
        }
        bool decide = a.page == Appeal::Verdict, receipt = a.page == Appeal::Receipt;
        x += 34;
        y = height - (decide ? 361. : 187.);
        speaker(x, y, 996, Appeal::names[a.speaker], Appeal::places[a.speaker], "0번 대기표    /    G-07");
        if (decide)
        {
            subtitle(Appeal::question, x, y + 45, 21);
            const char* keys[] = {"1 / A", "2 / X", "3 / Y"};
            for (int i = 0; i < 3; i++)
            {
                double t = y + 109 + i * 63;
                bool locked = i == 2 && !a.knows(Appeal::Maru);
                box(x, t - 8, 996, 1, 0xffffff50);
                text(keys[i], x, t + 7, 19, locked ? muted : mint);
                text(Appeal::decisions[i], x + 90, t + 7, 19, locked ? muted : paper);
                text(locked ? "광장 서쪽에서 마루의 증언을 먼저 기록하세요." : Appeal::costs[i], x + 308, t,
                     16, locked ? amber : white);
                if (!locked)
                    text(Appeal::effect[i], x + 308, t + 25, 15, mint);
            }
            text("결정은 바로 저장됩니다.    /    조사비 10,000원", x, height - 48, 16, amber);
        }
        else
        {
            auto l = a.lines(g.visits);
            subtitle(l.first, x, y + 42, 22);
            subtitle(l.second, x, y + 78, 22, a.ending ? mint : paper);
            box(x, y + 125, 996, 1, 0xffffff50);
            text(receipt      ? print("ENTER / A    거리로     +%d원    /    %s", Appeal::fee,
                                      Appeal::decisions[a.ending - 1])
                 : a.ending   ? "ENTER / A    대화로"
                 : !a.started ? "ENTER / A    의뢰 받기"
                 : a.speaker == Appeal::Sora || a.speaker == Appeal::Desk || a.knows(a.speaker)
                     ? "ENTER / A    수첩 열기"
                     : "ENTER / A    증언 기록",
                 x, height - 48, 18, mint);
        }
        text("ESC / B    대화로", x + 996, height - 47, 17, dialogueFog, 1);
    }
#include "soundings_hud.inl"
#include "recital_hud.inl"
#include "night_hud.inl"
#include "hand_hud.inl"
#include "flight_hud.inl"
    void draw(const Game& g)
    {
        if (g.theatre.open())
        {
            theatreView(g);
            flush();
            return;
        }
        if (g.hands.open())
        {
            clinicView(g);
            flush();
            return;
        }
        if (g.night.open())
        {
            nightView(g);
            flush();
            return;
        }
        if (g.recital.inside())
        {
            recitalView(g);
            flush();
            return;
        }
        if (g.soundings.open())
        {
            listeningView(g);
            flush();
            return;
        }
        if (g.source.open())
        {
            double x = width * .5 - 452, y = height - 186;
            int id = g.source.site;
            auto& voice = Testimony::at(id);
            const auto& lead = leads[Testimony::step(id)];
            speaker(x, y, 904, voice.name, voice.role, print("%s    /    %s", names[id], lead.title));
            subtitle(voice.first, x, y + 42);
            subtitle(g.source.finish(g.dispatch.book), x, y + 78);
            if (Testimony::assigned(g.dispatch))
                text("F / Y    증언 기록", x, height - 47, 18, dialogueGold);
            if (g.followUpAtMapo())
            {
                text("ENTER / A    일곱 초의 바다    ·    그 후", x, height - 47, 18, seaGlass);
                text("ESC / B    거리로", x + 904, height - 47, 17, dialogueFog, 1);
            }
            else
                text("ENTER / A    거리로", x + 904, height - 47, 17, dialogueFog, 1);
            flush();
            return;
        }
        if (g.appeal.open())
        {
            appealView(g);
            flush();
            return;
        }
        if (g.stall.open())
        {
            griddleView(g);
            flush();
            return;
        }
        if (g.fm.inside())
        {
            radioView(g);
            flush();
            return;
        }
        if (g.relay.active())
        {
            relayGuide(g);
            flush();
            return;
        }
        if (g.show.inside())
        {
            galleryView(g);
            flush();
            return;
        }
        if (g.rail.inside())
        {
            railView(g);
            flush();
            return;
        }
        if (g.cat.open())
        {
            catView(g);
            flush();
            return;
        }
        if (g.bonds.page != Bonds::Closed)
        {
            bondView(g);
            flush();
            return;
        }
        if (g.friendWalk.active())
        {
            companionView(g);
            flush();
            return;
        }
        if (g.freq.page != Frequency::Closed)
        {
            if (g.freq.page != Frequency::Field)
                frequencyView(g);
            else if (g.paused)
            {
                box(width * .5 - 275, height * .5 - 69, 550, 138, dark, 5);
                text("골목의 주파수    /    일시 정지", width * .5, height * .5 - 42, 23, amber, .5);
                text("ESC / B    계속 걷기       BACKSPACE    수색 중단", width * .5, height * .5 + 10, 18,
                     white, .5);
            }
            else if (!g.hide)
                signalGuide(g);
            flush();
            return;
        }
        if (g.garden.inside())
        {
            greenhouseView(g);
            flush();
            return;
        }
        if (g.room.inside())
        {
            roomView(g);
            flush();
            return;
        }
        if (g.post.page != Post::Closed)
        {
            postView(g);
            flush();
            return;
        }
        if (g.home.open())
        {
            walkingTogether(g);
            flush();
            return;
        }
        if (g.supper.open())
        {
            supperView(g);
            flush();
            return;
        }
        if (!g.gig.open() && (g.visits.open() || g.studioConversation()))
        {
            int id = g.visits.open() ? g.visits.speaker : Studio::district;
            if (g.canSurvey())
            {
                if (g.canInvite(id))
                {
                    box(width - 298, 197, 264, 82, dark, 4);
                    text(g.bonds.policy(id) ? "우리 사이    /    다시 만나기" : "둘만의 산책 초대장",
                         width - 277, 208, 18, lime);
                    text("도보 지도에서 K / LT", width - 277, 244, 17);
                }
                box(32, 197, 265, 82, dark, 4);
                box(32, 289, 265, 82, dark, 4);
                text("나란히", 51, 300, 20, cyan);
                text(g.friendWalk.policy(id) ? "Y / 십자키 아래   다시 걷기" : "Y / 십자키 아래   동행 초대",
                     51, 336, 17);
                text("골목의 주파수", 51, 208, 20, amber);
                text(g.freq.policy(id) ? "O / 십자키 위   후일담" : "O / 십자키 위   부탁 듣기", 51, 244, 17);
            }
            int route = g.post.routeFor(id);
            if (route >= 0 && g.visits.answer(id))
            {
                double x = width * .5 - 456;
                box(x, 121, 912, 49, dark, 4);
                text(print("새벽우편    /    %s", Post::letters[route].title), x + 23, 134, 18, inks[route]);
                text("U / X   편지 이야기", x + 883, 134, 18, lime, 1);
            }
            else if (auto note = g.post.followUp(id))
            {
                double x = width * .5 - 456;
                box(x, 121, 912, 49, dark, 4);
                text("새벽우편", x + 23, 134, 18, amber);
                text(note, x + 139, 134, 17);
            }
            if (g.supper.shared(id))
            {
                double x = width * .5 - 456;
                box(x, 30, 912, 79, dark, 5);
                int mode = g.home.policy(id);
                text(mode ? (mode == 1 ? "귀갓길 동행    /    맞춤등" : "귀갓길 동행    /    상시등")
                          : "두 그릇    /    그날 저녁",
                     x + 23, 40, 16, amber);
                if (!mode)
                    text("TAB / RB    귀갓길 동행", x + 884, 40, 16, lime, 1);
                text(mode ? g.home.outcome(id) : g.supper.later(id), x + 23, 69, 19, white);
            }
        }
        if (g.studio.open())
        {
            if (g.studio.page == Studio::Align)
                lightTable(g);
            else
                exhibition(g);
            flush();
            return;
        }
        if (g.visits.open())
        {
            if (g.gig.open())
                concert(g);
            else
                interview(g);
            flush();
            return;
        }
        if (g.shelter.open())
        {
            conversation(g);
            flush();
            return;
        }
        if (g.request.phase == Request::Offer)
        {
            auto& r = g.request;
            auto& task = g.relay;
            if (task.ledger)
            {
                relayLedger(g);
                flush();
                return;
            }
            double x = width * .5 - 452, y = height - 236;
            dialogueShade(y);
            box(x, y + 5, 3, 21, dialogueGold);
            subtitle(r.note().from, x + 15, y, 22, dialogueGold);
            subtitle(print("%s    /    골목이음   %d · 8", r.note().title, std::popcount(task.done)),
                     x + 904, y + 4, 17, dialogueFog, 1.);
            subtitle(r.note().line, x, y + 42);
            subtitle(task.known(r.kind) ? task.reply()
                     : task.length      ? "걸어서 이음 08에 맡기면 기록을 보낼지 직접 정할 수 있어요."
                                        : "이 자리에서는 걸어서 갈 수 있는 접수처가 없어요.",
                     x, y + 80, 17, dialogueFog);
            auto option = [&](double l, std::string_view label, std::string_view details, U tint) {
                box(l, y + 124, 375, 76, 0x101a24bc);
                box(l, y + 124, 375, 1, 0xdde9ef56);
                subtitle(label, l + 16, y + 134, 19, tint);
                text(details, l + 16, y + 167, 16, white);
            };
            if (task.length)
                option(x, "SPACE / X    도보 접수",
                       print("%.0f m   ·   시간 제한 없음   ·   5,000~7,500원", task.length), lime);
            if (r.preview.live())
                option(x + 389, print("ENTER / A    차량   ·   %s", names[r.site]),
                       print("%s    %.0f초    %d원", kilometres(r.preview.left).c_str(), r.budget, r.pay),
                       dialogueFog);
            text("TAB / Y  장부", x + 904, y + 136, 17, dialogueGold, 1);
            text("ESC / B  거절", x + 904, y + 172, 17, white, 1);
            flush();
            return;
        }
        if (g.board)
        {
            dossier(g);
            flush();
            return;
        }
        if (g.map)
        {
            mapView(g);
            flush();
            return;
        }
        if (g.paused)
        {
            controls(g);
            flush();
            return;
        }
        if (g.hide)
            return;
        if (g.flash > .02)
        {
            for (int i = 0; i < 35; i++)
            {
                U tint = alpha(0xff4c1cff, g.flash * .62 * (1. - i / 35.));
                box(0, i, width, 1, tint);
                box(0, height - i - 1, width, 1, tint);
            }
        }
        auto& s = g.sim;
        auto p = g.positionNow();
        int closest = g.site;
        for (int i = 0; i < SiteCount; i++)
            if ((p - place(i)).length() < (p - place(closest)).length())
                closest = i;
        if (int id = g.nearbyResident(); id >= 0)
            closest = id;
        const char* skies[] = {"맑음", "노을", "비", "심야"};
        const bool strolling = g.walkingFree() && !g.home.active();
        if (strolling)
            streetStatus(g, closest, skies[g.weather]);
        else
        {
            box(31, 32, 249, 78, 0x09131de5, 10);
            badge(55, 45);
            text(tileOf(s.car) == Neon::key ? "강남 상공" : names[closest], 51, 78, 19);
            text(skies[g.weather], 247, 79, 17, muted, 1);
        }
        if (g.journal.notice > 0)
        {
            int site = g.journal.latest;
            const auto& entry = DistrictJournal::entry(site);
            double center = width * .5;
            box(center - 290, 133, 580, 127, 0x091521f4, 10);
            text(print("%s    /    %s    ·    %02d/25", names[site], entry.speaker, g.journal.total()),
                 center - 258, 151, 18, cyan);
            text(g.journal.total() == 25 ? "+28,000 KRW" : "+3,000 KRW", center + 258, 151, 18, amber, 1);
            text(entry.line1, center, 189, 20, white, .5);
            text(entry.line2, center, 219, 20, white, .5);
        }
        else if (g.arrived > 0)
            shadow("목적지 도착", width * .5, 150, 25, cyan, .5);
        if (g.dispatch.directions.live())
            navigate(g);
        else if (g.dispatch.active || g.dispatch.delivered)
            delivery(g);
        else if (g.race.active || g.race.finished)
            sprint(g);
        else if (s.driving || g.flying)
        {
            box(width - 594, 32, 553, 40, dark, 6);
            text("B", width - 574, 40, 20, lime);
            text("사건 기록", width - 548, 42, 17);
            text("G", width - 438, 40, 20, lime);
            text("차고", width - 410, 42, 17);
            text("K", width - 342, 40, 20, amber);
            text("배달", width - 313, 42, 17);
            text("J", width - 238, 40, 20, lime);
            text("스프린트", width - 213, 42, 17);
            text("M", width - 122, 40, 20, lime);
            text("지도", width - 93, 42, 17);
            if (s.driving && !g.flying)
            {
                box(width - 339, 80, 298, 39, 0x100f24ed, 7);
                text("F5", width - 320, 89, 19, cyan);
                text("서울 2035   /   SKYLINE", width - 270, 90, 17, white);
            }
        }
        double mid = width * .5;
        auto& request = g.request;
        if (request.notice > 0)
        {
            bool success = request.phase == Request::Complete;
            box(mid - 310, 110, 620, 100, dark, 8);
            text(success ? print("의뢰 완료    +%d KRW", request.pay) : "제한 시간 초과", mid, 124, 22,
                 success ? lime : amber, .5);
            text(success ? request.note().reply : "시간이 지나서 접수가 끝났어요.", mid, 167, 19, white, .5);
        }
        if (!s.driving && !g.flying)
        {
            if (g.nearbyResident() < 0)
                streetClient(g);
            foot(g);
            if (strolling)
                guide(g);
        }
        if (g.time < 10 && !g.dispatch.active && !g.dispatch.directions.live() && !request.active() &&
            !g.race.active && !g.race.finished && !g.flying && s.driving)
        {
            box(width * .5 - 217, height - 70, 434, 37, 0x08131ee2, 7);
            text("WASD   운전     SHIFT   부스트     ESC   메뉴", width * .5, height - 61, 18, white, .5);
        }
        if (g.echo.notice > 0)
        {
            box(width * .5 - 179, height - 153, 358, 44, dark, 6);
            text("B   /   TAB     서진의 답장이 도착했습니다", width * .5, height - 141, 17, cyan, .5);
        }
        auto firstDot = vertices.size();
        radar(g);
        if (strolling)
        {
            for (size_t i = firstDot; i < vertices.size(); ++i)
            {
                auto& v = vertices[i];
                v.x = 116.f + (v.x - 139.f) * .84f;
                v.y = float(height - 119.) + (v.y - float(height - 141.)) * .84f;
            }
        }
        if (s.driving && !g.flying)
        {
            double x = width - 258, y = height - 165;
            shadow(print("%03d", int(std::round(std::abs(s.velocity) * 3.6))), x, y, 80, white, 0, .14);
            shadow(s.velocity < -.1 ? "R" : print("%d", std::min(6, int(1 + std::abs(s.velocity) * .106))),
                   x + 195, y + 13, 26, lime, 0, .11);
            shadow("KM/H", x + 169, y + 49, 18);
            for (int i = 0; i < 22; i++)
                box(x + i * 10 - 2, y + 92, 8, 9, i < 22 * s.energy ? (s.boosting ? amber : lime) : 0x151d2aba,
                    3);
            box(x - 7, y + 108, 224, 24, 0x071321ad, 4);
            shadow("BOOST", x - 4, y + 112, 15, white);
            shadow(print("%d%%", int(s.energy * 100)), x + 215, y + 112, 15, lime, 1);
        }
        else if (strolling)
        {
            bool parked = (s.walker - s.car).length() < 4.6;
            shadow(parked ? "F / Y    차량 탑승" : print("%lld  KRW", (long long)g.dispatch.balance),
                   width - 37, height - 57, 19, parked ? seaGlass : ivory, 1);
        }
        else
        {
            box(width - 254, height - 89, 208, 45, dark, 6);
            text(g.flying                            ? print("비행    %.0f m", g.altitude)
                 : (s.walker - s.car).length() < 4.6 ? "F    차량 탑승"
                                                     : print("%lld KRW", (long long)g.dispatch.balance),
                 width - 149, height - 78, 20, lime, .5);
        }
        flush();
    }
};
