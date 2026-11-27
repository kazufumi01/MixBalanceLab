#pragma once
#include <cmath>
#include <algorithm>
#include "MeterDSP.h"

// =============================================================================
//  Console Color DSP (Level-compensated ADAA saturation + subtle console EQ)
//    Model 0: Lab Reference (Pure linear bypass)
//    Model 1: 4K Solid-State (Symmetrical VCA/op-amp odd-harmonic punch + 9kHz air)
//    Model 2: 73 Class-A (Asymmetric transformer even-harmonic warmth + 95Hz bump)
//      NOTE per dsp-notes.md: Antiderivative F(x) evaluates both x and xPrev
//      with the SAME current bias b to prevent tiny-denominator spikes!
//    Model 3: US Discrete (Op-amp soft-knee drive + 1.8kHz forward midrange snap)
// =============================================================================
namespace console_dsp
{
struct RBJ
{
    meter::Biquad bq;
    void reset() { bq.reset(); }
    inline double process (double x) { return bq.process (x); }

    void setPeaking (double fs, double f0, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * meter::kPi * f0 / fs;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * q);
        const double a0 = 1.0 + alpha / A;
        bq.b0 = (1.0 + alpha * A) / a0;
        bq.b1 = (-2.0 * cw) / a0;
        bq.b2 = (1.0 - alpha * A) / a0;
        bq.a1 = (-2.0 * cw) / a0;
        bq.a2 = (1.0 - alpha / A) / a0;
    }

    void setHighShelf (double fs, double f0, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * meter::kPi * f0 / fs;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw * 0.5 * std::sqrt (2.0);
        const double sqA = 2.0 * std::sqrt (A) * alpha;
        const double a0 = (A + 1.0) - (A - 1.0) * cw + sqA;
        bq.b0 = (A * ((A + 1.0) + (A - 1.0) * cw + sqA)) / a0;
        bq.b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cw)) / a0;
        bq.b2 = (A * ((A + 1.0) + (A - 1.0) * cw - sqA)) / a0;
        bq.a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cw)) / a0;
        bq.a2 = ((A + 1.0) - (A - 1.0) * cw - sqA) / a0;
    }
};

struct DCBlocker
{
    double x1 = 0.0, y1 = 0.0, R = 0.9993;
    void prepare (double fs) { R = std::exp (-2.0 * meter::kPi * 5.0 / std::max (8000.0, fs)); reset(); }
    void reset() { x1 = y1 = 0.0; }
    inline double process (double x)
    {
        const double y = x - x1 + R * y1;
        x1 = x; y1 = y;
        return y;
    }
};

// Numerically stable log(cosh(u)) without overflow
inline double logCosh (double u)
{
    const double a = std::abs (u);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
}

