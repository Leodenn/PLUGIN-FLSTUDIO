#pragma once

#include "DSPUtils.h"
#include <array>
#include <vector>

namespace lmf::dsp {

class Compressor {
public:
    struct Parameters {
        bool active = true;
        float thresholdDb = -18.0f;  // -60..0 dB
        float ratio = 3.0f;          // 1.0..20.0
        float attackMs = 5.0f;       // 0.5..100 ms
        float releaseMs = 120.0f;    // 10..1000 ms
        float kneePct = 70.0f;       // 0% (Hard) .. 100% (Soft 10 dB knee)
        float makeupGainDb = 2.0f;   // -12..+24 dB
        float lookaheadMs = 5.0f;    // 0..20 ms
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    float getGainReductionDb() const noexcept { return currentGrDb_; }
    int getLatencySamples() const noexcept { return lookaheadSamples_; }

private:
    double sampleRate_ = 44100.0;
    Parameters params_;

    float attackCoeff_ = 0.9f;
    float releaseCoeff_ = 0.99f;
    float envelopeDb_ = -96.0f;
    float currentGrDb_ = 0.0f;

    SmoothedParam makeupSmooth_;
    std::array<std::vector<float>, 2> lookaheadBuffers_;
    std::array<int, 2> lookaheadWriteIndices_{};
    int lookaheadSamples_ = 0;

    float computeGainReductionDb(float inputDb) const noexcept;
};

} // namespace lmf::dsp
