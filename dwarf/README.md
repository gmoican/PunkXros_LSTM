# Octo Xros for MOD Dwarf

This mono LV2 port uses the v1.0.0 B3K weights and the same RTNeural inference code as the desktop plugin. The high band feeds the drive model and the low band feeds a 4:1 compressor. Both bands feed the 500 Hz mids EQ and output level. Mono keeps the bass pedal to one LSTM instance. Use the pedalboard bypass switch for a dry comparison.

The pedal has nine assignable controls. Drive sets the B3K distortion on the high band. Peak and Squash set the two serial low-band compressors, and Makeup adjusts their combined output. Low Pass and High Pass set the respective band cutoffs. Mix blends the bands before Mids and Level.

## Rebuild on x86-64 Linux

Initialize the pinned dependencies and select an AArch64 GNU/Linux cross-compiler with a sysroot compatible with the Dwarf. This build was tested with Bootlin's aarch64 glibc stable 2018.02-2 toolchain. The build script accepts the compiler path in CXX and an optional output directory.

```sh
git submodule update --init --recursive
CXX=/path/to/toolchain/bin/aarch64-linux-g++ ./dwarf/build.sh
```

The output is `Builds/dwarf/OctoXros-Dwarf.lv2.tar.gz`. The plugin loads its bundled JSON weights during instantiation. The audio callback uses fixed storage and the bundle provides its own knob artwork.

Dwarf builds use the fixed-size AArch64 NEON kernel for the B3K model. Set `OCTOXROS_KERNEL=eigen` for the reference build. See the [on-device comparison](bench/README.md) for reproduction steps.

## Stereo edition for Dwarf and MOD Desktop

**Octo Xros-ST** has two audio inputs and outputs, a separate B3K model, filters and compressor envelope for each channel, and one shared set of controls. Connect the upper jacks for left and the lower jacks for right. Its LV2 URI is `urn:punkxros:lv2:b3k-stereo`.

```sh
CXX=/path/to/toolchain/bin/aarch64-linux-g++ ./dwarf/build.sh Builds/dwarf stereo dwarf
./dwarf/build.sh Builds/mod-desktop stereo desktop
mkdir -p "$HOME/Documents/MOD Desktop/lv2"
cp -R Builds/mod-desktop/PunkXros-ST.lv2 "$HOME/Documents/MOD Desktop/lv2/"
```

The Dwarf installer below also accepts `Builds/dwarf/OctoXros-ST-Dwarf.lv2.tar.gz`. Reopen MOD Desktop after installing the native bundle.

## Install on a connected Dwarf

From the repository root, with the Dwarf reachable at its default USB address, run the MOD SDK installer request and check its response.

```sh
base64 -w0 Builds/dwarf/OctoXros-Dwarf.lv2.tar.gz | curl --fail-with-body --show-error -F 'package=@-' http://192.168.51.1/sdk/install
```

Open the Dwarf pedalboard, refresh the plugin list and search for **Octo Xros**. Connect a bass input to the pedal and route its output to your amp or monitoring chain.

## Verification

The AArch64 shared library was loaded in QEMU using the cross-toolchain sysroot. At 48 kHz it processed audio in place, passed bypass samples exactly and accepted varying block lengths. With Drive at 0.8 and the other controls at their defaults, its mono render of a one-second test signal differed from the corresponding desktop VST3 channel by about −97 dB RMS relative to the reference. Lilv discovered all nine ports. The six knob filmstrips and the footswitch hit area were checked in Chromium using MOD's widget code. Real-time CPU usage and physical hardware operation still require a Dwarf.

[MOD installation documentation](https://wiki.mod.audio/wiki/Understanding_LV2)
