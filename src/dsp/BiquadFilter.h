#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <complex>

#include "../Parameters.h"

struct BiquadCoefficients
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;   // a0 is normalised to 1.0
};

class BiquadFilter
{
public:
    void setCoefficients (const BiquadCoefficients& c) noexcept
    {
        const int next = writeSlot_ & 1;
        slots_[next] = c;
        activeSlot_.store (next, std::memory_order_release);
        writeSlot_ = next ^ 1;
    }

    void reset() noexcept
    {
        z1_ = 0.0;
        z2_ = 0.0;
    }

    float processSample (float x) noexcept
    {
        const auto& c   = slots_[activeSlot_.load (std::memory_order_relaxed) & 1];
        const double in = (double) x;
        const double y  = c.b0 * in + z1_;
        z1_ = c.b1 * in - c.a1 * y + z2_;
        z2_ = c.b2 * in - c.a2 * y;
        return (float) y;
    }

    void processBlock (float* data, int numSamples) noexcept
    {
        const auto& c = slots_[activeSlot_.load (std::memory_order_acquire) & 1];
        double z1 = z1_, z2 = z2_;
        for (int i = 0; i < numSamples; ++i)
        {
            const double in = (double) data[i];
            const double y  = c.b0 * in + z1;
            z1 = c.b1 * in - c.a1 * y + z2;
            z2 = c.b2 * in - c.a2 * y;
            data[i] = (float) y;
        }
        z1_ = z1;
        z2_ = z2;
    }

    std::complex<float> responseAt (float freqHz, float sampleRate) const
    {
        const auto& c   = slots_[activeSlot_.load (std::memory_order_acquire) & 1];
        const double w  = juce::MathConstants<double>::twoPi * freqHz / sampleRate;
        const std::complex<double> z1 (std::cos (w), -std::sin (w));
        const std::complex<double> z2 (std::cos (2.0 * w), -std::sin (2.0 * w));

        const std::complex<double> num (c.b0 + c.b1 * z1.real() + c.b2 * z2.real(),
                                        c.b1 * z1.imag() + c.b2 * z2.imag());
        const std::complex<double> den (1.0 + c.a1 * z1.real() + c.a2 * z2.real(),
                                        c.a1 * z1.imag() + c.a2 * z2.imag());

        const auto h = num / den;
        return std::complex<float> ((float) h.real(), (float) h.imag());
    }

    static BiquadCoefficients designPeak (float freq, float q, float gainDb, float sr)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double sn = std::sin (w0);
        const double alpha = sn / (2.0 * q);

        BiquadCoefficients c;
        c.b0 = 1.0 + alpha * A;
        c.b1 = -2.0 * cs;
        c.b2 = 1.0 - alpha * A;
        c.a1 = -2.0 * cs;
        c.a2 = 1.0 - alpha / A;
        const double a0 = 1.0 + alpha / A;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designLowShelf (float freq, float q, float gainDb, float sr)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double sn = std::sin (w0);
        const double alpha = sn / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        BiquadCoefficients c;
        c.b0 = A * ((A + 1.0) - (A - 1.0) * cs + twoSqrtAAlpha);
        c.b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cs);
        c.b2 = A * ((A + 1.0) - (A - 1.0) * cs - twoSqrtAAlpha);
        const double a0 = (A + 1.0) + (A - 1.0) * cs + twoSqrtAAlpha;
        c.a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cs);
        c.a2 = (A + 1.0) + (A - 1.0) * cs - twoSqrtAAlpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designHighShelf (float freq, float q, float gainDb, float sr)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double sn = std::sin (w0);
        const double alpha = sn / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        BiquadCoefficients c;
        c.b0 = A * ((A + 1.0) + (A - 1.0) * cs + twoSqrtAAlpha);
        c.b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cs);
        c.b2 = A * ((A + 1.0) + (A - 1.0) * cs - twoSqrtAAlpha);
        const double a0 = (A + 1.0) - (A - 1.0) * cs + twoSqrtAAlpha;
        c.a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cs);
        c.a2 = (A + 1.0) - (A - 1.0) * cs - twoSqrtAAlpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    // RBJ 标准二阶低通（Low-Pass / High-Cut）与高通（High-Pass / Low-Cut）：
    //   LP: b = (1−cs)/2 · (1, +2, 1)   HP: b = (1+cs)/2 · (1, −2, 1)
    // 提供语义明确的 designLowPass / designHighPass，并扶正 designLowCut（= High-Pass）
    // 与 designHighCut（= Low-Pass）的极性，使之与一阶函数命名一致。
    static BiquadCoefficients designLowPass (float freq, float q, float sr)
    {
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);

        BiquadCoefficients c;
        c.b0 = (1.0 - cs) / 2.0;
        c.b1 = 1.0 - cs;
        c.b2 = (1.0 - cs) / 2.0;
        const double a0 = 1.0 + alpha;
        c.a1 = -2.0 * cs;
        c.a2 = 1.0 - alpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designHighPass (float freq, float q, float sr)
    {
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);

        BiquadCoefficients c;
        c.b0 = (1.0 + cs) / 2.0;
        c.b1 = -(1.0 + cs);
        c.b2 = (1.0 + cs) / 2.0;
        const double a0 = 1.0 + alpha;
        c.a1 = -2.0 * cs;
        c.a2 = 1.0 - alpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designLowCut (float freq, float q, float sr)
    {
        return designHighPass (freq, q, sr);
    }

    static BiquadCoefficients designHighCut (float freq, float q, float sr)
    {
        return designLowPass (freq, q, sr);
    }

    static BiquadCoefficients designNotch (float freq, float q, float sr)
    {
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);

        BiquadCoefficients c;
        c.b0 = 1.0;
        c.b1 = -2.0 * cs;
        c.b2 = 1.0;
        const double a0 = 1.0 + alpha;
        c.a1 = -2.0 * cs;
        c.a2 = 1.0 - alpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designBandPass (float freq, float q, float sr)
    {
        const double w0 = juce::MathConstants<double>::twoPi * freq / sr;
        const double cs = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);

        BiquadCoefficients c;
        c.b0 = alpha;
        c.b1 = 0.0;
        c.b2 = -alpha;
        const double a0 = 1.0 + alpha;
        c.a1 = -2.0 * cs;
        c.a2 = 1.0 - alpha;
        c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
        c.a1 /= a0; c.a2 /= a0;
        return c;
    }

    static BiquadCoefficients designFirstOrderLowCut (float freq, float sr)
    {
        const double K = std::tan (juce::MathConstants<double>::pi * freq / sr);

        BiquadCoefficients c;
        c.b0 = 1.0 / (1.0 + K);
        c.b1 = -1.0 / (1.0 + K);
        c.b2 = 0.0;
        c.a1 = (K - 1.0) / (1.0 + K);
        c.a2 = 0.0;
        return c;
    }

    static BiquadCoefficients designFirstOrderHighCut (float freq, float sr)
    {
        const double K = std::tan (juce::MathConstants<double>::pi * freq / sr);

        BiquadCoefficients c;
        c.b0 = K / (1.0 + K);
        c.b1 = K / (1.0 + K);
        c.b2 = 0.0;
        c.a1 = (K - 1.0) / (1.0 + K);
        c.a2 = 0.0;
        return c;
    }

private:
    BiquadCoefficients slots_[2] {};
    std::atomic<int> activeSlot_ { 0 };
    int writeSlot_ = 1;
    double z1_ = 0.0, z2_ = 0.0;
};
