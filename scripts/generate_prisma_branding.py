#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
#
#  Prisma Launcher - Horizon-native Minecraft Launcher
#  Copyright (C) 2026 Prisma Launcher Contributors
#
#  This program is free software: you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation, version 3.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with this program.  If not, see <https://www.gnu.org/licenses/>.
"""Generate original clean-room Prisma Launcher vector & raster branding assets."""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

# Pure geometric faceted crimson prism on a dark obsidian squircle.
# Contains zero game textures, zero pixel-block art, and zero third-party logos.
PRISM_APP_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">
  <title>Prisma Launcher</title>
  <defs>
    <linearGradient id="bgGrad" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#191622"/>
      <stop offset="55%" stop-color="#12101a"/>
      <stop offset="100%" stop-color="#22111b"/>
    </linearGradient>
    <radialGradient id="glowGrad" cx="50%" cy="46%" r="48%">
      <stop offset="0%" stop-color="#ff3355" stop-opacity="0.32"/>
      <stop offset="65%" stop-color="#d81b4c" stop-opacity="0.10"/>
      <stop offset="100%" stop-color="#12101a" stop-opacity="0"/>
    </radialGradient>
    <linearGradient id="topFacet" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#ff6b81"/>
      <stop offset="100%" stop-color="#e11d48"/>
    </linearGradient>
    <linearGradient id="leftFacet" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#fb7185"/>
      <stop offset="100%" stop-color="#be123c"/>
    </linearGradient>
    <linearGradient id="rightFacet" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#9f1239"/>
      <stop offset="100%" stop-color="#6b0a26"/>
    </linearGradient>
    <linearGradient id="coreFacet" x1="20%" y1="0%" x2="80%" y2="100%">
      <stop offset="0%" stop-color="#ffe4e8"/>
      <stop offset="40%" stop-color="#ff4d6d"/>
      <stop offset="100%" stop-color="#b91c3c"/>
    </linearGradient>
    <linearGradient id="rimGrad" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#ffffff" stop-opacity="0.24"/>
      <stop offset="100%" stop-color="#fb7185" stop-opacity="0.18"/>
    </linearGradient>
  </defs>
  <rect x="20" y="20" width="472" height="472" rx="104" ry="104" fill="url(#bgGrad)" stroke="url(#rimGrad)" stroke-width="6"/>
  <circle cx="256" cy="252" r="196" fill="url(#glowGrad)"/>
  <!-- Outer faceted prism diamond -->
  <polygon points="256,82 394,202 356,374 256,430 156,374 118,202" fill="#881337" stroke="#fda4af" stroke-opacity="0.28" stroke-width="3"/>
  <!-- Upper left bevel -->
  <polygon points="256,82 118,202 198,214 256,154" fill="url(#leftFacet)"/>
  <!-- Upper right bevel -->
  <polygon points="256,82 394,202 314,214 256,154" fill="url(#topFacet)"/>
  <!-- Left lower flank -->
  <polygon points="118,202 156,374 256,430 198,214" fill="#be123c"/>
  <!-- Right lower flank -->
  <polygon points="394,202 356,374 256,430 314,214" fill="url(#rightFacet)"/>
  <!-- Inner bright prism core -->
  <polygon points="256,154 314,214 256,430 198,214" fill="url(#coreFacet)"/>
  <!-- Specular prism ridge highlights -->
  <polygon points="256,154 314,214 256,282 198,214" fill="#ffffff" fill-opacity="0.24"/>
  <polyline points="118,202 256,282 394,202" fill="none" stroke="#fff1f2" stroke-opacity="0.45" stroke-width="4" stroke-linejoin="round"/>
  <line x1="256" y1="82" x2="256" y2="430" stroke="#fff1f2" stroke-opacity="0.35" stroke-width="3"/>
</svg>
"""

# Foreground emblem layer for macOS 26 .icon liquid-glass bundle
PRISM_EMBLEM_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">
  <title>Prisma Launcher Emblem</title>
  <defs>
    <linearGradient id="eTop" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#ff6b81"/>
      <stop offset="100%" stop-color="#e11d48"/>
    </linearGradient>
    <linearGradient id="eLeft" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#fb7185"/>
      <stop offset="100%" stop-color="#be123c"/>
    </linearGradient>
    <linearGradient id="eRight" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#9f1239"/>
      <stop offset="100%" stop-color="#6b0a26"/>
    </linearGradient>
    <linearGradient id="eCore" x1="20%" y1="0%" x2="80%" y2="100%">
      <stop offset="0%" stop-color="#ffe4e8"/>
      <stop offset="45%" stop-color="#ff4d6d"/>
      <stop offset="100%" stop-color="#b91c3c"/>
    </linearGradient>
  </defs>
  <polygon points="256,82 394,202 356,374 256,430 156,374 118,202" fill="#881337"/>
  <polygon points="256,82 118,202 198,214 256,154" fill="url(#eLeft)"/>
  <polygon points="256,82 394,202 314,214 256,154" fill="url(#eTop)"/>
  <polygon points="118,202 156,374 256,430 198,214" fill="#be123c"/>
  <polygon points="394,202 356,374 256,430 314,214" fill="url(#eRight)"/>
  <polygon points="256,154 314,214 256,430 198,214" fill="url(#eCore)"/>
  <polygon points="256,154 314,214 256,282 198,214" fill="#ffffff" fill-opacity="0.28"/>
  <polyline points="118,202 256,282 394,202" fill="none" stroke="#fff1f2" stroke-opacity="0.50" stroke-width="4" stroke-linejoin="round"/>
  <line x1="256" y1="82" x2="256" y2="430" stroke="#fff1f2" stroke-opacity="0.38" stroke-width="3"/>
</svg>
"""

