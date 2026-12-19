# DSP audit and reconstruction roadmap

Audit scope: the current `main` baseline at `7949da0` and the reference repositories supplied in the project request. The implementation change in this branch is limited to the compressor detector; the wider processor list below is an audit, not a claim that the requested reconstruction is complete.

## Current signal path

`PluginProcessor::processBlock` reads the APVTS parameter atomics once per audio block, applies input gain and then runs:

`Input Gain -> NoiseGate -> NoiseReduction -> Equalizer -> Compressor -> DeEsser -> StereoProcessor -> Delay -> Reverb -> OutputProcessor`

The output processor applies output gain, optional `tanh` colour and peak limiting. The supported layouts are mono-in/mono-out, stereo-in/stereo-out, and mono-in/stereo-out. DSP modules are plain C++ classes; `prepare` allocates delay/reverb storage and the sample loops do not use heap allocation.

## Processor audit

| Module | What the source actually does | Status and caveats |
|---|---|---|
| Input / output gain | Per-sample smoothed linear gain. | Real processing; peak meters measure post-input-trim and post-output samples. |
| Gate | Hysteretic threshold gate with attack, hold, release, range and optional HPF/vocal-band detector filtering. | Real processing; key filter affects detection, not a separate external side-chain. |
| Noise reduction | Three Linkwitz-Riley-style low/mid/high splits with linked envelope-controlled downward expansion. | Real but deliberately simple broadband-in-band attenuation; it is **not** spectral denoising, RNNoise or DeepFilterNet. |
| EQ | Six biquads (HPF, shelves and bell filters), per-band enable and smoothed gain automation. | Real static EQ; no dynamic-EQ detector or gain-reduction control. |
| Compressor | Linked detector and gain reduction with ratio, soft knee, attack/release and makeup. | Real compressor. The previous detector smoothed absolute peak amplitude; this branch changes it to a 10 ms power/RMS window and adds a level-calibrated steady-state regression test. There is no lookahead. |
| De-esser | Band-pass side-chain envelope at the selected frequency controls a bell cut in the main path. | Real single-band frequency-selective attenuation; no split-band mode or dedicated sibilance classification. |
| Presence / stereo | Presence and high-shelf EQ, plus M/S width and pan on stereo signals. | Real processing; presence also operates on mono. Width is unchanged for mono. |
| Delay | Preallocated feedback delay with filtering and mono/stereo/ping-pong routing. | Real processing; effect delay is not reported as plugin latency. |
| Reverb | Preallocated multi-comb/all-pass network, predelay and damping. | Real algorithmic reverb; Room/Hall/Plate currently adjust feedback, damping and gain biases rather than selecting distinct validated algorithms. |
| Analog / limiter | Optional blended `tanh` colour; a smoothed peak-envelope limiter with a soft ceiling. | Real colour and peak control, but **not** oversampled saturation or true-peak/intersample limiting. No lookahead. |
| Doubler, mic model, exciter, dynamic EQ, calibration | No corresponding processor or connected APVTS control in this baseline. | Not implemented. Existing controls do not expose these modules. |

No evidence was found that a displayed module control is intentionally disconnected: the current APVTS IDs are cached by `cacheParameterPointers`, read in `updateDSPParameters`, and mapped to a processor in `processBlock`. The test suite checks processor DSP and state attachment creation, but not every automation path or frequency response numerically across all bands.

## Timing, automation, and correctness notes

- The plugin declares zero samples of latency in construction and `prepareToPlay`. That is consistent with the implemented algorithms: there is no lookahead or oversampling delay to report. Delay and reverb are audible effect tails, not host-compensation latency.
- APVTS values are sampled once per block with relaxed atomic loads. Automation therefore takes effect at block boundaries; gain, EQ gain, and some effect controls smooth transitions, while coefficient/ballistic parameters are not uniformly ramped.
- The compressor has no lookahead. The limiter has no oversampling or intersample detector, so its ceiling does not promise a true-peak bound.
- Input/output peak atomics are decayed by `getMeterSnapshot()` on the UI/message-thread read path. Consequently their decay rate depends on the UI polling cadence, rather than a fixed audio-time meter constant.
- Bypass returns the input unchanged and resets displayed gain-reduction values; it intentionally does not advance effect states while bypassed.
- The existing DSP suite covers gate/filter behavior, three-band attenuation, selected EQ response, compressor gain reduction, de-essing, stereo mono compatibility, delay/reverb activity, finite values, and several rates/block sizes. It does not measure host latency, true-peak overs, deterministic automation response, or a full rendered reference regression.

