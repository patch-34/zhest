#!/bin/bash
set -euo pipefail
src="$(find build-lab -type d -name 'P34 ZHEST Lab.clap' -print -quit)"
test -n "$src"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/payload" dist
file="P34 ZHEST Lab.clap"
ditto "$src" "$stage/payload/$file"
binary="$stage/payload/$file/Contents/MacOS/P34 ZHEST Lab"
lipo "$binary" -archs
lipo "$binary" -verify_arch x86_64 arm64
codesign --force --sign - --timestamp=none "$stage/payload/$file"
codesign --verify --all-architectures --strict "$stage/payload/$file"
pkgbuild --analyze --root "$stage/payload" "$stage/components.plist"
python3 - "$stage/components.plist" <<'PY'
import sys, plistlib, pathlib
p=pathlib.Path(sys.argv[1])
items=plistlib.loads(p.read_bytes())
for item in items:
    item.update(BundleIsRelocatable=False, BundleOverwriteAction="upgrade")
p.write_bytes(plistlib.dumps(items))
PY
pkgbuild --root "$stage/payload" --component-plist "$stage/components.plist" --ownership recommended \
    --install-location /Library/Audio/Plug-Ins/CLAP --version 0.1.0 \
    --identifier com.patch34.zhest.lab.pkg "$stage/lab.pkg"
cat > "$stage/Distribution.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>patch34 · ZHEST Lab · Dying Voices · CLAP 0.1.0</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="false"/>
  <allowed-os-versions><os-version min="12.0"/></allowed-os-versions>
  <choices-outline><line choice="lab"/></choices-outline>
  <choice id="lab" title="P34 ZHEST Lab"><pkg-ref id="com.patch34.zhest.lab.pkg"/></choice>
  <pkg-ref id="com.patch34.zhest.lab.pkg" version="0.1.0">#lab.pkg</pkg-ref>
</installer-gui-script>
XML
productbuild --distribution "$stage/Distribution.xml" --package-path "$stage" dist/patch34_ZHEST_Lab_0.1.0_CLAP.pkg
ditto -c -k --keepParent "$stage/payload/$file" dist/P34_ZHEST_Lab_manual.zip
mkdir -p dist/notices
find build-lab/_deps/clapext-src -maxdepth 1 -iname 'licen*' -type f -exec cp {} dist/notices/ \;
for dep in clap clap-helpers; do
    find "build-lab/_deps/clapext-src/clap-libs/$dep" -maxdepth 1 -iname "licen*" -type f -exec cp {} "dist/notices/$dep.txt" \;
done
cd dist
shasum -a 256 *.pkg *.zip | tee SHA256.txt
