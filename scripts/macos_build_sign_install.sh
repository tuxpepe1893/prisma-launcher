#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

SIGN_ID="${SIGN_ID:--}"
ENTITLEMENTS="$ROOT_DIR/program_info/App.entitlements"
if [ "$SIGN_ID" = "-" ]; then
  ENTITLEMENTS="$ROOT_DIR/program_info/AdhocSignedApp.entitlements"
fi
BUILD_DIR="$ROOT_DIR/build-release"
INSTALL_DIR="$ROOT_DIR/install"
APP="$INSTALL_DIR/Prisma Launcher.app"
DEST_APP="/Applications/Prisma Launcher.app"

export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export PKG_CONFIG_PATH="/opt/homebrew/opt/libarchive/lib/pkgconfig:/opt/homebrew/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtnetworkauth;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/qtimageformats;/opt/homebrew/opt/libarchive;/opt/homebrew/opt/extra-cmake-modules;/opt/homebrew"

if [ ! -f "$BUILD_DIR/build.ninja" ]; then
  cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    -DBUILD_TESTING=OFF \
    -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" \
    -DJava_JAVA_EXECUTABLE="$JAVA_HOME/bin/java" \
    -DJava_JAVAC_EXECUTABLE="$JAVA_HOME/bin/javac" \
    -DJava_JAR_EXECUTABLE="$JAVA_HOME/bin/jar"
fi

cmake --build "$BUILD_DIR" --parallel
rm -rf "$INSTALL_DIR"
cmake --install "$BUILD_DIR"

rm -f "$INSTALL_DIR/PrismaLauncher.app/Contents/MacOS/"*.dylib
mv "$INSTALL_DIR/PrismaLauncher.app" "$APP"
chmod +x "$APP/Contents/MacOS/prismalauncher"

# Recursively bundle and rewrite any remaining /opt/homebrew Mach-O references
python3 - "$APP" <<'PY'
import os, shutil, subprocess, sys

app = sys.argv[1]
fw_dir = os.path.join(app, "Contents", "Frameworks")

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
                if not dep.startswith("/opt/homebrew"):
                    continue
                if ".framework/" in dep:
                    fw_rel = dep.split("/lib/", 1)[-1]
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
                if dep.startswith("/opt/homebrew"):
                    remaining.append((p, dep))
assert len(remaining) == 0, f"Unbundled Homebrew refs remain: {remaining}"
PY

# Inside-out code signing with Hardened Runtime
if [ -d "$APP/Contents/Frameworks/Sparkle.framework" ]; then
  SPARKLE="$APP/Contents/Frameworks/Sparkle.framework/Versions/B"
  for xpc in "$SPARKLE"/XPCServices/*.xpc; do
    [ -d "$xpc" ] && codesign --force --options runtime --timestamp --sign "$SIGN_ID" "$xpc"
  done
  [ -f "$SPARKLE/Autoupdate" ] && codesign --force --options runtime --timestamp --sign "$SIGN_ID" "$SPARKLE/Autoupdate"
  [ -d "$SPARKLE/Updater.app" ] && codesign --force --options runtime --timestamp --sign "$SIGN_ID" "$SPARKLE/Updater.app"
fi

find "$APP/Contents/Frameworks" "$APP/Contents/PlugIns" -type f \( -name "*.dylib" -o -name "*.so" \) | while read -r lib; do
  codesign --force --timestamp --sign "$SIGN_ID" "$lib"
done

find "$APP/Contents/Frameworks" -maxdepth 1 -name "*.framework" -type d | while read -r fw; do
  codesign --force --timestamp --sign "$SIGN_ID" "$fw"
done

for jar in "$APP"/Contents/MacOS/jars/*.jar; do
  [ -f "$jar" ] && codesign --force --timestamp --sign "$SIGN_ID" "$jar"
done

codesign --force --options runtime --timestamp --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$APP/Contents/MacOS/prismalauncher"
codesign --force --options runtime --timestamp --entitlements "$ENTITLEMENTS" --sign "$SIGN_ID" "$APP"

codesign --verify --deep --strict "$APP"

rm -rf "/Applications/Prism Launcher.app" "$DEST_APP"
ditto "$APP" "$DEST_APP"
codesign --verify --deep --strict "$DEST_APP"
echo "Successfully built, signed ($SIGN_ID), verified, and installed: $DEST_APP"
