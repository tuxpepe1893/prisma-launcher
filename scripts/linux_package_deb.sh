#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prisma Launcher - Fork of Prism Launcher
# Copyright (C) 2026 Prisma Launcher Contributors
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-deb}"
STAGE_DIR="${STAGE_DIR:-$ROOT_DIR/install-deb}"
DIST_DIR="${DIST_DIR:-$ROOT_DIR/dist}"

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

DEB_ARCH="${APP_ARCH:-$(dpkg --print-architecture)}"

MSA_CLIENT_ID_FLAGS=()
if [ -n "${LAUNCHER_MSA_CLIENT_ID:-}" ]; then
  MSA_CLIENT_ID_FLAGS+=("-DLauncher_MSA_CLIENT_ID=${LAUNCHER_MSA_CLIENT_ID}")
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF \
  -DCMAKE_INSTALL_PREFIX=/usr \
  -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF \
  -DLauncher_BUILD_PLATFORM="debian-${DEB_ARCH}" \
  ${MSA_CLIENT_ID_FLAGS[@]+"${MSA_CLIENT_ID_FLAGS[@]}"}

cmake --build "$BUILD_DIR" --parallel

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR"
DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR"

DOC_DIR="$STAGE_DIR/usr/share/doc/prisma-launcher"
mkdir -p "$DOC_DIR"
cp "$ROOT_DIR/LICENSE" "$DOC_DIR/LICENSE"
cp "$ROOT_DIR/COPYING.md" "$DOC_DIR/COPYING.md"
rm -rf "$DOC_DIR/LICENSES"
cp -R "$ROOT_DIR/LICENSES" "$DOC_DIR/LICENSES"

SHLIBS_TMP="$(mktemp -d)"
trap 'rm -rf "$SHLIBS_TMP"' EXIT
mkdir -p "$SHLIBS_TMP/debian"
cat > "$SHLIBS_TMP/debian/control" <<'EOF'
Source: prisma-launcher
Section: games
Priority: optional
Maintainer: Prisma Launcher Contributors <noreply@github.com>

Package: prisma-launcher
Architecture: any
Description: Independent open-source launcher for the Horizon ecosystem
EOF

SHLIBS_DEPS="$(cd "$SHLIBS_TMP" && dpkg-shlibdeps -O "$STAGE_DIR/usr/bin/prismalauncher" | sed 's/^shlibs:Depends=//')"
if [ -n "$SHLIBS_DEPS" ]; then
  DEPENDS="${SHLIBS_DEPS}, libqt6svg6, qt6-image-formats-plugins"
else
  DEPENDS="libqt6svg6, qt6-image-formats-plugins"
fi

mkdir -p "$STAGE_DIR/DEBIAN"
chmod 0755 "$STAGE_DIR/DEBIAN"
cat > "$STAGE_DIR/DEBIAN/control" <<EOF
Package: prisma-launcher
Version: ${VERSION}
Section: games
Priority: optional
Architecture: ${DEB_ARCH}
Maintainer: Prisma Launcher Contributors <noreply@github.com>
Homepage: https://github.com/tuxpepe1893/prisma-launcher
Depends: ${DEPENDS}
Description: Independent open-source launcher for the Horizon ecosystem
 Prisma Launcher is an open-source launcher for the Horizon ecosystem, forked
 from Prism Launcher.
 .
 Note: Linux builds (amd64 and arm64) are currently untested.
 .
 NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG
 OR MICROSOFT.
EOF

mkdir -p "$DIST_DIR"
DEB_NAME="PrismaLauncher-${VERSION}-debian-${DEB_ARCH}.deb"
DEB_PATH="$DIST_DIR/$DEB_NAME"
rm -f "$DEB_PATH" "${DEB_PATH}.sha256"

dpkg-deb --build --root-owner-group "$STAGE_DIR" "$DEB_PATH"
dpkg-deb --info "$DEB_PATH"

CONTENTS="$(dpkg-deb --contents "$DEB_PATH")"
echo "$CONTENTS" | grep -Fq "./usr/bin/prismalauncher" || {
  echo "ERROR: Expected ./usr/bin/prismalauncher inside $DEB_NAME" >&2
  exit 1
}
echo "$CONTENTS" | grep -Fq "./usr/share/doc/prisma-launcher/LICENSE" || {
  echo "ERROR: Expected ./usr/share/doc/prisma-launcher/LICENSE inside $DEB_NAME" >&2
  exit 1
}

(cd "$DIST_DIR" && sha256sum "$DEB_NAME" > "${DEB_NAME}.sha256")
echo "Packaged and verified: $DEB_PATH"
cat "${DEB_PATH}.sha256"
