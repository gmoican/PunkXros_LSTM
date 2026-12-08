# Changelog

## 2026-12-08 · Punk Xros-ST

- Added a stereo LV2 edition for MOD Desktop (x86-64) and MOD Dwarf (AArch64), with left and right audio jacks on the pedalboard.
- Added a stereo-only Linux VST3 with its own plugin ID. Its 48 kHz stereo test render in REAPER 7.86 matched the original plugin sample for sample.
- Verified that each LV2 channel matched a separate mono instance on native Linux and in AArch64 emulation. Real-time CPU usage on a physical Dwarf still needs testing.
