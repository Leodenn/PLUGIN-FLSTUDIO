#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

/**
 * Input Trim, Analog Warmth Stage, Master Output Gain, and Zero-Latency Peak Limiter.
 * Limiter provides real Threshold (-12..0 dB) and Ceiling (-6.0..-0.1 dB) controls.
 */
class OutputProcessor {
public:
    struct Parameters {
        bool active = true;
        float inputGainDb = 0.0f;       // -24..+12 dB
        float outputGainDb = 0.0f;      // -24..+12 dB
        bool analogMode = true;         // Subtle harmonic transformer/tube warmth
        bool limiterEnabled = true;
        float limiterThresholdDb = -0.5f; // -12..0 dB
        float limiterCeilingDb = -0.1f;   // -6.0..-0.1 dB
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;

    // Applies Input Trim gain at the start of the vocal chain
    void processInput(float* const* channels, int numChannels, int numSamples) noexcept;

    // Applies Analog warmth, Output gain, and Peak Limiter at the end of the chain
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    float getLimiterReductionDb() const noexcept { return currentLimiterGrDb_; }
    float getLastPeakLinear() const noexcept { return lastPeakLinear_; }
    bool isClipping() const noexcept { return clipping_; }

private:
    double sampleRate_ = 44100.0;
    Parameters params_;

    SmoothedParam inputGainSmooth_;
    SmoothedParam outputGainSmooth_;

    float threshLin_ = 0.94406f;
    float ceilingLin_ = 0.98855f;
    float envAttackCoeff_ = 0.1f;
    float envReleaseCoeff_ = 0.999f;
    float limiterEnv_ = 1.0f;
    float currentLimiterGrDb_ = 0.0f;
    float lastPeakLinear_ = 0.0f;
    bool clipping_ = false;
};

} // namespace lmf::dsp
