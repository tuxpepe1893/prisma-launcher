#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""
Prisma Launcher - Fork of Prism Launcher
Copyright (C) 2026 Prisma Launcher Contributors

Validates Casks/prisma-launcher.rb syntax and required Homebrew cask metadata.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CASK_PATH = ROOT / "Casks" / "prisma-launcher.rb"

REQUIRED_PATTERNS = [
    (r'^\s*cask\s+"prisma-launcher"\s+do$', 'cask "prisma-launcher" header'),
    (r'^\s*version\s+"[0-9]+\.[0-9]+\.[0-9]+"$', "semantic version stanza"),
    (
        r'^\s*url\s+"https://github\.com/tuxpepe1893/prisma-launcher/releases/download/v#\{version\}/PrismaLauncher-#\{version\}-macos-arm64\.zip"$',
        "release download URL stanza",
    ),
    (r'^\s*name\s+"Prisma Launcher"$', "name stanza"),
    (r'^\s*desc\s+".+"$', "desc stanza"),
    (r'^\s*homepage\s+"https://github\.com/tuxpepe1893/prisma-launcher"$', "homepage stanza"),
    (r'^\s*livecheck\s+do$', "livecheck block"),
    (r'^\s*depends_on\s+macos:\s+">= :ventura"$', "macos dependency stanza"),
    (r'^\s*depends_on\s+arch:\s+:arm64$', "arm64 dependency stanza"),
    (r'^\s*app\s+"Prisma Launcher\.app"$', "app stanza"),
    (r'^\s*zap\s+trash:\s+\[$', "zap trash block"),
]


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate Casks/prisma-launcher.rb")
    parser.add_argument(
        "--syntax-only",
        action="store_true",
        help="Allow sha256 :no_check before the first release tag is published.",
    )
    args = parser.parse_args()

    if not CASK_PATH.is_file():
        print(f"FAIL: missing {CASK_PATH}", file=sys.stderr)
        return 1

    subprocess.check_call(["ruby", "-c", str(CASK_PATH)])

    text = CASK_PATH.read_text(encoding="utf-8")
    errors: list[str] = []

    for pattern, label in REQUIRED_PATTERNS:
        if not re.search(pattern, text, flags=re.MULTILINE):
            errors.append(f"Missing or malformed {label}")

    has_hex_sha = re.search(r'^\s*sha256\s+"[0-9a-f]{64}"$', text, flags=re.MULTILINE)
    has_no_check = re.search(r"^\s*sha256\s+:no_check$", text, flags=re.MULTILINE)
    if args.syntax_only:
        if not (has_hex_sha or has_no_check):
            errors.append("Expected sha256 to be a 64-char hex digest or :no_check")
    else:
        if not has_hex_sha:
            errors.append("Expected release cask to have a verified 64-char hex sha256 digest")

    if errors:
        for err in errors:
            print(f"FAIL: {err}", file=sys.stderr)
        return 1

    print("validate_cask: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
