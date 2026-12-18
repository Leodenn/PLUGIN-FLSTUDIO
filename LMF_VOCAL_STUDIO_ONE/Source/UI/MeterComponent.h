#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace lmf::ui {

class MeterComponent : public juce::Component {
public:
    enum class Mode {
        StereoLevel,   // Dual segmented LED bars (L/R) with dB scale
        GainReduction, // Top-down amber/orange segmented LED GR meter
        GateActivity   // Single green vertical gate activity LED bar
    };

    MeterComponent(const juce::String& title, Mode mode, float minDb = -48.0f);

    void setStereoLevels(float leftLinear, float rightLinear, bool clipFlag);
    void setGainReductionDb(float grDb);
    void setGateLinear(float gainLinear);
    void setOnClipClicked(std::function<void()> cb) { onClipClicked_ = std::move(cb); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;

private:
    juce::String title_;
    Mode mode_;
    float minDb_;

    float displayL_ = -60.0f;
    float displayR_ = -60.0f;
    float peakHoldL_ = -60.0f;
    float peakHoldR_ = -60.0f;
    int holdCounterL_ = 0;
    int holdCounterR_ = 0;
    bool clipping_ = false;

    float displayGr_ = 0.0f;
    float displayGate_ = 1.0f;

    std::function<void()> onClipClicked_;

    float linearToDbClamped(float lin) const noexcept;
    float dbToNorm(float db) const noexcept;
};

} // namespace lmf::ui
