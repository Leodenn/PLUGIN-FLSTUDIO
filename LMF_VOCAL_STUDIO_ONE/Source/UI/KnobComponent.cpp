#include "KnobComponent.h"
#include "LookAndFeel.h"
#include <cmath>

namespace lmf::ui {

KnobComponent::KnobComponent(juce::AudioProcessorValueTreeState& apvts,
                             const juce::String& paramId,
                             const juce::String& title,
                             juce::Colour accentColour,
                             const juce::String& unitSuffix,
                             Layout layout,
                             const juce::String& minLabel,
                             const juce::String& maxLabel)
    : accentColour_(accentColour),
      title_(title),
      unitSuffix_(unitSuffix),
      layout_(layout),
      minLabel_(minLabel),
      maxLabel_(maxLabel) {
    slider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(false, false, this);
    slider_.setDoubleClickReturnValue(true, apvts.getParameter(paramId)
                                                ? apvts.getParameter(paramId)->convertFrom0to1(
                                                      apvts.getParameter(paramId)->getDefaultValue())
                                                : 0.0f);
    slider_.getProperties().set("accentColour", static_cast<int>(accentColour_.getARGB()));
    addAndMakeVisible(slider_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
    slider_.onValueChange = [this]() { updateValueText(); };
    updateValueText();
}

void KnobComponent::setCustomFormatter(std::function<juce::String(double)> formatter) {
    customFormatter_ = std::move(formatter);
    updateValueText();
}

void KnobComponent::updateValueText() {
    const double val = slider_.getValue();
    if (customFormatter_) {
        valueText_ = customFormatter_(val);
    } else {
        juce::String txt;
        if (unitSuffix_ == "Hz" && std::abs(val) >= 1000.0) {
            txt = juce::String(val / 1000.0, 1) + " kHz";
        } else if (unitSuffix_ == ":1") {
            txt = juce::String(val, 1) + ":1";
        } else if (unitSuffix_ == "%") {
            txt = juce::String(static_cast<int>(std::round(val))) + "%";
        } else if (unitSuffix_ == "Q") {
            txt = juce::String(val, 2);
        } else {
            if (std::abs(val) >= 100.0) {
                txt = juce::String(static_cast<int>(std::round(val)));
            } else {
                txt = juce::String(val, 1);
            }
            if (unitSuffix_.isNotEmpty()) {
                txt << " " << unitSuffix_;
            }
        }
        valueText_ = txt;
    }
    repaint();
}

void KnobComponent::setModuleEnabled(bool enabled) {
    if (moduleEnabled_ != enabled) {
        moduleEnabled_ = enabled;
        slider_.setEnabled(enabled);
        repaint();
    }
}

void KnobComponent::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat();
    if (layout_ == Layout::Vertical) {
        const auto slBounds = slider_.getBounds().toFloat();

        if (minLabel_.isNotEmpty() || maxLabel_.isNotEmpty()) {
            g.setFont(StudioLookAndFeel::makeFont(8.0f, false));
            g.setColour(Colors::textMuted);
            g.drawText(minLabel_, static_cast<int>(bounds.getX()), static_cast<int>(slBounds.getBottom()) - 10,
                       24, 10, juce::Justification::left, false);
            g.drawText(maxLabel_, static_cast<int>(bounds.getRight()) - 26, static_cast<int>(slBounds.getBottom()) - 10,
                       26, 10, juce::Justification::right, false);
        }

        if (title_.isNotEmpty()) {
            g.setFont(StudioLookAndFeel::makeFont(9.5f, true));
            g.setColour(moduleEnabled_ ? Colors::textSecondary : Colors::textMuted);
            g.drawText(title_, 0, static_cast<int>(bounds.getHeight()) - 29, getWidth(), 13,
                       juce::Justification::centred, false);
        }

        const float pillW = std::min(bounds.getWidth() - 4.0f, 60.0f);
        const juce::Rectangle<float> pill((bounds.getWidth() - pillW) * 0.5f,
                                          bounds.getBottom() - 15.0f,
                                          pillW,
                                          14.0f);
        g.setColour(Colors::pillBg);
        g.fillRoundedRectangle(pill, 3.5f);
        g.setColour(Colors::borderLight);
        g.drawRoundedRectangle(pill, 3.5f, 0.9f);

        g.setFont(StudioLookAndFeel::makeFont(9.2f, true));
        g.setColour(moduleEnabled_ ? Colors::textPrimary : Colors::textMuted);
        g.drawText(valueText_, pill, juce::Justification::centred, false);
    } else {
        const auto slBounds = slider_.getBounds().toFloat();
        const float textX = slBounds.getRight() + 6.0f;
        const float textW = std::max(10.0f, bounds.getRight() - textX);

        g.setFont(StudioLookAndFeel::makeFont(10.5f, true));
        g.setColour(moduleEnabled_ ? Colors::textPrimary : Colors::textMuted);
        g.drawText(title_, static_cast<int>(textX), static_cast<int>(bounds.getCentreY()) - 15,
                   static_cast<int>(textW), 14, juce::Justification::centredLeft, false);

        const juce::Rectangle<float> pill(textX, bounds.getCentreY() + 1.0f, std::min(textW, 56.0f), 15.0f);
        g.setColour(Colors::pillBg);
        g.fillRoundedRectangle(pill, 3.5f);
        g.setColour(Colors::borderLight);
        g.drawRoundedRectangle(pill, 3.5f, 0.9f);

        g.setFont(StudioLookAndFeel::makeFont(9.2f, true));
        g.setColour(moduleEnabled_ ? Colors::textPrimary : Colors::textMuted);
        g.drawText(valueText_, pill, juce::Justification::centred, false);
    }
}

void KnobComponent::resized() {
    auto area = getLocalBounds();
    if (layout_ == Layout::Vertical) {
        const int bottomReserved = title_.isNotEmpty() ? 29 : 16;
        area.removeFromBottom(bottomReserved);
        const int side = std::min(area.getWidth(), area.getHeight());
        slider_.setBounds(area.withSizeKeepingCentre(side, side));
    } else {
        const int side = std::min(area.getHeight(), static_cast<int>(area.getWidth() * 0.52f));
        slider_.setBounds(area.getX() + 2, area.getCentreY() - side / 2, side, side);
    }
}

} // namespace lmf::ui
