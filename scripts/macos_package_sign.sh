#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prisma Launcher - Fork of Prism Launcher
# Copyright (C) 2026 Prisma Launcher Contributors
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

REQUIRE_FINDEAT_SIGN="${REQUIRE_FINDEAT_SIGN:-0}"
DEFAULT_FINDEAT_SIGN_ID="Developer ID Application: FINDEAT LTD (48R46AVQST)"
if [ "$REQUIRE_FINDEAT_SIGN" = "1" ]; then
  SIGN_ID="${SIGN_ID:-$DEFAULT_FINDEAT_SIGN_ID}"
  if [ "$SIGN_ID" = "-" ] || [[ "$SIGN_ID" != *"FINDEAT LTD"* ]]; then
    echo "ERROR: REQUIRE_FINDEAT_SIGN=1 requires a FINDEAT LTD Developer ID Application identity (got: '$SIGN_ID')" >&2
    exit 1
  fi
  if ! security find-identity -v -p codesigning | grep -Fq "$SIGN_ID"; then
    echo "ERROR: Signing identity '$SIGN_ID' was not found in the active keychain." >&2
    security find-identity -v -p codesigning >&2 || true
    exit 1
  fi
else
  SIGN_ID="${SIGN_ID:--}"
fi

ENTITLEMENTS="$ROOT_DIR/program_info/App.entitlements"
TIMESTAMP_FLAG="--timestamp"
if [ "$SIGN_ID" = "-" ]; then
  ENTITLEMENTS="$ROOT_DIR/program_info/AdhocSignedApp.entitlements"
  TIMESTAMP_FLAG="--timestamp=none"
fi

BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-release}"
INSTALL_DIR="${INSTALL_DIR:-$ROOT_DIR/install}"
DIST_DIR="${DIST_DIR:-$ROOT_DIR/dist}"
APP="$INSTALL_DIR/Prisma Launcher.app"
NOTARIZE="${NOTARIZE:-0}"

if [ -n "${APP_VERSION:-}" ]; then
  VERSION="$APP_VERSION"
else
  VERSION="$(python3 - <<'PY' "$ROOT_DIR/CMakeLists.txt"
import re, sys
from pathlib import Path
txt = Path(sys.argv[1]).read_text()
maj = re.search(r'set\(Launcher_VERSION_MAJOR\s+(\d+)\)', txt).group(1)
min_ = re.search(r'set\(Launcher_VERSION_MINOR\s+(\d+)\)', txt).group(1)
pat = re.search(r'set\(Launcher_VERSION_PATCH\s+(\d+)\)', txt).group(1)
print(f"{maj}.{min_}.{pat}")
PY
)"
fi
ARCH="${APP_ARCH:-$(uname -m)}"

export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export PKG_CONFIG_PATH="/opt/homebrew/opt/libarchive/lib/pkgconfig:/opt/homebrew/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtnetworkauth;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/qtimageformats;/opt/homebrew/opt/libarchive;/opt/homebrew/opt/extra-cmake-modules;/opt/homebrew"

JAVA_FLAGS=()
if [ -x "$JAVA_HOME/bin/java" ]; then
  JAVA_FLAGS+=(
    "-DJava_JAVA_EXECUTABLE=$JAVA_HOME/bin/java"
    "-DJava_JAVAC_EXECUTABLE=$JAVA_HOME/bin/javac"
    "-DJava_JAR_EXECUTABLE=$JAVA_HOME/bin/jar"
  )
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DBUILD_TESTING=OFF \
  -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" \
  -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF \
  "${JAVA_FLAGS[@]}"

cmake --build "$BUILD_DIR" --parallel
rm -rf "$INSTALL_DIR"
cmake --install "$BUILD_DIR"

rm -f "$INSTALL_DIR/PrismaLauncher.app/Contents/MacOS/"*.dylib
mv "$INSTALL_DIR/PrismaLauncher.app" "$APP"
chmod +x "$APP/Contents/MacOS/prismalauncher"

# Bundle LICENSE, COPYING.md, and full license texts inside the app bundle
LICENSE_DEST="$APP/Contents/Resources/licenses"
mkdir -p "$LICENSE_DEST"
cp "$ROOT_DIR/LICENSE" "$LICENSE_DEST/LICENSE"
cp "$ROOT_DIR/COPYING.md" "$LICENSE_DEST/COPYING.md"
rm -rf "$LICENSE_DEST/LICENSES"
cp -R "$ROOT_DIR/LICENSES" "$LICENSE_DEST/LICENSES"

