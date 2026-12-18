#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

/**
 * Traditional 3-band dynamic expander noise reduction (non-AI, zero latency, offline).
 * Controls: Amount, Threshold/Sensitivity, Attack, Release, and Mode (Gentle/Standard/Aggressive).
 */
class NoiseReduction {
public:
    enum class Mode {
        Gentle = 0,
        Standard = 1,
        Aggressive = 2
    };

    struct Parameters {
        bool active = false;
        float amountPct = 50.0f;     // 0..100%
        float thresholdDb = -30.0f;  // -70..0 dB
        float attackMs = 10.0f;      // 1..50 ms
        float releaseMs = 200.0f;    // 50..1000 ms
        Mode mode = Mode::Standard;
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    float getAverageReductionDb() const noexcept { return avgReductionDb_; }

private:
    static constexpr int kMaxChannels = 2;
    static constexpr int kNumBands = 3;

    struct BandFilters {
        BiquadFilter lp1A, lp1B;
        BiquadFilter hp1A, hp1B;
        BiquadFilter lp2A, lp2B;
        BiquadFilter hp2A, hp2B;
    };

    double sampleRate_ = 44100.0;
    Parameters params_;

    std::array<BandFilters, kMaxChannels> filters_;
    std::array<float, kNumBands> bandEnv_{};
    std::array<float, kNumBands> bandGain_{ 1.0f, 1.0f, 1.0f };
    std::array<float, kNumBands> bandAttackCoeff_{};
    std::array<float, kNumBands> bandReleaseCoeff_{};
    std::array<float, kNumBands> envAttackCoeff_{};
    std::array<float, kNumBands> envReleaseCoeff_{};

    float avgReductionDb_ = 0.0f;

    void updateFilterCoefficients() noexcept;
    void updateBallistics() noexcept;
};

} // namespace lmf::dsp
