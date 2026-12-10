#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prisma Launcher - Fork of Prism Launcher
# Copyright (C) 2026 Prisma Launcher Contributors
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
INSTALL_DIR="${INSTALL_DIR:-$ROOT_DIR/install}"
APP="$INSTALL_DIR/Prisma Launcher.app"
DEST_APP="/Applications/Prisma Launcher.app"

INSTALL_DIR="$INSTALL_DIR" "$ROOT_DIR/scripts/macos_package_sign.sh"

rm -rf "$DEST_APP"
ditto "$APP" "$DEST_APP"
codesign --verify --deep --strict "$DEST_APP"
echo "Successfully installed verified app: $DEST_APP"
