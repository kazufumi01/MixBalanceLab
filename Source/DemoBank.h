#pragma once
// MSN060 Demo material: the four StemSynth stems (Kick, Bass, Snare, Lead) plus Hi-Hat, Inst 1 (chords), Inst 2 (pad),
// Inst 3 (obligato) and a mixed Drum Loop. Every stem is a loop of the same length as StemSynth's (2 bars) and is
// calibrated to −16 LUFS, so Flat (all faders 0 dB) is equal loudness.
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "StemSynth.h"
#include "MeterDSP.h"
#include "Roles.h"
#include "DemoLevel.h"
#include <cmath>
#include <vector>

class DemoBank
{
public:
    static constexpr int kVar = StemSynth::kNumVariations;

    void prepare (double sampleRate)
    {
        fs = std::max (8000.0, sampleRate);
        synth.prepare (fs);
        static const double bpms[kVar] = { 96.0, 116.0, 84.0, 124.0, 92.0 };
        for (int v = 0; v < kVar; ++v)
        {
            const double beat = 60.0 / bpms[v];
            const int len = std::max (1024, (int) std::round (fs * beat * 8.0));
            lens[(size_t) v] = len;
            for (auto& b : ex[(size_t) v]) { b.setSize (2, len); b.clear(); }
            renderHat (v, beat, len);
            renderChords (v, beat, len);
            renderPad (v, beat, len);
            renderObligato (v, beat, len);
            // Drum Loop = Kick + Snare + Hi-Hat of this variation
            synth.setVariation (v);
            synth.resetPosition();
            auto& loop = ex[(size_t) v][4];
            for (int i = 0; i < len; ++i)
            {
                float l[4], r[4];
                synth.getSampleFrame (i, l, r);
                loop.setSample (0, i, l[0] + l[2] + ex[(size_t) v][0].getSample (0, i));
                loop.setSample (1, i, r[0] + r[2] + ex[(size_t) v][0].getSample (1, i));
            }
            for (int e = 0; e < 5; ++e) calibrate (ex[(size_t) v][(size_t) e], len);
        }
        // Output level of the Demo mix (2026-12-17): the eight default tracks at 0 dB faders sit at average -18 dBFS at most and
        // peak -6 dBFS at most (jpk-lab-core DemoLevel.h). The stems themselves stay at -16 LUFS: Flat = equal loudness.
        for (int v = 0; v < kVar; ++v)
        {
            setVariation (v); resetPosition();
            jpk::lab::demolevel::Meter mt (fs);
            for (int i = 0; i < lens[(size_t) v]; ++i)
            {
                float l[ms60::kNumRoles], r[ms60::kNumRoles], sl = 0, sr = 0;
                getFrame (i, l, r);
                for (int ro : { (int) ms60::RKick, (int) ms60::RSnare, (int) ms60::RHat, (int) ms60::RBass, (int) ms60::RVocal, (int) ms60::RInst1, (int) ms60::RInst2, (int) ms60::RInst3 })
                { sl += l[ro]; sr += r[ro]; }
                mt.push (sl, sr);
            }
            outGains[(size_t) v] = mt.gain();
        }
        synth.setVariation (0);
        synth.resetPosition();
        pos = 0; curVar = 0;
    }

    /** Gain of the summed Demo output for the current pattern (replaces the fixed 0.25 = -12 dB). */
    float outGain() const { return outGains[(size_t) curVar]; }

    void setVariation (int v) { curVar = juce::jlimit (0, kVar - 1, v); synth.setVariation (curVar); }
    void resetPosition() { pos = 0; synth.resetPosition(); }
    void advance (int n) { synth.advance (n); pos = (pos + n) % lens[(size_t) curVar]; }

