#pragma once
#include "NightService.h"

// On-board state is local to a ride. Only an arrival can stamp a ticket
// or commit the clinic decision. Leaving early never spends a fare.
struct NightRide
{
    using Pos = Metro::Pos;
    using Flow = Metro::Flow;
    enum Page
    {
        Away,
        Board,
        Calling,
        Doors,
        Closing,
        Running,
        Talk,
        Check,
        Vote,
        Collect,
        Leaving,
        Arrive,
        Letter
    };
    enum Finding
    {
        Undecided,
        Hand,
        Express
    };
    enum View
    {
        Seat,
        Aisle,
        Window,
        Street,
        Views
    };
    static constexpr int nurse = Metro::DistrictStart + 15;
    static constexpr int pay = 8700;
    static constexpr const char* names[] = {"강남역", "해온의원", "신논현역", "논현역"};
    static constexpr const char* subtitle[] = {"강남역 11번 출구", "해온의원 야간진료", "신논현역 환승",
                                               "논현역 회차지"};
    static constexpr double window = 30.5;
    // Sixteen bits, one for every possible stop pair (four diagonal
    // entries unused). The two directions have distinct stamps.
    unsigned trips = 0;
    int policy = Undecided, report = 0;
    bool answered = false;
    static constexpr unsigned ticket(int from, int to) { return 1u << ((from % 4) * 4 + to % 4); }
    bool stamped(int from, int to) const { return trips & ticket(from, to); }
    unsigned save() const
    {
        return trips | (unsigned(policy) << 16) | (unsigned(report) << 18) | (unsigned(answered) << 21);
    }
    void restore(unsigned word)
    {
        constexpr unsigned valid = 0xFFFFu ^ (1u | 1u << 5 | 1u << 10 | 1u << 15);
        trips = word & valid;
        int answer = int((word >> 16) & 3);
        bool validChoice = (trips & (ticket(0, 2) | ticket(0, 3))) && answer != 3;
        policy = validChoice ? answer : 0;
        report = policy ? int((word >> 18) & 7) : 0;
        answered = policy && bool(word & (1u << 21));
    }

