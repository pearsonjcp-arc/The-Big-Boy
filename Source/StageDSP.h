#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include "StageParams.h"

// ---------------------------------------------------------------------------
// RBJ biquad (transposed direct form II), one channel
// ---------------------------------------------------------------------------
struct Biquad
{
    enum class Type { Peak, LowShelf, HighShelf, HighPass, LowPass };

    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void set (Type t, double f, double gainDb, double q, double sr)
    {
        f = juce::jlimit (5.0, sr * 0.49, f);
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w  = 2.0 * juce::MathConstants<double>::pi * f / sr;
        const double c  = std::cos (w), s = std::sin (w);
        const double al = s / (2.0 * q);
        double B0, B1, B2, A0, A1, A2;

        switch (t)
        {
            case Type::Peak:
                B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A;
                A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
            case Type::LowShelf:
            {
                const double sq = 2 * std::sqrt (A) * al;
                B0 = A * ((A + 1) - (A - 1) * c + sq); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - sq);
                A0 = (A + 1) + (A - 1) * c + sq;       A1 = -2 * ((A - 1) + (A + 1) * c);    A2 = (A + 1) + (A - 1) * c - sq; break;
            }
            case Type::HighShelf:
            {
                const double sq = 2 * std::sqrt (A) * al;
                B0 = A * ((A + 1) + (A - 1) * c + sq); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - sq);
                A0 = (A + 1) - (A - 1) * c + sq;       A1 = 2 * ((A - 1) - (A + 1) * c);      A2 = (A + 1) - (A - 1) * c - sq; break;
            }
            case Type::HighPass:
                B0 = (1 + c) / 2; B1 = -(1 + c); B2 = (1 + c) / 2;
                A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case Type::LowPass:
            default:
                B0 = (1 - c) / 2; B1 = 1 - c; B2 = (1 - c) / 2;
                A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    inline float process (float xIn) noexcept
    {
        const double x = xIn;
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void reset() noexcept { z1 = z2 = 0; }
};

// ---------------------------------------------------------------------------
// The asymmetric soft/hard clipper fitted to the references.
// Each side: u / (1 + |u/L|^h)^(1/h)  -> h small = soft, h large = hard.
// Plus a squared term for extra even harmonics.
// ---------------------------------------------------------------------------
struct Shaper
{
    float Lp = 1, Ln = 1, hp = 2, hn = 2, ev = 0, bias = 0, offset = 0;

    void set (const StageParams& p)
    {
        Lp = p.limitPos; Ln = p.limitNeg; hp = p.hardPos; hn = p.hardNeg; ev = p.even; bias = p.bias;
        const float s0 = side (bias);
        offset = s0 + ev * s0 * s0;
    }

    inline float side (float u) const noexcept
    {
        if (u >= 0.0f) return u / std::pow (1.0f + std::pow (u / Lp, hp), 1.0f / hp);
        return u / std::pow (1.0f + std::pow (-u / Ln, hn), 1.0f / hn);
    }

    inline float process (float x) const noexcept
    {
        const float s = side (x + bias);
        return s + ev * s * s - offset;
    }
};

// ---------------------------------------------------------------------------
// One stage voice for one channel: pre filters -> drive (done outside, at the
// oversampled rate together with the shaper) -> post filters.
// ---------------------------------------------------------------------------
struct StageChannel
{
    Biquad preHp, prePeak, postLs, postPeak, postHs, postLp, postAir;
    Biquad interHp, interLp;   // between the two clippers, at the oversampled rate
    double dcX = 0, dcY = 0, dcR = 0.9986;

    void prepare (const StageParams& p, double sr)
    {
        preHp   .set (Biquad::Type::HighPass,  p.preHpHz,   0.0,          0.7071,    sr);
        prePeak .set (Biquad::Type::Peak,      p.prePeakHz, p.prePeakDb,  p.prePeakQ, sr);
        postLs  .set (Biquad::Type::LowShelf,  p.lowShelfHz, p.lowShelfDb, 0.7071,   sr);
        postPeak.set (Biquad::Type::Peak,      p.midHz,     p.midDb,      p.midQ,    sr);
        postHs  .set (Biquad::Type::HighShelf, p.highShelfHz, p.highShelfDb, 0.7071, sr);
        postLp  .set (Biquad::Type::LowPass,   p.lowPassHz, 0.0,          p.lowPassQ, sr);
        postAir .set (Biquad::Type::HighShelf, p.airHz,     p.airDb,      0.7071,    sr);
        dcR = std::exp (-2.0 * juce::MathConstants<double>::pi * 10.0 / sr);
    }

    void prepareInterstage (const StageParams& p, double osRate)
    {
        interHp.set (Biquad::Type::HighPass, p.interHpHz, 0.0, 0.7071, osRate);
        interLp.set (Biquad::Type::LowPass,  juce::jmin ((double) p.interLpHz, osRate * 0.45), 0.0, 0.7071, osRate);
        interHp.reset(); interLp.reset();
    }

    void reset()
    {
        for (auto* b : { &preHp, &prePeak, &postLs, &postPeak, &postHs, &postLp, &postAir, &interHp, &interLp }) b->reset();
        dcX = dcY = 0;
    }

    inline float pre (float x) noexcept { return prePeak.process (preHp.process (x)); }

    inline float post (float x) noexcept
    {
        const double y = x - dcX + dcR * dcY;   // DC blocker
        dcX = x; dcY = y;
        return postAir.process (postLp.process (postHs.process (postPeak.process (postLs.process ((float) y)))));
    }
};
