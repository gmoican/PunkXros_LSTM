# Octo Xros

![Octo Xros pedal](docs/images/OctoXros-screen.png)

Octo Xros is the Linux and MOD edition of Punk Xros with the optional Squash (Tight) low-band compressor. It uses the existing plugin IDs and bundle filenames so saved sessions can load the renamed effect.

## Octo Xros-ST

Octo Xros-ST is a stereo edition of the B3K bass effect for Linux VST3 and MOD Desktop. MOD Dwarf uses the mono edition. It installs alongside Octo Xros. Both channels share the controls. Each channel has its own drive model and low-band compressor sidechain, so a peak on the left reduces gain only on the left.

For MOD Desktop and Dwarf builds, see the [LV2 installation guide](dwarf/README.md). For release notes, see the [changelog](CHANGELOG.md).

## Peak, Squash and Makeup

Drive sets the B3K high-band distortion. Peak controls the low-band peak compressor (4:1, 30 ms attack, 40 ms release). At 0% Peak passes the low band through. Increasing Peak lowers its threshold from 0 to −48 dBFS. The active Peak stage blends 90% compressed and 10% dry low band. Squash follows Peak with Tight-style RMS compression, from bypass at 0% to −36 dBFS and 12:1 at 100%. Makeup applies a manual −36 to +36 dB trim after both stages. Stereo channels have independent detectors.

Mix blends the two processed bands. From 0 to 50% the low band stays at unity while the high band rises linearly from silence to unity. From 50 to 100% the high band stays at unity while the low band fades to silence. Mids and Output Level follow the sum.

[OctoBASS reference algorithm](https://github.com/gianni-cappelletti/October-Production-Co/blob/c895d4ca4d3e055f4da1533d599fae2bd8dee066/libs/octobass-core/src/VCACompressor.cpp)

## Native Linux VST3

This branch ports Guillermo Moñino Cánovas's [PunkXros_LSTM v1.0.0](https://github.com/gmoican/PunkXros_LSTM/tree/v1.0.0) to native Linux for use in REAPER. It uses the original embedded B3K model, crossover, compressor and pedal graphics.

On Ubuntu or Pop!_OS, install the build dependencies (CMake 3.24.1 or later is required).

```sh
sudo apt install build-essential cmake ninja-build pkg-config libasound2-dev libx11-dev libxext-dev libxinerama-dev libxrandr-dev libxcursor-dev libfreetype-dev libfontconfig-dev libgl-dev
```

From the repository root, build the release version. On machines with limited RAM, setting `CMAKE_BUILD_PARALLEL_LEVEL=1` also limits the JUCE tools built during configuration.

```sh
git submodule update --init --recursive
export CMAKE_BUILD_PARALLEL_LEVEL=1
cmake -S . -B Builds/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Builds/linux --target PunkXros_VST3
```

The build installs the complete bundle in `~/.vst3/Punk Xros.vst3`. In REAPER, rescan for new plug-ins under **Preferences → Plug-ins → VST**, then add **VST3: Octo Xros (punkarra4)** to a bass track. The plug-in's On/Off switch lets you compare the processed signal with the original.

To install **Octo Xros-ST** alongside the original, build the stereo-only edition in its own directory. It has a distinct VST3 class ID and uses the original stereo processing with shared controls and independent channel histories.

```sh
cmake -S . -B Builds/linux-st -G Ninja -DCMAKE_BUILD_TYPE=Release -DPUNKXROS_STEREO=ON
cmake --build Builds/linux-st --target PunkXrosST_VST3
```

Verified locally with REAPER 7.86 on x86-64 Linux. A 48 kHz stereo render processed both channels, the On/Off switch passed the dry samples exactly, and the saved Drive setting was restored when reopening the project.

The original project's MIT copyright notice is in [LICENSE](LICENSE). The pinned [JUCE](https://github.com/juce-framework/JUCE/blob/ae5144833e852815d61642af87c69b9db44984f7/LICENSE.md) and [RTNeural](https://github.com/jatinchowdhury18/RTNeural/blob/8623524a4daedb43d4950e0c77c9fe1d5f49506e/LICENSE) dependencies have their own licenses.

## Introduction
This is a simple vst3/au multiband distortion plugin made with [JUCE](https://juce.com/) that I built to introduce myself in the JUCE framework. The functionality is somewhat inspired by the [Microtubes X by Darkglass](https://www.darkglass.com/creation/microtubes-x/), but I implemented my own processing without trying out the original pedal. I also used Machine Learning to train a model based on the [Darkglass Microtubes B3k pedal](https://www.darkglass.com/creation/microtubes-b3k/).

## Features
- **Low frequencies processing**:
    - Low pass: Selects the cutoff frequency (between 50-500Hz) at which a low-pass filter is applied.
    - The `Level` control increases the input gain of a compressor that is only applied to this band.
- **High frequencies processing**: ±12dB of gain that feed a parallel exciter processor.
    - High pass: Selects the cutoff frequency (between 100-1000Hz) at which a high-pass filter is applied.
    - The `Level` control increases the input gain of a distortion that is only applied to this band.
- **Mix**: Blends the low and high frequencies bands.
- **Mids**: ±12dB at 500Hz applied after the previous processing.
- **Level**: Output gain.

## Interesting links

* [Neural Networks for Real-Time Audio](https://medium.com/nerd-for-tech/neural-networks-for-real-time-audio-introduction-ed5d575dc341)
* [TS-9 cloned with Machine Learning](https://github.com/GuitarML/TS-M1N3/tree/main)
* [RTNeural](https://github.com/jatinchowdhury18/RTNeural)