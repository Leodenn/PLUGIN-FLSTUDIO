#pragma once

#include "DSPUtils.h"
#include <array>
#include <vector>

namespace lmf::dsp {

class TruePeakLimiter {
public:
    struct Parameters { bool active = true; float ceilingDb = -1.0f; float releaseMs = 80.0f; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
    int getLatencySamples() const noexcept { return latencySamples_; }
    float getReductionDb() const noexcept { return reductionDb_; }
private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    float ceilingLinear_ = 0.89125f;
    float releaseCoeff_ = 0.999f;
    float gain_ = 1.0f;
    int latencySamples_ = 1;
    float reductionDb_ = 0.0f;
    std::array<std::vector<float>, 2> ring_;
    std::array<int, 2> writeIndex_{};
};

} // namespace lmf::dsp