## Reference review and reuse constraints

No reference implementation has been copied into this project.

| Reference | Findings | License / decision |
|---|---|---|
| [Morass](https://github.com/bogware/morass) | `src/dsp/VocalChain.cpp` demonstrates a block-settings snapshot, separated DSP chain, dynamic-EQ detector, oversampling stages and latency aggregation. Its processor sequence is a useful architectural comparison; inspect `src/dsp/VocalCompressor.h`, `Saturator.h`, `Exciter.h`, `Doubler.h`, `MicProfile.h`, `ReverbEngine.h`, and its tests for behavior-specific details. | Repository declares GPL-3.0. Do not copy implementation into this AGPL-3.0 project without a deliberate license-compatibility review. Architectural ideas only. |
| AirCast URL supplied | `https://github.com/thetylerwoodwardproject/AirCast` returned GitHub API 404 and the owner/repository could not be verified as a public repository during this audit. Its DSP and license could not be reviewed. | No source reuse; request a corrected/public URL before evaluating it. |
| [Gragarda Voice VST](https://github.com/Gragarda/gragarda-voice-vst) | Its README reports 21.5 ms latency for its fast denoiser and 41.5 ms for maximum quality, recommends 48 kHz, and describes reporting fixed latency to the host. `src/PluginProcessor.cpp` hosts RNNoise/DeepFilterNet engines. These are repository-reported figures, not independently benchmarked measurements in this audit. | GitHub detects GPL-2.0; the README describes GPL-2.0-or-later code and says the distributed plugin is AGPLv3, built with JUCE. Verify the DSP-core submodule and its dependencies independently before any reuse. |
| [Local Mic Effects](https://github.com/angelcandas/local-mic-effects) | Its `SpectralDenoiser.h` describes a 512-sample FFT frame (10.7 ms at 48 kHz; 1024 samples above 64 kHz) with 75% overlap and states `prepare()` allocates. The tree also has `VocalDynamics`, `ParametricEq`, `VoiceRepair`, `Space`, `FxChain` and tests. The documented frame size is algorithmic buffering, not a complete host-latency measurement. | AGPL-3.0. Reuse still requires attribution, provenance and dependency review; no code was copied. |
| [DeepFilterNet](https://github.com/Rikorose/DeepFilterNet) | Neural spectral suppression is a substantially different pipeline from the current three-band expander. The README describes full-band 48 kHz operation and a delay-compensation option; a JUCE audio-thread integration would need bounded frame processing, preallocated buffers, measured host latency, Windows x64 packaging, CPU-load tests and failure-safe bypass. | GitHub reports repository SPDX as `NOASSERTION`; the repository contains MIT and Apache-2.0 license texts. Verify the exact crate, model and data terms before adding any component. Not integrated. |
| [RNNoise](https://github.com/xiph/rnnoise) | C implementation of recurrent neural noise reduction. Its public API reports frame size at runtime and current source defines 480 samples (10 ms at 48 kHz); frame accumulation, rate conversion and channel strategy must be included in latency and CPU measurements. | BSD-3-Clause. Not integrated; favorable license alone does not establish real-time safety or acceptable CPU use. |

## Changes and remaining work

Implemented in this branch:

- The compressor's detector now smooths linked channel power over 10 ms and converts the result to RMS level before applying the existing knee/ratio curve. This is measured by `testCompressorUsesRmsDetector`, which checks the expected steady-state gain reduction for a calibrated sine input.
- No dependencies or DSP models were added.

Not implemented or not proven by this change:

- Dedicated HPF control separate from the six-band EQ, mic profiles, dynamic EQ, lookahead compression, oversampled saturation/exciter, doubler, distinct Room/Plate/Hall algorithms, Mid/Side routing options, true-peak limiting, and calibration recommendations.
- DeepFilterNet/RNNoise integration, including real-time CPU budget, resampling, latency reporting and audio-thread safety.
- Full golden-file audio regressions, measured automation sweeps, response curves for every EQ band, attack/release characterization, and independently measured latency/true-peak tests.
- Production listening validation on representative speech, sibilants, room noise and transient material.

These items should be implemented as separately testable modules, each with a documented latency/CPU budget and regression criteria. Do not present a processor as complete until its own tests and host integration checks pass.
