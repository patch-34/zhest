#!/bin/bash
# Run Universal.command first. No installer scripts, admin access or Developer ID.
set -euo pipefail
cd "$(dirname "$0")"
out="$PWD/build-universal"
src="$out/Zhest_artefacts/Release"
version=$(plutil -extract CFBundleShortVersionString raw "$src/AU/P34 ZHEST.component/Contents/Info.plist")
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
work=$(mktemp -d "$out/staging.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/packages" "$work/resources" "$out/dist"
component() {
    local id="$1" format="$2" dir="$3" name="$4"
    local bundle="$src/$format/$name" root="$work/$id" plist="$work/$id.plist"
    [[ $(plutil -extract CFBundleShortVersionString raw "$bundle/Contents/Info.plist") == "$version" ]]
    lipo -archs "$bundle/Contents/MacOS/P34 ZHEST"
    lipo "$bundle/Contents/MacOS/P34 ZHEST" -verify_arch x86_64 arm64
    codesign --verify --all-architectures --strict "$bundle"
    mkdir -p "$root"
    ditto "$bundle" "$root/$name"
    pkgbuild --analyze --root "$root" "$plist"
    python3 - "$plist" "$name" <<'PY'
import plistlib, sys
from pathlib import Path
p = Path(sys.argv[1])
items = plistlib.loads(p.read_bytes())
assert len(items)==1 and items[0]['RootRelativeBundlePath']==sys.argv[2], items
items[0].update(BundleIsRelocatable=False, BundleOverwriteAction='upgrade')
p.write_bytes(plistlib.dumps(items))
PY
    pkgbuild --root "$root" --component-plist "$plist" --ownership recommended \
        --install-location "/Library/Audio/Plug-Ins/$dir" --version "$version" \
        --identifier "com.patch34.zhest.pkg.$id" "$work/packages/$id.pkg"
}
component au AU Components "P34 ZHEST.component"
component vst3 VST3 VST3 "P34 ZHEST.vst3"
sed "s/@VERSION@/$version/g" Packaging/Distribution.xml > "$work/Distribution.xml"
cp Packaging/Welcome.txt "$work/resources/"
file="patch34_ZHEST_${version}_Universal_test.pkg"
productbuild --distribution "$work/Distribution.xml" --resources "$work/resources" \
    --package-path "$work/packages" "$work/$file"
installer -showChoicesXML -pkg "$work/$file" -target CurrentUserHomeDirectory > "$work/choices.plist"
plutil -p "$work/choices.plist"
mv "$work/$file" "$out/dist/$file"
cd "$out/dist"
shasum -a 256 "$file" | tee "$file.sha256"
