# Module implementation status

## Implemented and connected

- Noise gate, noise reduction and RNNoise-backed neural noise suppression
- Six-band EQ plus dynamic EQ
- Lookahead compressor with reported latency
- Oversampled saturation
- Harmonic exciter
- Vocal doubler
- Documented microphone profiles: Neutral, Large Diaphragm, Broadcast, Ribbon, Dynamic
- Room, Hall and Plate reverb modes
- True-peak limiter
- Vocal calibration recommendations
- Mono/stereo handling, global and module bypasses, APVTS automation/state

## Pending external validation

- Listening tests with project-specific reference recordings
- Windows x64 binary and Standalone verification must run in GitHub Actions on `windows-latest`

## Microphone profiles

- Neutral: identity, for flat recordings
- Large Diaphragm: +1.5 dB at 180 Hz, +1.2 dB at 3.2 kHz, +1 dB high shelf
- Broadcast: 100 Hz high-pass, low-mid presence and controlled high-mid response
- Ribbon: 70 Hz high-pass and warm, rolled-off high-frequency profile
- Dynamic: 50 Hz high-pass, 1.2 kHz presence and controlled upper-air response
