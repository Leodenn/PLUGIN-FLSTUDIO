#include "PresetManager.h"

namespace lmf {

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts) {
    buildFactoryPresets();
}

void PresetManager::buildFactoryPresets() {
    factoryPresets_.clear();

    // 1. Vocal Natural
    factoryPresets_.push_back({
        "Vocal Natural",
        "Lead",
        {
            { "global_bypass", 0.0f }, { "in_gain", 0.0f }, { "analog_mode", 1.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -45.0f }, { "gate_attack", 1.0f }, { "gate_hold", 60.0f }, { "gate_release", 120.0f }, { "gate_range", -80.0f }, { "gate_key_filter", 0.0f },
            { "nr_active", 1.0f }, { "nr_amount", 50.0f }, { "nr_threshold", -30.0f }, { "nr_attack", 10.0f }, { "nr_release", 200.0f }, { "nr_mode", 1.0f },
            { "eq_active", 1.0f }, { "eq_low", -2.0f }, { "eq_mid", 0.0f }, { "eq_high", 3.0f },
            { "comp_active", 1.0f }, { "comp_threshold", -18.0f }, { "comp_ratio", 3.0f }, { "comp_attack", 5.0f }, { "comp_release", 120.0f }, { "comp_knee", 75.0f }, { "comp_makeup", 2.0f },
            { "deess_active", 1.0f }, { "deess_threshold", -30.0f }, { "deess_freq", 4000.0f }, { "deess_attack", 1.0f }, { "deess_release", 100.0f }, { "deess_amount", 60.0f },
            { "reverb_active", 1.0f }, { "reverb_mix", 20.0f }, { "reverb_predelay", 20.0f }, { "reverb_decay", 1.8f }, { "reverb_tone", 50.0f }, { "reverb_type", 1.0f },
            { "delay_active", 1.0f }, { "delay_mix", 20.0f }, { "delay_time", 250.0f }, { "delay_feedback", 30.0f }, { "delay_lowcut", 200.0f }, { "delay_highcut", 8000.0f }, { "delay_type", 2.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 100.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 18.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -0.5f }, { "out_lim_ceiling", -0.1f }, { "out_gain", 0.0f }
        }
    });

    // 2. Studio Clean
    factoryPresets_.push_back({
        "Studio Clean",
        "Studio",
        {
            { "global_bypass", 0.0f }, { "in_gain", 0.0f }, { "analog_mode", 0.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -48.0f }, { "gate_attack", 1.2f }, { "gate_hold", 65.0f }, { "gate_release", 110.0f }, { "gate_range", -75.0f }, { "gate_key_filter", 1.0f },
            { "nr_active", 1.0f }, { "nr_amount", 40.0f }, { "nr_threshold", -42.0f }, { "nr_attack", 8.0f }, { "nr_release", 180.0f }, { "nr_mode", 0.0f },
            { "eq_active", 1.0f }, { "eq_low", -1.5f }, { "eq_mid", 1.8f }, { "eq_high", 2.5f },
            { "comp_active", 1.0f }, { "comp_threshold", -20.0f }, { "comp_ratio", 3.8f }, { "comp_attack", 8.0f }, { "comp_release", 110.0f }, { "comp_knee", 65.0f }, { "comp_makeup", 2.5f },
            { "deess_active", 1.0f }, { "deess_threshold", -28.0f }, { "deess_freq", 6500.0f }, { "deess_attack", 0.8f }, { "deess_release", 80.0f }, { "deess_amount", 55.0f },
            { "reverb_active", 1.0f }, { "reverb_mix", 16.0f }, { "reverb_predelay", 14.0f }, { "reverb_decay", 1.4f }, { "reverb_tone", 68.0f }, { "reverb_type", 2.0f },
            { "delay_active", 0.0f }, { "delay_mix", 12.0f }, { "delay_time", 240.0f }, { "delay_feedback", 20.0f }, { "delay_lowcut", 250.0f }, { "delay_highcut", 7000.0f }, { "delay_type", 1.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 110.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 28.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -0.8f }, { "out_lim_ceiling", -0.2f }, { "out_gain", 0.5f }
        }
    });

    // 3. Vocal Presence
    factoryPresets_.push_back({
        "Vocal Presence",
        "Pop / Urban",
        {
            { "global_bypass", 0.0f }, { "in_gain", 0.5f }, { "analog_mode", 1.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -44.0f }, { "gate_attack", 1.0f }, { "gate_hold", 55.0f }, { "gate_release", 100.0f }, { "gate_range", -80.0f }, { "gate_key_filter", 2.0f },
            { "nr_active", 0.0f }, { "nr_amount", 25.0f }, { "nr_threshold", -46.0f }, { "nr_attack", 8.0f }, { "nr_release", 160.0f }, { "nr_mode", 1.0f },
            { "eq_active", 1.0f }, { "eq_low", -2.5f }, { "eq_mid", 3.5f }, { "eq_high", 4.2f },
            { "comp_active", 1.0f }, { "comp_threshold", -22.0f }, { "comp_ratio", 4.8f }, { "comp_attack", 4.0f }, { "comp_release", 90.0f }, { "comp_knee", 50.0f }, { "comp_makeup", 3.5f },
            { "deess_active", 1.0f }, { "deess_threshold", -29.0f }, { "deess_freq", 6200.0f }, { "deess_attack", 0.5f }, { "deess_release", 75.0f }, { "deess_amount", 68.0f },
            { "reverb_active", 1.0f }, { "reverb_mix", 22.0f }, { "reverb_predelay", 24.0f }, { "reverb_decay", 2.1f }, { "reverb_tone", 72.0f }, { "reverb_type", 2.0f },
            { "delay_active", 1.0f }, { "delay_mix", 16.0f }, { "delay_time", 320.0f }, { "delay_feedback", 28.0f }, { "delay_lowcut", 300.0f }, { "delay_highcut", 6500.0f }, { "delay_type", 2.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 122.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 52.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -1.2f }, { "out_lim_ceiling", -0.2f }, { "out_gain", 0.8f }
        }
    });

    // 4. Podcast
    factoryPresets_.push_back({
        "Podcast",
        "Voiceover",
        {
            { "global_bypass", 0.0f }, { "in_gain", 1.0f }, { "analog_mode", 1.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -42.0f }, { "gate_attack", 1.5f }, { "gate_hold", 95.0f }, { "gate_release", 140.0f }, { "gate_range", -85.0f }, { "gate_key_filter", 3.0f },
            { "nr_active", 1.0f }, { "nr_amount", 65.0f }, { "nr_threshold", -36.0f }, { "nr_attack", 6.0f }, { "nr_release", 180.0f }, { "nr_mode", 2.0f },
            { "eq_active", 1.0f }, { "eq_low", 1.8f }, { "eq_mid", 2.2f }, { "eq_high", 1.0f },
            { "comp_active", 1.0f }, { "comp_threshold", -21.0f }, { "comp_ratio", 5.2f }, { "comp_attack", 6.0f }, { "comp_release", 120.0f }, { "comp_knee", 45.0f }, { "comp_makeup", 3.8f },
            { "deess_active", 1.0f }, { "deess_threshold", -26.0f }, { "deess_freq", 5800.0f }, { "deess_attack", 0.8f }, { "deess_release", 85.0f }, { "deess_amount", 55.0f },
            { "reverb_active", 0.0f }, { "reverb_mix", 5.0f }, { "reverb_predelay", 8.0f }, { "reverb_decay", 0.6f }, { "reverb_tone", 40.0f }, { "reverb_type", 0.0f },
            { "delay_active", 0.0f }, { "delay_mix", 0.0f }, { "delay_time", 200.0f }, { "delay_feedback", 10.0f }, { "delay_lowcut", 250.0f }, { "delay_highcut", 5000.0f }, { "delay_type", 0.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 100.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 22.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -1.0f }, { "out_lim_ceiling", -0.3f }, { "out_gain", 1.0f }
        }
    });

    // 5. Warm Voice
    factoryPresets_.push_back({
        "Warm Voice",
        "Ballad / Acoustic",
        {
            { "global_bypass", 0.0f }, { "in_gain", 0.0f }, { "analog_mode", 1.0f },
            { "gate_active", 1.0f }, { "gate_threshold", -52.0f }, { "gate_attack", 3.0f }, { "gate_hold", 100.0f }, { "gate_release", 190.0f }, { "gate_range", -60.0f }, { "gate_key_filter", 1.0f },
            { "nr_active", 0.0f }, { "nr_amount", 25.0f }, { "nr_threshold", -48.0f }, { "nr_attack", 12.0f }, { "nr_release", 220.0f }, { "nr_mode", 0.0f },
            { "eq_active", 1.0f }, { "eq_low", 2.8f }, { "eq_mid", -0.8f }, { "eq_high", -1.2f },
            { "comp_active", 1.0f }, { "comp_threshold", -16.0f }, { "comp_ratio", 2.6f }, { "comp_attack", 16.0f }, { "comp_release", 180.0f }, { "comp_knee", 90.0f }, { "comp_makeup", 1.8f },
            { "deess_active", 1.0f }, { "deess_threshold", -24.0f }, { "deess_freq", 7200.0f }, { "deess_attack", 1.5f }, { "deess_release", 110.0f }, { "deess_amount", 35.0f },
            { "reverb_active", 1.0f }, { "reverb_mix", 24.0f }, { "reverb_predelay", 28.0f }, { "reverb_decay", 2.4f }, { "reverb_tone", 35.0f }, { "reverb_type", 1.0f },
            { "delay_active", 1.0f }, { "delay_mix", 14.0f }, { "delay_time", 360.0f }, { "delay_feedback", 28.0f }, { "delay_lowcut", 220.0f }, { "delay_highcut", 4800.0f }, { "delay_type", 1.0f },
            { "stereo_active", 1.0f }, { "stereo_width", 108.0f }, { "stereo_pan", 0.0f }, { "stereo_presence", 15.0f },
            { "out_active", 1.0f }, { "out_lim_thresh", -0.5f }, { "out_lim_ceiling", -0.1f }, { "out_gain", 0.0f }
        }
    });
}

