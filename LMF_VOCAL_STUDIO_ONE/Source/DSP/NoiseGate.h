#pragma once

#include "DSPUtils.h"

namespace lmf::dsp {

class NoiseGate {
public:
    enum class KeyFilterMode {
        Off = 0,
        HighPass80Hz = 1,
        HighPass120Hz = 2,
        VocalBand = 3
    };

    struct Parameters {
        bool active = true;
        float thresholdDb = -45.0f; // -90..0 dB
        float attackMs = 1.0f;      // 0.1..100 ms
        float holdMs = 60.0f;       // 0..500 ms
        float releaseMs = 120.0f;   // 10..1000 ms
        float rangeDb = -80.0f;     // -100..0 dB
        KeyFilterMode keyFilter = KeyFilterMode::Off;
    };

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& params) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;

    bool isGateOpen() const noexcept { return gateOpen_; }
    float getCurrentGainDb() const noexcept { return linearToDb(currentGain_); }
    float getCurrentGainLinear() const noexcept { return currentGain_; }

private:
    static constexpr int kMaxChannels = 2;

    enum class State {
        Closed,
        Opening,
        Hold,
        Closing
    };

    double sampleRate_ = 44100.0;
    Parameters params_;
    KeyFilterMode lastKeyFilter_ = KeyFilterMode::Off;

    std::array<BiquadFilter, kMaxChannels> keyHpf_;
    std::array<BiquadFilter, kMaxChannels> keyLpf_;

    State state_ = State::Closed;
    float currentGain_ = 1.0f;
    float envelope_ = 0.0f;
    int holdCounterSamples_ = 0;

    float attackCoeff_ = 0.9f;
    float releaseCoeff_ = 0.99f;
    float envAttackCoeff_ = 0.5f;
    float envReleaseCoeff_ = 0.99f;
    float openThreshLin_ = 0.0056f;
    float closeThreshLin_ = 0.0042f;
    float rangeLin_ = 0.0001f;
    int holdSamplesTotal_ = 2646;
    bool gateOpen_ = false;

    void updateKeyFilters() noexcept;
};

} // namespace lmf::dsp
