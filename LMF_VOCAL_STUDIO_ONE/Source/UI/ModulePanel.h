#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

namespace lmf::ui {

class ModulePanel : public juce::Component {
public:
    enum class IconType {
        Gate,
        NoiseReduction,
        Equalizer,
        Compressor,
        DeEsser,
        Reverb,
        Delay,
        Stereo,
        Limiter
    };

    ModulePanel(juce::AudioProcessorValueTreeState& apvts,
                const juce::String& activeParamId,
                const juce::String& title,
                const juce::String& subtitle,
                juce::Colour accentColour,
                IconType iconType);

    void tickAnimation();
    bool isModuleActive() const noexcept { return powerLedButton_.getToggleState(); }
    juce::Colour getAccentColour() const noexcept { return accentColour_; }

    void setOnActiveChanged(std::function<void(bool)> cb) { onActiveChanged_ = std::move(cb); }

    juce::Rectangle<int> getContentArea() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class PowerLedButton : public juce::Button {
    public:
        explicit PowerLedButton(juce::Colour accent) : juce::Button("Power"), accent_(accent) {
            setClickingTogglesState(true);
        }
        void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool /*isDown*/) override;
    private:
        juce::Colour accent_;
    };

    juce::String title_;
    juce::String subtitle_;
    juce::Colour accentColour_;
    IconType iconType_;

    PowerLedButton powerLedButton_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment_;

    float activeAnim_ = 1.0f;
    bool lastToggleState_ = true;
    std::function<void(bool)> onActiveChanged_;

    void drawModuleIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) const;
};

} // namespace lmf::ui
