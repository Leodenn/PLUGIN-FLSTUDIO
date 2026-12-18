#pragma once

#include "DSPUtils.h"
#include <vector>

namespace lmf::dsp {

/**
 * Stereo vocal Reverb with preallocated comb + allpass diffusion network:
 * Controls: Room Size (0..100%), Decay (0.1..10.0 s), Damping (0..100%),
 * Wet/Dry Mix (0..100%), Pre-Delay (0..200 ms), Type (Room/Hall/Plate), and Bypass.
 * Zero memory allocation in process().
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
        float roomSizePct = 55.0f; // 0..100%
        float decaySec = 1.8f;     // 0.1..10.0 s
        float dampingPct = 45.0f;  // 0..100% (0=bright, 100=warm damped)
        float mixPct = 18.0f;      // 0..100% Wet/Dry
        float predelayMs = 18.0f;  // 0..200 ms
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
        int writeIndex = 0;
        int activeLength = 1;
        float filterStore = 0.0f;

        void allocate(int maxSize) {
            buffer.assign(static_cast<size_t>(std::max(16, maxSize)), 0.0f);
            writeIndex = 0;
            activeLength = static_cast<int>(buffer.size());
            filterStore = 0.0f;
        }

        void setActiveLength(int len) noexcept {
            activeLength = std::clamp(len, 16, static_cast<int>(buffer.size()));
        }

        void reset() noexcept {
            std::fill(buffer.begin(), buffer.end(), 0.0f);
            writeIndex = 0;
            filterStore = 0.0f;
        }

        inline float process(float input, float feedback, float damp1, float damp2) noexcept {
            const int sz = static_cast<int>(buffer.size());
            int readIdx = writeIndex - activeLength;
            if (readIdx < 0) readIdx += sz;

            const float output = buffer[static_cast<size_t>(readIdx)];
            filterStore = flushDenormal(output * damp2 + filterStore * damp1);
            buffer[static_cast<size_t>(writeIndex)] = flushDenormal(input + filterStore * feedback);
            if (++writeIndex >= sz) {
                writeIndex = 0;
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
    std::array<std::array<int, kNumCombs>, kMaxChannels> baseCombLengths_{};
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
