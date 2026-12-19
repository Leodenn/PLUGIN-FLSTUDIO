#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>

namespace lmf::dsp {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr double kPiD = 3.14159265358979323846;
constexpr double kTwoPiD = 6.28318530717958647692;
constexpr float kMinDb = -100.0f;
constexpr float kMinLinear = 1.0e-5f;

inline float flushDenormal(float x) noexcept {
    if (!std::isfinite(x) || std::abs(x) < 1.0e-20f) {
        return 0.0f;
    }
    return x;
}

inline double flushDenormal(double x) noexcept {
    if (!std::isfinite(x) || std::abs(x) < 1.0e-28) {
        return 0.0;
    }
    return x;
}

inline float sanitizeAudio(float x) noexcept {
    return std::isfinite(x) ? x : 0.0f;
}

inline double sanitizeDouble(double x) noexcept {
    return std::isfinite(x) ? x : 0.0;
}

inline float dbToLinear(float db) noexcept {
    if (db <= kMinDb) {
        return 0.0f;
    }
    return std::pow(10.0f, db * 0.05f);
}

inline float linearToDb(float linear) noexcept {
    const float safe = std::max(std::abs(linear), kMinLinear);
    return 20.0f * std::log10(safe);
}

inline float timeMsToCoeff(double sampleRate, float timeMs) noexcept {
    const double safeSr = std::max(1000.0, sampleRate);
    const double safeMs = std::max(0.05, static_cast<double>(timeMs));
    return static_cast<float>(std::exp(-1.0 / (safeSr * safeMs * 0.001)));
}

class SmoothedParam {
public:
    void prepare(double sampleRate, float rampTimeMs = 15.0f) noexcept {
        const double safeSr = std::max(1000.0, sampleRate);
        stepsTotal_ = std::max(1, static_cast<int>(std::round(safeSr * std::max(0.1f, rampTimeMs) * 0.001)));
        current_ = target_;
        stepsRemaining_ = 0;
        stepDelta_ = 0.0f;
    }

    void setCurrentAndTarget(float value) noexcept {
        current_ = value;
        target_ = value;
        stepsRemaining_ = 0;
        stepDelta_ = 0.0f;
    }

    void setTarget(float value) noexcept {
        if (std::abs(value - target_) < 1.0e-6f) {
            return;
        }
        target_ = value;
        stepsRemaining_ = stepsTotal_;
        stepDelta_ = (target_ - current_) / static_cast<float>(stepsTotal_);
    }

    float getNext() noexcept {
        if (stepsRemaining_ > 0) {
            current_ += stepDelta_;
            --stepsRemaining_;
            if (stepsRemaining_ == 0) {
                current_ = target_;
            }
        }
        return current_;
    }

    float getCurrent() const noexcept { return current_; }
    float getTarget() const noexcept { return target_; }
    bool isSmoothing() const noexcept { return stepsRemaining_ > 0; }

private:
    float current_ = 0.0f;
    float target_ = 0.0f;
    float stepDelta_ = 0.0f;
    int stepsTotal_ = 64;
    int stepsRemaining_ = 0;
};

struct BiquadCoeffs {
    double b0 = 1.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a1 = 0.0;
    double a2 = 0.0;

    static BiquadCoeffs makeIdentity() noexcept {
        return {};
    }

    static BiquadCoeffs makeLowShelf(double sampleRate, double freqHz, double q, double gainDb) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = (A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha)) * invA0;
        c.b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0)) * invA0;
        c.b2 = (A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha)) * invA0;
        c.a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosW0)) * invA0;
        c.a2 = ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0;
        return c;
    }

    static BiquadCoeffs makeHighShelf(double sampleRate, double freqHz, double q, double gainDb) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = (A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha)) * invA0;
        c.b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0)) * invA0;
        c.b2 = (A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha)) * invA0;
        c.a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW0)) * invA0;
        c.a2 = ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0;
        return c;
    }

    static BiquadCoeffs makePeak(double sampleRate, double freqHz, double q, double gainDb) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));

        const double a0 = 1.0 + alpha / A;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = (1.0 + alpha * A) * invA0;
        c.b1 = (-2.0 * cosW0) * invA0;
        c.b2 = (1.0 - alpha * A) * invA0;
        c.a1 = (-2.0 * cosW0) * invA0;
        c.a2 = (1.0 - alpha / A) * invA0;
        return c;
    }

    static BiquadCoeffs makeLowPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));

        const double a0 = 1.0 + alpha;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = ((1.0 - cosW0) * 0.5) * invA0;
        c.b1 = (1.0 - cosW0) * invA0;
        c.b2 = ((1.0 - cosW0) * 0.5) * invA0;
        c.a1 = (-2.0 * cosW0) * invA0;
        c.a2 = (1.0 - alpha) * invA0;
        return c;
    }

    static BiquadCoeffs makeHighPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));

        const double a0 = 1.0 + alpha;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = ((1.0 + cosW0) * 0.5) * invA0;
        c.b1 = (-(1.0 + cosW0)) * invA0;
        c.b2 = ((1.0 + cosW0) * 0.5) * invA0;
        c.a1 = (-2.0 * cosW0) * invA0;
        c.a2 = (1.0 - alpha) * invA0;
        return c;
    }

    static BiquadCoeffs makeBandPass(double sampleRate, double freqHz, double q) noexcept {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(freqHz, 10.0, sr * 0.45);
        const double w0 = kTwoPiD * f / sr;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * std::max(0.1, q));

        const double a0 = 1.0 + alpha;
        const double invA0 = 1.0 / a0;

        BiquadCoeffs c;
        c.b0 = alpha * invA0;
        c.b1 = 0.0;
        c.b2 = -alpha * invA0;
        c.a1 = (-2.0 * cosW0) * invA0;
        c.a2 = (1.0 - alpha) * invA0;
        return c;
    }

    double getMagnitudeSquared(double freqHz, double sampleRate) const noexcept {
        const double w = kTwoPiD * std::clamp(freqHz, 1.0, sampleRate * 0.49) / std::max(8000.0, sampleRate);
        const std::complex<double> zInv = std::polar(1.0, -w);
        const std::complex<double> zInv2 = zInv * zInv;
        const std::complex<double> num = b0 + b1 * zInv + b2 * zInv2;
        const std::complex<double> den = 1.0 + a1 * zInv + a2 * zInv2;
        const double mag = std::abs(num / den);
        return mag * mag;
    }
};

class BiquadFilter {
public:
    void setCoefficients(const BiquadCoeffs& coeffs) noexcept {
        c_ = coeffs;
    }

    void reset() noexcept {
        z1_ = 0.0;
        z2_ = 0.0;
    }

    inline float processSample(float input) noexcept {
        const double x = static_cast<double>(sanitizeAudio(input));
        const double y = c_.b0 * x + z1_;
        z1_ = flushDenormal(c_.b1 * x - c_.a1 * y + z2_);
        z2_ = flushDenormal(c_.b2 * x - c_.a2 * y);
        return static_cast<float>(y);
    }

private:
    BiquadCoeffs c_;
    double z1_ = 0.0;
    double z2_ = 0.0;
};

} // namespace lmf::dsp
