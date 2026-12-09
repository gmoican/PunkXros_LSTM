# Changelog

## Unreleased

- Accelerated B3K inference on the MOD Dwarf with a fixed-size NEON matrix kernel. The supported Dwarf edition is mono. The stereo prototype exceeded the audio deadline on hardware. Stereo remains available for MOD Desktop and Linux VST3.

- Renamed Punk Xros and Punk Xros-ST to Octo Xros and Octo Xros-ST. The VST3 class IDs, LV2 URIs and installed bundle paths are preserved for saved projects.

- Separated Peak from Drive and replaced automatic compensation with a shared low-band Makeup control. Existing pedalboards may need level adjustment.
- Added Squash (Tight) to the low band in Linux VST3 and both LV2 editions. The default 0% setting preserves the original bass compression.

## 2026-12-08 · Punk Xros-ST

- Added a stereo LV2 edition for MOD Desktop (x86-64) and MOD Dwarf (AArch64), with left and right audio jacks on the pedalboard.
- Added a stereo-only Linux VST3 with its own plugin ID. Its 48 kHz stereo test render in REAPER 7.86 matched the original plugin sample for sample.
- Verified that each LV2 channel matched a separate mono instance on native Linux and in AArch64 emulation. Real-time CPU usage on a physical Dwarf still needs testing.
