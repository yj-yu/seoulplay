#pragma once
#include "streetlens.h"

// The city's shared cameras are another lens on the player's own world.
// Keep the negative on the PC and leave the photographer where they stood.
struct Panorama
{
    struct Stop
    {
        const char* name;
        int resident;
        // A note at the viewpoint. After the interview the resident
        // signs the print with a response to the player's actual choice.
        const char* note[3];
        double east, south;
        struct Mark
        {
            double angle, radius, height, target, pan;
        } from, to;
    };
    static constexpr Stop route[] = {
        {"남산 서울타워",
         19,
         {"전파가 끊긴 날에도 저 불은 보였어요.",
          "면접 끝나고 엄마한테 다시 전화했어요. 여보세요, 하자마자 웃더라고요.",
          "발음 점수는 그대로예요. 그래도 오늘은 제 목소리로 안부를 남겼어요."},
         899.98,
         1697.52,
         {3.42, 407., 397., 361., -.222},
         {3.908, 387., 448., 360., -.136}},
        {"광화문",
         15,
         {"저 기둥에 누가 두 글자를 새겼대요. 아래에서만 보인대요.",
          "옛 색을 찾은 날, 지운 두 글자를 제 작업복 안에 적었어요.",
          "새 낙서 옆에 종이를 뒀어요. 요즘은 그 위에 이름을 적고들 가요."},
         -104.33,
         -1046.07,
         {-.36, 41., 38.94, 44.2, .065},
         {.34, 37., 39.54, 45.35, -.054}},
        {"남대문",
         16,
         {"사진 속 두 사람은 이 문 앞에서 처음 만났대요.",
          "엄마 사진을 들고 왔어요. 동생이 그 사진이랑 똑같이 웃었어요.",
          "엄마 얼굴은 흐려도 문 앞에 선 두 사람의 그림자는 선명해요."},
         -238.24,
         723.39,
         {-.43, 41., 48.7, 55.2, .071},
         {.063, 34., 49.2, 56.3, -.032}},
        {"옛 서울역",
         14,
         {"여행 가방에 매달린 이름표만 읽던 역이었어요.",
          "가방이 무거운 손님이 또 왔어요. 돌아갈 땐 제 가게가 지도에서 사라진대요.",
          "오늘은 누가 제 화살표 밑에 계단이 몇 개인지도 적어 놨어요."},
         -584.04,
         1178.2,
         {1.335, 86., 40.1, 42.5, .027},
         {1.665, 74., 40.6, 42.6, -.031}},
        {"여의도",
         13,
         {"주가가 오를 때도 내릴 때도 저 불은 밤새 켜져 있어요.",
          "경보는 맞았어요. 친구는 아직도 내가 뭘 더 알고 있었냐고 물어요.",
          "그날 밥 먹은 친구가 매주 전화를 해요. 이번 주는 주식 얘길 안 했어요."},
         -4357.,
         4527.,
         {3.41, 836., 153., 189., -.07},
         {3.77, 653., 119., 221., .09}},
        {"흥인지문",
         21,
         {"성벽이 한 번 더 돌아가는 자리에 천 시장이 있어요.",
          "주머니를 만든 아이가 이 문을 그려 왔어요. 안감에 달아 달래요.",
          "이불에 남은 교복 이름표를 떼려다 그냥 뒀어요. 열 명이 같이 만든 셈이죠."},
         2791.74,
         -516.25,
         {1.29, 53., 41., 36.6, .051},
         {1.98, 43., 38.6, 37.2, -.043}},
        {"삼성동",
         10,
         {"길을 묻던 자리에 이제 무인 부스 하나가 남았어요.",
          "호출기는 여전히 일해요. 전 그 옆에 작은 동네 지도를 그려요.",
          "새 의자를 옮겨 봤어요. 야간 근무자도 여기 앉으면 저 위까지 보여요."},
         7244.,
         6157.9,
         {1.36, 529., 146., 143., -.155},
         {1.993, 388., 117., 154., .068}},
        {"잠실",
         12,
         {"호수에 비친 탑까지 한 장에 담는 자리가 있대요.",
          "사람들이 몰린 날 찍은 사진이에요. 제일 잘 나온 건 우연히 찍힌 뒷모습이었어요.",
          "아무도 없는 사진을 보냈더니 다들 언제 다시 모이냐고 해요."},
         10985.6,
         5991.3,
         {.42, 764., 454., 280., -.166},
         {.771, 666., 472., 313., .097}},
        {"잠실 · 유리 돛",
         9,
         {"저 많은 창문 중에 밤새 불이 꺼지지 않는 방을 알아요.",
          "센서가 제 불을 꺼 준 밤에도 저기 야근하는 친구한테는 문자가 갔대요.",
          "옆방 형이 저 유리 닦는 일을 해요. 우리가 걷는 길이 실처럼 보인대요."},
         10985.55,
         5991.30,
         {2.61, 107., 118., 179., .17},
         {1.73, 102., 238., 304., -.113}},
        {"잠실 · 빛의 회랑",
         11,
         {"저 불 아래서 증인이랑 만나기로 했어요. 녹취에는 없는 얘기가 있대요.",
          "그분이 시계를 보더니 47초를 재 봤어요. 둘이 저 끝까지 걸어갔어요.",
          "기록에서 뺀 47초 동안, 그분은 여기서 딸한테 전화를 걸었대요."},
         10985.55,
         5991.30,
         {.058, 32., 18.93, 20.38, -.045},
         {-.181, 9.7, 19.18, 22.47, .087}},
        {"한남대교 · 세 개의 활",
         20,
         {"첫차 타면 저 아치가 세 번 지나가요. 세 번째엔 꼭 잠이 깨요.",
          "딸이 저 다리에서 제 차를 찾았대요. 뉴스에 또 나오냐고 묻더라고요.",
          "운행 기록은 냈어요. 딸이랑 아침 먹을 수 있게 해 준 길도 저 길인데."},
         3102.66,
         4383.77,
         {.099, 292., 45., 38., .067},
         {.356, 141., 94., 36., -.053}}};

