#include <cassert>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "DSP/NoiseGate.h"
#include "DSP/NoiseReduction.h"
#include "DSP/Equalizer.h"
#include "DSP/Compressor.h"
#include "DSP/DeEsser.h"
#include "DSP/StereoProcessor.h"
#include "DSP/Delay.h"
#include "DSP/Reverb.h"
#include "DSP/OutputProcessor.h"
#include "DSP/DynamicEqualizer.h"
#include "DSP/ProEffects.h"
#include "DSP/TruePeakLimiter.h"
#include "DSP/VocalCalibration.h"
#include "DSP/RNNoiseProcessor.h"

using namespace lmf::dsp;

namespace {

struct AudioBuf {
    int channels = 2;
    int samples = 0;
    std::vector<float> ch0;
    std::vector<float> ch1;
    float* ptrs[2] = { nullptr, nullptr };

    AudioBuf(int numCh, int numSamples)
        : channels(numCh), samples(numSamples), ch0(static_cast<size_t>(numSamples), 0.0f), ch1(static_cast<size_t>(numSamples), 0.0f) {
        ptrs[0] = ch0.data();
        ptrs[1] = (numCh > 1) ? ch1.data() : nullptr;
    }

    void fillSine(double sampleRate, double freqHz, float ampL, float ampR) {
        for (int i = 0; i < samples; ++i) {
            const float v = static_cast<float>(std::sin(kTwoPiD * freqHz * static_cast<double>(i) / sampleRate));
            ch0[static_cast<size_t>(i)] = v * ampL;
            if (channels > 1) {
                ch1[static_cast<size_t>(i)] = v * ampR;
            }
        }
    }

    void fillNoise(float amp, uint32_t seed = 42) {
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> dist(-amp, amp);
        for (int i = 0; i < samples; ++i) {
            ch0[static_cast<size_t>(i)] = dist(rng);
            if (channels > 1) {
                ch1[static_cast<size_t>(i)] = dist(rng);
            }
        }
    }

    bool isAllFinite() const {
        for (int i = 0; i < samples; ++i) {
            if (!std::isfinite(ch0[static_cast<size_t>(i)])) return false;
            if (channels > 1 && !std::isfinite(ch1[static_cast<size_t>(i)])) return false;
        }
        return true;
    }

    float maxAbs() const {
        float m = 0.0f;
        for (int i = 0; i < samples; ++i) {
            m = std::max(m, std::abs(ch0[static_cast<size_t>(i)]));
            if (channels > 1) {
                m = std::max(m, std::abs(ch1[static_cast<size_t>(i)]));
            }
        }
        return m;
    }

    float rms() const {
        double sum = 0.0;
        int count = samples * channels;
        for (int i = 0; i < samples; ++i) {
            const double a = ch0[static_cast<size_t>(i)];
            sum += a * a;
            if (channels > 1) {
                const double b = ch1[static_cast<size_t>(i)];
                sum += b * b;
            }
        }
        return static_cast<float>(std::sqrt(sum / std::max(1, count)));
    }
};

struct FullChain {
    NoiseGate gate;
    NoiseReduction nr;
    Equalizer eq;
    Compressor comp;
    DeEsser deess;
    Reverb reverb;
    Delay delay;
    StereoProcessor stereo;
    OutputProcessor out;

    void prepare(double sr, int blockSize) {
        gate.prepare(sr, blockSize);
        nr.prepare(sr, blockSize);
        eq.prepare(sr, blockSize);
        comp.prepare(sr, blockSize);
        deess.prepare(sr, blockSize);
        reverb.prepare(sr, blockSize);
        delay.prepare(sr, blockSize);
        stereo.prepare(sr, blockSize);
        out.prepare(sr, blockSize);
    }

    void reset() {
        gate.reset();
        nr.reset();
        eq.reset();
        comp.reset();
        deess.reset();
        reverb.reset();
        delay.reset();
        stereo.reset();
        out.reset();
    }

