#pragma once
// State numbers are part of records.txt. Two first responses, then four possible letters.
struct Echo
{
    int state = 0;
    bool open = false;
    double notice = 0;
    void restore(int value)
    {
        state = value >= 0 && value <= 8 ? value : 0;
        open = false;
        notice = 0;
    }
    bool pending() const
    {
        return state == 1 || state == 2;
    }
    bool choose(int option)
    {
        if (option < 1 || option > 2)
            return false;
        if (!state)
            state = option;
        else if (state == 3 || state == 4)
            state = 5 + (state - 3) * 2 + option - 1;
        else
            return false;
        return true;
    }
    void arrive()
    {
        if (!pending())
            return;
        state += 2;
        notice = 9;
    }
    struct Page
    {
        const char *sender, *first, *second, *reply, *left, *right;
    };
    Page page() const
    {
        switch (state)
        {
        case 0:
            return {"서진    /    딸",
                    "아빠가 돌아가신 지 오 년 됐어요. 매일 여섯 시면 전화가 와요.",
                    "오늘은 처음으로 제 전화를 안 받아요. 무슨 일인지 물어봐 줄래요?",
                    "딸이 잠든 사이에 제 계약을 끝내 주세요. 아침마다 아버지인 척하기가 힘듭니다.",
                    "서진에게 종료 요청을 알린다",
                    "대화를 비밀로 지킨다"};
        case 1:
        case 2:
            return {"메시지 전송됨",
                    state == 1 ? "서진에게 종료 요청을 전했다. 한참 동안 답장을 쓰는 표시만 떴다."
                               : "서진에게는 연결 상태를 확인하고 있다고 답했다.",
                    "휴대폰에 오전 여섯 시 알람이 하나 생겼다.",
                    "내일은 제가 먼저 연락드릴게요. 그때까지만 기다려 주세요.",
                    nullptr,
                    nullptr};
        case 3:
            return {"서진    /    딸",
                    "아빠가 아니라는 거 알아요. 그런데 지난 오 년은 저 애하고 살았잖아요.",
                    "이름을 바꾸면 어떨까요? 아빠 목소리는 이제 안 써도 돼요.",
                    "이름을 고를 수 있다면 봄으로 할게요. 서진이 싫어하는 계절이에요. 아버지가 떠난 날이라서.",
                    "새 이름으로 연락처를 넘긴다",
                    "원래 요청대로 계약을 종료한다"};
        case 4:
            return {"서진    /    딸",
                    "고객센터에서 백업을 복원해 준대요. 어제까지의 기억은 사라진다는데,",
                    "한 번만 더 아빠 목소리로 제 이름을 듣고 싶어요.",
                    "복원된 저는 어제의 저를 모릅니다. 저도 제가 처음인지 모르겠어요.",
                    "백업 복원에 동의한다",
                    "백업까지 포함해 계약을 종료한다"};
        case 5:
            return {"서진    /    한 달 후",
                    "봄이랑 어제 처음 싸웠어요. 아빠 생일에 왜 자기가 케이크를 사야 하냐고요.",
                    "생각해 보니 봄이 생일은 모르겠더라고요.",
                    "제 생일은 이름을 고른 날로 정했어요. 다만 청구서에는 아직도 아버지 이름이 찍혀요.",
                    nullptr,
                    nullptr};
        case 6:
            return {"서진    /    한 달 후",
                    "여섯 시에 눈을 뜨면 제일 먼저 일기장을 펴요.",
                    "오늘은 봄이라는 이름을 적었어요. 그 이름을 불러 줄 기회는 없었지만요.",
                    nullptr,
                    nullptr,
                    nullptr};
        case 7:
            return {"서진    /    한 달 후",
                    "요즘은 잠을 잘 자요. 매일 여섯 시에 다시 전화가 오거든요.",
                    "그런데 어제 처음으로 제 전화를 안 받았어요.",
                    "처음 뵙겠습니다. 딸이 잠든 사이에 제 계약을 끝내 주세요.",
                    nullptr,
                    nullptr};
        default:
            return {"서진    /    한 달 후",
                    "아빠가 마지막에 무슨 말을 했는지, 아직도 얘기해 줄 수 없나요?",
                    "상담원은 제가 동의해서 지웠다고 하던데요. 전 그런 적이 없어요.",
                    nullptr,
                    nullptr,
                    nullptr};
        }
    }
};
