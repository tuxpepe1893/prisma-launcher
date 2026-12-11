#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prisma Launcher - Fork of Prism Launcher
# Copyright (C) 2026 Prisma Launcher Contributors
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-rpm}"
STAGE_DIR="${STAGE_DIR:-$ROOT_DIR/install-rpm}"
RPM_TOPDIR="${RPM_TOPDIR:-$ROOT_DIR/rpmbuild-top}"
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

RPM_ARCH="${APP_ARCH:-$(rpm --eval '%{_arch}')}"

MSA_CLIENT_ID_FLAGS=()
if [ -n "${LAUNCHER_MSA_CLIENT_ID:-}" ]; then
  MSA_CLIENT_ID_FLAGS+=("-DLauncher_MSA_CLIENT_ID=${LAUNCHER_MSA_CLIENT_ID}")
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF \
  -DCMAKE_INSTALL_PREFIX=/usr \
  -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF \
  -DLauncher_BUILD_PLATFORM="dnf-${RPM_ARCH}" \
  ${MSA_CLIENT_ID_FLAGS[@]+"${MSA_CLIENT_ID_FLAGS[@]}"}

cmake --build "$BUILD_DIR" --parallel

rm -rf "$STAGE_DIR" "$RPM_TOPDIR"
mkdir -p "$STAGE_DIR" "$RPM_TOPDIR"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR"

LIC_DIR="$STAGE_DIR/usr/share/licenses/prisma-launcher"
mkdir -p "$LIC_DIR"
cp "$ROOT_DIR/LICENSE" "$LIC_DIR/LICENSE"
cp "$ROOT_DIR/COPYING.md" "$LIC_DIR/COPYING.md"
rm -rf "$LIC_DIR/LICENSES"
cp -R "$ROOT_DIR/LICENSES" "$LIC_DIR/LICENSES"

FILES_LIST="$RPM_TOPDIR/SPECS/files.list"
python3 - "$STAGE_DIR" "$FILES_LIST" <<'PY'
from pathlib import Path
import sys

stage = Path(sys.argv[1])
out_path = Path(sys.argv[2])

owned_dirs = [
    "/usr/share/PrismaLauncher",
    "/usr/share/licenses/prisma-launcher",
    "/usr/share/licenses/prisma-launcher/LICENSES",
]

lines = []
for d in owned_dirs:
    if (stage / d.lstrip("/")).is_dir():
        lines.append(f'%dir "{d}"')

for item in sorted(stage.rglob("*")):
    if item.is_symlink() or item.is_file():
        rel = "/" + item.relative_to(stage).as_posix()
        if rel.startswith(("/usr/share/man/", "/usr/share/info/")) and not rel.endswith((".gz", ".xz", ".bz2", ".zst")):
            lines.append(f"{rel}*")
        else:
            lines.append(f'"{rel}"')

out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
PY

SPEC_FILE="$RPM_TOPDIR/SPECS/prisma-launcher.spec"
cat > "$SPEC_FILE" <<EOF
%global debug_package %{nil}
%global _build_id_links none

Name:           prisma-launcher
Version:        ${VERSION}
Release:        1%{?dist}
Summary:        Independent open-source launcher for the Horizon ecosystem
License:        GPL-3.0-only
URL:            https://github.com/tuxpepe1893/prisma-launcher
Requires:       qt6-qtsvg
Requires:       qt6-qtimageformats

%description
Prisma Launcher is an open-source launcher for the Horizon ecosystem, forked
from Prism Launcher.

Note: Linux builds (x86_64 and aarch64) are currently untested.

NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG
OR MICROSOFT.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}
cp -a "${STAGE_DIR}"/. %{buildroot}/

%files -f ${FILES_LIST}
EOF

rpmbuild -bb --define "_topdir $RPM_TOPDIR" "$SPEC_FILE"

mkdir -p "$DIST_DIR"
RPM_NAME="PrismaLauncher-${VERSION}-dnf-${RPM_ARCH}.rpm"
RPM_PATH="$DIST_DIR/$RPM_NAME"
rm -f "$RPM_PATH" "${RPM_PATH}.sha256"

BUILT_RPM="$(find "$RPM_TOPDIR/RPMS" -name '*.rpm' -type f | head -n 1)"
[ -n "$BUILT_RPM" ] || {
  echo "ERROR: No RPM file produced under $RPM_TOPDIR/RPMS" >&2
  exit 1
}
cp "$BUILT_RPM" "$RPM_PATH"

rpm -qip "$RPM_PATH"
RPM_FILES="$(rpm -qlp "$RPM_PATH")"
echo "$RPM_FILES" | grep -Fq "/usr/bin/prismalauncher" || {
  echo "ERROR: Expected /usr/bin/prismalauncher inside $RPM_NAME" >&2
  exit 1
}
echo "$RPM_FILES" | grep -Fq "/usr/share/licenses/prisma-launcher/LICENSE" || {
  echo "ERROR: Expected /usr/share/licenses/prisma-launcher/LICENSE inside $RPM_NAME" >&2
  exit 1
}

(cd "$DIST_DIR" && sha256sum "$RPM_NAME" > "${RPM_NAME}.sha256")
echo "Packaged and verified: $RPM_PATH"
cat "${RPM_PATH}.sha256"
