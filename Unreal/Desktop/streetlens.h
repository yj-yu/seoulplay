#pragma once
#include "album.h"
#include <chrono>

// The negative stays on the PC. Only the fictional archive decision and
// one-time payment travel with records.txt, independent of the BMP files.
struct StreetLens
{
    unsigned done = 0, mapped = 0;
    enum Page
    {
        Closed,
        Finder,
        Credit,
        Receipt
    };
    Page page = Closed;
    int id = -1, zoom = 1, ev = 0, film = 0, focus = 0;
    double yaw = 0, pitch = 0, notice = 0;
    bool guides = true, pending = false, failed = false, obstructed = false;
    static constexpr int focal[] = {18, 24, 35, 50, 70, 105, 135};
    static constexpr int planes[] = {0, 2, 5, 10, 20};
    static constexpr int fee = 4000;
    int policy(int site) const
    {
        if (site < DistrictStart || site >= SiteCount)
            return 0;
        unsigned bit = DistrictJournal::bit(site);
        return mapped & bit ? 1 : done & bit ? 2 : 0;
    }
    // The two captions are the resident's marginal notes on the finished
    // print. They stay available on subsequent visits, even without the BMP.
    const char* caption(int site) const
    {
        static constexpr const char* notes[][2] = {
            {"택배가 이젠 안 헤매요. 고시원 불빛까지 길잡이가 됐네요.",
             "방 번호는 안 썼어요. 엄마한테만 약도를 그려 드렸죠."},
            {"교대하러 온 분이 부스를 찾았어요. 벌써 대기 줄이 보여요.",
             "제 의자에서 좀 쉬세요. 여긴 말로 알려 드려요."},
            {"그날 법정을 찾는 사람이 늘었어요. 증인도 이 길로 오는데.",
             "법원 이름을 뺐어요. 방청하려던 학생이 다시 묻더군요."},
            {"같은 자리에서 찍은 달이 벌써 백 장이에요.", "호숫가에 저 혼자예요. 다음 달에도 혼자일까요?"},
            {"옛 동료가 절 찾았어요. 공장 앞에서 또 한 장 찍었죠.",
             "회사는 안 보이네요. 친구는 굴뚝만 보고도 알던데요."},
            {"이 길에 짐이 몰리네요. 딸이 카트를 더 빌려 왔어요.",
             "단골 할머니는 화살표를 보고 찾아오셨어요."},
            {"단청을 보러들 오세요. 처마 밑이 벌써 닳았어요.", "처마 위치는 제자가 알죠. 제자가 그만두면요?"},
            {"엄마 사진을 보러 오셨대요. 전부 모르는 분들이에요.",
             "사진관 이름은 뺐어요. 엄마 이름은 저만 알죠."},
            {"관객이 벌써 왔어요. 아직 기타 줄도 못 갈았는데.",
             "우리끼리 부를 수 있겠네요. 빈 의자는 좀 아쉽고요."},
            {"길을 못 찾던 손님이 왔어요. 퇴근해도 작업 중으로 뜨네요.",
             "구두 안쪽에 제 번호를 적었어요. 새 손님은 어떻게 올까요?"},
            {"연습 상대가 찾아왔어요. 면접관도 여길 볼 수 있겠죠?",
             "떨리는 목소리까지 남았네요. 여기가 어딘지는 비밀이에요."},
            {"강을 보러들 오세요. 물이 불 땐 길도 닫혀야 할 텐데.",
             "배 묶는 자리는 비워 두죠. 막배는 저한테 물어보세요."},
            {"첫 수강생이 왔어요. 이제 이곳이 학원으로 뜬대요.",
             "천 조각을 우편으로 보냈어요. 수업은 둘이서 했고요."},
            {"대신 와 줄 분도 길을 알아요. 벨은 한 번만 눌러 주세요.",
             "안부 묻는 집은 표시하지 않았어요. 대타가 좀 늦겠네요."},
            {"편지 속 주소를 찾아왔대요. 지금은 다른 분이 사시는데.",
             "발신지 대신 날짜를 썼어요. 답장을 보낼 수는 없겠네요."},
            {"막차를 타러 다들 여기 모여요. 제 퇴근 시간에 맞춰서요.",
             "버스 번호는 남겼어요. 몇 시에 타는지는 우리만 알죠."},
            {"비행기 사진 찍는 분들이 이젠 집 앞에서 기다려요.",
             "집이 조용하네요. 소음 재러 오신 분은 길을 잃었고요."},
            {"새벽조가 지름길을 찾았어요. 출근 기록도 여기서 시작돼요.",
             "뒷문은 그대로예요. 신입은 제가 마중 나가야겠죠."},
            {"나사 하나 사러도 잘 찾아오세요. 창고가 매장이 됐어요.",
             "부품 번호만 보여요. 거래처에 골목 사진을 한 장 더 줬죠."},
            {"청취자가 꽃을 두고 갔어요. 녹음실 밖에서 기다린대요.",
             "방송국 이름은 가렸는데 웃음소리로 절 알아봤대요."},
            {"산책 모임이 생겼어요. 조용한 길은 하나 줄었죠.",
             "길은 우리만 알아요. 로봇이 멈추면 같이 내려와야죠."},
            {"야간 손님이 늘었어요. 불을 켜 두면 문 연 줄 아시네요.",
             "약봉지에 약도를 그렸어요. 글씨가 좀 작으려나."},
            {"쉼터를 쉽게 찾아와요. 문 앞에서 돌아가는 분도 보여요.",
             "뒷문은 열어 뒀어요. 처음 오시는 분도 아셔야 할 텐데."},
            {"수선 맡길 분들이 찾아와요. 아버지 코트도 팔리냐네요.",
             "단춧구멍을 보면 제 솜씨죠. 간판 없어도 아는 분은 알아요."},
            {"걷는 분들이 늘었어요. 뿌리 쪽 흙이 벌써 단단해졌네요.",
             "나무 밑이 한적해요. 그늘 찾는 분께만 알려 드릴게요."}};
        static_assert(std::size(notes) == DistrictJournal::count);
        int choice = policy(site);
        return choice ? notes[site - DistrictStart][choice - 1] : "";
    }
    void restore(unsigned photos, unsigned locations, const Encounters& visits)
    {
        done = photos & visits.met & DistrictJournal::mask;
        mapped = locations & done;
    }
    bool open() const
    {
        return page != Closed;
    }
    void begin(int district, double direction)
    {
        auto saved = done, publicPhotos = mapped;
        *this = {};
        done = saved;
        mapped = publicPhotos;
        page = Finder;
        id = district;
        yaw = direction;
    }
    void turn(double x, double y)
    {
        if (page != Finder || pending)
            return;
        double k = 24. / focal[zoom];
        yaw += x * k;
        pitch = std::clamp(pitch + y * k, -1.46, 1.46);
    }
    bool decide(int choice)
    {
        if (page != Credit || id < DistrictStart || id >= SiteCount || policy(id) ||
            (choice != 1 && choice != 2))
            return false;
        auto bit = DistrictJournal::bit(id);
        done |= bit;
        if (choice == 1)
            mapped |= bit;
        page = Receipt;
        return true;
    }
    // Reserve a unique directory atomically, including across two sessions.
    // A failed write must never advance the assignment or replace an old print.
    static bool store(const fs::path& profile, int width, int height)
    {
        if (profile.empty() || width <= 0 || height <= 0 || width > 16384 || height > 16384)
            return false;
        auto root = profile.parent_path() / "StreetPhotos";
        std::error_code ec;
        fs::create_directories(root, ec);
        if (ec)
            return false;
        auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();
        fs::path folder;
        do
        {
            folder = root / std::to_string(stamp++);
        } while (!fs::create_directory(folder, ec) && !ec);
        if (ec)
            return false;
        auto target = folder / "Seoul.bmp";
        std::ofstream out(target, std::ios::binary);
        int stride = (width * 3 + 3) & ~3;
        Album::Print bgr(size_t(stride) * height);
        GLint previous;
        glGetIntegerv(GL_PACK_ALIGNMENT, &previous);
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glReadPixels(0, 0, width, height, GL_BGR, GL_UNSIGNED_BYTE, bgr.data());
        glPixelStorei(GL_PACK_ALIGNMENT, previous);
        if (glGetError() == GL_NO_ERROR)
        {
            auto prefix = Album::header(width, height);
            out.write(reinterpret_cast<const char*>(prefix.data()), prefix.size());
            out.write(reinterpret_cast<const char*>(bgr.data()), bgr.size());
            out.close();
            if (out)
                return true;
        }
        else
            out.close();
        fs::remove(target, ec);
        fs::remove(folder, ec);
        return false;
    }
};
