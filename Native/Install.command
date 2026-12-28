#!/bin/bash
# Optional, per-user install. Move any previous builds to a dated backup first.
set -euo pipefail
cd "$(dirname "$0")"
root="$HOME/Library/Audio/Plug-Ins"
out="build/Zhest_artefacts/Release"
au="P34 ZHEST.component"
vst="P34 ZHEST.vst3"
for f in "$out/AU/$au" "$out/VST3/$vst"; do
    if [[ ! -d "$f" ]]; then echo "Run Build.command first."; exit 1; fi
    /usr/bin/codesign --verify --strict "$f"
done
if [[ "${1:-}" != "--ci" ]]; then
    echo "Close your DAWs before installing into $root."
    read -r -p "Install both P34 ZHEST plug-ins for your user account? [y/N] " reply
    [[ "$reply" == y || "$reply" == Y ]] || exit 0
fi
backup="$HOME/Library/Application Support/patch34/ZHEST/Backups/$(date +%Y%m%d-%H%M%S)-$$"
copy_bundle() {
    local src="$1" dir="$2" name="$3"
    mkdir -p "$dir"
    if [[ -e "$dir/$name" || -L "$dir/$name" ]]; then
        mkdir -p "$backup"
        mv "$dir/$name" "$backup/"
        echo "Previous build saved in $backup"
    fi
    /usr/bin/ditto "$src" "$dir/$name"
    /usr/bin/codesign --verify --strict "$dir/$name"
    echo "Installed $dir/$name"
}
copy_bundle "$out/AU/$au" "$root/Components" "$au"
copy_bundle "$out/VST3/$vst" "$root/VST3" "$vst"
echo "Open your DAW and scan for P34 ZHEST."
