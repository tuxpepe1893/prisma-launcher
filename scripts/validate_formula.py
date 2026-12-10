#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""
Prisma Launcher - Fork of Prism Launcher
Copyright (C) 2026 Prisma Launcher Contributors

Validates Formula/prisma-launcher.rb syntax and required Homebrew formula metadata.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FORMULA_PATH = ROOT / "Formula" / "prisma-launcher.rb"

REQUIRED_PATTERNS = [
    (r'^class PrismaLauncher < Formula$', "PrismaLauncher formula class header"),
    (r'^\s*desc\s+".+"$', "desc stanza"),
    (r'^\s*homepage\s+"https://github\.com/tuxpepe1893/prisma-launcher"$', "homepage stanza"),
    (r'^\s*license\s+"GPL-3\.0-only"$', "license stanza"),
    (
        r'^\s*head\s+"https://github\.com/tuxpepe1893/prisma-launcher\.git",\s+branch:\s+"main"$',
        "head stanza",
    ),
    (r'^\s*depends_on\s+:linux$', "linux dependency stanza"),
    (r'^\s*def install$', "install method"),
    (r'^\s*def caveats$', "caveats method"),
    (r'^\s*test do$', "test block"),
]


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate Formula/prisma-launcher.rb")
    parser.add_argument(
        "--syntax-only",
        action="store_true",
        help="Allow HEAD-only formula before the first release tag is published.",
    )
    args = parser.parse_args()

    if not FORMULA_PATH.is_file():
        print(f"FAIL: missing {FORMULA_PATH}", file=sys.stderr)
        return 1

    subprocess.check_call(["ruby", "-c", str(FORMULA_PATH)])

    text = FORMULA_PATH.read_text(encoding="utf-8")
    errors: list[str] = []

    for pattern, label in REQUIRED_PATTERNS:
        if not re.search(pattern, text, flags=re.MULTILINE):
            errors.append(f"Missing or malformed {label}")

    if not args.syntax_only:
        has_release_url = re.search(
            r'^\s*url\s+"https://github\.com/tuxpepe1893/prisma-launcher/archive/refs/tags/v[0-9]+\.[0-9]+\.[0-9]+\.tar\.gz"$',
            text,
            flags=re.MULTILINE,
        )
        has_hex_sha = re.search(r'^\s*sha256\s+"[0-9a-f]{64}"$', text, flags=re.MULTILINE)
        if not has_release_url:
            errors.append("Expected release formula to contain a tagged source tarball url stanza")
        if not has_hex_sha:
            errors.append("Expected release formula to contain a verified 64-char hex sha256 digest")

    if errors:
        for err in errors:
            print(f"FAIL: {err}", file=sys.stderr)
        return 1

    print("validate_formula: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
