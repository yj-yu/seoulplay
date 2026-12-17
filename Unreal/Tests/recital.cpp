#include "../Desktop/acoustic_shell.h"
#include "../Desktop/recital_audio.h"
#include <cassert>
#include <set>
#include <iostream>
using namespace std;

int main()
{
    const auto m = AcousticShell::build();
    assert(m.indices.size() > 92000);
    for (size_t i = 0; i < m.indices.size(); i += 3)
    {
        auto at = [&](int j) {
            const auto& v = m.vertices.at(m.indices.at(i + j));
            Point p = v.p;
            assert(p.x * p.x + p.z * p.z < 48.f && p.h < 7.2f && p.h >= -1.8f);
            return V{p.x, p.z, p.h};
        };
        V a = at(0), b = at(1), c = at(2), n = (b - a).cross(c - a);
        assert(n.dot(n) > 1.e-17);
    }
    for (int i = 0; i < 24; i++)
    {
        Pos u{cos(6.283 * i / 24), sin(6.283 * i / 24)};
        for (auto x : Resonance::head)
        {
            assert(!Resonance::clear(x + u * .8));
            assert(Resonance::clear(x + u * 1.01));
        }
    }
    constexpr int hz = RecitalAudio::hz;
    set<uint64_t> waveforms;
    for (int n = -3; n < 40; ++n)
    {
        Resonance r;
        r.restore(n);
        assert(r.save() == (((n >= 9 && n <= 15) || (n >= 17 && n <= 23)) ? n : 0));
        if (!r.save())
            continue;
        assert(!r.inside());
        r.enter(2., 1.);
        int signedMix = r.mask;
        assert(r.save() == n && r.saved == signedMix);
        r.feet = {};
        r.listen();
        assert(r.archive() && r.page == Resonance::Master);
        r.toggle();
        assert(r.save() == n);
        r.toggle();
        r.publish();
        assert(r.save() == n && r.active(r.source));
        for (int j = 0; j < 16; j++)
        {
            r.next((j % 2) * 2 - 1);
            assert(r.active(r.source));
        }
        auto samples = [&](int block, bool train, bool mute) {
            RecitalAudio mixer;
            vector<float> out(hz * 16);
            for (int i = 0; i < hz * 8; i += block)
            {
                int count = min(block, hz * 8 - i);
                mixer.render(r, train, double(i) / hz, {1, 0}, mute, out.data() + 2 * i, count);
            }
            return out;
        };
        vector<float> music = samples(2400, false, false);
        assert(samples(743, false, false) == music);
        if (n == 9)
        {
            auto silent = samples(199, false, true);
            for (auto v : silent)
                assert(v == 0);
        }
        uint64_t fingerprint = 0;
        double sum = 0, peak = 0;
        for (auto v : music)
        {
            assert(std::isfinite(v) && abs(v) < .85);
            sum += v * v;
            peak = max(peak, abs(double(v)));
            fingerprint = fingerprint * 1315423911u + unsigned(int(v * 2147483647.));
        }
        assert(sum > 170 && peak > .063);
        waveforms.insert(fingerprint);
        int touched = 0;
        for (int j = 0; j < 480; ++j)
            touched |= r.strikes(j / 60., (j + 1) / 60., false);
        assert(touched == signedMix);
        r.turn(Resonance::Outside);
        auto train = samples(2304, r.release == Resonance::Relay, false);
        assert((train == vector<float>(train.size())) == (r.release == Resonance::Original));
        if (r.release == Resonance::Relay)
        {
            int hits = 0;
            for (int j = 0; j < 480; ++j)
                hits |= r.strikes(j / 60., (j + 1) / 60., true);
            assert(hits == signedMix);
        }
        else
            assert(!r.strikes(0., 8., true));
    }
    assert(waveforms.size() == 14);
    cout << m.indices.size() / 3 << " non-degenerate acoustic shell triangles. " << waveforms.size()
         << " editions, exact block-independent audio, carriage, haptics and malformed saves OK\n";
}
