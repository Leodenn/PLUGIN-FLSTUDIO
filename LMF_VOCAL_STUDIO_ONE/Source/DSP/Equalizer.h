#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

class Equalizer {
public:
    static constexpr double kLowFreqHz = 110.0;
    static constexpr double kMidFreqHz = 1800.0;
    static constexpr double kHighFreqHz = 8500.0;
    static constexpr double kLowQ = 0.70710678;
    static constexpr double kMidQ = 0.90;
    static constexpr double kHighQ = 0.70710678;

    struct Parameters {
        bool active = true;
        float lowDb = 0.0f;   // -12..+12 dB
        float midDb = 0.0f;   // -12..+12 dB
        float highDb = 0.0f;  // -12..+12 dB
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    // Computes the exact combined EQ magnitude response in dB at freqHz for UI curve rendering
    static float computeResponseDb(double freqHz, double sampleRate, const Parameters& params) noexcept;

private:
    static constexpr int kMaxChannels = 2;

    double sampleRate_ = 44100.0;
    Parameters params_;

    SmoothedParam lowSmooth_;
    SmoothedParam midSmooth_;
    SmoothedParam highSmooth_;

    std::array<BiquadFilter, kMaxChannels> lowFilters_;
    std::array<BiquadFilter, kMaxChannels> midFilters_;
    std::array<BiquadFilter, kMaxChannels> highFilters_;

    void updateFilterCoefficients(float lowDb, float midDb, float highDb) noexcept;
};

} // namespace lmf::dsp
