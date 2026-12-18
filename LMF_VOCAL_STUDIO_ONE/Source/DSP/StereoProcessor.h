#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

/**
 * Stereo Width, Pan & Vocal Presence processor.
 * Uses Mid/Side processing with a 160 Hz high-pass on Side to preserve
 * low-end focus and 100% mono sum compatibility ((L+R)*0.5 == M).
 */
class StereoProcessor {
public:
    struct Parameters {
        bool active = true;
        float widthPct = 100.0f;   // 0..200%
        float panPct = 0.0f;       // -100% (L) .. +100% (R)
        float presencePct = 18.0f; // 0..100%
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    static constexpr int kMaxChannels = 2;

    double sampleRate_ = 44100.0;
    Parameters params_;

    SmoothedParam widthSmooth_;
    SmoothedParam panSmooth_;
    SmoothedParam presenceSmooth_;

    BiquadFilter sideHighPass_;
    std::array<BiquadFilter, kMaxChannels> presenceFilter_;
    std::array<BiquadFilter, kMaxChannels> airFilter_;
    float lastPresencePct_ = -1.0f;

    void updatePresenceFilters(float presencePct) noexcept;
};

} // namespace lmf::dsp
