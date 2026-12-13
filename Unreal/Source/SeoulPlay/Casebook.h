#pragma once
#include "Metro.h"
namespace Metro
{
struct Lead
{
    int site;
    const char* title;
    const char* note;
};
inline constexpr Lead leads[] = {
    {16, "충무로의 빈 봉투", "주거 AI ‘한’은 빈집이라 했다. 미라의 필름엔 저녁 밥상이 있다."},
    {15, "두 번째 도장", "종로 인쇄소의 주문서엔 같은 집의 이사 동의서가 두 장 있다."},
    {14, "떠나지 않은 사람", "용산의 세입자는 이삿짐을 싼 적도, 동의서에 서명한 적도 없다."},
    {17, "지워진 인터뷰", "마포의 라디오 작가가 방송에서 잘린 증언을 복원했다."},
    {23, "다섯 집의 이름", "서대문의 상담소에서 대조한 다섯 장의 서명이 모두 같다."},
    {29, "반송 우편", "은평의 반송함에 보증금 반환 통지서가 수북하다."},
    {30, "옥탑의 영수증", "강북의 옥탑방 세입자가 영수증 뒷면에 차량 번호를 적었다."},
    {31, "새벽 운행표", "도봉의 이삿짐 로봇은 열세 번을 다녀왔다. 적재량은 매번 0kg."},
    {22, "열쇠 꾸러미", "노원 관리인은 빈집 열쇠를 청람개발 직원에게 넘겼다고 한다."},
    {24, "장학금 장부", "성북의 장학재단 장부에 사라진 보증금과 같은 금액이 보인다."},
    {21, "원단 사이", "동대문의 재단사가 원단 속에 밀린 임금 명세서를 숨겨 뒀다."},
    {32, "마지막 야간조", "중랑의 봉제 작업장에 붙은 폐업 공고가 어제 날짜다."},
    {20, "한강의 건너편", "광진의 이삿짐 기사는 폐업한 공장 설비가 아직 돈다고 했다."},
    {18, "불이 켜진 층", "성수 공장 노동자의 의수에는 지워진 야간 근무 기록이 남았다."},
    {33, "사라진 열두 시간", "강동의 노무사가 출근표와 급여대장 사이의 공백을 찾아냈다."},
    {12, "모델하우스", "송파의 분양 전단 속 공원은 아직 사람들이 사는 골목이다."},
    {10, "유리 회의실", "청람회는 ‘한’의 판정 기준을 바꿨다. 전기를 아끼면 빈집이 됐다."},
    {11, "보류된 감정서", "서초의 감정평가사가 반려된 원본 한 부를 남겨 뒀다."},
    {19, "빈 강의실", "동작의 고시원 철거 명단에 취업 준비생 쉰 명이 빠져 있다."},
    {9, "다시 찍은 골목", "관악에서 같은 구도로 찍은 두 사진의 촬영일이 뒤바뀌었다."},
    {27, "낡은 사원증", "금천의 제보자가 미라에게 청람회 회계팀 사원증을 맡겼다."},
    {26, "복구된 명단", "구로의 정비사가 복원한 판정 이력에 스물다섯 구가 다 나온다."},
    {28, "편집실의 밤", "목동의 기자가 자정 뉴스에 쓸 자료의 출처를 물었다."},
    {25, "출발 전 통화", "강서에서 떠나려던 회계 담당자가 마지막으로 증언을 남겼다."},
    {13, "여의도 0시", "국회 앞에 미라가 기다린다. 이제 누구에게 원본을 맡길까."}};
static_assert(sizeof(leads) / sizeof(*leads) == SiteCount - DistrictStart);
inline constexpr const char* chapters[] = {"사라진 세입자", "돌아오지 않은 돈", "야간 노동자",
                                           "청람회의 설계도", "자정의 보도"};
struct Casebook
{
    int done = 0, choices = 0, press = 0;
    void restore(int n, int decisions, int bits)
    {
        done = std::clamp(n, 0, 25);
        choices = std::clamp(decisions, std::max(0, (done - 1) / 5), done / 5);
        press = bits & ((1 << choices) - 1);
    }
    bool decide() const
    {
        return done > choices * 5 + 4;
    }
    bool ended() const
    {
        return choices == 5;
    }
    int index() const
    {
        return std::min(24, done - int(decide()));
    }
    const Lead& lead() const
    {
        return leads[index()];
    }
    int publicity() const
    {
        int n = 0;
        for (int i = 0; i < choices; i++)
            n += (press >> i) & 1;
        return n;
    }
    bool choose(bool publish)
    {
        if (!decide())
            return false;
        if (publish)
            press |= 1 << choices;
        choices++;
        return true;
    }
    const char* ending() const
    {
        return publicity() >= 4   ? "특집 보도로 청람회가 드러났다. 미라는 증인들의 이사를 돕는다."
               : publicity() <= 1 ? "세입자들이 공동 소송을 냈다. 제보자의 이름은 끝까지 남지 않았다."
                                  : "보도와 증언이 맞물렸다. 주민들은 철거를 멈추고 협상에 들어갔다.";
    }
};
} // namespace Metro
