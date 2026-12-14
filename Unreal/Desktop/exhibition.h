#pragma once
#include "streetlens.h"
#include <charconv>

// A walking exhibition of the player's local, full-resolution StreetPhotos.
// Keep only three display copies and one preview in memory. File numbers,
// not directory order or paths, identify prints across sessions.
struct Exhibition
{
    using Id = int64_t;
    static constexpr int width = 1024, height = 576, fee = 12000;
    static constexpr Pos host{3.42, -1.85};
    static constexpr Pos guests[] = {{-4.43, .3}, {4.46, .84}, {-2.86, -1.72}};
    static constexpr int districts[] = {12, 18, 15};
    static constexpr double facing[] = {1.97, -2.04, 1.1};
    int speaker = 0;
    const char* comment() const
    {
        static constexpr const char* lines[][2] = {
            {"모임 시각을 색으로 골라 봤어요. ‘온색’에 새벽도 저녁도 들어가서 두 번 모였죠.",
             "첫차 이야기 읽고 아버지랑 같은 자리에서 찍어 봤어요. 정류장이 바뀌었더라고요."},
            {"가죽 견본도 이렇게 찾으면 편하겠어요. 손님은 꼭 ‘비 오기 전 하늘색’을 찾거든요.",
             "빵 냄새라니. 난 그 골목만 가면 아직도 구두약 냄새가 나요. 옆집이었는데."},
            {"복원 전후가 똑같은 색으로 떠요. 반나절 걸려 살린 칼자국은 한 줄도 없고요.",
             "스승님 얘기를 써 볼까 해요. 그런데 제 글이 남으면 그게 정답처럼 읽히겠죠?"}};
        return lines[speaker][policy - 1];
    }
    const char* memory(int answer) const
    {
        static constexpr const char* lines[][3] = {
            {"호수 사진 모임에서 왔어요. 다음엔 벽 한쪽을 빌려도 될까요?",
             "지난번에 모임 시간을 올린 덕에요. 오늘도 그때 만난 분들이랑 왔어요.",
             "한산한 시간마다 혼자 찍은 사진을 여기서야 같이 보네요."},
            {"성수에서 구두를 지어요. 이 손으로 처음 만든 구두 사진을 아직 갖고 있죠.",
             "모터를 바꾼 뒤에야 카메라를 쥘 수 있었어요. 보험에는 이것도 일로 잡힐까요?",
             "수리계 열 집에 사진 한 장씩 돌렸어요. 손을 내밀어 악수하는 사진이요."},
            {"오래된 기둥을 고치는 일이 제 일이에요. 늘 손대기 전부터 찍어 둬요.",
             "표면을 복원하기 전 사진, 딱 한 장 남았어요. 스승님 이름이 거기 있어요.",
             "남겨 둔 칼자국 옆에 새 글자가 늘어요. 이제는 매일 한 장씩 찍어요."}};
        return lines[speaker][answer];
    }
    enum Page
    {
        Outside,
        Floor,
        Pick,
        Opening,
        Review,
        Conversation
    };
    Page page = Outside;
    Pos feet{};
    double look = 0, pitch = 0, age = 0, speech = 0;
    int policy = 0, slot = 0, selection = 0;
    std::array<Id, 3> wall{};
    struct Print
    {
        Album::Print bgr;
        int tone = 0;
        bool present() const
        {
            return !bgr.empty();
        }
    };
    std::array<Print, 3> mounted;
    Print preview;
    std::vector<Id> files;
    fs::path root;
    unsigned dirty = 0;
    bool error = false;
    bool inside() const
    {
        return page != Outside;
    }
    static double center(int k)
    {
        return (k - 1) * 3.28;
    }
    static fs::path file(const fs::path& root, Id id)
    {
        return root / std::to_string(id) / "Seoul.bmp";
    }
    static bool size(std::ifstream& in, int& w, int& h)
    {
        std::array<uint8_t, 54> header{};
        if (!in.read(reinterpret_cast<char*>(header.data()), header.size()))
            return false;
        w = header[18] + 256 * header[19];
        h = header[22] + 256 * header[23];
        if (w < 1 || h < 1 || w > 16384 || h > 16384 || header != Album::header(w, h))
            return false;
        in.seekg(0, std::ios::end);
        return in.tellg() == 54 + ((w * 3 + 3) & ~3) * h;
    }
    // The exporter writes bottom-up BGR scanlines, including alignment
    // padding. Fit even very wide shots without cropping or stretching.
    static Print read(const fs::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        int w, h;
        if (!size(in, w, h))
            return {};
        Print result;
        double scale = std::min(double(width) / w, double(height) / h);
        int nx = std::clamp(int(w * scale + .5), 1, width), ny = std::clamp(int(h * scale + .5), 1, height);
        int stride = (w * 3 + 3) & ~3;
        result.bgr.assign(width * height * 3, 16);
        Album::Print row(stride);
        int last = -1;
        int64_t red = 0, green = 0, blue = 0;
        for (int y = 0; y < ny; y++)
        {
            int sy = (2 * y + 1) * h / (2 * ny);
            if (sy != last)
            {
                if (sy != last + 1 || last < 0)
                    in.seekg(54 + sy * stride);
                if (!in.read(reinterpret_cast<char*>(row.data()), stride))
                    return {};
                last = sy;
            }
            auto dst = result.bgr.data() + 3 * ((y + (height - ny) / 2) * width + (width - nx) / 2);
            for (int x = 0; x < nx; x++)
            {
                auto src = row.data() + 3 * ((2 * x + 1) * w / (2 * nx));
                std::memcpy(dst + x * 3, src, 3);
                blue += src[0];
                green += src[1];
                red += src[2];
            }
        }
        int pixels = nx * ny;
        result.tone = red + green + blue < 205 * pixels ? 0
                      : red > blue + 12 * pixels        ? 1
                      : blue > red + 12 * pixels        ? 2
                                                        : 3;
        return result;
    }
    static const char* caption(int policy, int k, int tone)
    {
        static constexpr const char* automatic[] = {
            "저조도   /   그림자가 넓은 사진", "온색   /   붉은빛이 많은 사진",
            "한색   /   푸른빛이 많은 사진", "중간색   /   붉은빛과 푸른빛이 비슷한 사진"};
        static constexpr const char* neighbour[] = {
            "첫차를 기다릴 때마다 아버지는 내 손에 따뜻한 캔을 쥐여 줬어요.",
            "그날 안내 음성은 공사 중이라 했어요. 빵 냄새는 여전했죠.",
            "돌아오는 길에 동생과 같은 보폭으로 걸어 봤어요. 생각보다 느렸어요."};
        return policy == 1 ? automatic[tone] : policy == 2 ? neighbour[k] : "";
    }
    void restore(int choice, std::array<Id, 3> ids)
    {
        policy = choice == 1 || choice == 2 ? choice : 0;
        wall = {};
        for (int i = 0; i < 3; ++i)
            if (ids[i] > 0 && std::find(wall.begin(), wall.end(), ids[i]) == wall.end())
                wall[i] = ids[i];
    }
    void enter(const fs::path& profile, double yaw, double tilt)
    {
        look = yaw;
        pitch = tilt;
        feet = {0, -4.42};
        age = 0;
        page = Floor;
        files.clear();
        root = profile.parent_path() / "StreetPhotos";
        std::error_code ec;
        if (!profile.empty())
        {
            for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
            {
                std::error_code err;
                if (!fs::is_directory(it->symlink_status(err)))
                    continue;
                auto name = it->path().filename().u8string();
                auto start = reinterpret_cast<const char*>(name.data());
                Id id = 0;
                auto r = std::from_chars(start, start + name.size(), id);
                if (r.ec != std::errc() || r.ptr != start + name.size() || id <= 0 || name[0] == u8'0')
                    continue;
                auto path = file(root, id);
                if (!fs::is_regular_file(fs::symlink_status(path, err)))
                    continue;
                std::ifstream in(path, std::ios::binary);
                int w, h;
                if (size(in, w, h))
                    files.push_back(id);
            }
            std::sort(files.rbegin(), files.rend());
        }
        for (int k = 0; k < 3; k++)
        {
            mounted[k] = {};
            if (wall[k] && std::find(files.begin(), files.end(), wall[k]) != files.end())
                mounted[k] = read(file(root, wall[k]));
            if (!mounted[k].present())
                wall[k] = 0;
        }
        dirty = 7;
    }
    int total() const
    {
        return int(std::count_if(wall.begin(), wall.end(), [](Id i) { return i > 0; }));
    }
    bool clear(Pos p) const
    {
        if (std::abs(p.x) > 4.96 || p.y > 2.55 || p.y < -4.84)
            return false;
        if (p.x > 2.25 && p.y < -1.32 && p.y > -3.06)
            return false;
        if (std::abs(p.x) > 4.08 && (p.y > 1.68 || p.y < -3.69))
            return false;
        if (std::abs(p.x + 2.77) < 1.32 && std::abs(p.y + 2.98) < .65)
            return false;
        if (policy)
            for (auto q : guests)
                if ((p - q).length() < .47)
                    return false;
        return true;
    }
    void step(AfterRain::Controls c, double dt)
    {
        Pos d = forward(c.view) * c.gas + right(c.view) * c.turn;
        d = d * (dt * 2.8 / std::max(1., d.length()));
        if (clear({feet.x + d.x, feet.y}))
            feet.x += d.x;
        if (clear({feet.x, feet.y + d.y}))
            feet.y += d.y;
    }
    int nearby() const
    {
        // The windowside guest stands between the desk and the last print.
        // Overlapping approach areas should not hide a closer conversation.
        double distance = (feet - host).length();
        int target = distance < 2.15 ? 3 : -1;
        for (int i = 0; i < 3; ++i)
        {
            if (feet.y > .43 && std::abs(feet.x - center(i)) < 1.57)
            {
                distance = 2.898 - feet.y;
                target = i;
            }
        }
        if (policy)
            for (int i = 0; i < 3; ++i)
            {
                double gap = (feet - guests[i]).length();
                if (gap < 1.54 && (target < 0 || gap < distance))
                {
                    distance = gap;
                    target = 4 + i;
                }
            }
        return target;
    }
    Id candidate() const
    {
        return selection ? files[selection - 1] : 0;
    }
    bool duplicate() const
    {
        Id id = candidate();
        return id && id != wall[slot] && std::find(wall.begin(), wall.end(), id) != wall.end();
    }
    const Print& shown(int k) const
    {
        return page == Pick && slot == k ? preview : mounted[k];
    }
    void select(int step)
    {
        int count = int(files.size()) + 1;
        selection = (selection + step % count + count) % count;
        preview = selection ? read(file(root, candidate())) : Print{};
        error = selection && !preview.present();
        dirty |= 1u << slot;
    }
    void inspect()
    {
        int k = nearby();
        if (k < 0)
            return;
        if (k >= 4)
        {
            speaker = k - 4;
            speech = 0;
            page = Conversation;
            return;
        }
        if (k == 3)
        {
            speech = 0;
            page = policy ? Review : Opening;
            return;
        }
        page = Pick;
        slot = k;
        selection = 0;
        for (int i = 0; i < int(files.size()); ++i)
        {
            Id id = files[i];
            if (id == wall[k] || (!wall[k] && std::find(wall.begin(), wall.end(), id) == wall.end()))
            {
                selection = i + 1;
                break;
            }
        }
        select(0);
    }
    void cancel()
    {
        if (page == Pick)
            dirty |= 1u << slot;
        preview = {};
        page = Floor;
    }
    bool hang()
    {
        if (page != Pick || duplicate() || error)
            return false;
        wall[slot] = candidate();
        mounted[slot] = std::move(preview);
        cancel();
        return true;
    }
    bool openShow(int choice)
    {
        if (page != Opening || policy || total() != 3 || (choice != 1 && choice != 2))
            return false;
        policy = choice;
        speech = 0;
        page = Review;
        return true;
    }
    int nextFilm(int film, const StreetLens& lens) const
    {
        if (film < 2)
            return film + 1;
        if (film == 2 && (lens.done & ~lens.mapped))
            return 3;
        return film < 4 && policy ? 3 + policy : 0;
    }
};
