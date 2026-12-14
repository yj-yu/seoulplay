#pragma once
#include <array>

// Only the accepted look is saved. The three-bit fields are append-only.
struct Mirror
{
    enum Field
    {
        Cut,
        Hair,
        Skin,
        Accessory,
        Jacket,
        Arm,
        Charm,
        Count
    };
    enum Frame
    {
        Face,
        Full,
        Bag
    };
    using Look = std::array<int, Count>;
    static constexpr Look sizes = {5, 6, 5, 4, 7, 2, 5};
    static constexpr const char* labels[] = {"머리 모양", "머리 색", "피부 톤",  "얼굴 장식",
                                             "겉옷 염색", "왼팔",    "가방 장식"};
    static constexpr const char* names[Count][7] = {
        {"내린 앞머리", "단발", "웨이브", "비녀 올림머리", "짧은 머리"},
        {"먹빛", "밤색", "구릿빛", "잿빛", "청록", "은빛"},
        {"살구", "모래", "황토", "밤색", "흑갈색"},
        {"없음", "둥근 안경", "구리테 안경", "헤드폰"},
        {"원래 색", "한강 청록", "벽돌", "은행잎", "분청", "노을빛", "연보라"},
        {"세라믹 의수", "의수 없음"},
        {"없음", "옥상 새싹", "작은 모아", "빈 릴", "매듭 한 쌍"}};
    static constexpr const char* hints[] = {
        "장식은 모든 옷과 새벽우편 가방에 달 수 있어요.", "한뼘온실에서 수확물을 나누면 조합이 건네요.",
        "골목의 주파수에서 원본을 보내 모아를 다시 띄우세요.", "골목의 주파수에서 녹음을 현장에서 지우세요.",
        "우리 사이에서 둘만의 산책을 마치고 약속을 정하세요."};
    static constexpr const char* stories[] = {
        "옷의 이동 효과와 제작비는 바뀌지 않아요.", "옥상 농부 조합에서 첫 수확을 기념해 보낸 화분.",
        "주민의 목소리를 싣고 다시 날아오른 모아의 모형.", "이름은 지웠지만 목소리를 기억하는 이의 빈 릴.",
        "다음에 만날 날을 기약하며 묶은 두 고리."};
    static constexpr unsigned pigments[3][7] = {
        {0x231e29, 0x593931, 0x96462d, 0x796963, 0x205051, 0xc8c2b3},
        {0xffc6a7, 0xe7a582, 0xc38661, 0x985e47, 0x663f35},
        {0, 0x368780, 0xb04731, 0xe7a335, 0xd3d2be, 0xe77974, 0x9979be}};
    static int palette(int row)
    {
        return row == Hair ? 0 : row == Skin ? 1 : row == Jacket ? 2 : -1;
    }
    Look worn{}, draft{};
    int field = Cut;
    bool open = false;
    Frame frame = Face;
    double angle = 0;
    void select(int row)
    {
        field = (row + Count) % Count;
        frame = field == Charm ? Bag : field >= Jacket ? Full : Face;
        angle = frame == Bag ? 3.14159265 : field == Arm ? -.68 : .18;
    }
    void show()
    {
        draft = worn;
        open = true;
        select(Cut);
    }
    void step(int delta)
    {
        draft[field] = (draft[field] + sizes[field] + delta) % sizes[field];
    }
    void zoom()
    {
        frame = frame == Full ? (field == Charm ? Bag : Face) : Full;
    }
    unsigned save() const
    {
        unsigned bits = 0;
        for (int i = 0; i < Count; ++i)
            bits |= unsigned(worn[i]) << (3 * i);
        return bits;
    }
    void restore(unsigned bits)
    {
        *this = {};
        for (int i = 0; i < Count; i++)
        {
            int value = (bits >> (3 * i)) & 7;
            if (value < sizes[i])
                worn[i] = value;
        }
    }
};