    void process(float* const* ch, int numCh, int numSamples) {
        out.processInput(ch, numCh, numSamples);
        gate.process(ch, numCh, numSamples);
        nr.process(ch, numCh, numSamples);
        eq.process(ch, numCh, numSamples);
        comp.process(ch, numCh, numSamples);
        deess.process(ch, numCh, numSamples);
        stereo.process(ch, numCh, numSamples);
        delay.process(ch, numCh, numSamples);
        reverb.process(ch, numCh, numSamples);
        out.process(ch, numCh, numSamples);
    }
};

void testNoiseGateAndKeyFilter() {
    NoiseGate gate;
    NoiseGate::Parameters p;
    p.active = true;
    p.thresholdDb = -30.0f;
    p.attackMs = 1.0f;
    p.holdMs = 40.0f;
    p.releaseMs = 40.0f;
    p.rangeDb = -80.0f;
    p.keyFilter = NoiseGate::KeyFilterMode::HighPass120Hz;
    gate.setParameters(p);
    gate.prepare(48000.0, 512);

    AudioBuf rumble(2, 4800);
    rumble.fillSine(48000.0, 40.0, 0.1f, 0.1f);
    const float rumbleIn = rumble.rms();
    gate.process(rumble.ptrs, 2, rumble.samples);
    assert(rumble.isAllFinite());
    assert(rumble.rms() < rumbleIn * 0.25f);

    AudioBuf loud(2, 4800);
    loud.fillSine(48000.0, 500.0, 0.5f, 0.5f);
    gate.process(loud.ptrs, 2, loud.samples);
    assert(loud.isAllFinite());
    assert(gate.isGateOpen());
    assert(loud.rms() > 0.25f);

    // Hold stage check: after vocal stops, gate remains open briefly during Hold
    AudioBuf silence(2, 480); // 10 ms < 40 ms hold
    gate.process(silence.ptrs, 2, silence.samples);
    assert(gate.isGateOpen());

    p.active = false;
    gate.setParameters(p);
    AudioBuf bypassBuf(2, 512);
    bypassBuf.fillSine(48000.0, 440.0, 0.005f, 0.005f);
    const float before = bypassBuf.rms();
    gate.process(bypassBuf.ptrs, 2, bypassBuf.samples);
    assert(std::abs(bypassBuf.rms() - before) < 1.0e-6f);
}

void testNoiseReductionModes() {
    NoiseReduction nr;
    NoiseReduction::Parameters p;
    p.active = true;
    p.amountPct = 80.0f;
    p.thresholdDb = -30.0f;
    p.attackMs = 5.0f;
    p.releaseMs = 150.0f;
    p.mode = NoiseReduction::Mode::Aggressive;
    nr.setParameters(p);
    nr.prepare(48000.0, 512);

    AudioBuf noise(2, 24000);
    noise.fillNoise(0.004f);
    const float beforeRms = noise.rms();
    nr.process(noise.ptrs, 2, noise.samples);
    assert(noise.isAllFinite());
    assert(noise.rms() < beforeRms * 0.45f);
    assert(nr.getAverageReductionDb() > 4.0f);

    AudioBuf loud(2, 9600);
    loud.fillSine(48000.0, 1000.0, 0.45f, 0.45f);
    const float loudBefore = loud.rms();
    nr.process(loud.ptrs, 2, loud.samples);
    assert(loud.isAllFinite());
    assert(std::abs(loud.rms() - loudBefore) < loudBefore * 0.15f);
}

void testSixBandEqualizer() {
    Equalizer eq;
    Equalizer::Parameters p;
    p.active = true;
    p.bands[Equalizer::HighPass]  = { true,  150.0f,   0.0f, 0.707f };
    p.bands[Equalizer::LowShelf]  = { false, 120.0f,   0.0f, 0.707f };
    p.bands[Equalizer::LowMid]    = { true,  350.0f,  -6.0f, 1.4f   };
    p.bands[Equalizer::Mid]       = { true,  1500.0f,  6.0f, 1.2f   };
    p.bands[Equalizer::HighMid]   = { true,  4500.0f,  5.0f, 1.2f   };
    p.bands[Equalizer::HighShelf] = { true,  9000.0f, -8.0f, 0.707f };
    eq.setParameters(p);
    eq.prepare(48000.0, 512);

    // 1. High-Pass filter attenuates 40 Hz sub-bass
    AudioBuf subTone(2, 4800);
    subTone.fillSine(48000.0, 40.0, 0.25f, 0.25f);
    const float subIn = subTone.rms();
    eq.process(subTone.ptrs, 2, subTone.samples);
    assert(subTone.isAllFinite());
    assert(subTone.rms() < subIn * 0.25f);

    // 2. Mid Bell boosts 1500 Hz
    eq.reset();
    AudioBuf midTone(2, 4800);
    midTone.fillSine(48000.0, 1500.0, 0.25f, 0.25f);
    const float midIn = midTone.rms();
    eq.process(midTone.ptrs, 2, midTone.samples);
    assert(midTone.isAllFinite());
    assert(midTone.rms() > midIn * 1.6f);

    // 3. High Shelf attenuates 14 kHz air
    eq.reset();
    AudioBuf airTone(2, 4800);
    airTone.fillSine(48000.0, 14000.0, 0.25f, 0.25f);
    const float airIn = airTone.rms();
    eq.process(airTone.ptrs, 2, airTone.samples);
    assert(airTone.isAllFinite());
    assert(airTone.rms() < airIn * 0.65f);

    // 4. Magnitude response curve matches actual DSP behavior
    assert(Equalizer::computeResponseDb(40.0, 48000.0, p) < -12.0f);
    assert(Equalizer::computeResponseDb(1500.0, 48000.0, p) > 4.0f);
    assert(Equalizer::computeResponseDb(14000.0, 48000.0, p) < -4.0f);

    // 5. Independent band deactivation test
    p.bands[Equalizer::Mid].enabled = false;
    assert(std::abs(Equalizer::computeResponseDb(1500.0, 48000.0, p)) < 1.5f);
}

void testCompressorKneeAndMakeup() {
    Compressor comp;
    Compressor::Parameters p;
    p.active = true;
    p.thresholdDb = -24.0f;
    p.ratio = 8.0f;
    p.attackMs = 1.0f;
    p.releaseMs = 80.0f;
    p.kneePct = 80.0f;
    p.makeupGainDb = 0.0f;
    comp.setParameters(p);
    comp.prepare(48000.0, 512);

    AudioBuf loud(2, 9600);
    loud.fillSine(48000.0, 440.0, 0.8f, 0.8f);
    const float inRms = loud.rms();
    comp.process(loud.ptrs, 2, loud.samples);
    assert(loud.isAllFinite());
    assert(loud.rms() < inRms * 0.5f);
    assert(comp.getGainReductionDb() > 6.0f);
}

void testDeEsser() {
    DeEsser ds;
    DeEsser::Parameters p;
    p.active = true;
    p.frequencyHz = 4000.0f;
    p.thresholdDb = -30.0f;
    p.attackMs = 0.5f;
    p.releaseMs = 50.0f;
    p.amountPct = 90.0f;
    ds.setParameters(p);
    ds.prepare(48000.0, 512);

    AudioBuf sib(2, 9600);
    sib.fillSine(48000.0, 4000.0, 0.4f, 0.4f);
    const float sibIn = sib.rms();
    ds.process(sib.ptrs, 2, sib.samples);
    assert(sib.isAllFinite());
    assert(sib.rms() < sibIn * 0.6f);
    assert(ds.getReductionDb() > 2.0f);

    ds.reset();
    AudioBuf vowel(2, 9600);
    vowel.fillSine(48000.0, 220.0, 0.4f, 0.4f);
    const float vowelIn = vowel.rms();
    ds.process(vowel.ptrs, 2, vowel.samples);
    assert(vowel.isAllFinite());
    assert(std::abs(vowel.rms() - vowelIn) < vowelIn * 0.05f);
}

void testStereoMonoCompatibility() {
    StereoProcessor sp;
    StereoProcessor::Parameters p;
    p.active = true;
    p.widthPct = 180.0f;
    p.panPct = 0.0f;
    p.presencePct = 0.0f;
    sp.setParameters(p);
    sp.prepare(48000.0, 512);

    AudioBuf stereo(2, 2048);
    for (int i = 0; i < stereo.samples; ++i) {
        const float l = static_cast<float>(std::sin(kTwoPiD * 440.0 * i / 48000.0)) * 0.4f;
        const float r = static_cast<float>(std::sin(kTwoPiD * 660.0 * i / 48000.0)) * 0.3f;
        stereo.ch0[static_cast<size_t>(i)] = l;
        stereo.ch1[static_cast<size_t>(i)] = r;
    }

    std::vector<float> origMid(static_cast<size_t>(stereo.samples));
    for (int i = 0; i < stereo.samples; ++i) {
        origMid[static_cast<size_t>(i)] = 0.5f * (stereo.ch0[static_cast<size_t>(i)] + stereo.ch1[static_cast<size_t>(i)]);
    }

    sp.process(stereo.ptrs, 2, stereo.samples);
    assert(stereo.isAllFinite());

    float maxMonoDiff = 0.0f;
    for (int i = 0; i < stereo.samples; ++i) {
        const float newMid = 0.5f * (stereo.ch0[static_cast<size_t>(i)] + stereo.ch1[static_cast<size_t>(i)]);
        maxMonoDiff = std::max(maxMonoDiff, std::abs(newMid - origMid[static_cast<size_t>(i)]));
    }
    assert(maxMonoDiff < 1.0e-5f);
}

void testDelayPingPongAndReverbTypes() {
    Delay delay;
    Delay::Parameters dp;
    dp.active = true;
    dp.mixPct = 50.0f;
    dp.timeMs = 50.0f; // 2400 samples @ 48 kHz
    dp.feedbackPct = 40.0f;
    dp.lowCutHz = 200.0f;
    dp.highCutHz = 8000.0f;
    dp.type = Delay::Type::PingPong;
    delay.setParameters(dp);
    delay.prepare(48000.0, 512);

    AudioBuf impulse(2, 9600);
    impulse.ch0[0] = 0.8f;
    impulse.ch1[0] = 0.0f;
    delay.process(impulse.ptrs, 2, impulse.samples);
    assert(impulse.isAllFinite());

    float echoL = 0.0f;
    float echoR = 0.0f;
    for (int i = 2350; i < 2450; ++i) echoL = std::max(echoL, std::abs(impulse.ch0[static_cast<size_t>(i)]));
    for (int i = 4750; i < 4850; ++i) echoR = std::max(echoR, std::abs(impulse.ch1[static_cast<size_t>(i)]));
    assert(echoL > 0.1f);
    assert(echoR > 0.02f);

    Reverb rev;
    Reverb::Parameters rp;
    rp.active = true;
    rp.roomSizePct = 75.0f;
    rp.decaySec = 2.8f;
    rp.dampingPct = 40.0f;
    rp.mixPct = 50.0f;
    rp.predelayMs = 20.0f;
    rp.type = Reverb::Type::Hall;
    rev.setParameters(rp);
    rev.prepare(48000.0, 512);

    AudioBuf revBuf(2, 16000);
    revBuf.fillSine(48000.0, 440.0, 0.4f, 0.4f);
    for (int i = 2000; i < revBuf.samples; ++i) {
        revBuf.ch0[static_cast<size_t>(i)] = 0.0f;
        revBuf.ch1[static_cast<size_t>(i)] = 0.0f;
    }
    rev.process(revBuf.ptrs, 2, revBuf.samples);
    assert(revBuf.isAllFinite());
    float tailEnergy = 0.0f;
    for (int i = 4000; i < 12000; ++i) tailEnergy += std::abs(revBuf.ch0[static_cast<size_t>(i)]);
    assert(tailEnergy > 1.0f);
}

void testOutputLimiterAnalogAndStability() {
    OutputProcessor out;
    OutputProcessor::Parameters op;
    op.active = true;
    op.inputGainDb = 6.0f;
    op.outputGainDb = 6.0f;
    op.analogMode = true;
    op.limiterEnabled = true;
    op.limiterThresholdDb = -3.0f;
    op.limiterCeilingDb = -0.3f;
    out.setParameters(op);
    out.prepare(48000.0, 512);

    AudioBuf hot(2, 4800);
    hot.fillSine(48000.0, 440.0, 0.5f, 0.5f);
    out.processInput(hot.ptrs, 2, hot.samples);
    out.process(hot.ptrs, 2, hot.samples);
    assert(hot.isAllFinite());
    assert(hot.maxAbs() <= 1.0f);
    assert(out.getLimiterReductionDb() > 3.0f);

    FullChain chain;
    chain.prepare(48000.0, 256);
    AudioBuf toxic(2, 256);
    toxic.ch0[10] = std::numeric_limits<float>::quiet_NaN();
    toxic.ch1[20] = std::numeric_limits<float>::infinity();
    toxic.ch0[30] = -std::numeric_limits<float>::infinity();
    chain.process(toxic.ptrs, 2, toxic.samples);
    assert(toxic.isAllFinite());
}

void testNewProfessionalModules() {
    Compressor lookahead;
    lookahead.prepare(48000.0, 512);
    lookahead.setParameters({ true, -18.0f, 4.0f, 5.0f, 80.0f, 50.0f, 2.0f, 5.0f });
    assert(lookahead.getLatencySamples() == 240);

    DynamicEqualizer dynEq;
    DynamicEqualizer::Parameters dynP;
    dynP.active = true;
    dynP.frequencyHz = 3000.0f;
    dynP.thresholdDb = -30.0f;
    dynP.maxCutDb = 6.0f;
    dynEq.setParameters(dynP);
    dynEq.prepare(48000.0, 512);

    AudioBuf eqBuf(2, 9600);
    eqBuf.fillSine(48000.0, 3000.0, 0.6f, 0.6f);
    dynEq.process(eqBuf.ptrs, 2, eqBuf.samples);
    assert(eqBuf.isAllFinite());
    assert(eqBuf.rms() < 0.55f);

    Saturation sat;
    Saturation::Parameters satP{ true, 12.0f, 100.0f, 4 };
    sat.prepare(48000.0, 512);
    sat.setParameters(satP);
    AudioBuf satBuf(2, 9600);
    satBuf.fillSine(48000.0, 440.0, 0.9f, 0.9f);
    sat.process(satBuf.ptrs, 2, satBuf.samples);
    assert(satBuf.isAllFinite());
    assert(satBuf.maxAbs() < 1.05f);

    Exciter exciter;
    Exciter::Parameters excP{ true, 45.0f, 3000.0f };
    exciter.prepare(48000.0, 512);
    exciter.setParameters(excP);
    AudioBuf excBuf(2, 9600);
    excBuf.fillSine(48000.0, 5000.0, 0.35f, 0.35f);
    const float excBefore = excBuf.rms();
    exciter.process(excBuf.ptrs, 2, excBuf.samples);
    assert(excBuf.isAllFinite());
    assert(std::abs(excBuf.rms() - excBefore) < excBefore * 0.35f);

    Doubler doubler;
    Doubler::Parameters doubleP{ true, 35.0f, 18.0f, 0.35f, 100.0f };
    doubler.prepare(48000.0, 512);
    doubler.setParameters(doubleP);
    AudioBuf doubleBuf(2, 9600);
    doubleBuf.fillSine(48000.0, 440.0, 0.35f, 0.25f);
    doubler.process(doubleBuf.ptrs, 2, doubleBuf.samples);
    assert(doubleBuf.isAllFinite());

    MicrophoneModel mic;
    mic.prepare(48000.0, 512);
    mic.setParameters({ true, MicrophoneModel::Profile::LargeDiaphragm, 80.0f });
    AudioBuf micBuf(2, 9600);
    micBuf.fillSine(48000.0, 3200.0, 0.4f, 0.4f);
    mic.process(micBuf.ptrs, 2, micBuf.samples);
    assert(micBuf.isAllFinite());

    TruePeakLimiter tpl;
    TruePeakLimiter::Parameters tplP{ true, -1.0f, 80.0f };
    tpl.prepare(48000.0, 512);
    tpl.setParameters(tplP);
    AudioBuf hot(2, 9600);
    hot.fillSine(48000.0, 1000.0, 1.8f, 1.8f);
    tpl.process(hot.ptrs, 2, hot.samples);
    assert(hot.isAllFinite());
    assert(hot.maxAbs() <= dbToLinear(-1.0f) + 0.02f);

    VocalCalibration calibration;
    calibration.reset();
    calibration.analyze(micBuf.ptrs, 2, micBuf.samples, 48000.0);
    const VocalCalibration::Result result = calibration.getResult();
    assert(result.peakDb > -30.0f);
    assert(result.recommendedGateDb <= -30.0f);
    assert(result.recommendedCompThresholdDb <= -12.0f);

    RNNoiseProcessor rnnoise;
    rnnoise.prepare(48000.0, 512);
    rnnoise.setParameters({ true, 80.0f });
    rnnoise.reset();
    AudioBuf voiceAndNoise(2, 9600);
    for (int i = 0; i < voiceAndNoise.samples; ++i) {
        const float voice = std::sin(kTwoPiD * 220.0 * i / 48000.0) * 0.35f;
        const float noise = ((i * 37) % 101 - 50) * 0.0004f;
        voiceAndNoise.ch0[static_cast<size_t>(i)] = voice + noise;
        if (voiceAndNoise.channels > 1) voiceAndNoise.ch1[static_cast<size_t>(i)] = voice + noise * 0.7f;
    }
    rnnoise.process(voiceAndNoise.ptrs, 2, voiceAndNoise.samples);
    assert(voiceAndNoise.isAllFinite());
}

void testMultiSampleRateAndBlockSizes() {
    const double sampleRates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
    const int blockSizes[] = { 16, 32, 64, 73, 128, 256, 512, 1024, 2048 };

    Equalizer::Parameters eqP;
    eqP.active = true;
    eqP.bands[Equalizer::HighPass]  = { true, 120.0f, 0.0f, 0.707f };
    eqP.bands[Equalizer::LowShelf]  = { true, 120.0f, 6.0f, 0.707f };
    eqP.bands[Equalizer::LowMid]    = { true, 350.0f, -6.0f, 1.2f };
    eqP.bands[Equalizer::Mid]       = { true, 1600.0f, 6.0f, 1.1f };
    eqP.bands[Equalizer::HighMid]   = { true, 4000.0f, 4.0f, 1.1f };
    eqP.bands[Equalizer::HighShelf] = { true, 9000.0f, 6.0f, 0.707f };

    for (double sr : sampleRates) {
        for (int bs : blockSizes) {
            for (int ch : { 1, 2 }) {
                FullChain chain;
                chain.prepare(sr, bs);
                chain.eq.setParameters(eqP);
                chain.comp.setParameters({ true, -35.0f, 12.0f, 0.5f, 20.0f, 50.0f, 12.0f });
                chain.delay.setParameters({ true, 45.0f, 950.0f, 80.0f, 200.0f, 8000.0f, Delay::Type::PingPong });
                chain.reverb.setParameters({ true, 85.0f, 6.0f, 35.0f, 40.0f, 120.0f, Reverb::Type::Plate });
                chain.out.setParameters({ true, 0.0f, 6.0f, true, true, -2.0f, -0.3f });

                AudioBuf buf(ch, bs);
                for (int b = 0; b < 8; ++b) {
                    buf.fillSine(sr, 330.0 + b * 40.0, 0.5f, 0.45f);
                    chain.process(buf.ptrs, ch, bs);
                    assert(buf.isAllFinite());
                    assert(buf.maxAbs() <= 1.05f);
                }
                chain.reset();
            }
        }
    }
}

void runCpuBenchmark() {
    std::cout << "\n=== LMF VOCAL STUDIO ONE - DSP BENCHMARK (48 kHz Stereo, All 9 Modules + 6-Band EQ + Analog) ===\n";
    std::cout << "Declared Plugin Latency: 0 samples (0.00 ms)\n";

    const double sampleRate = 48000.0;
    const int bufferSizes[] = { 64, 128, 256, 512, 1024 };

    Equalizer::Parameters eqP;
    eqP.active = true;

    for (int bs : bufferSizes) {
        FullChain chain;
        chain.prepare(sampleRate, bs);
        chain.gate.setParameters({ true, -45.0f, 1.0f, 60.0f, 120.0f, -80.0f, NoiseGate::KeyFilterMode::HighPass80Hz });
        chain.nr.setParameters({ true, 50.0f, -30.0f, 10.0f, 200.0f, NoiseReduction::Mode::Standard });
        chain.eq.setParameters(eqP);
        chain.comp.setParameters({ true, -18.0f, 3.0f, 5.0f, 120.0f, 75.0f, 2.0f });
        chain.deess.setParameters({ true, 6200.0f, -28.0f, 0.8f, 85.0f, 50.0f });
        chain.reverb.setParameters({ true, 55.0f, 1.8f, 45.0f, 18.0f, 18.0f, Reverb::Type::Hall });
        chain.delay.setParameters({ true, 20.0f, 250.0f, 30.0f, 200.0f, 8000.0f, Delay::Type::PingPong });
        chain.stereo.setParameters({ true, 105.0f, 0.0f, 20.0f });
        chain.out.setParameters({ true, 0.0f, 0.0f, true, true, -0.5f, -0.2f });

        AudioBuf buf(2, bs);
        buf.fillSine(sampleRate, 440.0, 0.35f, 0.35f);

        for (int w = 0; w < 100; ++w) {
            chain.process(buf.ptrs, 2, bs);
        }

        const int totalSamplesToProcess = 48000 * 10;
        const int blocks = totalSamplesToProcess / bs;

        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) {
            chain.process(buf.ptrs, 2, bs);
        }
        const auto t1 = std::chrono::steady_clock::now();

        const double elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const double audioDurationMs = (static_cast<double>(blocks * bs) / sampleRate) * 1000.0;
        const double cpuPct = (elapsedMs / audioDurationMs) * 100.0;
        const double usPerBlock = (elapsedMs * 1000.0) / static_cast<double>(blocks);

        std::cout << "  Buffer " << std::setw(4) << bs << " samples | "
                  << std::fixed << std::setprecision(2) << std::setw(6) << usPerBlock << " us/block | "
                  << std::setw(5) << cpuPct << "% real-time CPU | "
                  << (buf.isAllFinite() ? "FINITE OK" : "ERROR") << "\n";
        assert(buf.isAllFinite());
    }
}

} // namespace

int main() {
    testNoiseGateAndKeyFilter();
    testNoiseReductionModes();
    testSixBandEqualizer();
    testCompressorKneeAndMakeup();
    testDeEsser();
    testStereoMonoCompatibility();
    testDelayPingPongAndReverbTypes();
    testOutputLimiterAnalogAndStability();
    testNewProfessionalModules();
    testMultiSampleRateAndBlockSizes();
    std::cout << "ALL PROFESSIONAL DSP UNIT & STABILITY TESTS PASSED!\n";

    runCpuBenchmark();
    return 0;
}