    /** Fills outL / outR (kNumRoles entries) for one sample, indexed by Role. */
    inline void getFrame (int offset, float* outL, float* outR) const
    {
        float l[4], r[4];
        synth.getSampleFrame (offset, l, r);
        const int idx = (pos + offset) % lens[(size_t) curVar];
        const auto& b = ex[(size_t) curVar];
        outL[ms60::RKick] = l[0];  outR[ms60::RKick] = r[0];
        outL[ms60::RBass] = l[1];  outR[ms60::RBass] = r[1];
        outL[ms60::RSnare] = l[2]; outR[ms60::RSnare] = r[2];
        outL[ms60::RVocal] = l[3]; outR[ms60::RVocal] = r[3];
        const int map[5] { ms60::RHat, ms60::RInst1, ms60::RInst2, ms60::RInst3, ms60::RLoop };
        for (int e = 0; e < 5; ++e) { outL[map[e]] = b[(size_t) e].getSample (0, idx); outR[map[e]] = b[(size_t) e].getSample (1, idx); }
        outL[ms60::ROff] = outR[ms60::ROff] = 0.0f;
    }

private:
    std::array<float, kVar> outGains { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f };
    double fs = 48000.0;
    StemSynth synth;
    std::array<int, kVar> lens {};
    std::array<std::array<juce::AudioBuffer<float>, 5>, kVar> ex;   // 0 hat, 1 inst1, 2 inst2, 3 inst3, 4 drum loop
    int pos = 0, curVar = 0;