def monochrome_prism_svg(stroke_color: str, fill_color: str) -> str:
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24">
  <title>Prisma Instance</title>
  <polygon points="12,2 20,9 18,19 12,22 6,19 4,9" fill="none" stroke="{stroke_color}" stroke-width="1.6" stroke-linejoin="round"/>
  <polygon points="12,5 16,9.5 12,22 8,9.5" fill="{fill_color}" fill-opacity="0.25" stroke="{stroke_color}" stroke-width="1.2" stroke-linejoin="round"/>
  <polyline points="4,9 12,13 20,9" fill="none" stroke="{stroke_color}" stroke-width="1.2" stroke-linejoin="round"/>
</svg>
"""

def runtime_chip_svg(color: str) -> str:
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24">
  <title>Runtime</title>
  <rect x="6" y="6" width="12" height="12" rx="2" fill="none" stroke="{color}" stroke-width="1.6"/>
  <rect x="9.5" y="9.5" width="5" height="5" rx="0.8" fill="{color}"/>
  <path d="M9 3v3M12 3v3M15 3v3M9 18v3M12 18v3M15 18v3M3 9h3M3 12h3M3 15h3M18 9h3M18 12h3M18 15h3" stroke="{color}" stroke-width="1.6" stroke-linecap="round"/>
</svg>
"""

INSTANCE_CRYSTAL_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">
  <title>Crystal</title>
  <polygon points="32,4 54,22 44,58 20,58 10,22" fill="#0ea5e9"/>
  <polygon points="32,4 54,22 32,32 10,22" fill="#38bdf8"/>
  <polygon points="32,32 54,22 44,58 32,58" fill="#0284c7"/>
  <polygon points="32,12 43,22 32,48 21,22" fill="#bae6fd" fill-opacity="0.55"/>
</svg>
"""

INSTANCE_COMPASS_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">
  <title>Compass</title>
  <circle cx="32" cy="32" r="27" fill="#1e293b" stroke="#94a3b8" stroke-width="3"/>
  <circle cx="32" cy="32" r="20" fill="#0f172a"/>
  <polygon points="43,21 35,35 21,43 29,29" fill="#f43f5e"/>
  <polygon points="43,21 35,35 32,32" fill="#fda4af"/>
  <polygon points="21,43 29,29 32,32" fill="#e2e8f0"/>
  <circle cx="32" cy="32" r="3" fill="#ffffff"/>
</svg>
"""

INSTANCE_SPARK_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">
  <title>Spark</title>
  <rect x="6" y="6" width="52" height="52" rx="14" fill="#312e81"/>
  <polygon points="35,10 17,36 30,36 27,54 47,27 34,27" fill="#fbbf24"/>
  <polygon points="35,10 30,36 34,27 47,27" fill="#fde68a"/>
</svg>
"""

UNKNOWN_SERVER_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128" width="128" height="128">
  <title>Server</title>
  <rect x="4" y="4" width="120" height="120" rx="18" fill="#1f2937"/>
  <circle cx="64" cy="64" r="38" fill="none" stroke="#9ca3af" stroke-width="4"/>
  <ellipse cx="64" cy="64" rx="18" ry="38" fill="none" stroke="#9ca3af" stroke-width="3.5"/>
  <line x1="26" y1="64" x2="102" y2="64" stroke="#9ca3af" stroke-width="3.5"/>
  <path d="M32 45 C48 51, 80 51, 96 45" fill="none" stroke="#9ca3af" stroke-width="3"/>
  <path d="M32 83 C48 77, 80 77, 96 83" fill="none" stroke="#9ca3af" stroke-width="3"/>
</svg>
"""


def render_svg(svg_path: Path, png_path: Path, size: int) -> None:
    png_path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(png_path), str(svg_path)],
        check=True,
    )


