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

    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        for (int bs : { 32, 128, 512 }) {
            // Stereo layout
            proc.setPlayConfigDetails(2, 2, sr, bs);
            proc.prepareToPlay(sr, bs);

            juce::AudioBuffer<float> buf(2, bs);
            juce::MidiBuffer midi;
            fillSineBuffer(buf, sr, 440.0, 0.35f);
            proc.processBlock(buf, midi);
            assert(bufferAllFinite(buf));

            // Mono layout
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

void testGlobalBypassAndStatePersistence() {
    LMFVocalStudioOneAudioProcessor proc;
    proc.setPlayConfigDetails(2, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);

    // Apply Vocal Presence preset
    proc.getPresetManager().applyFactoryPresetByName("Vocal Presence");
    const float expectedMid = proc.getAPVTS().getRawParameterValue("eq_mid")->load();
    assert(std::abs(expectedMid - 3.5f) < 0.05f);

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

    // Test A/B comparison and state serialization round-trip
    proc.toggleAB();
    assert(proc.isSlotBActive());
    proc.getPresetManager().applyFactoryPresetByName("Podcast");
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
    assert(std::abs(restored.getAPVTS().getRawParameterValue("eq_mid")->load() - 3.5f) < 0.05f);
}

void testAllFactoryPresetsFinite() {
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
}

} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceInit;
    testProcessorLifecycleAndLayouts();
    testGlobalBypassAndStatePersistence();
    testAllFactoryPresetsFinite();
    std::cout << "ALL JUCE PLUGIN INTEGRATION TESTS PASSED!\n";
    return 0;
}
