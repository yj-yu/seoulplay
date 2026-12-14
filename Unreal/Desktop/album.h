#pragma once
#include "gl.h"
#include "encounters.h"

// One local print per district, independent of framebuffer size. Store exact
// 24-bit BMPs so the player can also open the pictures outside the game.
struct PhotoPages
{
    enum Page
    {
        Closed,
        Book,
        Lens,
        Review,
        Exhibit
    };
    Page page = Closed;
};
template <int Scale> struct PhotoAlbum : PhotoPages
{
    static constexpr int count = DistrictJournal::count, w = 600 * Scale, h = 400 * Scale, bytes = w * h * 3;
    static_assert(count == 25);
    static constexpr bool together = Scale == 2;
    using Print = std::vector<uint8_t>;
    std::array<Print, count + 1> shots; // Last slot is the unconfirmed exposure.
    unsigned dirty = 0;
    int selected = 0, featured = -1, rewards = 0, award = 0;
    int pan = 0, zoom = 1, film = 0;
    bool automatic = false, exposing = false, error = false;
    static int crop(int width, int height)
    {
        return std::min(width / 3, height * 2 / 5);
    }
    int district() const
    {
        return selected + DistrictStart;
    }
    // The subject writes a note after the interview. Keep these in district
    // order, with one possible inscription for each answer.
    static const char* inscription(int id, const Encounters& people)
    {
        static constexpr const char* lines[][2] = {
            {"불을 끄면 관리실에 먼저 밤이 와요.", "옆방 형이 두고 간 컵이에요."},
            {"호출기는 퇴근할 일이 없네요.", "이 의자엔 늘 두 사람이 앉아요."},
            {"47초를 다 치는 데 한 줄이면 됐죠.", "그분이 지워 달란 말은 적지 않았어요."},
            {"호수보다 사람 얼굴을 더 찍었어요.", "서로 찍어 줄 사람이 없던 날이에요."},
            {"친구가 오늘도 공장에 나갔대요.", "밥값은 반씩 냈어요. 손해도 그랬으면."},
            {"딸 덕에 짐 하나 더 맡았어요.", "이 화살표는 제가 그렸어요."},
            {"그 이름은 이제 제 앨범에만 있어요.", "스승님 글씨 옆에 누가 하트를 팠어요."},
            {"엄마 웃음이 저랑 닮아 가요.", "옷깃의 저 주름은 제가 기억해요."},
            {"다들 후렴을 불러서 제 목소릴 놓쳤죠.", "마지막 한 분이 가사를 받아 적었어요."},
            {"이 손으로 쉰 시간도 기록됐대요.", "열 집 신발은 제가 고쳐 드려요."},
            {"제 목소리로 다시 엄마한테 전화했어요.", "점수는 빨개도 이게 제 인사예요."},
            {"떠내려간 배에 아무도 없어서 다행이죠.", "다음 마을 분이 저한테 전화를 했어요."},
            {"수당 대신 첫 수업 주머니를 받았죠.", "교복 명찰은 다 떼서 돌려줬어요."},
            {"전지 갈고 남은 시간엔 귤을 깠어요.", "달력에 제 이름이 세 번 적혀 있었죠."},
            {"개봉 날짜는 할머니가 직접 쓰셨어요.", "고모 이름을 처음 소리 내 읽었어요."},
            {"막차가 제 퇴근을 먼저 알아요.", "택시 기사님이 우리 병동을 다 외워요."},
            {"방음창 너머로 집 보러 온 분을 봤어요.", "평균으로는 참 조용한 골목이죠."},
            {"급여는 돌아왔고 야간조는 떠났죠.", "반장님 서명 옆에 제 이름도 썼어요."},
            {"나사 하나 기다리다 사흘을 걸었대요.", "오늘 마지막 손님은 자전거를 탔어요."},
            {"첫 생방송 때처럼 떨며 안부를 물었죠.", "엽서 속 웃음소리는 제가 낸 게 아니에요."},
            {"같이 내려온 기념으로 한 장 남겨요.", "로봇이 지난봄의 저를 보여 줬어요."},
            {"오늘은 화면 뒤에 커튼을 달았대요.", "전화로 손주 이름을 다 외웠어요."},
            {"의자가 온 날부터 이름도 받으래요.", "그늘에 계신 분들 몫도 물을 떴어요."},
            {"안주머니에서 아버지 표가 나왔어요.", "코트 단추 하나는 제 몫으로 뒀어요."},
            {"나무는 살았고 그늘은 비었어요.", "멀쩡한 나무 밑에서 한참 쉬었어요."}};
        static_assert(std::size(lines) == count);
        int answer = people.answer(id);
        return answer ? lines[id - DistrictStart][answer - 1] : "";
    }
    int total() const
    {
        int result = 0;
        for (int i = 0; i < count; ++i)
            result += !shots[i].empty();
        return result;
    }
    void show(int id)
    {
        selected = std::clamp(id - DistrictStart, 0, count - 1);
        page = Book;
        error = exposing = false;
        award = 0;
    }
    void pose()
    {
        page = Lens;
        pan = film = 0;
        zoom = 1;
        exposing = error = false;
        award = 0;
    }
    void select(int step)
    {
        selected = (selected + step + count) % count;
        award = 0;
    }
    static fs::path file(const fs::path& profile, int index)
    {
        return profile.parent_path() / (together ? "Together" : "Portraits") /
               ("Seoul-" + std::to_string(index + 1) + ".bmp");
    }
    static std::array<uint8_t, 54> header(int width = w, int height = h)
    {
        std::array<uint8_t, 54> result{'B', 'M'};
        auto put = [&](int offset, int value) {
            for (int i = 0; i < 4; ++i)
                result[offset + i] = uint8_t(value >> (8 * i));
        };
        int size = ((width * 3 + 3) & ~3) * height;
        put(2, size + 54);
        put(10, 54);
        put(14, 40);
        put(18, width);
        put(22, height);
        result[26] = 1;
        result[28] = 24;
        put(34, size);
        return result;
    }
    // Bits 0..5 encode the displayed print and caption type. Keep reward
    // flags even when a file is removed or only records.txt is transferred.
    int save() const
    {
        return (rewards << 6) | (featured < 0 ? 0 : featured + 1 + (automatic ? count : 0));
    }
    void restore(const fs::path& profile, int state, const Encounters& visits)
    {
        *this = {};
        if (profile.empty() || state < 0 || state > 255)
            return;
        rewards = state >> 6;
        for (int i = 0; i < count; ++i)
        {
            if (!visits.answer(i + DistrictStart))
                continue;
            std::ifstream in(file(profile, i), std::ios::binary);
            std::array<uint8_t, 54> prefix{};
            if (!in.read(reinterpret_cast<char*>(prefix.data()), prefix.size()) || prefix != header())
                continue;
            Print data(bytes);
            if (in.read(reinterpret_cast<char*>(data.data()), bytes) && in.peek() == EOF)
            {
                shots[i] = std::move(data);
                dirty |= 1u << i;
            }
        }
        int slot = (state & 63) - 1;
        if (slot >= 0 && slot < count * 2 && !shots[slot % count].empty())
        {
            featured = slot % count;
            automatic = slot >= count;
        }
    }
    bool keep(const fs::path& profile, bool preview)
    {
        if (page != Review || shots[count].size() != bytes)
            return false;
        error = true;
        if (!preview)
        {
            if (profile.empty())
                return false;
            auto path = file(profile, selected), temp = path;
            temp += ".tmp";
            std::error_code ec;
            fs::create_directories(path.parent_path(), ec);
            if (ec)
                return false;
            std::ofstream out(temp, std::ios::binary);
            auto prefix = header();
            out.write(reinterpret_cast<const char*>(prefix.data()), prefix.size());
            out.write(reinterpret_cast<const char*>(shots[count].data()), bytes);
            out.close();
            if (!out)
                return false;
            fs::rename(temp, path, ec);
            if (ec)
                return false;
        }
        error = false;
        shots[selected] = std::move(shots[count]);
        dirty |= 1u << selected;
        if (featured == selected)
            featured = -1;
        page = Book;
        award = 0;
        if constexpr (together)
            return true;
        if (total() >= 5 && !(rewards & 1))
        {
            rewards |= 1;
            award += 15000;
        }
        if (total() == count && !(rewards & 2))
        {
            rewards |= 2;
            award += 50000;
        }
        return true;
    }
};
using Album = PhotoAlbum<1>;
