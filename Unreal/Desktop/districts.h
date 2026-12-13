#pragma once
#include "Dispatch.h"

// Order matches Districts.inl. Keep these bits stable across saved careers.
struct DistrictJournal
{
    struct Entry
    {
        const char *title, *benefit, *speaker, *line1, *line2;
    };
    static constexpr Entry entries[] = {
        {"새벽의 불빛", "고시원 화재 조기 감지", "수험생", "잠든 날도 불을 켜 둬요.", "빈방으로 잡힐까 봐요."},
        {"빈자리", "자율 주차로 골목 확보", "주차 관리원", "차 댈 곳이 늘었죠.", "제 의자는 치웠더군요."},
        {"쉼표의 길이", "법정 실시간 자동 기록", "속기사", "말은 한 자도 안 틀려요.",
         "한참 운 건 어디에 쓰죠?"},
        {"두 번째 호수", "석촌호수 혼잡 분산", "호숫가 사진사", "다들 한산할 때 와요.",
         "우연히 만날 일이 없죠."},
        {"장 마감", "연금 손실 조기 경보", "퇴직자", "손해 보기 전에 팔았죠.", "그게 우리 공장 주식이었어요."},
        {"최단 경로", "용산역 환승 동선 단축", "짐 보관소 직원", "딸이 만든 길 안내예요.",
         "우리 가게는 늘 건너뛰죠."},
        {"손때", "고궁 목재 손상 예측", "단청장", "썩은 곳은 기막히게 찾아요.", "옛 칼자국도 지우라네요."},
        {"노출 시간", "충무로 사진 자동 복원", "현상소 주인", "엄마 얼굴이 또렷해졌어요.",
         "저렇게 웃던 분은 아닌데."},
        {"첫 곡", "신인 음악가 맞춤 추천", "홍대 기타리스트", "처음으로 객석이 꽉 찼죠.",
         "다들 후렴만 알고 왔어요."},
        {"오른손", "성수 의수 고장 예측", "구두 장인", "이 손으로 다시 일해요.", "일한 시간은 회사도 알죠."},
        {"면접 연습", "채용 편견 자동 점검", "취업 준비생", "이름은 가려 준대요.", "그런데 말투도 바꾸래요."},
        {"저녁 바람", "한강 수위 실시간 예측", "뱃사공", "경보 덕에 동생이 살았죠.", "해제는 왜 늘 늦을까요."},
        {"한 벌의 값", "원단 낭비 최소화", "재단사", "버리는 천이 거의 없어요.", "조각보 수업은 접었고요."},
        {"늦은 안부", "독거 가구 이상 징후 감지", "생활지원사", "알람이 울려야 찾아가요.",
         "별일 없는 날이 더 외로운데."},
        {"다시 읽는 편지", "옛 필체 자동 해독", "기록 연구원", "할아버지 일기를 읽었어요.",
         "가려 둔 줄까지 전부요."},
        {"마지막 버스", "심야 수요 맞춤 배차", "간호사", "야근해도 집에 갈 수 있죠.",
         "그래서 야근이 더 늘었어요."},
        {"조용한 활주로", "항공기 소음 분산", "공항 옆 주민", "평균 소음은 줄었대요.",
         "우리 집 위로 몰렸나 봐요."},
        {"출입증", "공장 사고 위험 사전 감지", "설비 기사", "졸린 날 문을 막아 줘요.",
         "그날은 무급이더라고요."},
        {"작은 주문", "공동 배송비 절감", "부품상", "배송료가 반으로 줄었죠.", "낱개 주문은 못 받아요."},
        {"대역", "목동 방송 음성 복구", "라디오 진행자", "목을 다쳐도 방송은 나가요.",
         "제 복귀 날짜만 없어요."},
        {"산책 친구", "보행 로봇 낙상 예방", "북한산 등산객", "다시 산에 오르게 됐어요.",
         "정상은 허가가 안 난대요."},
        {"계단 위의 약국", "언덕길 무인 약 배달", "약사", "비 오는 날에도 약이 가요.",
         "얼굴빛은 볼 수 없어요."},
        {"쉼터", "폭염 대피소 자동 개방", "경비원", "밤새 냉방을 해 줘요.", "주소 없는 분은 못 들어가요."},
        {"수선비", "중고 옷 수명 예측", "수선집 주인", "멀쩡한 옷은 덜 버려요.",
         "아버지 코트는 수명 끝이래요."},
        {"다음 숲", "가로수 병충해 조기 진단", "수목 관리사", "옆 나무들은 살렸어요.",
         "벨 때는 제 도장이 필요했죠."}};
    static constexpr int count = SiteCount - DistrictStart;
    static_assert(std::size(entries) == count);
    static constexpr unsigned mask = (1u << count) - 1;
    unsigned collected = 0;
    int target = -1, latest = -1;
    double notice = 0;
    static const Entry& entry(int site)
    {
        return entries[site - DistrictStart];
    }
    static Pos stop(int site)
    {
        return assignment(site).guide.front();
    }
    static unsigned bit(int site)
    {
        return 1u << (site - DistrictStart);
    }
    bool owns(int site) const
    {
        return (collected & bit(site)) != 0;
    }
    int total() const
    {
        int n = 0;
        for (unsigned bits = collected; bits; bits &= bits - 1)
            ++n;
        return n;
    }
    void cancel()
    {
        target = -1;
        notice = 0;
    }
    int finish()
    {
        int site = target;
        target = -1;
        return collect(site);
    }
    int collect(int site)
    {
        if (site < DistrictStart || site >= SiteCount || owns(site))
            return 0;
        collected |= bit(site);
        latest = site;
        notice = 8;
        return collected == mask ? 28000 : 3000;
    }
};
