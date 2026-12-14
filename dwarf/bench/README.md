# Dwarf B3K kernel benchmark

Build the mono reference and candidate bundles into separate directories. Set `CXX` to the AArch64 compiler used for the Dwarf build.

```sh
PUNKXROS_KERNEL=eigen ./dwarf/build.sh Builds/reference
PUNKXROS_KERNEL=neon ./dwarf/build.sh Builds/candidate
"$CXX" -std=c++14 -O3 -mcpu=cortex-a35 -static-libstdc++ -static-libgcc \
    -IJUCE/modules/juce_audio_processors/format_types/LV2_SDK/lv2 \
    dwarf/bench/compare.cpp -ldl -o Builds/compare
"$CXX" -std=c++14 -O3 -mcpu=cortex-a35 -static-libstdc++ -static-libgcc \
    -DRTNEURAL_NAMESPACE=RTNeural -DRTNEURAL_USE_EIGEN=1 -DRTNEURAL_DEFAULT_ALIGNMENT=16 \
    -Imodules/RTNeural -Imodules/RTNeural/modules/Eigen -Imodules/RTNeural/modules/json -Isource \
    dwarf/bench/stages.cpp -o Builds/stages
```

Copy the two binaries and bundle directories into a temporary directory on the Dwarf. Run these there, outside the live pedalboard.

```sh
./stages
./compare reference/PunkXros.lv2 candidate/PunkXros.lv2 200
```

The audio comparison isolates the distortion branch and covers silence, state resets, changing block sizes and Drive changes. The timing test runs the complete plugin at 48 kHz, Mix 50% and Drive 50%, with 128 frames per call. It reports median thread CPU time across five warmed-up trials in alternating order. The stage benchmark times the fixed matrix shape and the reference gate activations plus state update in isolation. Use the complete plugin timings to select the kernel.

## Hardware context

On 2026-12-09, an earlier mono build with the same B3K kernel and additional low-band controls took 1,730 µs per 128 frames with NEON and 2,104 µs with Eigen on a 1.2 GHz MOD Dwarf. Its test renders matched sample for sample. The block deadline at 48 kHz is 2,667 µs. Repeat the test on hardware for timings of this six-knob build. Emulation is suitable for output comparisons only.
