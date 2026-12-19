#pragma once

namespace lmf::dsp {

class VocalCalibration {
public:
    struct Result {
        float rmsDb = -96.0f;
        float peakDb = -96.0f;
        float highFrequencyRatio = 0.0f;
        float noiseFloorDb = -96.0f;
        float recommendedGateDb = -48.0f;
        float recommendedCompThresholdDb = -18.0f;
        float recommendedDeEssDb = -28.0f;
        float recommendedInputGainDb = 0.0f;
    };

    void reset() noexcept;
    void analyze(const float* const* channels, int numChannels, int numSamples, double sampleRate) noexcept;
    Result getResult() const noexcept { return result_; }

private:
    Result result_;
    double sumSquares_ = 0.0;
    double sumHighSquares_ = 0.0;
    double peak_ = 0.0;
    int sampleCount_ = 0;
};

} // namespace lmf::dsp
