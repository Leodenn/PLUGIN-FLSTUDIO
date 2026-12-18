#include "LookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace lmf::ui {

StudioLookAndFeel::StudioLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, Colors::chassisLight);
    setColour(juce::Label::textColourId, Colors::textPrimary);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFFFFFF));
    setColour(juce::TextButton::buttonOnColourId, Colors::electricBlue);
    setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::ComboBox::backgroundColourId, juce::Colours::white);
    setColour(juce::ComboBox::textColourId, Colors::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Colors::borderLight);
    setColour(juce::ComboBox::arrowColourId, Colors::textSecondary);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::electricBlue.withAlpha(0.12f));
    setColour(juce::PopupMenu::highlightedTextColourId, Colors::electricBlue);
}

juce::Font StudioLookAndFeel::makeFont(float size, bool bold, bool italic) {
    auto opts = juce::FontOptions(size);
    if (bold && italic) {
        opts = opts.withStyle("Bold Italic");
    } else if (bold) {
        opts = opts.withStyle("Bold");
    } else if (italic) {
        opts = opts.withStyle("Italic");
    }
    return juce::Font(opts);
}

void StudioLookAndFeel::drawCrownLogo(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour col) {
    const float x = area.getX();
    const float y = area.getY();
    const float w = area.getWidth();
    const float h = area.getHeight();

    juce::Path crown;
    crown.startNewSubPath(x + w * 0.12f, y + h * 0.78f);
    crown.lineTo(x + w * 0.06f, y + h * 0.24f);
    crown.lineTo(x + w * 0.34f, y + h * 0.50f);
    crown.lineTo(x + w * 0.50f, y + h * 0.12f);
    crown.lineTo(x + w * 0.66f, y + h * 0.50f);
    crown.lineTo(x + w * 0.94f, y + h * 0.24f);
    crown.lineTo(x + w * 0.88f, y + h * 0.78f);
    crown.closeSubPath();

    juce::ColourGradient grad(col.brighter(0.25f), area.getTopLeft(),
                              col.darker(0.15f), area.getBottomRight(), false);
    g.setGradientFill(grad);
    g.fillPath(crown);

    g.setColour(col.darker(0.18f));
    g.fillRoundedRectangle(x + w * 0.12f, y + h * 0.83f, w * 0.76f, std::max(2.0f, h * 0.10f), 1.0f);
}

void StudioLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider& slider) {
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    if (radius <= 6.0f) {
        return;
    }

    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool enabled = slider.isEnabled();
    const bool hovered = slider.isMouseOverOrDragging();

    const int accentArgb = static_cast<int>(slider.getProperties().getWithDefault("accentColour", static_cast<int>(Colors::electricBlue.getARGB())));
    const auto accent = enabled ? juce::Colour(static_cast<juce::uint32>(accentArgb)) : Colors::textMuted;

    // Subtle precision tick dots around outer perimeter
    const float tickR = radius - 1.5f;
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float tx = centre.x + std::sin(a) * tickR;
        const float ty = centre.y - std::cos(a) * tickR;
        g.setColour((t <= sliderPos + 0.02f && enabled) ? accent.withAlpha(0.85f) : Colors::borderStrong.withAlpha(0.65f));
        g.fillEllipse(tx - 0.9f, ty - 0.9f, 1.8f, 1.8f);
    }

    // Light recessed track arc
    const float arcRadius = radius - 4.5f;
    const float arcThick = 3.0f;

    juce::Path trackArc;
    trackArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xFFE1E7F0));
    g.strokePath(trackArc, juce::PathStrokeType(arcThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active colored arc
    if (sliderPos > 0.002f && enabled) {
        juce::Path glowArc;
        glowArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        if (hovered) {
            g.setColour(accent.withAlpha(0.22f));
            g.strokePath(glowArc, juce::PathStrokeType(arcThick + 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour(accent);
        g.strokePath(glowArc, juce::PathStrokeType(arcThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Clean light brushed pearl/anodized aluminum dial cap
    const float knobRadius = std::max(5.0f, radius - 9.0f);
    const juce::Rectangle<float> knobBounds(centre.x - knobRadius, centre.y - knobRadius,
                                            knobRadius * 2.0f, knobRadius * 2.0f);

    // Subtle soft drop shadow for depth
    g.setColour(juce::Colour(0xFF9AA5B8).withAlpha(0.32f));
    g.fillEllipse(knobBounds.translated(0.0f, 1.4f).expanded(0.8f));

    // Satin light metallic dial face
    juce::ColourGradient capGrad(juce::Colour(0xFFFFFFFF), knobBounds.getTopLeft(),
                                 juce::Colour(0xFFE2E8F0), knobBounds.getBottomRight(), false);
    g.setGradientFill(capGrad);
    g.fillEllipse(knobBounds);

    // Outer precision ring
    g.setColour(hovered && enabled ? accent : Colors::borderStrong);
    g.drawEllipse(knobBounds, hovered && enabled ? 1.4f : 1.0f);

    const auto innerRing = knobBounds.reduced(2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.drawEllipse(innerRing, 0.9f);

    // Pointer indicator notch
    juce::Path pointer;
    const float ptrLen = knobRadius * 0.56f;
    const float ptrThick = 2.2f;
    pointer.addRoundedRectangle(-ptrThick * 0.5f, -knobRadius + 2.5f, ptrThick, ptrLen, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(enabled ? accent : Colors::textMuted);
    g.fillPath(pointer);
}

void StudioLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown) {
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto baseCol = backgroundColour;

    if (button.getToggleState()) {
        baseCol = button.findColour(juce::TextButton::buttonOnColourId);
    }

    if (shouldDrawButtonAsDown) {
        baseCol = baseCol.darker(0.10f);
    } else if (shouldDrawButtonAsHighlighted) {
        baseCol = button.getToggleState() ? baseCol.brighter(0.08f) : baseCol.darker(0.04f);
    }

    g.setColour(baseCol);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(button.getToggleState() ? baseCol.darker(0.12f)
                                        : (shouldDrawButtonAsHighlighted ? Colors::electricBlue.withAlpha(0.6f) : Colors::borderStrong));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void StudioLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool /*shouldDrawButtonAsHighlighted*/,
                                       bool /*shouldDrawButtonAsDown*/) {
    g.setFont(makeFont(10.5f, true));
    g.setColour(button.findColour(button.getToggleState()
                                      ? juce::TextButton::textColourOnId
                                      : juce::TextButton::textColourOffId)
                    .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.45f));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(4, 1),
                     juce::Justification::centred, 1);
}

void StudioLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                     int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                     juce::ComboBox& box) {
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(isButtonDown ? Colors::pillBg : juce::Colours::white);
    g.fillRoundedRectangle(bounds, 4.5f);
    g.setColour(box.hasKeyboardFocus(false) ? Colors::electricBlue : Colors::borderStrong);
    g.drawRoundedRectangle(bounds, 4.5f, 1.0f);

    const float arrowX = static_cast<float>(width) - 13.0f;
    const float arrowY = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path arrow;
    arrow.addTriangle(arrowX, arrowY, arrowX + 7.0f, arrowY, arrowX + 3.5f, arrowY + 4.5f);
    g.setColour(Colors::textSecondary);
    g.fillPath(arrow);
}

juce::Font StudioLookAndFeel::getComboBoxFont(juce::ComboBox& /*box*/) {
    return makeFont(10.5f, false);
}

juce::Font StudioLookAndFeel::getLabelFont(juce::Label& /*label*/) {
    return makeFont(10.0f, false);
}

juce::Font StudioLookAndFeel::getTextButtonFont(juce::TextButton&, int /*buttonHeight*/) {
    return makeFont(10.5f, true);
}

} // namespace lmf::ui