# Ensure Qt plugins exist if CMake install omitted any optional plugins
PLUGIN_DEST="$APP/Contents/PlugIns"
mkdir -p "$PLUGIN_DEST"
for qt_root in /opt/homebrew/share/qt/plugins /opt/homebrew/opt/qtbase/share/qt/plugins /opt/homebrew/opt/qtsvg/share/qt/plugins /opt/homebrew/opt/qtimageformats/share/qt/plugins; do
  [ -d "$qt_root" ] || continue
  for subdir in platforms styles imageformats iconengines tls networkinformation; do
    if [ -d "$qt_root/$subdir" ]; then
      mkdir -p "$PLUGIN_DEST/$subdir"
      for dylib in "$qt_root/$subdir/"*.dylib; do
        [ -f "$dylib" ] || continue
        base="$(basename "$dylib")"
        if [ ! -e "$PLUGIN_DEST/$subdir/$base" ]; then
          cp -L "$dylib" "$PLUGIN_DEST/$subdir/$base"
        fi
      done
    fi
  done
done

# Ensure qt.conf directs Qt inside the bundle
if [ ! -f "$APP/Contents/Resources/qt.conf" ]; then
  cat > "$APP/Contents/Resources/qt.conf" <<'EOF'
[Paths]
Plugins = PlugIns
EOF
fi

# Recursively bundle and rewrite any remaining Homebrew or /usr/local Mach-O references
python3 - "$APP" <<'PY'
import os
import shutil
import subprocess
import sys

app = sys.argv[1]
fw_dir = os.path.join(app, "Contents", "Frameworks")
os.makedirs(fw_dir, exist_ok=True)
BAD_PREFIXES = ("/opt/homebrew", "/usr/local")

def is_macho(p):
    if os.path.islink(p) or not os.path.isfile(p):
        return False
    try:
        with open(p, "rb") as fp:
            m = fp.read(4)
        return m in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca")
    except OSError:
        return False

def get_deps(p):
    out = subprocess.check_output(["otool", "-L", p], text=True)
    return [l.strip().split(" ")[0] for l in out.splitlines()[1:] if l.strip()]

def has_bad_prefix(dep):
    return any(dep.startswith(pfx) for pfx in BAD_PREFIXES)

changed = True
while changed:
    changed = False
    for root, _, files in os.walk(app):
        for f in files:
            p = os.path.join(root, f)
            if not is_macho(p):
                continue
            deps = get_deps(p)
            os.chmod(p, os.stat(p).st_mode | 0o200)
            for idx, dep in enumerate(deps):
                if not has_bad_prefix(dep):
                    continue
                if ".framework/" in dep:
                    fw_src = dep.split(".framework/", 1)[0] + ".framework"
                    fw_name = os.path.basename(fw_src)
                    fw_dest = os.path.join(fw_dir, fw_name)
                    if not os.path.exists(fw_dest) and os.path.exists(fw_src):
                        shutil.copytree(os.path.realpath(fw_src), fw_dest, symlinks=True)
                        changed = True
                    fw_rel = fw_name + "/" + dep.split(".framework/", 1)[1]
                    new_ref = f"@executable_path/../Frameworks/{fw_rel}"
                else:
                    base = os.path.basename(dep)
                    dest = os.path.join(fw_dir, base)
                    if not os.path.exists(dest):
                        shutil.copy2(os.path.realpath(dep), dest)
                        os.chmod(dest, 0o755)
                        changed = True
                    new_ref = f"@executable_path/../Frameworks/{base}"
                if idx == 0 and (p.endswith(".dylib") or ".framework/Versions/" in p):
                    subprocess.check_call(["install_name_tool", "-id", new_ref, p])
                else:
                    subprocess.check_call(["install_name_tool", "-change", dep, new_ref, p])
                changed = True

remaining = []
for root, _, files in os.walk(app):
    for f in files:
        p = os.path.join(root, f)
        if is_macho(p):
            for dep in get_deps(p):
                if has_bad_prefix(dep):
                    remaining.append((p, dep))
assert len(remaining) == 0, f"Unbundled non-system Mach-O refs remain: {remaining}"
PY

