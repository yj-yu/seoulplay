#pragma once
#include "welcome.h"
#include <bit>

// A public griddle sits to one side of each district's pedestrian approach.
// These three approaches have their wide pavement on the opposite side.
struct Hotteok
{
    static Pos front(int site)
    {
        auto d = Welcome::axis(site);
        return Pos{-d.y, d.x} * ((site == 10 || site == 15 || site == 17) ? -1. : 1.);
    }
    static Pos point(int site)
    {
        return Encounters::spot(site).arrival - Welcome::axis(site) * 4. - front(site) * 2.;
    }
    static bool contains(int site, Pos p)
    {
        auto d = p - point(site);
        return std::abs(Flow::dot(d, front(site))) < .68 &&
               std::abs(Flow::dot(d, Welcome::axis(site))) < 1.21;
    }
    struct Note
    {
        const char *filling, *reserved, *window;
    };
    static constexpr Note notes[] = {
        {"검은깨", "공부 끝날 때 딱 맞춰 왔어요. 방 번호가 봉투에 찍혔네요.",
         "옆방 형이 줄을 맡아 줬어요. 오늘은 둘이 반씩 먹었죠."},
        {"밤꿀", "교대 전에 받아요. 쉬는 시각이 바뀌면 제 몫은 취소돼요.",
         "빈 부스에 세 분이 모였어요. 그동안 호출은 제가 받았고요."},
        {"조청", "재판이 길어져도 제 건 남아요. 출석한 날만 주더라고요.",
         "증인석에 앉았던 분과 처음 말을 섞었어요. 이름은 안 물었죠."},
        {"잣", "예약한 사진 모임이 다 모였어요. 지나던 아이는 못 샀고요.",
         "호수에 온 가족이 한 장씩 샀어요. 모임 사람들은 기다리다 갔죠."},
        {"땅콩", "야간조 여섯 명 몫이 왔어요. 퇴직한 친구 건 없었어요.",
         "퇴직한 친구가 먼저 줄을 섰어요. 일하는 저는 냄새만 맡았죠."},
        {"약밤", "기차가 늦어도 받아요. 표가 없는 배웅객은 신청이 안 돼요.",
         "짐을 들고 줄을 못 서는 분이 있어요. 가방을 잠깐 맡아 드렸죠."},
        {"대추", "보수반 전원이 따뜻할 때 먹었어요. 견습생 등록은 다음 달이래요.",
         "외국 손님과 하나씩 나눴죠. 기둥 칠하는 시간이 늦어졌어요."},
        {"유자", "인화 시간에 맞춰 나왔어요. 손님과 제 주문도 한데 묶였더군요.",
         "처음 본 분이 사진을 찍어 주셨어요. 제 호떡은 그새 식었죠."},
        {"쑥", "공연 끝나니 기다리고 있었어요. 앙코르 시간까지 기록됐네요.",
         "길에서 듣던 분이 제 몫을 남겼어요. 마지막 버스는 놓쳤대요."},
        {"호두", "양손이 바쁜 날이라 살았어요. 작업량이 적은 날은 빠지네요.",
         "수리계 사람들이 돌아가며 서요. 첫날은 제 차례였어요."},
        {"단팥", "면접 시간에 맞춰 줬어요. 내일도 면접 보냐고 먼저 묻더군요.",
         "줄 서서 자기소개를 연습했어요. 다섯 번째 분부터는 그냥 웃었죠."},
        {"생강", "배가 닿자마자 받았어요. 오늘 승선 명단까지 알고 있더군요.",
         "낚시꾼이 제 몫을 양보했어요. 배를 묶어 두고 오면 늘 늦거든요."},
        {"흑설탕", "수업에 맞춰 스무 장이 왔어요. 참관하던 분은 못 받았어요.",
         "줄에서 장갑 꿰매는 법을 알려 줬어요. 수업 시작은 좀 늦었죠."},
        {"귤청", "돌봄 가는 집마다 하나씩 챙겼어요. 방문 순서도 봉투에 적혀요.",
         "어르신이 직접 나오셨어요. 자리가 없어서 제가 대신 섰죠."},
        {"계피", "반납 기한에 맞춰 간식이 와요. 무슨 책을 빌렸는지도 알겠죠.",
         "줄에서 편지 얘길 했어요. 도서관 문은 그사이 닫혔네요."},
        {"흑임자", "병동까지 세 장이 왔어요. 대타로 온 간호사는 명단에 없었죠.",
         "퇴근한 동료가 기다려 줬어요. 뜨거울 때 먹으려고 반씩 나눴죠."},
        {"사과", "늦게 착륙해도 받아요. 비행편이 바뀌니 집으로 연락이 왔네요.",
         "창가 자리를 내줬어요. 비행기 한 대 뜰 때마다 주문을 다시 받아요."},
        {"옥수수", "야간 근무표대로 나눠 줘요. 결근 처리된 날엔 저녁도 없었죠.",
         "반장님이 대신 섰어요. 내일도 부탁하기엔 좀 어렵네요."},
        {"볶은콩", "배송 묶음마다 한 장씩 왔어요. 낱개 맡긴 손님 건 빠졌어요.",
         "자전거를 세우고 기다렸대요. 주문한 나사도 같이 건넸죠."},
        {"버터", "방송 끝날 때 맞춰 줘요. 재방송인 날에도 한 장이 남았대요.",
         "줄에서 목소리를 알아보셨어요. 생방송 시작 직전까지 얘기했죠."},
        {"도토리", "일행이 다 내려오니 따뜻했어요. 혼자 먼저 간 친구도 내려온 걸로 떠요.",
         "마지막 등산객까지 기다렸어요. 오늘은 식은 것도 맛있네요."},
        {"도라지청", "약 타는 날에 맞춰 왔어요. 단골 날짜가 옆 가게까지 알려졌군요.",
         "약국 문을 조금 일찍 닫았어요. 얼굴 보고 안부 물으려고요."},
        {"고구마", "쉼터 안에는 모자라지 않았어요. 문밖 분들은 셈에 안 들었죠.",
         "문밖에서 기다리던 분도 받았어요. 안에서 찾을 땐 다 떨어졌고요."},
        {"참깨", "옷 찾으러 올 시간에 맞춰 나와요. 수선을 취소하니 간식도 사라졌죠.",
         "줄에서 단추를 달아 드렸어요. 제 차례는 두 번 지나갔죠."},
        {"솔잎", "나무 돌보는 분들 몫이 왔어요. 봉사 나온 아이들은 못 받았어요.",
         "그늘 아래 줄을 섰어요. 뿌리를 밟지 말라고 한참 안내했죠."}};
    static_assert(std::size(notes) == DistrictJournal::count);
    enum Page
    {
        Closed,
        Offer,
        Grill,
        Break,
        Share,
        Receipt
    };
    Page page = Closed;
    unsigned done = 0, reserved = 0, clean = 0;
    int id = DistrictStart, slot = 0, earned = 0, misses = 0;
    bool slow = false;
    double age = 0;
    struct Cake
    {
        int side = 0;
        double heat = 0, flip = 0;
    };
    std::array<Cake, 3> cakes{};
    bool open() const
    {
        return page != Closed;
    }
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount)
            return 0;
        auto bit = DistrictJournal::bit(site);
        return !(done & bit) ? 0 : reserved & bit ? 1 : 2;
    }
    const char* reply(int site) const
    {
        auto& msg = notes[site - DistrictStart];
        return policy(site) == 1 ? msg.reserved : msg.window;
    }
    void restore(unsigned served, unsigned ai, unsigned perfect)
    {
        done = served & ((1u << DistrictJournal::count) - 1);
        reserved = ai & done;
        clean = perfect & done;
    }
    int tip() const
    {
        return 300 * std::min(5, std::popcount(done & ~reserved));
    }
    double margin() const
    {
        return 1.8 + .18 * std::min(5, std::popcount(reserved));
    }
    double target(int i) const
    {
        // Three burners. Reverse the order in alternate neighbourhoods.
        return (cakes[i].side ? 2.25 : 2.6) + 1.28 * ((i + id) % 3);
    }
    bool burnt(int i) const
    {
        return cakes[i].side < 2 && cakes[i].heat > target(i) + margin();
    }
    bool ready(int i) const
    {
        return cakes[i].side < 2 && !burnt(i) && cakes[i].heat >= target(i);
    }
    void arrive(int site)
    {
        id = site;
        slot = 0;
        earned = misses = 0;
        age = 0;
        slow = false;
        cakes = {};
        page = Offer;
    }
    void start()
    {
        page = Grill;
        age = 0;
        slot = (3 - id % 3) % 3;
    }
    void tick(double dt)
    {
        if (page != Grill)
            return;
        double elapsed = dt * (slow ? .5 : 1.);
        age += elapsed;
        for (int i = 0; i < 3; i++)
        {
            auto& c = cakes[i];
            if (c.side < 2 && !burnt(i))
                c.heat += elapsed;
            c.flip = std::max(0., c.flip - dt);
        }
    }
    bool turn(int i)
    {
        if (page != Grill || i < 0 || i > 2)
            return false;
        slot = i;
        auto& c = cakes[i];
        bool retry = burnt(i);
        if (retry)
        {
            c = {};
            ++misses;
        }
        else
        {
            if (!ready(i))
                return false;
            c.side++;
            c.heat = 0;
            c.flip = .42;
        }
        // Replacing one cake must not leave the cursor on cold dough
        // while another is ready. Give the earliest deadline priority.
        double next = 100.;
        for (int k = 0; k < 3; k++)
        {
            if (cakes[k].side == 2)
                continue;
            double left = target(k) - cakes[k].heat;
            if (left < next)
            {
                next = left;
                slot = k;
            }
        }
        if (next == 100.)
            page = Share;
        return !retry;
    }
    bool settle(int choice)
    {
        if (page != Share || choice < 1 || choice > 2)
            return false;
        int previous = policy(id);
        if (previous && choice != previous)
            return false;
        unsigned bit = DistrictJournal::bit(id);
        earned = previous ? 0 : 6000 + tip();
        done |= bit;
        if (choice == 1)
            reserved |= bit;
        if (!misses && !(clean & bit))
        {
            clean |= bit;
            earned += 2000;
        }
        page = Receipt;
        return true;
    }
};
