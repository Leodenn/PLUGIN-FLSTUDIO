#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

class DynamicEqualizer {
public:
    struct Parameters {
        bool active = false;
        float frequencyHz = 2500.0f;
        float thresholdDb = -32.0f;
        float ratio = 2.0f;
        float attackMs = 8.0f;
        float releaseMs = 120.0f;
        float maxCutDb = 6.0f;
        float q = 1.2f;
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    float attackCoeff_ = 0.0f;
    float releaseCoeff_ = 0.0f;
    float envelopeDb_ = -100.0f;
    std::array<BiquadFilter, 2> detectors_;
    std::array<BiquadFilter, 2> filters_;
};

} // namespace lmf::dsp
