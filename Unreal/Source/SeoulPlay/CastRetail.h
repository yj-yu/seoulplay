#pragma once
#include "CastActing.h"
#include "CastEmotion.h"
#include "CastFolio.h"

namespace SeoulCast::Retail
{
// Local X is along the window as seen from the pavement. The counter
// occupies y=3.13. Keep the shoes, body and working hand behind its lip.
struct Station
{
    float x;
    unsigned fabric, uniform;
    Kit kit;
    bool late;
};
constexpr Station counters[] = {
    {-.46f, 0x94634e, 4, Kit::Pass, false},  // portrait prints
    {-1.79f, 0x90654d, 0, Kit::Apron, true}, // vinyl
    {.57f, 0xe6e5d9, 6, Kit::Pass, true},    // pharmacy
    {-.49f, 0x536277, 6, Kit::Pass, false},   {-1.45f, 0xf2e5d0, 0, Kit::Apron, true},
    {-.54f, 0x626d4b, 0, Kit::Apron, false},  {.50f, 0x99bdd2, 4, Kit::Pass, false},
    {-1.86f, 0xb58c5b, 0, Kit::Apron, false}, {-1.86f, 0x416754, 0, Kit::Apron, true},
    {-.54f, 0xe4d1a9, 0, Kit::Apron, true},   {-.49f, 0x6f7789, 6, Kit::Pass, false},
    {1.51f, 0x906877, 4, Kit::Pass, true},    {.61f, 0x60848e, 4, Kit::Apron, false},
    {-1.48f, 0xc1bcab, 6, Kit::Pass, false},  {2.32f, 0xc17a4d, 0, Kit::Apron, true},
    {-.61f, 0x966c53, 4, Kit::Apron, false},
};
static_assert(std::size(counters) == 16);
constexpr double Depth = 3.756;
constexpr double HalfWidth = .86;
constexpr double HalfHeight = 1.14;
constexpr double FrameCenter = 1.05; // 90 mm below the floor protects filtered shoes

struct Shift
{
    unsigned person = Commuter, style = 0;
    double scale = 1., heading = 0., neck = 0.;
    Acting::Hands hands{};
    Folio item{};
    Expression face{};
    Motion motion{};

    static Shift sample(unsigned shop, unsigned seed, double clock, double toObserver, double distance)
    {
        const Station& counter = counters[shop];
        Shift s;
        // Locals moonlight in different uniforms. Use a persistent roster
        // per address, independent of time, load order and camera direction.
        s.person = Commuter + (shop * 19u + seed * 7u + seed / 17u) % CommuterCount;
        unsigned slim = outfitFor(s.person) & 1u;
        s.style = counter.uniform + slim;
        s.scale = .977 + .005 * (seed % 11) - .036 * slim;
        const double t = clock * (.873 + .013 * (seed % 19)) + .58 * seed;
        const double sw = std::sin(t * .68);
        // Look down to sort, turn toward the till, look up as a passerby
        // crosses the door. Keep the head and eyes on different rhythms.
        auto up = Motion::ease((std::cos(t * .621) - .27) / .65);
        const double connection = up * Motion::ease((12. - distance) / 5.);
        const double check = Motion::ease((std::sin(.846 * t) - .18) / .69);
        const double away = (seed & 1u ? 1. : -1.);
        s.heading = away * (.145 + .31 * check);
        auto& m = s.motion;
        m = Motion::sample(0., 0., 0., 4., s.scale, clock, s.style, 0.);
        Acting::stand(m, s.person, clock, connection);
        m.lean = -.102 + .085 * up + .017 * std::sin(t);
        m.twist += away * (.081 * check - .055 * sw);
        s.item = Folio::select(shop);
        const bool reading = s.item.width != 0.f;
        // At the record deck a sleeve comes up over the turntable and
        // returns to its crate. Narrow order pads sit lower in the hands.
        const double review = Motion::ease(.28 + .68 * check + .152 * sw + .13 * std::cos(.92 * t));
        const double lift = (shop == 1 ? .59 : .34) + (shop == 1 ? .41 : .66) * review;
        double down = reading ? -.553 + .146 * lift : -.272;
        m.headPitch = down * (1. - up) + .029 * sw;
        s.neck = away * (.224 * check - .04) + .074 * std::cos(.491 * t);
        if (reading)
            s.neck *= .24;
        const double direct = toObserver - s.heading - m.twist;
        s.neck += (std::clamp(direct, -.73, .73) - s.neck) * connection;
        s.face = Expression::sample(clock, seed, false, false);
        s.face.hair = HairMotion::sample(clock, seed, 0., 0., 0., 4., false);
        Acting::idleFace(s.face, s.person, clock, false, connection);
        s.face.attend(std::clamp(direct - s.neck, -.35, .35) * connection + (reading ? .028 : .044) * sw,
                      (reading ? -.182 : -.089) * (1. - up));
        double focus = distance / s.scale;
        if (reading)
            focus = .53 + (focus - .53) * up;
        s.face.focus(focus, s.neck);
        bindCollar(s.face, m.headPitch, s.neck, m.counterRoll);

        if (reading)
        {
            s.item.hold(m, s.hands, slim, lift);
            return s;
        }
        for (int i = 0; i < 2; ++i)
        {
            double side = i ? 1. : -1.;
            double pulse = .5 + .5 * std::sin(2.68 * t + .88 * i);
            double reaching = (1. - .62 * up) * (side == away ? check : 1. - check);
            m.armBias[i] += .21 + .231 * reaching + .071 * pulse - m.shoulder(i);
            m.bendBias[i] += .856 + .341 * reaching + .079 * sw - m.elbow(i);
            m.spread[i] = side * (.109 + .14 * reaching);
            m.inward[i] = -side * (.296 + .142 * pulse);
            auto& p = s.hands.palm[i];
            p.twist = side * (.76 + .142 * pulse);
            p.pitch = -.207 - .19 * pulse;
            p.curl = .24 + .32 * reaching + .279 * pulse;
        }
        return s;
    }
};
} // namespace SeoulCast::Retail
