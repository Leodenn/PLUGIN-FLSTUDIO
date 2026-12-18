#pragma once

#include "DSPUtils.h"
#include <array>

namespace lmf::dsp {

/**
 * 6-Band Professional Vocal Equalizer:
 *   0: High Pass (20..300 Hz, Q)
 *   1: Low Shelf (40..400 Hz, Gain, Q)
 *   2: Low Mid   (120..1000 Hz, Gain, Q)
 *   3: Mid       (400..4000 Hz, Gain, Q)
 *   4: High Mid  (1500..8000 Hz, Gain, Q)
 *   5: High Shelf(4000..16000 Hz, Gain, Q)
 * Each band has independent activation, frequency, gain (where applicable), and Q.
 */
class Equalizer {
public:
    static constexpr int kNumBands = 6;

    enum BandIndex {
        HighPass = 0,
        LowShelf = 1,
        LowMid   = 2,
        Mid      = 3,
        HighMid  = 4,
        HighShelf = 5
    };

    struct BandParams {
        bool enabled = true;
        float freqHz = 1000.0f;
        float gainDb = 0.0f;
        float q = 0.707f;
    };

    struct Parameters {
        bool active = true;
        std::array<BandParams, kNumBands> bands {{
            { true,  80.0f,    0.0f, 0.707f }, // High Pass
            { true,  120.0f,  -1.0f, 0.707f }, // Low Shelf
            { true,  320.0f,  -1.5f, 1.10f  }, // Low Mid
            { true,  1600.0f,  1.0f, 1.00f  }, // Mid
            { true,  3800.0f,  2.0f, 1.10f  }, // High Mid
            { true,  9500.0f,  2.0f, 0.707f }  // High Shelf
        }};
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    static float computeResponseDb(double freqHz, double sampleRate, const Parameters& params) noexcept;
    static BiquadCoeffs makeBandCoeffs(int bandIdx, double sampleRate, const BandParams& bp) noexcept;

private:
    static constexpr int kMaxChannels = 2;

    double sampleRate_ = 44100.0;
    Parameters params_;
    Parameters lastApplied_;
    bool coeffsDirty_ = true;

    std::array<std::array<BiquadFilter, kNumBands>, kMaxChannels> filters_;
    std::array<SmoothedParam, kNumBands> gainSmooth_;

    void updateAllCoefficients(const Parameters& p) noexcept;
};

} // namespace lmf::dsp
