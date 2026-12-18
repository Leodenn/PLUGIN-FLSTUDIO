#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

class DeEsser {
public:
    struct Parameters {
        bool active = true;
        float frequencyHz = 4000.0f; // 1000..16000 Hz
        float thresholdDb = -30.0f;  // -60..0 dB
        float attackMs = 1.0f;       // 0.1..100 ms
        float releaseMs = 100.0f;    // 10..1000 ms
        float amountPct = 65.0f;     // 0..100%
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    float getReductionDb() const noexcept { return currentReductionDb_; }

private:
    static constexpr int kMaxChannels = 2;

    double sampleRate_ = 44100.0;
    Parameters params_;
    float lastFreqHz_ = -1.0f;

    std::array<BiquadFilter, kMaxChannels> sidechainBandpass_;
    std::array<BiquadFilter, kMaxChannels> attenuationBell_;

    float envAttackCoeff_ = 0.5f;
    float envReleaseCoeff_ = 0.99f;
    float sidechainEnv_ = 0.0f;
    float smoothedAttenDb_ = 0.0f;
    float lastAppliedAttenDb_ = 0.0f;
    float currentReductionDb_ = 0.0f;

    void updateSidechainFilter() noexcept;
    void updateAttenuationFilter(float attenDb) noexcept;
};

} // namespace lmf::dsp