    Page page = Away;
    Metro::RiverStops::Motion path;
    // The clinic's signed test is a separate record. A passenger can
    // still choose to apply the historic vote on an individual ticket.
    int requestSignal = 0;
    bool honor = true;
    int from = 0, to = 0, stage = 0, focus = 0, draft = 0, seen = 0, camera = 0;
    bool passenger = false, hidden = false, pickedUp = false, newChoice = false, firstTrip = false,
         committed = false;
    double age = 0., elapsed = 0., announcement = 0., roll = 0.;
    double yaw = 0., pitch = 0., sway = 0., rate = 0., readTime = 0.;
    Pos origin{};
    double beforeYaw = 0., beforeTilt = 0.;
    std::vector<Metro::Flow::Car> visible;
    Metro::Flow::Car vehicle{};
    bool open() const { return page != Away; }
    bool active() const { return open() && page != Board && page != Letter; }
    bool aboard() const { return active() && page != Calling && page != Doors; }
    bool reviewing() const { return page == Check || page == Vote; }
    bool speaking() const { return page == Talk || (page == Check && focus == 2); }
    bool inCabin() const
    {
        return speaking() || (page == Check && !focus) || page == Collect || page == Closing ||
               page == Leaving || (page == Running && camera != Street);
    }
    bool mobile() const
    {
        return page == Running || page == Doors || page == Calling || page == Collect || page == Closing ||
               page == Leaving;
    }
    int platform() const
    {
        if (page == Arrive)
            return to;
        if (page == Collect || page == Leaving)
            return 1;
        if (page == Calling || page == Doors || page == Closing)
            return from;
        return -1;
    }
    void look(double dx, double dy)
    {
        if (page != Running)
            return;
        yaw = std::clamp(yaw + dx, -2.19, 2.19);
        pitch = std::clamp(pitch + dy, -1., 1.);
    }
    bool paused() const { return page == Check || page == Vote || page == Talk; }
    int dir() const { return Metro::RiverStops::stops[from].sign(); }
    bool terminal() const { return Metro::RiverStops::stops[from].terminal(); }
    bool holdsStory() const { return from == 0 && to >= 2 && to <= 3; }
    bool investigating() const { return holdsStory() && !policy && !draft; }
    bool updated() const { return holdsStory() && requestSignal && policy && honor && !draft; }
    bool stopping() const { return updated() || (draft ? draft : policy) == Hand; }
    static Pos meeting() { return Metro::RiverStops::stops[1].at(2.116, .978); }
    bool pocketCall() const { return requestSignal == 1 && honor && !pickedUp; }
    bool workerWaiting() const
    {
        return aboard() && holdsStory() && !pickedUp && path.t > Metro::RiverStops::stopLine(1) - 65. &&
               path.t < Metro::RiverStops::stopLine(1) + 44.;
    }
    bool shouldMeet() const { return holdsStory() && !pickedUp && (investigating() || stopping()); }
    int destination() const { return shouldMeet() ? 1 : to; }
    int displayStop() const { return investigating() && !reviewing() ? to : destination(); }
    // First eight rows of the on-board display are stop destinations.
    // Remaining rows are physical passenger notices on the cabin LCD.
    int monitor() const
    {
        if (reviewing())
            return requestSignal == 1 ? 16 : requestSignal == 2 ? 17 : 8;
        if (page == Arrive)
            return 9;
        if (page == Doors || page == Calling)
            return 10;
        if (page == Closing || page == Leaving)
            return 11;
        if (page == Collect)
            return requestSignal == 1 && honor ? 18 : 12;
        if (path.waiting)
            return 13;
        if (holdsStory() && announcement > 0. && !pickedUp && draft)
            return stopping() ? 14 : 15;
        return displayStop();
    }
    bool isService(const Metro::Flow::Car& car) const
    {
        return active() && car.bus && car.lane == Metro::RiverStops::serviceLane;
    }
    const auto& stop() const { return Metro::RiverStops::stops[from]; }
    const auto& end() const { return Metro::RiverStops::stops[to]; }
    struct Line
    {
        const char* first;
        const char* second;
    };
    Line lines(int history) const
    {
        if (requestSignal && page == Check)
            return {"검사는 끝났어요. 차윤 씨가 직접 버스를 불렀대요.",
                    "도착 예정 시각은 그대로예요. 오늘도 제겐 이 차 한 대뿐이에요."};
        if (requestSignal && honor && passenger && pickedUp)
            return requestSignal == 1 ?
                Line{"주머니 안에서 두 번 눌렀어요. 기사님 쪽에는 번호 하나만 떴대요.",
                     "한 손이 안 움직일 땐 누가 그 번호를 눌러 주죠?"} :
                Line{"손을 다 펴기도 전에 정차등이 켜졌어요. 같은 조 언니도 이걸 쓴대요.",
                     "내일은 그냥 인사를 해 보려고요. 내릴 사람한테요."};
        if (updated() || (honor && requestSignal && draft == Hand))
            return pickedUp ? Line{"차윤 씨가 빌려 간 우산을 돌려줬어요. 여기 제 발밑에 있어요.",
                                   "저랑 다섯 명은 환승을 놓쳤어요. 다음엔 그 시간표도 고칠 수 있을까요?"}
                            : Line{"신호가 왔대요. 오늘은 해온의원에 서요.",
                                   "한이 멈출 사람을 찾았네요. 놓칠 사람도 알고 있고요."};
        if (page == Check)
            return {"저 주황색 소매 보여요? 야간 청소 끝낸 차윤 씨예요.",
                    "그런데 오늘 나한테도 시간이 딱 이 차 한 대예요."};
        if (passenger && pickedUp)
            return {"의수 바꾸고 나서 손바닥을 대면 자꾸 다른 사람이라네요.",
                    "기사님이 절 봐 주셨어요. 먼저 타신 분들은 몇 시에들 들어가세요?"};
        if (holdsStory() && (draft || policy))
        {
            if (stopping())
                return pickedUp ? Line{"같이 일한 지 두 해 만에 처음 옆에 앉았어요.",
                                       "택시비를 보태 준대요. 그럼 저는 오늘도 아이가 잠든 뒤에 들어가겠네요."}
                                : Line{"기사님이 차를 세운대요. 제 환승표는 벌써 회색으로 바뀌었어요.",
                                       "아이한테 먼저 자라고 해야겠네요. 정말 기다리겠다면 어쩌죠."};
            return {"어제는 저한테도 불이 꺼진 채 지나갔어요. 오늘은 딱 맞춰 주네요.",
                    "문제는 그때도 여기, 한 칸이 비어 있었다는 거예요."};
        }
        if (history == 1)
            return {"그때 근무표를 연결한 뒤로 네 번이나 막차를 탔어요.",
                    "어젠 병동에서 묻더라고요. 퇴근하고 웬일로 반대편 차를 탔냐고."};
        if (history == 2)
            return {"그때 우리 둘이 택시 탔던 거 기억나요? 오늘은 손으로 예약했어요.",
                    "장갑 벗는 사이 또 늦을까 봐 마지막 병실부터 먼저 돌았거든요."};
        return {"우리 병동에서 저만 애가 잠들기 전에 집에 도착해요.",
                "한이 막차 시간까지 맞춰 주거든요. 그 아홉 분이 참 길어요."};
    }
    void change(Page next)
    {
        page = next;
        age = 0.;
        hidden = false;
    }
    void angle(int view)
    {
        camera = view;
        yaw = pitch = 0.;
    }
    void openAt(int id, Pos p, double look, double tilt, int notice = 0)
    {
        unsigned memory = save();
        *this = {};
        restore(memory);
        requestSignal = notice;
        from = id;
        to = terminal() ? id : id == 0 ? 2 : id == 7 ? 6 : id + dir();
        origin = p;
        beforeYaw = look;
        beforeTilt = tilt;
        change(Board);
    }
    void choose(int step)
    {
        if (step != 1 && step != -1)
            return;
        if (page == Board && !terminal())
        {
            do
            {
                int next = to / 4 * 4 + (to % 4 + step + 4) % 4;
                to = next;
            } while ((to - from) * dir() <= 0);
        }
        else if (page == Check)
        {
            focus = (focus + step + 3) % 3;
            age = 0.;
            readTime = 0.;
        }
        else if (page == Talk && pickedUp)
        {
            passenger = !passenger;
            age = 0.;
        }
        else if (page == Vote)
        {
            stage = stage == Hand ? Express : Hand;
        }
    }
    void request()
    {
        if (page != Board || terminal())
            return;
        path.pullIn(from);
        change(Calling);
    }
    bool ready() const { return page == Doors && age >= .82; }
    double door() const
    {
        using Metro::RiverStops::ease;
        if (page == Doors || page == Arrive || page == Collect)
            return ease(age / .82);
        if (page == Closing || page == Leaving)
            return 1. - ease(age / .82);
        return 0.;
    }
    void board()
    {
        if (!ready())
            return;
        change(Closing);
        angle(Seat);
    }
    bool confirm()
    {
        if (page != Vote || (stage != Hand && stage != Express))
            return false;
        draft = stage;
        change(Running);
        angle(Window);
        announcement = 4.;
        return true;
    }
    void acknowledge()
    {
        if (page == Check)
        {
            seen |= 1 << focus;
            readTime = 1.7;
        }
    }
    void question()
    {
        if (page == Check && seen)
        {
            stage = Hand;
            change(Vote);
        }
    }
    void talk()
    {
        if (page == Running)
        {
            passenger = pickedUp;
            change(Talk);
        }
        else if (page == Talk)
            change(Running);
    }
    bool receive()
    {
        if (page != Board || !policy)
            return false;
        bool fresh = !answered;
        answered = true;
        change(Letter);
        return fresh;
    }
    // Pays exactly once on the first through journey that
    // resolves the clinic incident, regardless of the chosen policy.
    int arrive()
    {
        if (page != Arrive || committed)
            return 0;
        committed = true;
        bool first = !stamped(from, to);
        trips |= ticket(from, to);
        firstTrip = first;
        if (holdsStory() && draft && !policy)
        {
            policy = draft;
            report = seen;
            newChoice = true;
            return pay;
        }
        return 0;
    }
    void close()
    {
        change(Away);
        visible.clear();
    }
    void advance(double dt, const std::vector<Metro::Signal>& lamps, double now)
    {
        using namespace Metro::RiverStops;
        age += dt;
        readTime = std::max(0., readTime - dt);
        if (!active() || paused())
            return;
        elapsed += dt;
        announcement = std::max(0., announcement - dt);
        if (page == Calling)
        {
            if (path.advance(stopLine(from), dt, lamps, now))
                change(Doors);
        }
        else if (page == Closing || page == Leaving)
        {
            if (age > 1.14)
            {
                change(Running);
                announcement = 3.42;
                angle(Seat);
            }
        }
        else if (page == Running)
        {
            bool at = path.advance(stopLine(destination()), dt, lamps, now);
            if (investigating() && path.t >= stopLine(1) - window)
            {
                change(Check);
                focus = 0;
            }
            else if (at)
            {
                announcement = 0.;
                if (shouldMeet())
                {
                    change(Collect);
                    angle(Window);
                }
                else
                    change(Arrive);
            }
        }
        else if (page == Collect && age >= 6.61)
        {
            pickedUp = true;
            change(Leaving);
        }
        if (page != Running && page != Calling)
            path.decel *= std::exp(-dt * 6.);
        // Damped pendulum under the longitudinal component of acceleration.
        double remain = std::min(dt, .25);
        while (remain > 1.e-7)
        {
            double h = std::min(remain, 1. / 120.);
            rate += h * (path.decel * 6.5 - 38. * sway - 2.71 * rate);
            sway += rate * h;
            remain -= h;
        }
        roll = std::clamp(.005 * std::sin(path.travel * .91) * path.speed / 12. + .036 * sway, -.018, .018);
    }
    // Skip only the road ahead. The driver cannot skip the observation,
    // the decision itself, the passenger boarding, or the final receipt.
    void shorten()
    {
        using namespace Metro::RiverStops;
        if (page == Calling)
        {
            path.t = stopLine(from);
            path.speed = 0.;
            change(Doors);
            return;
        }
        if (page != Running)
            return;
        double target = stopLine(destination());
        double landing = target - dir() * (investigating() ? window + 1. : 19.);
        double distance = dir() * (landing - path.t);
        if (distance < .6)
            return;
        path.t = landing;
        path.travel += distance;
        path.speed = investigating() ? 11. : 8.5;
        path.waiting = false;
        path.decel = 0.;
        announcement = 0.;
    }
    Pos center() const { return active() ? Metro::RiverStops::track(path.t, path.dir) : origin; }
    void sync(const Metro::Surface& world, const Flow& traffic)
    {
        if (!active())
            return;
        vehicle = Metro::RiverStops::chassis(world, path.t, path.dir, path.speed, path.travel);
        visible.clear();
        Pos f = vehicle.path.axis;
        for (const auto& c : traffic.cars)
        {
            Pos v = c.p - vehicle.p;
            double a = Flow::dot(v, f), b = std::abs(v.x * f.y - v.y * f.x);
            // Reserve the outside lane for the service. Keep vehicles from
            // overlapping the passenger cabin when the source tile changes.
            if (std::abs(c.h - vehicle.h) < 3.2 && b < 2.72 && a > -13. - c.half() && a < 28. + c.half())
                continue;
            visible.push_back(c);
        }
        visible.push_back(vehicle);
    }
};
