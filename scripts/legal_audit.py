#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""
Prisma Launcher - Fork of Prism Launcher
Copyright (C) 2026 Prisma Launcher Contributors

Automated legal, copyright, Mojang EULA, and upstream compliance verification gate.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

FORBIDDEN_PATHS = [
    "launcher/resources/pe_dark",
    "launcher/resources/pe_light",
    "launcher/resources/pe_colored",
    "launcher/resources/pe_blue",
    "launcher/resources/flat",
    "launcher/resources/flat_white",
    "launcher/resources/assets",
    "libraries/launcher",
    "libraries/libnbtplusplus/test",
    "tests/testdata/PackageManifest",
    "program_info/PrismaLauncher.icon/Assets/redstone.svg",
    "program_info/org.prismalauncher.PrismaLauncher.desktop.in",
    "program_info/org.prismalauncher.PrismaLauncher.metainfo.xml.in",
    "program_info/org.prismalauncher.PrismaLauncher.mime.xml",
    "program_info/org.prismalauncher.PrismaLauncher.svg",
    "program_info/org.prismalauncher.PrismaLauncher_256.png",
    "tests/testdata/Libraries/codecwav-20101023.jar",
    "tests/testdata/Packwiz/borderless-mining.pw.toml",
    "tests/testdata/Packwiz/screenshot-to-clipboard-fabric.pw.toml",
    "launcher/resources/multimc/scalable/instances/flame.svg",
    "launcher/resources/multimc/scalable/instances/gear.svg",
    "launcher/resources/multimc/scalable/instances/magitech.svg",
]

REQUIRED_NONEMPTY_FILES = [
    "LICENSE",
    "COPYING.md",
    "README.md",
    "HORIZON.md",
    "LICENSES/GPL-3.0-only.txt",
    "LICENSES/LGPL-3.0-or-later.txt",
    "LICENSES/LGPL-2.1-or-later.txt",
    "LICENSES/LGPL-2.0-or-later.txt",
    "LICENSES/Apache-2.0.txt",
    "LICENSES/BSD-3-Clause.txt",
    "LICENSES/BSD-2-Clause.txt",
    "LICENSES/MIT.txt",
    "LICENSES/BSL-1.0.txt",
    "LICENSES/Zlib.txt",
    "program_info/io.github.tuxpepe1893.PrismaLauncher.svg",
    "program_info/io.github.tuxpepe1893.PrismaLauncher_256.png",
    "program_info/PrismaLauncher.icon/Assets/prism_emblem.svg",
    "program_info/prisma_icon_1024.png",
    "program_info/prismalauncher.icns",
    "program_info/prismalauncher.ico",
    "scripts/macos_package.sh",
    "scripts/macos_build_install.sh",
    "scripts/linux_package_deb.sh",
    "scripts/linux_package_rpm.sh",
    "Formula/prisma-launcher.rb",
    "scripts/validate_formula.py",
    "docs/RELEASES.md",
]

MOJANG_DISCLAIMER = "NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT."

DISCLAIMER_FILES = [
    "README.md",
    "HORIZON.md",
    "COPYING.md",
    "launcher/ui/dialogs/AboutDialog.cpp",
    "program_info/io.github.tuxpepe1893.PrismaLauncher.metainfo.xml.in",
]

SKIP_DIRS = {".git", "build", "build-test", "build-release", "install", "dist", "LICENSES"}

GLOBAL_FORBIDDEN_PATTERNS = [
    "meta.prismlauncher.org",
    "prismlauncher.org",
    "coc@scrumplex.net",
    "askPlayDemo",
    "Prism Launcher - Minecraft Launcher (Horizon Edition)",
    'rm -rf "/Applications/Prism Launcher.app"',
    "org.prismalauncher.PrismaLauncher",
    "FINDEAT",
    "48R46AVQST",
    "MACOS_CERT_P12",
    "notarytool",
    "docs/RELEASE_SIGNING.md",
    "macos_package_sign.sh",
    "macos_build_sign_install.sh",
    "c36a9fb6-4f2a-41ff-90bd-ae7cc92031eb",
]

TESTS_FORBIDDEN_PATTERNS = [
    "launchermeta.mojang.com",
    "launcher.mojang.com",
    "libraries.minecraft.net",
]

TESTDATA_FORBIDDEN_PATTERNS = [
    "cdn.modrinth.com",
    "edge.forgecdn.net",
]


def is_text_file(path: Path) -> bool:
    try:
        chunk = path.read_bytes()[:4096]
    except OSError:
        return False
    return b"\x00" not in chunk


def main() -> int:
    errors: list[str] = []

    for rel in FORBIDDEN_PATHS:
        if (ROOT / rel).exists():
            errors.append(f"Forbidden path still exists: {rel}")

    for rel in REQUIRED_NONEMPTY_FILES:
        p = ROOT / rel
        if not p.is_file() or p.stat().st_size == 0:
            errors.append(f"Required file missing or empty: {rel}")

    for rel in DISCLAIMER_FILES:
        p = ROOT / rel
        if p.is_file():
            txt = p.read_text(encoding="utf-8", errors="replace")
            if MOJANG_DISCLAIMER not in txt:
                errors.append(f"Missing verbatim Mojang disclaimer in: {rel}")

    for path in sorted(ROOT.rglob("*")):
        if not path.is_file():
            continue
        rel_parts = path.relative_to(ROOT).parts
        if rel_parts[0] in SKIP_DIRS:
            continue
        rel = path.relative_to(ROOT).as_posix()
        if rel in {
            "scripts/legal_audit.py",
            "scripts/generate_prisma_branding.py",
            "COPYING.md",
            "launcher/resources/documents/credits.html",
        }:
            continue
        if not is_text_file(path):
            continue

        content = path.read_text(encoding="utf-8", errors="replace")
        for pat in GLOBAL_FORBIDDEN_PATTERNS:
            if pat in content:
                errors.append(f"Forbidden string {pat!r} found in {rel}")

        if rel.startswith("tests/"):
            for pat in TESTS_FORBIDDEN_PATTERNS:
                if pat in content:
                    errors.append(f"Forbidden Mojang/Minecraft URL {pat!r} in {rel}")

        if rel.startswith("tests/testdata/"):
            for pat in TESTDATA_FORBIDDEN_PATTERNS:
                if pat in content:
                    errors.append(f"Forbidden third-party mod URL {pat!r} in {rel}")

    # Check no cat.png icons remain under multimc
    for p in (ROOT / "launcher/resources/multimc").rglob("cat.png"):
        errors.append(f"Forbidden non-free icon still exists: {p.relative_to(ROOT).as_posix()}")

    if errors:
        for err in errors:
            print(f"FAIL: {err}", file=sys.stderr)
        return 1

    print("legal_audit: all checks passed cleanly.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
