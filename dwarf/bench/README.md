# Dwarf B3K kernel benchmark

Build the mono and stereo reference and candidate bundles into separate directories. Set `CXX` to the AArch64 compiler used for the Dwarf build.

```sh
for edition in mono stereo; do
    OCTOXROS_KERNEL=eigen ./dwarf/build.sh Builds/reference "$edition" dwarf
    OCTOXROS_KERNEL=neon ./dwarf/build.sh Builds/candidate "$edition" dwarf
done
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
./compare reference/PunkXros-ST.lv2 candidate/PunkXros-ST.lv2 200
```

The audio comparison isolates the distortion branch and covers independent stereo inputs, silence, state resets, changing block sizes and Drive changes. The timing test runs the complete plugin at 48 kHz, Mix 50%, Peak 50%, Squash 0%, with 128 frames per call. It reports median thread CPU time across five warmed-up trials in alternating order. The stage benchmark times the fixed matrix shape and the reference gate activations plus state update in isolation. Use the complete plugin timings to select the kernel.

## Physical Dwarf result (2026-12-09)

At a reported CPU frequency of 1.2 GHz, the 64-row kernel used 1,730 µs per mono block versus 2,104 µs for Eigen. Stereo used 3,320 µs versus 3,962 µs. Both editions produced identical samples to their reference on the comparison signal. At 48 kHz a 128-frame period lasts 2,667 µs. The stereo processing time exceeded that period even with the faster kernel.

The matrix microbenchmark measured 8.85 µs/sample for Eigen and 7.96, 7.45 and 7.20 µs/sample for NEON tiles of 16, 32 and 64 rows. Reference gate activations and state update took 5.32 µs/sample.
