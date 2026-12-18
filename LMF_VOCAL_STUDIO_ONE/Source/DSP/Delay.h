#pragma once

#include "DSPUtils.h"
#include <vector>

namespace lmf::dsp {

class Delay {
public:
    enum class Type {
        Mono = 0,
        Stereo = 1,
        PingPong = 2
    };

    struct Parameters {
        bool active = false;
        float mixPct = 18.0f;       // 0..100%
        float timeMs = 280.0f;      // 10..1000 ms
        float feedbackPct = 30.0f;  // 0..85%
        float lowCutHz = 200.0f;    // 20..2000 Hz
        float highCutHz = 8000.0f;  // 1000..20000 Hz
        Type type = Type::PingPong;
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    static constexpr int kMaxChannels = 2;
    static constexpr float kMaxDelayMs = 1500.0f;

    double sampleRate_ = 44100.0;
    Parameters params_;

    std::array<std::vector<float>, kMaxChannels> buffers_;
    int bufferSize_ = 0;
    int writePos_ = 0;

    SmoothedParam delaySamplesSmooth_;
    SmoothedParam feedbackSmooth_;
    SmoothedParam mixSmooth_;

    std::array<BiquadFilter, kMaxChannels> hpFilters_;
    std::array<BiquadFilter, kMaxChannels> lpFilters_;
    float lastLowCutHz_ = -1.0f;
    float lastHighCutHz_ = -1.0f;

    void updateFeedbackFilters() noexcept;
};

} // namespace lmf::dsp