# Inside-out code signing with Hardened Runtime
if [ -d "$APP/Contents/Frameworks/Sparkle.framework" ]; then
  SPARKLE="$APP/Contents/Frameworks/Sparkle.framework/Versions/B"
  for xpc in "$SPARKLE"/XPCServices/*.xpc; do
    [ -d "$xpc" ] && codesign --force --options runtime "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$xpc"
  done
  [ -f "$SPARKLE/Autoupdate" ] && codesign --force --options runtime "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$SPARKLE/Autoupdate"
  [ -d "$SPARKLE/Updater.app" ] && codesign --force --options runtime "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$SPARKLE/Updater.app"
fi

find "$APP/Contents/Frameworks" "$APP/Contents/PlugIns" -type f \( -name "*.dylib" -o -name "*.so" \) | while read -r lib; do
  codesign --force "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$lib"
done

find "$APP/Contents/Frameworks" -maxdepth 1 -name "*.framework" -type d | while read -r fw; do
  codesign --force "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$fw"
done

for jar in "$APP"/Contents/MacOS/jars/*.jar; do
  [ -f "$jar" ] && codesign --force "$TIMESTAMP_FLAG" --sign "$SIGN_ID" "$jar"
done

if [ -d "$APP/Contents/Helpers" ]; then
  find "$APP/Contents/Helpers" -type f -perm -111 | while read -r helper; do
    codesign --force --options runtime "$TIMESTAMP_FLAG" --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$helper"
  done
fi

for exe in "$APP/Contents/MacOS"/*; do
  [ -f "$exe" ] && [ -x "$exe" ] || continue
  [ "$(basename "$exe")" = "prismalauncher" ] && continue
  codesign --force --options runtime "$TIMESTAMP_FLAG" --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$exe"
done

codesign --force --options runtime "$TIMESTAMP_FLAG" --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$APP/Contents/MacOS/prismalauncher"
codesign --force --options runtime "$TIMESTAMP_FLAG" --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$APP"

codesign --verify --deep --strict --verbose=2 "$APP"

if [ "$REQUIRE_FINDEAT_SIGN" = "1" ]; then
  CODESIGN_INFO="$(codesign -dvv "$APP" 2>&1)"
  echo "$CODESIGN_INFO" | grep -E "Authority=|Identifier=|TeamIdentifier=|flags="
  echo "$CODESIGN_INFO" | grep -Fq "Authority=Developer ID Application: FINDEAT LTD" || {
    echo "ERROR: Verified bundle does not carry FINDEAT LTD Developer ID Application authority" >&2
    exit 1
  }
  echo "$CODESIGN_INFO" | grep -Fq "Identifier=io.github.tuxpepe1893.PrismaLauncher" || {
    echo "ERROR: Verified bundle identifier mismatch" >&2
    exit 1
  }
fi

mkdir -p "$DIST_DIR"
ZIP_NAME="PrismaLauncher-${VERSION}-macos-${ARCH}.zip"
ZIP_PATH="$DIST_DIR/$ZIP_NAME"
rm -f "$ZIP_PATH" "$ZIP_PATH.sha256"
ditto -c -k --sequesterRsrc --keepParent "$APP" "$ZIP_PATH"

if [ "$NOTARIZE" = "1" ]; then
  if [ -n "${APPLE_NOTARY_KEY_PATH:-}" ] && [ -n "${APPLE_NOTARY_KEY_ID:-}" ] && [ -n "${APPLE_NOTARY_ISSUER_ID:-}" ]; then
    xcrun notarytool submit "$ZIP_PATH" \
      --key "$APPLE_NOTARY_KEY_PATH" \
      --key-id "$APPLE_NOTARY_KEY_ID" \
      --issuer "$APPLE_NOTARY_ISSUER_ID" \
      --wait
  elif [ -n "${APPLE_ID:-}" ] && [ -n "${APPLE_APP_SPECIFIC_PASSWORD:-}" ] && [ -n "${APPLE_TEAM_ID:-}" ]; then
    xcrun notarytool submit "$ZIP_PATH" \
      --apple-id "$APPLE_ID" \
      --password "$APPLE_APP_SPECIFIC_PASSWORD" \
      --team-id "$APPLE_TEAM_ID" \
      --wait
  elif [ -n "${NOTARY_KEYCHAIN_PROFILE:-}" ]; then
    xcrun notarytool submit "$ZIP_PATH" \
      --keychain-profile "$NOTARY_KEYCHAIN_PROFILE" \
      --wait
  else
    echo "ERROR: NOTARIZE=1 set without App Store Connect API key, Apple ID, or keychain profile." >&2
    exit 1
  fi
  xcrun stapler staple "$APP"
  xcrun stapler validate "$APP"
  rm -f "$ZIP_PATH"
  ditto -c -k --sequesterRsrc --keepParent "$APP" "$ZIP_PATH"
fi

(cd "$DIST_DIR" && shasum -a 256 "$ZIP_NAME" > "${ZIP_NAME}.sha256")
echo "Packaged and verified: $ZIP_PATH"
cat "$ZIP_PATH.sha256"
