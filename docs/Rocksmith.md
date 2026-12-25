# Rocksmith as the second input

This branch builds on the GP-50 and GC7 baseline. The second input can capture at 48 kHz while the engine runs at 44.1 kHz. Capture is converted before note detection, and the second instrument is mixed into the common playback output.

## Verification

- `tests/extra_input_resampler.cpp` covers continuity across blocks, channel isolation, and filtering.
- `tests/gp50_resampler.cpp` covers the existing GP-50 output path.
- The Windows x64 build for Electron 35 and hardware testing are pending. With the GP-50 set to 32 samples and Rocksmith assigned as the second input, check that the panels detect independently and that both instruments play through the shared speakers.

See the [GP-50 build notes](BUILD_GP50_TEST2.txt) for the build procedure and pinned dependencies.
