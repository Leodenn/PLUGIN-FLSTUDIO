#include "LookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace lmf::ui {

StudioLookAndFeel::StudioLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, Colors::chassisDark);
    setColour(juce::Label::textColourId, Colors::textPrimary);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1D222C));
    setColour(juce::TextButton::buttonOnColourId, Colors::gold);
    setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xFF121419));
    setColour(juce::ComboBox::backgroundColourId, Colors::recessedBg);
    setColour(juce::ComboBox::textColourId, Colors::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Colors::borderMetal);
    setColour(juce::ComboBox::arrowColourId, Colors::textSecondary);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF181C24));
    setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::gold.withAlpha(0.24f));
    setColour(juce::PopupMenu::highlightedTextColourId, Colors::goldBright);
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

    juce::ColourGradient grad(col.brighter(0.35f), area.getTopLeft(),
                              col.darker(0.35f), area.getBottomRight(), false);
    g.setGradientFill(grad);
    g.fillPath(crown);

    g.setColour(col.darker(0.25f));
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

    const int accentArgb = static_cast<int>(slider.getProperties().getWithDefault("accentColour", static_cast<int>(Colors::gold.getARGB())));
    const auto accent = enabled ? juce::Colour(static_cast<juce::uint32>(accentArgb)) : Colors::textMuted;

    // Subtle tick dots around outer perimeter
    const float tickR = radius - 1.5f;
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float tx = centre.x + std::sin(a) * tickR;
        const float ty = centre.y - std::cos(a) * tickR;
        g.setColour((t <= sliderPos + 0.02f && enabled) ? accent.withAlpha(0.7f) : Colors::borderHighlight.withAlpha(0.55f));
        g.fillEllipse(tx - 0.9f, ty - 0.9f, 1.8f, 1.8f);
    }

    // Track arc
    const float arcRadius = radius - 4.5f;
    const float arcThick = 2.6f;

    juce::Path trackArc;
    trackArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xFF212632));
    g.strokePath(trackArc, juce::PathStrokeType(arcThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active colored glow arc
    if (sliderPos > 0.002f && enabled) {
        juce::Path glowArc;
        glowArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accent.withAlpha(hovered ? 0.35f : 0.20f));
        g.strokePath(glowArc, juce::PathStrokeType(arcThick + 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(accent);
        g.strokePath(glowArc, juce::PathStrokeType(arcThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Metallic dark hardware dial cap
    const float knobRadius = std::max(5.0f, radius - 8.5f);
    const juce::Rectangle<float> knobBounds(centre.x - knobRadius, centre.y - knobRadius,
                                            knobRadius * 2.0f, knobRadius * 2.0f);

    // Outer recessed bezel shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(knobBounds.expanded(1.5f));

    // Brushed metallic dial face
    juce::ColourGradient capGrad(juce::Colour(0xFF2D333F), knobBounds.getTopLeft(),
                                 juce::Colour(0xFF101319), knobBounds.getBottomRight(), false);
    g.setGradientFill(capGrad);
    g.fillEllipse(knobBounds);

    // Inner specular bevel ring
    g.setColour(hovered && enabled ? accent.withAlpha(0.75f) : Colors::borderHighlight.withAlpha(0.65f));
    g.drawEllipse(knobBounds, 1.1f);

    const auto innerRing = knobBounds.reduced(2.5f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawEllipse(innerRing, 0.9f);

    // Pointer indicator notch
    juce::Path pointer;
    const float ptrLen = knobRadius * 0.58f;
    const float ptrThick = 2.0f;
    pointer.addRoundedRectangle(-ptrThick * 0.5f, -knobRadius + 2.5f, ptrThick, ptrLen, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(enabled ? accent.interpolatedWith(juce::Colours::white, 0.45f) : Colors::textMuted);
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
        baseCol = baseCol.darker(0.18f);
    } else if (shouldDrawButtonAsHighlighted) {
        baseCol = baseCol.brighter(0.12f);
    }

    juce::ColourGradient grad(baseCol.brighter(0.08f), bounds.getTopLeft(),
                              baseCol.darker(0.14f), bounds.getBottomLeft(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 4.5f);

    g.setColour(button.getToggleState() ? baseCol.brighter(0.25f) : Colors::borderHighlight);
    g.drawRoundedRectangle(bounds, 4.5f, 1.0f);
}

void StudioLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool /*shouldDrawButtonAsHighlighted*/,
                                       bool /*shouldDrawButtonAsDown*/) {
    g.setFont(makeFont(11.0f, true));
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
    g.setColour(isButtonDown ? juce::Colour(0xFF1A1E28) : Colors::recessedBg);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(box.hasKeyboardFocus(false) ? Colors::gold : Colors::borderMetal);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    const float arrowX = static_cast<float>(width) - 14.0f;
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
    return makeFont(10.5f, false);
}

juce::Font StudioLookAndFeel::getTextButtonFont(juce::TextButton&, int /*buttonHeight*/) {
    return makeFont(11.0f, true);
}

} // namespace lmf::ui
