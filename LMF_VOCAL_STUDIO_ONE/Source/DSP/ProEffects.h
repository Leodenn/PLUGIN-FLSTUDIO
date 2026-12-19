#pragma once

#include "DSPUtils.h"
#include <vector>

namespace lmf::dsp {

class Saturation {
public:
    struct Parameters { bool active = false; float driveDb = 3.0f; float mixPct = 100.0f; int oversampling = 4; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    std::array<std::vector<float>, 2> work_;
};

class Exciter {
public:
    struct Parameters { bool active = false; float amountPct = 20.0f; float frequencyHz = 3000.0f; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    std::array<BiquadFilter, 2> highPass_;
};

class Doubler {
public:
    struct Parameters { bool active = false; float amountPct = 25.0f; float delayMs = 18.0f; float modulationHz = 0.35f; float widthPct = 100.0f; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
private:
    double sampleRate_ = 48000.0;
    Parameters parameters_;
    std::array<std::vector<float>, 2> delay_;
    std::array<int, 2> writeIndex_{};
    std::array<double, 2> phase_{};
};

class MicrophoneModel {
public:
    enum class Profile { Neutral = 0, LargeDiaphragm = 1, Broadcast = 2, Ribbon = 3, Dynamic = 4 };
    struct Parameters { bool active = false; Profile profile = Profile::Neutral; float amountPct = 50.0f; };
    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& p) noexcept;
    void process(float* const* channels, int numChannels, int numSamples) noexcept;
private:
    Parameters parameters_;
    double sampleRate_ = 48000.0;
    std::array<std::array<BiquadFilter, 3>, 2> filters_;
};

} // namespace lmf::dsp
