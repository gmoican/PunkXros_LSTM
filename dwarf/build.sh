#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${1:-Builds/dwarf}
bundle="$dest/PunkXros.lv2"
mkdir -p "$bundle/modgui"
rt=modules/RTNeural
case "${PUNKXROS_KERNEL:-neon}" in
    neon) flags=(-DPUNKXROS_DWARF_NEON=1) ;;
    eigen) flags=() ;;
    *) echo "Expected PUNKXROS_KERNEL=neon or eigen" >&2; exit 2 ;;
esac
"${CXX:-aarch64-linux-gnu-g++}" -std=c++14 -O3 -mcpu=cortex-a35 "${flags[@]}" -fPIC -shared \
    -fvisibility=hidden -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL -Wl,--no-undefined \
    -DRTNEURAL_NAMESPACE=RTNeural -DRTNEURAL_USE_EIGEN=1 -DRTNEURAL_DEFAULT_ALIGNMENT=16 \
    -I"$rt" -I"$rt/modules/Eigen" -I"$rt/modules/json" -Isource \
    -IJUCE/modules/juce_audio_processors/format_types/LV2_SDK/lv2 \
    dwarf/plugin.cpp source/RTNeuralLSTM.cpp -o "$bundle/punkxros.so"
cp dwarf/*.ttl assets/models/b3k_model.json LICENSE "$bundle/"
cp -r dwarf/modgui/. "$bundle/modgui/"
cp assets/gui/{background,lightOff}.png "$bundle/modgui/"
cp docs/images/Xros.png "$bundle/modgui/screenshot.png"
cp "$rt/LICENSE" "$bundle/LICENSE-RTNeural"
cp -r dwarf/licenses "$bundle/"
tar -C "$dest" -czf "$dest/PunkXros-Dwarf.lv2.tar.gz" PunkXros.lv2