    static constexpr int count = int(std::size(route));
    int index = -1;
    double phase = 0.;
    bool still = false;
    StreetLens local;
    bool active() const { return index >= 0; }
    const Stop& view() const { return route[index]; }
    bool streetLevel() const { return active() && std::max(view().from.radius, view().to.radius) < 100.; }

    struct Frame
    {
        Pos eye;
        double altitude, yaw, pitch;
    };
    Frame frame() const
    {
        const auto& p = view();
        double t = .5 + .5 * std::sin(phase);
        auto mix = [t](double a, double b) { return std::lerp(a, b, t); };
        double angle = mix(p.from.angle, p.to.angle);
        double radius = mix(p.from.radius, p.to.radius);
        double h = mix(p.from.height, p.to.height);
        double aim = mix(p.from.target, p.to.target);
        double pan = mix(p.from.pan, p.to.pan);
        return {{p.east + radius * std::sin(angle), -p.south - radius * std::cos(angle)},
                h,
                pan - angle,
                std::atan2(h - aim, radius)};
    }

    void select(StreetLens& lens, int delta)
    {
        if (!active())
        {
            local = lens;
            index = 0;
            still = false;
            lens.id = -1;
        }
        index = (index + delta % count + count) % count;
        phase = -.41;
        lens.yaw = lens.pitch = lens.notice = 0.;
        lens.zoom = 1;
        lens.focus = 0;
        lens.failed = lens.obstructed = false;
    }
    void advance(double dt)
    {
        if (!still)
            phase = std::fmod(phase + dt * .235, 6.283185307179586);
    }
    void leave(StreetLens& lens)
    {
        if (!active())
            return;
        lens = local;
        lens.notice = 0.;
        index = -1;
    }
};
