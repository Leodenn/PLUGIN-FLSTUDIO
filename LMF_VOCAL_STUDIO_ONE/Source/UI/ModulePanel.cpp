#include "ModulePanel.h"
#include "LookAndFeel.h"
#include <cmath>

namespace lmf::ui {

void ModulePanel::PowerLedButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool /*isDown*/) {
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float r = 4.5f;
    const bool on = getToggleState();

    if (on) {
        g.setColour(accent_.withAlpha(shouldDrawButtonAsHighlighted ? 0.35f : 0.20f));
        g.fillEllipse(c.x - r - 2.5f, c.y - r - 2.5f, (r + 2.5f) * 2.0f, (r + 2.5f) * 2.0f);
        g.setColour(accent_);
        g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.fillEllipse(c.x - 1.5f, c.y - 2.0f, 2.5f, 2.0f);
    } else {
        g.setColour(Colors::recessedBg);
        g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Colors::electricBlue : Colors::borderStrong);
        g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.1f);
    }
}

ModulePanel::ModulePanel(juce::AudioProcessorValueTreeState& apvts,
                         const juce::String& activeParamId,
                         const juce::String& title,
                         const juce::String& subtitle,
                         juce::Colour accentColour,
                         IconType iconType)
    : title_(title),
      subtitle_(subtitle),
      accentColour_(accentColour),
      iconType_(iconType),
      powerLedButton_(accentColour) {
    addAndMakeVisible(powerLedButton_);
    powerAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, activeParamId, powerLedButton_);

    lastToggleState_ = powerLedButton_.getToggleState();
    activeAnim_ = lastToggleState_ ? 1.0f : 0.0f;
    powerLedButton_.onClick = [this]() {
        if (onActiveChanged_) {
            onActiveChanged_(powerLedButton_.getToggleState());
        }
    };
}

void ModulePanel::tickAnimation() {
    const bool isOn = powerLedButton_.getToggleState();
    if (isOn != lastToggleState_) {
        lastToggleState_ = isOn;
        if (onActiveChanged_) {
            onActiveChanged_(isOn);
        }
    }

    const float target = isOn ? 1.0f : 0.0f;
    if (std::abs(target - activeAnim_) > 0.01f) {
        activeAnim_ += (target - activeAnim_) * 0.28f;
        if (std::abs(target - activeAnim_) <= 0.01f) {
            activeAnim_ = target;
        }
        repaint();
    }
}

juce::Rectangle<int> ModulePanel::getContentArea() const {
    auto r = getLocalBounds().reduced(6, 6);
    r.removeFromTop(42);
    return r;
}

void ModulePanel::drawModuleIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) const {
    g.setColour(col.withAlpha(0.11f));
    g.fillRoundedRectangle(box, 5.0f);
    g.setColour(col.withAlpha(0.45f));
    g.drawRoundedRectangle(box, 5.0f, 1.0f);

    const float x = box.getX();
    const float y = box.getY();
    const float w = box.getWidth();
    const float h = box.getHeight();
    g.setColour(col);

    switch (iconType_) {
        case IconType::Gate: {
            juce::Path p;
            p.startNewSubPath(x + w * 0.18f, y + h * 0.72f);
            p.lineTo(x + w * 0.34f, y + h * 0.28f);
            p.lineTo(x + w * 0.66f, y + h * 0.28f);
            p.lineTo(x + w * 0.82f, y + h * 0.72f);
            g.strokePath(p, juce::PathStrokeType(1.5f));
            break;
        }
        case IconType::NoiseReduction: {
            juce::Path p;
            p.startNewSubPath(x + w * 0.16f, y + h * 0.50f);
            p.lineTo(x + w * 0.32f, y + h * 0.26f);
            p.lineTo(x + w * 0.48f, y + h * 0.74f);
            p.lineTo(x + w * 0.64f, y + h * 0.30f);
            p.lineTo(x + w * 0.84f, y + h * 0.50f);
            g.strokePath(p, juce::PathStrokeType(1.5f));
            break;
        }
        case IconType::Equalizer: {
            for (int i = 0; i < 3; ++i) {
                const float lx = x + w * (0.28f + i * 0.22f);
                g.drawLine(lx, y + h * 0.22f, lx, y + h * 0.78f, 1.3f);
                const float cy = y + h * (i == 1 ? 0.36f : 0.60f);
                g.fillRect(lx - 2.5f, cy - 1.5f, 5.0f, 3.0f);
            }
            break;
        }
        case IconType::Compressor: {
            juce::Path p;
            p.startNewSubPath(x + w * 0.18f, y + h * 0.74f);
            p.lineTo(x + w * 0.46f, y + h * 0.44f);
            p.lineTo(x + w * 0.82f, y + h * 0.26f);
            g.strokePath(p, juce::PathStrokeType(1.6f));
            break;
        }
        case IconType::DeEsser: {
            g.setFont(StudioLookAndFeel::makeFont(13.0f, true));
            g.drawText("S", box, juce::Justification::centred, false);
            break;
        }
        case IconType::Reverb: {
            const auto c = box.getCentre();
            const float r = w * 0.28f;
            juce::Path cube;
            cube.startNewSubPath(c.x, c.y - r);
            cube.lineTo(c.x + r, c.y - r * 0.45f);
            cube.lineTo(c.x + r, c.y + r * 0.55f);
            cube.lineTo(c.x, c.y + r);
            cube.lineTo(c.x - r, c.y + r * 0.55f);
            cube.lineTo(c.x - r, c.y - r * 0.45f);
            cube.closeSubPath();
            g.strokePath(cube, juce::PathStrokeType(1.4f));
            break;
        }
        case IconType::Delay: {
            g.drawEllipse(box.reduced(5.0f), 1.4f);
            const auto c = box.getCentre();
            g.drawLine(c.x, c.y, c.x, c.y - 4.5f, 1.4f);
            g.drawLine(c.x, c.y, c.x + 3.5f, c.y + 1.5f, 1.4f);
            break;
        }
        case IconType::Stereo: {
            g.setFont(StudioLookAndFeel::makeFont(9.5f, true));
            g.drawText("L R", box, juce::Justification::centred, false);
            break;
        }
        case IconType::Limiter: {
            juce::Path shield;
            shield.startNewSubPath(x + w * 0.5f, y + h * 0.18f);
            shield.lineTo(x + w * 0.78f, y + h * 0.30f);
            shield.lineTo(x + w * 0.72f, y + h * 0.68f);
            shield.lineTo(x + w * 0.5f, y + h * 0.84f);
            shield.lineTo(x + w * 0.28f, y + h * 0.68f);
            shield.lineTo(x + w * 0.22f, y + h * 0.30f);
            shield.closeSubPath();
            g.strokePath(shield, juce::PathStrokeType(1.4f));
            break;
        }
    }
}

