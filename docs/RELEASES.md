<!--
SPDX-License-Identifier: GPL-3.0-only
Prisma Launcher - Fork of Prism Launcher
Copyright (C) 2026 Prisma Launcher Contributors
-->

# Unsigned macOS & Experimental Linux / Windows Releases + Homebrew Distribution

`NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT.`

Prisma Launcher builds **unsigned (ad-hoc signed)** macOS Apple Silicon (`arm64`) releases alongside **Linux** (`arm64` / `amd64`) Debian (`.deb`), DNF (`.rpm`), Homebrew Formula (`Formula/prisma-launcher.rb`), and **Windows** (`amd64` / `arm64`, Untested) `.zip` targets via GitHub Actions.

> **Linux Support Notice (Untested):** All Linux CI artifacts (`.deb`, `.rpm`, and the Linux Homebrew formula) are currently **untested as of now** and have not yet been verified on physical Linux desktop installations.

## Packaging Model

- **macOS Unsigned / Ad-hoc Build**: No Apple Developer ID certificate, Apple keychain import, or Apple notarization credentials are used anywhere in CI or local packaging scripts.
  - [`scripts/macos_package.sh`](../scripts/macos_package.sh) builds in `Release` mode, bundles `LICENSE`, `COPYING.md`, and [`LICENSES/`](../LICENSES/) inside `Prisma Launcher.app/Contents/Resources/licenses`, bundles Qt plugins (`Contents/PlugIns`) and Homebrew shared libraries/frameworks (`Contents/Frameworks`) recursively via `otool -L` + `install_name_tool`, and applies an inside-out ad-hoc signature (`codesign --sign - --timestamp=none`) with [`program_info/AdhocSignedApp.entitlements`](../program_info/AdhocSignedApp.entitlements).
  - Outputs `dist/PrismaLauncher-<version>-macos-arm64.zip` and `dist/PrismaLauncher-<version>-macos-arm64.zip.sha256`.
- **Linux Debian `.deb` (`amd64` & `arm64`, Untested)**: [`scripts/linux_package_deb.sh`](../scripts/linux_package_deb.sh) builds in `Release` mode installed under `/usr`, computes shared library dependencies via `dpkg-shlibdeps`, bundles `LICENSE`, `COPYING.md`, and [`LICENSES/`](../LICENSES/) under `/usr/share/doc/prisma-launcher`, and produces `dist/PrismaLauncher-<version>-debian-<arch>.deb` + `.sha256`.
- **Linux Fedora/DNF `.rpm` (`x86_64` & `aarch64`, Untested)**: [`scripts/linux_package_rpm.sh`](../scripts/linux_package_rpm.sh) builds in `Release` mode installed under `/usr`, bundles `LICENSE`, `COPYING.md`, and [`LICENSES/`](../LICENSES/) under `/usr/share/licenses/prisma-launcher`, builds a binary RPM via `rpmbuild`, and produces `dist/PrismaLauncher-<version>-dnf-<arch>.rpm` + `.sha256`.
- **Windows `.zip` (`amd64` & `arm64`, Untested)**: [`scripts/windows_package.ps1`](../scripts/windows_package.ps1) installs the MSVC `Release` build, runs `windeployqt`, bundles `LICENSE`, `COPYING.md`, and [`LICENSES/`](../LICENSES/) under `licenses\`, and produces `dist/PrismaLauncher-<version>-windows-<arch>.zip` + `.sha256`.

## Opening Unsigned Builds on macOS

Because macOS builds are not signed with an Apple Developer ID certificate or notarized by Apple, macOS Gatekeeper blocks the first launch:

1. Try to open **Prisma Launcher** from `/Applications` (or run `open -a "Prisma Launcher"`), then click **Done** / **OK** on the warning dialog.
2. Open **System Settings -> Privacy & Security**.
3. Scroll down to the **Security** section and click **Open Anyway** next to `"Prisma Launcher.app" was blocked from use because it is not from an identified developer`.
4. Confirm **Open** and authenticate if prompted.

## Release & Homebrew Tap Workflow

1. Pushing a semantic tag `vX.Y.Z` (or dispatching `.github/workflows/release.yml` manually) runs:
   - Legal, EULA, YAML, bash, Cask, and Formula validation (`scripts/legal_audit.py`, `scripts/validate_cask.py`, `scripts/validate_formula.py`).
   - Full macOS (`ctest`) and 4-target Linux (`debian`/`dnf` x `amd64`/`arm64`, `QT_QPA_PLATFORM=offscreen ctest`) unit test suites.
   - Packaging via `./scripts/macos_package.sh`, `./scripts/linux_package_deb.sh`, and `./scripts/linux_package_rpm.sh`.
   - GitHub Release publication with `.zip`, `.deb`, `.rpm`, and `.sha256` assets.
   - Automated update of [`Casks/prisma-launcher.rb`](../Casks/prisma-launcher.rb) and [`Formula/prisma-launcher.rb`](../Formula/prisma-launcher.rb) (PR `chore/tap-v<version>` + `proposed-tap` workflow artifact).
2. Users install or upgrade via Homebrew:

```bash
brew tap tuxpepe1893/prisma-launcher https://github.com/tuxpepe1893/prisma-launcher
brew trust tuxpepe1893/prisma-launcher # Required on Homebrew 7+ for third-party formulae

# macOS (Cask — always pass --cask so Homebrew does not select the Linux formula)
brew install --cask tuxpepe1893/prisma-launcher/prisma-launcher
brew upgrade --cask tuxpepe1893/prisma-launcher/prisma-launcher

# Linux (Formula - Untested; add --HEAD before first tagged release)
brew install tuxpepe1893/prisma-launcher/prisma-launcher
brew upgrade prisma-launcher
```

## Local macOS Build & Install

```bash
./scripts/macos_build_install.sh
```
