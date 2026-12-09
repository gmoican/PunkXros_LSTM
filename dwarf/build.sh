#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=${1:-Builds/dwarf}
edition=${2:-mono}
platform=${3:-dwarf}
if [[ $platform == dwarf && $edition == stereo ]]; then
    echo "MOD Dwarf supports the mono edition. Select desktop for stereo LV2." >&2
    exit 2
fi
case "$edition" in
    mono) suffix=; stereo=0; metadata=dwarf/punkxros.ttl ;;
    stereo) suffix=-ST; stereo=1; metadata=dwarf/punkxros-st.ttl ;;
    *) echo "Expected mono or stereo" >&2; exit 2 ;;
esac
case "$platform" in
    dwarf) compiler=${CXX:-aarch64-linux-gnu-g++}; flags=(-mcpu=cortex-a35); target=Dwarf; default_kernel=neon ;;
    desktop) compiler=${CXX:-g++}; flags=(); target=Desktop; default_kernel=eigen ;;
    *) echo "Expected dwarf or desktop" >&2; exit 2 ;;
esac
case "${OCTOXROS_KERNEL:-$default_kernel}:$platform" in
    eigen:*) ;;
    neon:dwarf) flags+=(-DOCTOXROS_DWARF_NEON=1) ;;
    *) echo "Expected eigen, or neon with the dwarf target" >&2; exit 2 ;;
esac
name="PunkXros$suffix"
bundle="$dest/$name.lv2"
mkdir -p "$bundle/modgui"
rt=modules/RTNeural
"$compiler" -std=c++14 -O3 "${flags[@]}" -fPIC -shared \
    -fvisibility=hidden -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL -Wl,--no-undefined \
    -DPUNKXROS_STEREO="$stereo" \
    -DRTNEURAL_NAMESPACE=RTNeural -DRTNEURAL_USE_EIGEN=1 -DRTNEURAL_DEFAULT_ALIGNMENT=16 \
    -I"$rt" -I"$rt/modules/Eigen" -I"$rt/modules/json" -Isource \
    -IJUCE/modules/juce_audio_processors/format_types/LV2_SDK/lv2 \
    dwarf/plugin.cpp source/RTNeuralLSTM.cpp -o "$bundle/punkxros.so"
for file in manifest modgui; do
    sed -e "s/b3k-mono/b3k-$edition/g" -e "s/\"Octo Xros\"/\"Octo Xros$suffix\"/g" \
        "dwarf/$file.ttl" > "$bundle/$file.ttl"
done
cp "$metadata" "$bundle/punkxros.ttl"
cp assets/models/b3k_model.json LICENSE "$bundle/"
cp -r dwarf/modgui/. "$bundle/modgui/"
cp assets/gui/{background,lightOff}.png "$bundle/modgui/"
cp "docs/images/OctoXros$suffix-screen.png" "$bundle/modgui/screenshot.png"
cp "docs/images/OctoXros$suffix-thumb.png" "$bundle/modgui/thumbnail.png"
cp "$rt/LICENSE" "$bundle/LICENSE-RTNeural"
cp -r dwarf/licenses "$bundle/"
tar -C "$dest" -czf "$dest/OctoXros$suffix-$target.lv2.tar.gz" "$name.lv2"