juce::StringArray PresetManager::getFactoryPresetNames() const {
    juce::StringArray names;
    for (const auto& preset : factoryPresets_) {
        names.add(preset.name);
    }
    return names;
}

void PresetManager::setParamValue(const juce::String& paramId, float plainValue) {
    if (auto* param = apvts_.getParameter(paramId)) {
        const float norm = param->convertTo0to1(plainValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

void PresetManager::applyFactoryPreset(int index) {
    if (index < 0 || index >= static_cast<int>(factoryPresets_.size())) {
        return;
    }

    const auto& preset = factoryPresets_[static_cast<size_t>(index)];
    for (const auto& [paramId, value] : preset.values) {
        setParamValue(paramId, value);
    }

    currentPresetName_ = preset.name;
    currentPresetIndex_ = index;
}

bool PresetManager::applyFactoryPresetByName(const juce::String& name) {
    for (int i = 0; i < static_cast<int>(factoryPresets_.size()); ++i) {
        if (factoryPresets_[static_cast<size_t>(i)].name == name) {
            applyFactoryPreset(i);
            return true;
        }
    }
    return false;
}

void PresetManager::restoreDefaults() {
    for (auto* param : apvts_.processor.getParameters()) {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param)) {
            ranged->beginChangeGesture();
            ranged->setValueNotifyingHost(ranged->getDefaultValue());
            ranged->endChangeGesture();
        }
    }
    currentPresetName_ = "Vocal Natural";
    currentPresetIndex_ = 0;
}

bool PresetManager::savePresetToFile(const juce::File& file) const {
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml) {
        return false;
    }
    xml->setAttribute("presetName", file.getFileNameWithoutExtension());
    xml->setAttribute("pluginName", "LMF RECORD'S - Vocal Studio One");
    xml->setAttribute("formatVersion", 2);
    return xml->writeTo(file);
}

bool PresetManager::loadPresetFromFile(const juce::File& file) {
    if (!file.existsAsFile()) {
        return false;
    }
    auto xml = juce::XmlDocument::parse(file);
    if (!xml || !xml->hasTagName(apvts_.state.getType())) {
        return false;
    }
    auto tree = juce::ValueTree::fromXml(*xml);
    if (!tree.isValid()) {
        return false;
    }
    apvts_.replaceState(tree);
    currentPresetName_ = file.getFileNameWithoutExtension();
    currentPresetIndex_ = -1;
    return true;
}

juce::File PresetManager::getDefaultPresetDirectory() {
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("LMF RECORD'S")
                   .getChildFile("Vocal Studio One")
                   .getChildFile("Presets");
    if (!dir.exists()) {
        dir.createDirectory();
    }
    return dir;
}

} // namespace lmf
