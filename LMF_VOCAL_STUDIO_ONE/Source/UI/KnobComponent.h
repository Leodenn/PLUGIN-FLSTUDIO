#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

namespace lmf::ui {

class KnobComponent : public juce::Component {
public:
    enum class Layout {
        Vertical,
        HorizontalRight
    };

    KnobComponent(juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramId,
                  const juce::String& title,
                  juce::Colour accentColour,
                  const juce::String& unitSuffix = {},
                  Layout layout = Layout::Vertical,
                  const juce::String& minLabel = {},
                  const juce::String& maxLabel = {});

    void setCustomFormatter(std::function<juce::String(double)> formatter);
    void setModuleEnabled(bool enabled);

    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::Slider& getSlider() noexcept { return slider_; }

private:
    juce::Slider slider_;
    juce::Colour accentColour_;
    juce::String title_;
    juce::String unitSuffix_;
    Layout layout_;
    juce::String minLabel_;
    juce::String maxLabel_;
    juce::String valueText_;
    bool moduleEnabled_ = true;

    std::function<juce::String(double)> customFormatter_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;

    void updateValueText();
};

} // namespace lmf::ui
