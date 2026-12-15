#pragma once
#include "StreetSim.h"

namespace SeoulCast
{
// Fixed addresses for the 25 district contacts. Both renderers place the
// same contact at the same doorway independently of streamed pedestrians.
struct Locations
{
    struct Spot
    {
        AfterRain::Pos arrival, resident;
    };
    // Fixed world positions, independent of crowds and streaming order.
    static constexpr Spot spots[] = {
        {{-2316.438, -9727.935}, {-2339.243, -9724.949}},   // Gwanak-gu
        {{6014.306, -5391.520}, {5991.900, -5396.712}},     // Gangnam-gu
        {{4798.297, -9144.252}, {4775.825, -9149.149}},     // Seocho-gu
        {{11273.336, -5719.479}, {11252.074, -5728.250}},   // Songpa-gu
        {{-7168.681, -4421.549}, {-7164.072, -4399.016}},   // Yeongdeungpo-gu
        {{1041.595, -3798.451}, {1031.625, -3777.724}},     // Yongsan-gu
        {{111.505, 856.615}, {88.749, 859.953}},            // Jongno-gu
        {{1786.297, -292.952}, {1787.844, -315.900}},       // Jung-gu
        {{-6702.170, -102.355}, {-6680.378, -95.000}},      // Mapo-gu
        {{5149.622, -357.526}, {5150.197, -334.533}},       // Seongdong-gu
        {{-3347.799, -6037.776}, {-3347.497, -6014.778}},   // Dongjak-gu
        {{9278.536, -3067.945}, {9276.311, -3045.053}},     // Gwangjin-gu
        {{5408.356, 819.892}, {5429.947, 811.967}},         // Dongdaemun-gu
        {{6931.541, 9783.737}, {6953.656, 9790.056}},       // Nowon-gu
        {{-3682.755, 1409.130}, {-3685.044, 1386.245}},     // Seodaemun-gu
        {{3397.182, 2517.679}, {3381.187, 2534.207}},       // Seongbuk-gu
        {{-11356.459, -1699.302}, {-11369.702, -1718.107}}, // Gangseo-gu
        {{-7938.806, -7964.536}, {-7958.153, -7976.973}},   // Guro-gu
        {{-7262.269, -12240.287}, {-7240.297, -12233.486}}, // Geumcheon-gu
        {{-9830.822, -5555.991}, {-9809.682, -5546.931}},   // Yangcheon-gu
        {{-4394.984, 3900.065}, {-4417.937, 3901.536}},     // Eunpyeong-gu
        {{4277.765, 8041.357}, {4292.622, 8058.915}},       // Gangbuk-gu
        {{6031.764, 11421.085}, {6033.823, 11443.993}},     // Dobong-gu
        {{10155.823, 4404.324}, {10137.998, 4389.789}},     // Jungnang-gu
        {{12838.353, -4076.904}, {12858.126, -4088.653}},   // Gangdong-gu
    };
    static constexpr unsigned seed(int site)
    {
        return (unsigned(site) * 0x27530u) | (site == 18 ? 14u : unsigned(site % 12));
    }
    static constexpr double scale(unsigned id) { return .93 + (id % 13) * .01; }
};
} // namespace SeoulCast