void ModulePanel::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    // Subtle elevation shadow
    g.setColour(juce::Colour(0xFF94A3B8).withAlpha(0.14f));
    g.fillRoundedRectangle(bounds.translated(0.0f, 1.5f), 8.0f);

    // Clean light white/pearl card surface
    juce::ColourGradient bgGrad(Colors::panelBgTop, bounds.getTopLeft(),
                                Colors::panelBg, bounds.getBottomLeft(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Crisp hairline border tinted by active state
    const auto borderCol = Colors::borderLight.interpolatedWith(accentColour_, 0.35f * activeAnim_);
    g.setColour(borderCol);
    g.drawRoundedRectangle(bounds, 8.0f, 1.1f);

    // Top crisp accent strip when active
    g.setColour(accentColour_.withAlpha(0.85f * activeAnim_ + 0.15f));
    g.fillRoundedRectangle(bounds.getX() + 10.0f, bounds.getY() + 1.0f,
                           bounds.getWidth() - 20.0f, 2.5f, 1.2f);

    // Header Icon + Title + Subtitle
    const auto activeCol = Colors::textMuted.interpolatedWith(accentColour_, activeAnim_);
    const bool compact = (getWidth() < 112);

    if (!compact) {
        drawModuleIcon(g, juce::Rectangle<float>(8.0f, 10.0f, 22.0f, 22.0f), activeCol);
        g.setFont(StudioLookAndFeel::makeFont(10.5f, true));
        g.setColour(Colors::textPrimary.withMultipliedAlpha(0.50f + 0.50f * activeAnim_));
        g.drawText(title_, 34, 8, getWidth() - 52, 14, juce::Justification::centredLeft, true);

        g.setFont(StudioLookAndFeel::makeFont(8.2f, true));
        g.setColour(activeCol);
        g.drawText(subtitle_, 34, 22, getWidth() - 52, 11, juce::Justification::centredLeft, true);
    } else {
        g.setFont(StudioLookAndFeel::makeFont(10.0f, true));
        g.setColour(activeCol);
        g.drawText(title_, 6, 9, getWidth() - 22, 14, juce::Justification::centred, true);

        g.setFont(StudioLookAndFeel::makeFont(7.8f, true));
        g.setColour(Colors::textSecondary);
        g.drawText(subtitle_, 6, 23, getWidth() - 12, 11, juce::Justification::centred, true);
    }

    // Subtle header divider
    g.setColour(Colors::borderLight);
    g.drawHorizontalLine(40, 8.0f, static_cast<float>(getWidth()) - 8.0f);
}

void ModulePanel::resized() {
    powerLedButton_.setBounds(getWidth() - 19, 7, 14, 14);
}

} // namespace lmf::ui
