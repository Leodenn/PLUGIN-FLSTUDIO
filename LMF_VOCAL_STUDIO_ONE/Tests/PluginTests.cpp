#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace {

bool bufferAllFinite(const juce::AudioBuffer<float>& buf) {
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
        const float* data = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            if (!std::isfinite(data[i])) {
                return false;
            }
        }
    }
    return true;
}

float bufferRms(const juce::AudioBuffer<float>& buf) {
    double sum = 0.0;
    const int total = buf.getNumChannels() * buf.getNumSamples();
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
        const float* data = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            sum += static_cast<double>(data[i]) * static_cast<double>(data[i]);
        }
    }
    return static_cast<float>(std::sqrt(sum / std::max(1, total)));
}

void fillSineBuffer(juce::AudioBuffer<float>& buf, double sr, double freqHz, float amp) {
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
        float* data = buf.getWritePointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            data[i] = amp * static_cast<float>(std::sin(2.0 * 3.14159265358979323846 * freqHz * i / sr));
        }
    }
}

void testProcessorLifecycleAndLayouts() {
    LMFVocalStudioOneAudioProcessor proc;
    assert(proc.getLatencySamples() == 0);
    assert(proc.getNumPrograms() == 8);

    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        for (int bs : { 32, 128, 512 }) {
            proc.setPlayConfigDetails(2, 2, sr, bs);
            proc.prepareToPlay(sr, bs);

            juce::AudioBuffer<float> buf(2, bs);
            juce::MidiBuffer midi;
            fillSineBuffer(buf, sr, 440.0, 0.35f);
            proc.processBlock(buf, midi);
            assert(bufferAllFinite(buf));

            proc.setPlayConfigDetails(1, 1, sr, bs);
            proc.prepareToPlay(sr, bs);
            juce::AudioBuffer<float> monoBuf(1, bs);
            fillSineBuffer(monoBuf, sr, 440.0, 0.35f);
            proc.processBlock(monoBuf, midi);
            assert(bufferAllFinite(monoBuf));

            proc.releaseResources();
        }
    }
}

void testGlobalBypassPresetsClipAndState() {
    LMFVocalStudioOneAudioProcessor proc;
    proc.setPlayConfigDetails(2, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);

    // Verify all 8 required presets can be applied by exact name
    const char* requiredPresets[] = {
        "Clean Vocal", "Warm Vocal", "Deep Voice", "Bright Vocal",
        "Podcast", "Rap Vocal", "Pop Vocal", "Studio Recording"
    };
    for (const char* name : requiredPresets) {
        assert(proc.getPresetManager().applyFactoryPresetByName(name));
    }

    // Apply Pop Vocal preset and inspect 6-band EQ param
    assert(proc.getPresetManager().applyFactoryPresetByName("Pop Vocal"));
    const float expectedMid = proc.getAPVTS().getRawParameterValue("eq_mid_gain")->load();
    assert(std::abs(expectedMid - 2.0f) < 0.05f);

    // Verify Global Bypass leaves input untouched
    auto* bypassParam = proc.getAPVTS().getParameter("global_bypass");
    bypassParam->setValueNotifyingHost(1.0f);

    juce::AudioBuffer<float> dry(2, 512);
    fillSineBuffer(dry, 48000.0, 500.0, 0.25f);
    juce::AudioBuffer<float> processed(dry);
    juce::MidiBuffer midi;
    proc.processBlock(processed, midi);

    const float rmsDiff = std::abs(bufferRms(dry) - bufferRms(processed));
    assert(rmsDiff < 1.0e-5f);

    // Turn off bypass and verify processed signal differs from dry
    bypassParam->setValueNotifyingHost(0.0f);
    juce::AudioBuffer<float> wet(dry);
    proc.processBlock(wet, midi);
    assert(bufferAllFinite(wet));
    assert(std::abs(bufferRms(dry) - bufferRms(wet)) > 0.005f);

    // Verify Input Clipping telemetry triggers on > 0 dBFS input and resets cleanly
    juce::AudioBuffer<float> hotIn(2, 256);
    fillSineBuffer(hotIn, 48000.0, 440.0, 1.2f);
    proc.processBlock(hotIn, midi);
    assert(proc.getMeterSnapshot().inputClipping);
    proc.resetClipIndicator();
    assert(!proc.getMeterSnapshot().inputClipping);
    assert(!proc.getMeterSnapshot().outputClipping);

    // Test A/B comparison and state serialization round-trip
    proc.toggleAB();
    assert(proc.isSlotBActive());
    assert(proc.getPresetManager().applyFactoryPresetByName("Podcast"));
    assert(std::abs(proc.getAPVTS().getRawParameterValue("comp_ratio")->load() - 5.2f) < 0.1f);

    juce::MemoryBlock stateData;
    proc.getStateInformation(stateData);
    assert(stateData.getSize() > 0);

    LMFVocalStudioOneAudioProcessor restored;
    restored.setPlayConfigDetails(2, 2, 48000.0, 512);
    restored.prepareToPlay(48000.0, 512);
    restored.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize()));

    assert(restored.isSlotBActive());
    assert(std::abs(restored.getAPVTS().getRawParameterValue("comp_ratio")->load() - 5.2f) < 0.1f);

    restored.toggleAB();
    assert(!restored.isSlotBActive());
    assert(std::abs(restored.getAPVTS().getRawParameterValue("eq_mid_gain")->load() - 2.0f) < 0.05f);
}

void testAllFactoryPresetsFiniteAndEditorSafe() {
    LMFVocalStudioOneAudioProcessor proc;
    proc.setPlayConfigDetails(2, 2, 48000.0, 256);
    proc.prepareToPlay(48000.0, 256);
    juce::MidiBuffer midi;

    for (int i = 0; i < proc.getNumPrograms(); ++i) {
        proc.setCurrentProgram(i);
        juce::AudioBuffer<float> buf(2, 256);
        fillSineBuffer(buf, 48000.0, 440.0, 0.4f);
        proc.processBlock(buf, midi);
        assert(bufferAllFinite(buf));
    }

    // Instantiate and resize PluginEditor to verify all APVTS attachments match valid parameter IDs
    std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
    assert(editor != nullptr);
    assert(editor->getWidth() == 900 && editor->getHeight() == 600);
    editor->setSize(900, 600);
    editor->setSize(720, 480);
    editor->setSize(1920, 1080);
}

} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceInit;
    testProcessorLifecycleAndLayouts();
    testGlobalBypassPresetsClipAndState();
    testAllFactoryPresetsFiniteAndEditorSafe();
    std::cout << "ALL JUCE PLUGIN INTEGRATION TESTS PASSED!\n";
    return 0;
}
