#pragma once
#include "album.h"

// The companion stays in the simulation. Only the two render poses move to
// the mark. Cancelling the shot never teleports either walker or adds steps.
struct Together
{
    using Prints = PhotoAlbum<2>;
    Prints photos;
    enum Pose
    {
        Smile,
        Peace,
        HighFive,
        Count
    };
    static constexpr const char* poses[] = {"나란히", "브이", "하이파이브"};
    static constexpr const char* messages[] = {
        "옆방 형한테도 보여 줄래요. 낮에 제가 어떻게 생겼나 궁금하대요.",
        "부스 유리에 비친 제 얼굴 옆에 누가 있는 건 오랜만이네요.",
        "셔터가 닫힐 때까지 둘 다 한마디도 안 했네요. 좋은 침묵도 있어요.",
        "맨날 찍어 주기만 했는데, 오늘은 나도 여기 있네요.",
        "공장 출입증엔 웃으면 안 됐거든요. 저 이렇게 웃는군요.",
        "딸애가 짐 없이 나온 아빠 사진 한 장만 달랬어요. 이거다.",
        "우리 둘 어깨가 닿는 데에 도장을 찍을까요?",
        "자동 복원은 끄고 뽑을게요. 눈가가 엄마랑 똑같거든요.",
        "우리 둘이 밴드 하면 첫 앨범 표지는 이걸로 해요.",
        "딸한테 자랑해야지. 아빠도 친구 만나고 다닌다고.",
        "사진에서도 제 말투가 들릴까요? 저 지금 고향 말 쓰고 있어요.",
        "배에 붙여 둘게요. 나루에 기다리는 사람이 있다는 뜻으로.",
        "두 사람 옷 색깔로 조각보를 하나 지어 볼게요.",
        "이 사진 찍은 동안엔 아무 집 초인종도 안 울렸어요.",
        "이 사진 뒷면은 비워 둬요. 나중에 우리가 직접 쓰게.",
        "오늘은 인계장에 안 적을 일이 하나 생겼어요.",
        "사진 속 서울은 참 조용하네요. 귀 기울여 봐요.",
        "출근 인증이냐고 물어보면 오늘은 같이 놀았다고 할래요.",
        "자전거 앞 바구니에 딱 맞겠어요. 다음엔 둘이 타요.",
        "라디오에선 못 보여 주니까 오늘 밤엔 말로 그려 볼게요.",
        "산에서 찍은 건 다 뒷모습인데, 이건 눈이 보이네요.",
        "약 봉투 말고 사진에 날짜 적는 건 얼마 만인지.",
        "쉼터 벽에 걸고 싶네요. 거기선 제 얼굴도 늘 뒷전이거든요.",
        "이 정도 크기면 코트 안주머니에 꼭 맞춰 접을 수 있어요.",
        "이 계절에 한 장 더 찍어요. 우리 뒤로 나무가 얼마나 컸나 보게요."};
    // First-answer recollections are read from the interview itself. A
    // photograph contains no decision flags or personal metadata.
    static constexpr const char* afterFirst[] = {
        "센서가 저보고 푹 잤대요. 사진 보니 눈 밑은 아직 까만데.",
        "호출기가 대신 부스를 지키니까 저도 사진 찍으러 나오네요.",
        "녹취엔 침묵이 47초였죠. 그때 표정은 여기 남겨 둘게요.",
        "모임에선 늘 제가 찍었거든요. 이번엔 저도 화면 안에 있네요.",
        "연금 경보 덕에 한숨 돌린 친구가 이젠 제 안색을 걱정해요.",
        "역에선 가방 무게부터 재요. 오늘은 둘 다 빈손이네요.",
        "AI가 살려 낸 색이 저 노을 같았어요. 칼자국은 사라졌지만.",
        "엄마 웃음을 복원한 날부터 거울 보고 따라 했어요. 좀 닮았죠?",
        "추천곡 또 불렀어요. 다음엔 이 사진 보고 딴 노래 써 볼게요.",
        "새 모터가 잘 버티네요. 보험사가 이걸 작업으로 세진 않겠죠?",
        "면접 연습할 땐 이렇게 웃으면 안 된대요. 입 모양이 달라져서.",
        "그날 떠내려간 배도 우리 둘이 사진 한 장 찍어 뒀으면 좋았을걸.",
        "남겨 둔 천으로 아이들이 이 사진 넣을 주머니를 만들었어요.",
        "전지 갈아 드린 댁에서 사진 좀 보내 달래요. 귤이 또 왔거든요.",
        "봉인한 편지 열 때 이 사진도 꺼내요. 그땐 우리가 몇 살일까요?",
        "버스가 기다려 준 덕에 찍었네요. 병동엔 몇 시로 떴으려나.",
        "새 방음창에 우리 둘이 비쳤어요. 밖에선 비행기가 지나갔고요.",
        "수면 기록 내고 야간조에서 빠졌어요. 저녁에 만나기는 좋네요.",
        "나사 한 개가 아직도 배송 중이에요. 사진 한 장은 금방인데.",
        "합성 음성 안내가 끝나면 제 목소리로 이 사진 얘기를 할게요.",
        "같이 내려온 사람들한테 한 장씩 뽑아 줄까 해요.",
        "입술 색으로 아픈 걸 알아봤어요. 오늘은 그냥 웃는 것만 볼게요.",
        "의자가 늘었어요. 이름 안 쓰고 둘이 앉아 본 건 오늘이 처음이에요.",
        "안감을 새로 대길 잘했어요. 버스표 옆에 이 사진도 넣어 둘게요.",
        "울타리 친 나무도 사진에 담아 놨어요. 내년엔 같이 비교해 봐요."};
    static_assert(std::size(messages) == DistrictJournal::count &&
                  std::size(afterFirst) == DistrictJournal::count);
    const char* note(const Encounters& people) const
    {
        return (people.answer(photos.district()) == 1 ? afterFirst : messages)[photos.selected];
    }
    int pose = Peace;
    double yaw = 0, age = 0;
    bool blocked = false;
    bool live() const
    {
        return photos.page == Album::Lens;
    }
    bool open() const
    {
        return photos.page != Album::Closed;
    }
    bool has(int id) const
    {
        return id >= DistrictStart && id < SiteCount && !photos.shots[id - DistrictStart].empty();
    }
    void begin(int id, double look)
    {
        photos.show(id);
        photos.pose();
        yaw = look + 3.14159265359;
        age = 0;
        pose = Peace;
        blocked = false;
    }
    Pos mark(Pos p, bool player) const
    {
        return p + right(yaw) * (player ? .305 : -.305);
    }
    static constexpr double radius = 2.24;
    void aim(Camera& camera, Pos feet, double z, double aspect) const
    {
        // Album crop is 3:2 and at most 80% of the full frame height.
        double height = 1.53 + .018 * photos.zoom;
        double span = pose == Peace ? 1.65 - .095 * photos.zoom : 1.56 - .14 * photos.zoom;
        camera.view(at(feet + forward(yaw) * radius, z + 1.62), at(forward(yaw) * (-radius), height - 1.62),
                    aspect, radius * std::min(2 * aspect, 2.4) / span);
    }
};