def main() -> None:
    prog = ROOT / "program_info"
    app_id = "io.github.tuxpepe1893.PrismaLauncher"

    app_svg = prog / f"{app_id}.svg"
    app_svg.write_text(PRISM_APP_SVG, encoding="utf-8")

    # macOS 26 .icon asset
    emblem_dir = prog / "PrismaLauncher.icon" / "Assets"
    emblem_dir.mkdir(parents=True, exist_ok=True)
    (emblem_dir / "prism_emblem.svg").write_text(PRISM_EMBLEM_SVG, encoding="utf-8")
    redstone_old = emblem_dir / "redstone.svg"
    if redstone_old.exists():
        redstone_old.unlink()

    # App PNGs
    render_svg(app_svg, prog / "prisma_icon_1024.png", 1024)
    render_svg(app_svg, prog / f"{app_id}_256.png", 256)

    # macOS .icns and Windows .ico
    with tempfile.TemporaryDirectory() as tmp:
        tmpdir = Path(tmp)
        iconset = tmpdir / "prismalauncher.iconset"
        iconset.mkdir()
        icns_sizes = [
            ("icon_16x16.png", 16),
            ("icon_16x16@2x.png", 32),
            ("icon_32x32.png", 32),
            ("icon_32x32@2x.png", 64),
            ("icon_128x128.png", 128),
            ("icon_128x128@2x.png", 256),
            ("icon_256x256.png", 256),
            ("icon_256x256@2x.png", 512),
            ("icon_512x512.png", 512),
            ("icon_512x512@2x.png", 1024),
        ]
        for fname, sz in icns_sizes:
            render_svg(app_svg, iconset / fname, sz)
        subprocess.run(
            ["iconutil", "-c", "icns", str(iconset), "-o", str(prog / "prismalauncher.icns")],
            check=True,
        )

        # Windows .ico with standard resolutions
        base_ico_png = tmpdir / "ico_256.png"
        render_svg(app_svg, base_ico_png, 256)
        with Image.open(base_ico_png) as img:
            img.save(
                prog / "prismalauncher.ico",
                format="ICO",
                sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)],
            )

    # MultiMC/legacy theme icons & instance icons
    multimc = ROOT / "launcher" / "resources" / "multimc"
    (multimc / "scalable" / "launcher.svg").write_text(PRISM_APP_SVG, encoding="utf-8")
    instances_dir = multimc / "scalable" / "instances"
    (instances_dir / "prisma.svg").write_text(PRISM_APP_SVG, encoding="utf-8")
    (instances_dir / "crystal.svg").write_text(INSTANCE_CRYSTAL_SVG, encoding="utf-8")
    (instances_dir / "compass.svg").write_text(INSTANCE_COMPASS_SVG, encoding="utf-8")
    (instances_dir / "spark.svg").write_text(INSTANCE_SPARK_SVG, encoding="utf-8")

    for sz in (16, 24, 32, 48, 256):
        render_svg(app_svg, multimc / f"{sz}x{sz}" / "minecraft.png", sz)

    # Breeze & MultiMC clean monochrome/vector icons for minecraft & java
    (ROOT / "launcher" / "resources" / "breeze_dark" / "scalable" / "minecraft.svg").write_text(
        monochrome_prism_svg("#eff0f1", "#eff0f1"), encoding="utf-8"
    )
    (ROOT / "launcher" / "resources" / "breeze_light" / "scalable" / "minecraft.svg").write_text(
        monochrome_prism_svg("#232629", "#232629"), encoding="utf-8"
    )
    (ROOT / "launcher" / "resources" / "breeze_dark" / "scalable" / "java.svg").write_text(
        runtime_chip_svg("#eff0f1"), encoding="utf-8"
    )
    (ROOT / "launcher" / "resources" / "breeze_light" / "scalable" / "java.svg").write_text(
        runtime_chip_svg("#232629"), encoding="utf-8"
    )
    (multimc / "scalable" / "java.svg").write_text(runtime_chip_svg("#4d5562"), encoding="utf-8")

    # Replace unknown_server.png (Mojang Alpha hillside)
    with tempfile.TemporaryDirectory() as tmp:
        tmp_svg = Path(tmp) / "unknown_server.svg"
        tmp_svg.write_text(UNKNOWN_SERVER_SVG, encoding="utf-8")
        render_svg(tmp_svg, multimc / "128x128" / "unknown_server.png", 128)

    # Clean up old org.prismalauncher.PrismaLauncher.{svg,_256.png} if present
    for old_name in ("org.prismalauncher.PrismaLauncher.svg", "org.prismalauncher.PrismaLauncher_256.png"):
        old_file = prog / old_name
        if old_file.exists():
            old_file.unlink()

    print("Generated all Prisma Launcher clean-room branding assets.")


if __name__ == "__main__":
    main()