    static double noteHz (int midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); }

    void add (juce::AudioBuffer<float>& b, int len, int i, float l, float r) const
    {
        const int k = i % len;
        b.setSample (0, k, b.getSample (0, k) + l);
        b.setSample (1, k, b.getSample (1, k) + r);
    }

    void calibrate (juce::AudioBuffer<float>& buf, int len) const
    {
        meter::KWeighting kl, kr; kl.prepare (fs); kr.prepare (fs);
        auto* dl = buf.getWritePointer (0); auto* dr = buf.getWritePointer (1);
        const int warm = std::min (len, (int) (fs * 0.4));
        for (int i = len - warm; i < len; ++i) { (void) kl.process (dl[i]); (void) kr.process (dr[i]); }
        double sum = 0.0;
        for (int i = 0; i < len; ++i) { const double a = kl.process (dl[i]), b = kr.process (dr[i]); sum += a * a + b * b; }
        const double mean = sum / (double) len, target = std::pow (10.0, (-16.0 + 0.691) / 10.0);
        if (mean > 1e-12) buf.applyGain ((float) std::sqrt (target / mean));
    }

    void renderHat (int v, double beat, int len)
    {
        auto& b = ex[(size_t) v][0];
        juce::Random rng (1234 + v);
        const bool sixteenth = v == 4 || v == 1;              // trap / dance: 16ths (dance: 8ths with open hats, see below)
        const double step = sixteenth && v == 4 ? beat / 4.0 : beat / 2.0;
        const int steps = (int) std::round (8.0 * beat / step);
        for (int s = 0; s < steps; ++s)
        {
            const bool open = (v == 1 && s % 4 == 2) || (v == 3 && s % 8 == 7);
            const float vel = (s % 2 == 0 ? 1.0f : 0.65f) * (open ? 0.9f : 1.0f);
            const double decay = open ? 0.07 : 0.012;
            const int dur = (int) (fs * (open ? 0.28 : 0.06)), start = (int) std::round (s * step * fs);
            double p1 = 0.0, p2 = 0.0;
            for (int i = 0; i < dur; ++i)
            {
                const double n = rng.nextDouble() * 2.0 - 1.0;
                const double hp = n - p1; p1 = n;                      // high-pass (difference)
                const double hp2 = hp - p2; p2 = hp;
                const float x = (float) (hp2 * std::exp (-(double) i / (fs * decay)) * vel * 0.35);
                add (b, len, start + i, x * 0.85f, x);
            }
        }
    }

    void renderChords (int v, double beat, int len)
    {
        auto& b = ex[(size_t) v][1];
        const int am[3] { 57, 60, 64 }, f[3] { 53, 57, 60 };       // A minor, F major (low triads)
        // hit times in beats within each 4-beat bar
        static const std::vector<double> hits[kVar] {
            { 0.0, 1.5, 2.0, 3.0 }, { 0.5, 1.5, 2.5, 3.5 }, { 0.0, 2.0 }, { 0.0, 0.5, 1.5, 2.0, 2.5, 3.5 }, { 0.0, 2.5 } };
        for (int bar = 0; bar < 2; ++bar)
        {
            const int* notes = bar == 0 ? am : f;
            for (double h : hits[v])
            {
                const int start = (int) std::round ((bar * 4.0 + h) * beat * fs), dur = (int) (fs * (v == 2 ? 1.2 : 0.55));
                const double len0 = v == 2 ? 0.5 : 0.22;
                for (int n = 0; n < 3; ++n)
                {
                    const double w = 2.0 * juce::MathConstants<double>::pi * noteHz (notes[n]) / fs;
                    double ph = 0.0, lp = 0.0;
                    for (int i = 0; i < dur; ++i)
                    {
                        double s = 0.0;
                        for (int k = 1; k <= 6; ++k) s += std::sin (ph * k) / k;   // band-limited saw
                        ph += w;
                        lp += 0.18 * (s - lp);
                        const double env = std::min (1.0, i / (fs * 0.004)) * std::exp (-(double) i / (fs * len0));
                        const float x = (float) (lp * env * 0.25);
                        add (b, len, start + i, x * (n == 0 ? 1.0f : 0.8f), x * (n == 2 ? 1.0f : 0.8f));
                    }
                }
            }
        }
    }

    void renderPad (int v, double beat, int len)
    {
        auto& b = ex[(size_t) v][2];
        const int am[4] { 57, 64, 69, 72 }, f[4] { 53, 60, 65, 69 };
        const double barS = beat * 4.0;
        for (int bar = 0; bar < 2; ++bar)
        {
            const int* notes = bar == 0 ? am : f;
            const int start = (int) std::round (bar * barS * fs), dur = (int) (fs * (barS + 0.8));
            for (int n = 0; n < 4; ++n)
                for (int d = 0; d < 2; ++d)
                {
                    const double hz = noteHz (notes[n]) * (d == 0 ? 0.997 : 1.003);
                    const double w = 2.0 * juce::MathConstants<double>::pi * hz / fs;
                    double ph = d * 1.3;
                    for (int i = 0; i < dur; ++i)
                    {
                        const double t = i / fs;
                        const double env = std::min (1.0, t / 0.5) * (t > barS ? std::max (0.0, 1.0 - (t - barS) / 0.8) : 1.0);
                        const float x = (float) ((std::sin (ph) + 0.4 * std::sin (2.0 * ph) + 0.2 * std::sin (3.0 * ph)) * env * 0.12);
                        ph += w;
                        add (b, len, start + i, d == 0 ? x : x * 0.7f, d == 0 ? x * 0.7f : x);
                    }
                }
        }
    }

    void renderObligato (int v, double beat, int len)
    {
        auto& b = ex[(size_t) v][3];
        static const int scale[5] { 81, 84, 88, 91, 93 };          // A minor pentatonic, high
        static const double times[kVar][6] { { 0.5, 1.75, 3.0, 4.5, 6.0, 7.25 }, { 0.75, 2.25, 3.5, 5.0, 6.25, 7.5 }, { 1.0, 2.5, 4.0, 5.5, 6.5, 7.5 },
                                             { 0.25, 1.5, 2.75, 4.25, 5.75, 7.0 }, { 1.5, 3.0, 4.5, 5.0, 6.5, 7.75 } };
        for (int k = 0; k < 6; ++k)
        {
            const double hz = noteHz (scale[(k * 2 + v) % 5]);
            const int start = (int) std::round (times[v][k] * beat * fs), dur = (int) (fs * 0.9);
            const double w1 = 2.0 * juce::MathConstants<double>::pi * hz / fs, w2 = w1 * 2.76;
            double p1 = 0.0, p2 = 0.0;
            const float pl = k % 2 == 0 ? 0.9f : 0.5f, pr = k % 2 == 0 ? 0.5f : 0.9f;
            for (int i = 0; i < dur; ++i)
            {
                const double t = i / fs;
                const float x = (float) ((std::sin (p1) * std::exp (-t / 0.35) + 0.35 * std::sin (p2) * std::exp (-t / 0.12)) * std::min (1.0, i / (fs * 0.002)) * 0.3);
                p1 += w1; p2 += w2;
                add (b, len, start + i, x * pl, x * pr);
            }
        }
    }
};
