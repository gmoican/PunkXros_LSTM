# Punk Xros for MOD Dwarf

This mono LV2 port uses the v1.0.0 B3K weights and the same RTNeural inference code as the desktop plugin. The high band feeds the drive model and the low band feeds a 4:1 compressor. Both bands feed the 500 Hz mids EQ and output level. Mono keeps the bass pedal to one LSTM instance. Use the pedalboard bypass switch for a dry comparison.

The MOD pedalboard shows the original pedal artwork with six interactive knobs. Drive, Level, Mix, Mids, Low Pass and High Pass are also LV2 controls available for hardware assignments. Low Pass sets the compressor band's cutoff. High Pass sets the distortion band's cutoff.

## Rebuild on x86-64 Linux

Initialize the pinned dependencies and select an AArch64 GNU/Linux cross-compiler with a sysroot compatible with the Dwarf. This build was tested with Bootlin's aarch64 glibc stable 2018.02-2 toolchain. The build script accepts the compiler path in CXX and an optional output directory.

```sh
git submodule update --init --recursive
CXX=/path/to/toolchain/bin/aarch64-linux-g++ ./dwarf/build.sh
```

The output is `Builds/dwarf/PunkXros-Dwarf.lv2.tar.gz`. The plugin loads its bundled JSON weights during instantiation. The audio callback uses fixed storage and the bundle provides its own knob artwork.

## Install on a connected Dwarf

From the repository root, with the Dwarf reachable at its default USB address, run the MOD SDK installer request and check its response.

```sh
base64 -w0 Builds/dwarf/PunkXros-Dwarf.lv2.tar.gz | curl --fail-with-body --show-error -F 'package=@-' http://192.168.51.1/sdk/install
```

Open the Dwarf pedalboard, refresh the plugin list and search for **Punk Xros**. Connect a bass input to the pedal and route its output to your amp or monitoring chain.

## Verification

The AArch64 shared library was loaded in QEMU using the cross-toolchain sysroot. At 48 kHz it processed audio in place, passed bypass samples exactly and accepted varying block lengths. With Drive at 0.8 and the other controls at their defaults, its mono render of a one-second test signal differed from the corresponding desktop VST3 channel by about −97 dB RMS relative to the reference. Lilv discovered all nine ports. The six knob filmstrips and the footswitch hit area were checked in Chromium using MOD's widget code. Real-time CPU usage and physical hardware operation still require a Dwarf.

[MOD installation documentation](https://wiki.mod.audio/wiki/Understanding_LV2)