class ConsoleChannelColor
{
public:
    void prepare (double sampleRate)
    {
        fs = std::max (8000.0, sampleRate);
        for (int c = 0; c < 2; ++c)
        {
            eq4kAir[c].setHighShelf (fs, 9000.0, +0.40);
            eq73Low[c].setPeaking (fs, 95.0, 0.75, +0.50);
            eq73Top[c].setHighShelf (fs, 15000.0, -0.35);
            eqUsMid[c].setPeaking (fs, 1850.0, 0.70, +0.45);
            dc[c].prepare (fs);
            xPrev4k[c] = xPrev73[c] = xPrevUs[c] = 0.0;
        }
        mixCoeff = 1.0 - std::exp (-1.0 / (fs * 0.012)); // 12 ms smooth wet/dry transition
        mix = 0.0;
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            eq4kAir[c].reset(); eq73Low[c].reset(); eq73Top[c].reset(); eqUsMid[c].reset();
            dc[c].reset();
            xPrev4k[c] = xPrev73[c] = xPrevUs[c] = 0.0;
        }
    }

    // Exact bit-transparent bypass when colorEnabled == false AND mix has settled to 0!
    inline void processStereo (float& l, float& r, bool colorEnabled, int model)
    {
        const double targetMix = (colorEnabled && model > 0) ? 1.0 : 0.0;
        if (targetMix == 0.0 && mix < 1e-7)
        {
            mix = 0.0;
            wasBypassed = true;
            return; // 100% bit-exact untouched signal
        }

        const double chIn[2] = { (double) l, (double) r };
        if (wasBypassed)
        {
            for (int c = 0; c < 2; ++c)
                xPrev4k[c] = xPrev73[c] = xPrevUs[c] = chIn[c];
            wasBypassed = false;
        }

        mix += mixCoeff * (targetMix - mix);
        // Smoothly crossfade between console models when model changes while Color is ON
        for (int m = 1; m <= 3; ++m)
        {
            const double tm = (model == m) ? 1.0 : 0.0;
            modelWeight[m] += mixCoeff * (tm - modelWeight[m]);
        }

        double chOut[2] = { chIn[0], chIn[1] };

        for (int c = 0; c < 2; ++c)
        {
            const double dry = chIn[c];

            // 1: 4K Solid-State (+22 dBu line-amp headroom: k = 0.44)
            double w4k = dry;
            {
                const double k = 0.44;
                const double xp = xPrev4k[c];
                xPrev4k[c] = dry;
                const double dx = dry - xp;
                double sat = std::abs (dx) < 1e-6
                           ? std::tanh (k * 0.5 * (dry + xp)) / k
                           : (logCosh (k * dry) - logCosh (k * xp)) / (k * k * dx);
                w4k = eq4kAir[c].process (sat * 1.003);
            }

            // 2: 73 Class-A (constant/current bias b evaluated identically on dry and xp per dsp-notes.md!)
            double w73 = dry;
            {
                const double k = 0.48, b = 0.065;
                const double tb = std::tanh (k * b);
                auto F = [k, b, tb] (double u) { return logCosh (k * (u + b)) / (k * k) - (u * tb) / k; };
                auto f = [k, b, tb] (double u) { return (std::tanh (k * (u + b)) - tb) / k; };
                const double xp = xPrev73[c];
                xPrev73[c] = dry;
                const double dx = dry - xp;
                const double sat = std::abs (dx) < 1e-6 ? f (0.5 * (dry + xp)) : (F (dry) - F (xp)) / dx;
                w73 = eq73Top[c].process (eq73Low[c].process (dc[c].process (sat * 1.004)));
            }

            // 3: US Discrete (+22 dBu discrete op-amp punch: k = 0.46)
            double wUs = dry;
            {
                const double k = 0.46;
                auto F = [k] (double u) { return std::sqrt (1.0 + (k * u) * (k * u)) / (k * k); };
                auto f = [k] (double u) { return u / std::sqrt (1.0 + (k * u) * (k * u)); };
                const double xp = xPrevUs[c];
                xPrevUs[c] = dry;
                const double dx = dry - xp;
                const double sat = std::abs (dx) < 1e-6 ? f (0.5 * (dry + xp)) : (F (dry) - F (xp)) / dx;
                wUs = eqUsMid[c].process (sat * 1.003);
            }

            const double wet = modelWeight[1] * w4k + modelWeight[2] * w73 + modelWeight[3] * wUs
                             + std::max (0.0, 1.0 - (modelWeight[1] + modelWeight[2] + modelWeight[3])) * dry;
            chOut[c] = dry + mix * (wet - dry);
        }

        l = (float) chOut[0];
        r = (float) chOut[1];
    }

private:
    double fs = 48000.0;
    double mix = 0.0, mixCoeff = 0.002;
    double modelWeight[4] { 0.0, 1.0, 0.0, 0.0 };
    bool wasBypassed = true;
    RBJ eq4kAir[2], eq73Low[2], eq73Top[2], eqUsMid[2];
    DCBlocker dc[2];
    double xPrev4k[2] { 0, 0 }, xPrev73[2] { 0, 0 }, xPrevUs[2] { 0, 0 };
};
} // namespace console_dsp
