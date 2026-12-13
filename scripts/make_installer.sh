#!/bin/zsh
# Builds Cotton Cloud (AU and VST3, universal) and packs an installer into a DMG.
#
#   scripts/make_installer.sh
#
# Optional environment variables:
#   JUCE_DIR              JUCE checkout (default /Applications/JUCE)
#   SIGN_IDENTITY         "Developer ID Application: ..." to sign the plugins.
#                         Without it the plugins are ad-hoc signed.
#   INSTALLER_IDENTITY    "Developer ID Installer: ..." to sign the .pkg
#   NOTARY_PROFILE        notarytool keychain profile; notarises the DMG
#   OUTPUT_DIR            where the DMG is written (default dist/)
set -euo pipefail

ROOT="${0:A:h:h}"
SRC="$ROOT/NewProject"
JUCE_DIR="${JUCE_DIR:-/Applications/JUCE}"
OUTPUT_DIR="${OUTPUT_DIR:-$ROOT/dist}"
WORK="$(mktemp -d /tmp/cotton_cloud_installer.XXXXXX)"
BUILD="$WORK/build"
trap 'rm -rf "$WORK"' EXIT

NAME="Cotton Cloud"
IDENTIFIER="com.byleew.cottoncloud"
VERSION="$(sed -n 's/^project(.* VERSION \([0-9.]*\)).*/\1/p' "$SRC/CMakeLists.txt")"
[[ -n "$VERSION" ]] || { echo "could not read the version from CMakeLists.txt"; exit 1; }

echo "==> Building $NAME $VERSION (arm64 + x86_64)"
cmake -S "$SRC" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCOPY_PLUGIN_AFTER_BUILD=OFF \
  -DJUCE_DIR="$JUCE_DIR" > "$WORK/configure.log"
cmake --build "$BUILD" --target Cotton_Cloud_AU Cotton_Cloud_VST3 -j"$(sysctl -n hw.ncpu)" > "$WORK/build.log" 2>&1 \
  || { tail -30 "$WORK/build.log"; exit 1; }

AU="$(find "$BUILD" -name "$NAME.component" -maxdepth 5 | head -1)"
VST3="$(find "$BUILD" -name "$NAME.vst3" -maxdepth 5 | head -1)"
[[ -d "$AU" && -d "$VST3" ]] || { echo "plugin bundles not found"; exit 1; }

echo "==> Signing"
for bundle in "$AU" "$VST3"; do
  if [[ -n "${SIGN_IDENTITY:-}" ]]; then
    codesign --force --deep --timestamp --options runtime -s "$SIGN_IDENTITY" "$bundle"
  else
    codesign --force --deep -s - "$bundle"
  fi
  codesign --verify --deep "$bundle"
done

echo "==> Packaging"
PKGS="$WORK/pkgs"; mkdir -p "$PKGS"

# one component package per format; relocation is off so an old copy in
# another folder is never "updated" instead of the system one
make_component() { # bundle, install folder, package id suffix
  local bundle="$1" folder="$2" suffix="$3" stage="$WORK/stage_$3"
  mkdir -p "$stage$folder"
  ditto "$bundle" "$stage$folder/${bundle:t}"
  pkgbuild --analyze --root "$stage" "$WORK/$suffix.plist" > /dev/null
  /usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/$suffix.plist" 2> /dev/null || true
  /usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/$suffix.plist"
  pkgbuild --root "$stage" --component-plist "$WORK/$suffix.plist" \
    --identifier "$IDENTIFIER.$suffix" --version "$VERSION" \
    --install-location / "$PKGS/$suffix.pkg" > /dev/null
}
make_component "$AU" "/Library/Audio/Plug-Ins/Components" au
make_component "$VST3" "/Library/Audio/Plug-Ins/VST3" vst3

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>$NAME $VERSION</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
  <choices-outline>
    <line choice="au"/>
    <line choice="vst3"/>
  </choices-outline>
  <choice id="au" title="Audio Unit (AU)" description="For Logic Pro, GarageBand and other Audio Unit hosts. Installs to /Library/Audio/Plug-Ins/Components.">
    <pkg-ref id="$IDENTIFIER.au"/>
  </choice>
  <choice id="vst3" title="VST3" description="For Ableton Live, Reaper, Cubase and other VST3 hosts. Installs to /Library/Audio/Plug-Ins/VST3.">
    <pkg-ref id="$IDENTIFIER.vst3"/>
  </choice>
  <pkg-ref id="$IDENTIFIER.au" version="$VERSION">au.pkg</pkg-ref>
  <pkg-ref id="$IDENTIFIER.vst3" version="$VERSION">vst3.pkg</pkg-ref>
</installer-gui-script>
XML

PRODUCT="$WORK/$NAME Installer.pkg"
productbuild --distribution "$WORK/distribution.xml" --package-path "$PKGS" "$PRODUCT" > /dev/null
if [[ -n "${INSTALLER_IDENTITY:-}" ]]; then
  productsign --sign "$INSTALLER_IDENTITY" "$PRODUCT" "$PRODUCT.signed"
  mv "$PRODUCT.signed" "$PRODUCT"
fi

echo "==> Creating the disk image"
DMGROOT="$WORK/dmg"; mkdir -p "$DMGROOT" "$OUTPUT_DIR"
cp "$PRODUCT" "$DMGROOT/"
DMG="$OUTPUT_DIR/Cotton-Cloud-$VERSION.dmg"
rm -f "$DMG"
hdiutil create -volname "$NAME $VERSION" -srcfolder "$DMGROOT" -format UDZO -ov "$DMG" > /dev/null

if [[ -n "${NOTARY_PROFILE:-}" ]]; then
  echo "==> Notarising"
  xcrun notarytool submit "$DMG" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$DMG"
fi

echo "==> Done: $DMG"
