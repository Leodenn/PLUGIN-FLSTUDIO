#pragma once

#include "DSPUtils.h"
#include <vector>

namespace lmf::dsp {

/**
 * Stereo vocal Reverb with preallocated comb + allpass diffusion network,
 * pre-delay up to 200 ms, Decay (0.1..10.0s), Tone (0..100%), Mix (0..100%),
 * and Type selector (Room / Hall / Plate).
 */
class Reverb {
public:
    enum class Type {
        Room = 0,
        Hall = 1,
        Plate = 2
    };

    struct Parameters {
        bool active = true;
        float mixPct = 20.0f;      // 0..100%
        float predelayMs = 20.0f;  // 0..200 ms
        float decaySec = 1.8f;     // 0.1..10.0 s
        float tonePct = 50.0f;     // 0..100% (0=warm dark, 100=bright open)
        Type type = Type::Hall;
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    static constexpr int kMaxChannels = 2;
    static constexpr int kNumCombs = 8;
    static constexpr int kNumAllpasses = 4;

    struct CombFilter {
        std::vector<float> buffer;
        int index = 0;
        float filterStore = 0.0f;

        void allocate(int size) {
            buffer.assign(static_cast<size_t>(std::max(1, size)), 0.0f);
            index = 0;
            filterStore = 0.0f;
        }

        void reset() noexcept {
            std::fill(buffer.begin(), buffer.end(), 0.0f);
            index = 0;
            filterStore = 0.0f;
        }

        inline float process(float input, float feedback, float damp1, float damp2) noexcept {
            const float output = buffer[static_cast<size_t>(index)];
            filterStore = flushDenormal(output * damp2 + filterStore * damp1);
            buffer[static_cast<size_t>(index)] = flushDenormal(input + filterStore * feedback);
            if (++index >= static_cast<int>(buffer.size())) {
                index = 0;
            }
            return output;
        }
    };

    struct AllpassFilter {
        std::vector<float> buffer;
        int index = 0;

        void allocate(int size) {
            buffer.assign(static_cast<size_t>(std::max(1, size)), 0.0f);
            index = 0;
        }

        void reset() noexcept {
            std::fill(buffer.begin(), buffer.end(), 0.0f);
            index = 0;
        }

        inline float process(float input) noexcept {
            const float bufOut = buffer[static_cast<size_t>(index)];
            const float output = -input + bufOut;
            buffer[static_cast<size_t>(index)] = flushDenormal(input + bufOut * 0.5f);
            if (++index >= static_cast<int>(buffer.size())) {
                index = 0;
            }
            return output;
        }
    };

    double sampleRate_ = 44100.0;
    Parameters params_;

    std::array<std::array<CombFilter, kNumCombs>, kMaxChannels> combs_;
    std::array<std::array<AllpassFilter, kNumAllpasses>, kMaxChannels> allpasses_;

    std::array<std::vector<float>, kMaxChannels> predelayBuffers_;
    int predelaySize_ = 0;
    int predelayWritePos_ = 0;

    std::array<BiquadFilter, kMaxChannels> inputHighPass_;

    SmoothedParam mixSmooth_;
    SmoothedParam feedbackSmooth_;
    SmoothedParam dampSmooth_;
    SmoothedParam predelaySamplesSmooth_;
    SmoothedParam wetGainSmooth_;

    void updateCharacterTargets() noexcept;
};

} // namespace lmf::dsp
