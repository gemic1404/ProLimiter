# Pro Limiter — BY NENAD SISKOV

A JUCE-based VST3/Standalone limiter starter project.

## Included
- Input gain, threshold and output ceiling
- Attack, release and lookahead controls
- Stereo-linked peak detection
- Auto Gain / Auto Makeup controls
- Input/output peak and gain-reduction displays
- Parameter state recall
- Dark mastering-style interface with the requested author credit

## Build on Windows
1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Install CMake.
3. Download JUCE from https://juce.com/get-juce/ and place the JUCE source folder beside this `CMakeLists.txt`, named exactly `JUCE`.
4. Open a Developer PowerShell in this project folder.
5. Run:
   ```powershell
   cmake -B build -S . -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release
   ```
6. The VST3 bundle will be under `build/ProLimiter_artefacts/Release/VST3/`.

## Important engineering notes
This is a functional **starter implementation**, not yet a release-certified mastering limiter.
- The loudness-based Auto Gain is an RMS-based approximation (the UI marks the target with `*`); it is not a standards-compliant integrated LUFS meter.
- The peak limiter includes a short delay/lookahead path and a final ceiling clamp. For production use, validate latency reporting, oversampling, inter-sample true-peak detection, denormal handling, and limiter behavior at multiple sample rates and buffer sizes.
- The displayed output meter is sample peak, not true peak. The “True Peak” branding in the concept UI should only be enabled after oversampled true-peak limiting/metering is implemented and tested.
- This project has not been compiled in this environment. Build and test it in your DAW before use on important audio.
