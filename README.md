<div align="center">

<img src="program_info/io.github.tuxpepe1893.PrismaLauncher.svg" width="120" height="120" alt="Prisma Launcher Logo" />

# Prisma Launcher

**open-source launcher for the Horizon ecosystem.**

[![Build Status](https://img.shields.io/github/actions/workflow/status/tuxpepe1893/prisma-launcher/ci.yml?branch=main&style=for-the-badge&logo=githubactions&logoColor=white&label=Build%20%26%20Tests)](https://github.com/tuxpepe1893/prisma-launcher/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/tuxpepe1893/prisma-launcher?include_prereleases&style=for-the-badge&logo=github&color=6e5494&label=Release)](https://github.com/tuxpepe1893/prisma-launcher/releases)
[![License](https://img.shields.io/badge/License-GPL--3.0--only-brightgreen?style=for-the-badge)](LICENSE)

[![GitHub Stars](https://img.shields.io/github/stars/tuxpepe1893/prisma-launcher?style=for-the-badge&logo=github&color=f5c542)](https://github.com/tuxpepe1893/prisma-launcher/stargazers)
[![GitHub Forks](https://img.shields.io/github/forks/tuxpepe1893/prisma-launcher?style=for-the-badge&logo=git&color=f05032)](https://github.com/tuxpepe1893/prisma-launcher/forks)
[![Open Issues](https://img.shields.io/github/issues/tuxpepe1893/prisma-launcher?style=for-the-badge&color=2f81f7)](https://github.com/tuxpepe1893/prisma-launcher/issues)
[![macOS Platform](https://img.shields.io/badge/macOS-Apple%20Silicon%20(13%2B)-000000?style=for-the-badge&logo=apple&logoColor=white)](#-install-via-homebrew)
[![Linux Platform](https://img.shields.io/badge/Linux-Debian%20%26%20DNF%20%E2%80%A2%20arm64%20%2F%20amd64%20(Untested)-e95420?style=for-the-badge&logo=linux&logoColor=white)](#-native-linux-packages-debian--dnf--untested)
[![Windows Platform](https://img.shields.io/badge/Windows-amd64%20%26%20arm64%20(Untested)-0078D6?style=for-the-badge&logo=windows&logoColor=white)](#-windows-builds-amd64--arm64--untested)

[Highlights](#-highlights) •
[Install via Homebrew](#-install-via-homebrew) •
[Linux Packages (Untested)](#-native-linux-packages-debian--dnf--untested) •
[Unsigned macOS Security Guide](#-opening-unsigned-builds-on-macos) •
[Build from Source](#-build-from-source) •
[Compliance](#-compliance--licenses)

</div>

> [!IMPORTANT]
> **NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT.**

> [!WARNING]
> **Linux Support Status (Untested):** Linux CI builds and packages for **Debian** (`.deb` on `amd64` / `arm64`), **DNF / Fedora** (`.rpm` on `x86_64` / `aarch64`), and **Homebrew on Linux** (`Formula/prisma-launcher.rb`) are currently **untested** as of now. Please report any Linux runtime, packaging, or dependency issues via [GitHub Issues](https://github.com/tuxpepe1893/prisma-launcher/issues).

Prisma Launcher is a clean, GPL-3.0-only fork of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) tailored for macOS Apple Silicon (`arm64`) and Linux (`arm64` / `amd64`) within the Horizon ecosystem, built without proprietary artwork, offline/demo bypasses, or third-party launcher metadata endpoints.

---

## ✨ Highlights

| Area | Details |
| :--- | :--- |
| **Horizon Integration** | Delegates launch preparation and execution through the Horizon launch API (`HorizonPrepareStep`, `HorizonLaunchStep`, `HorizonLaunchApi`). |
| **Mojang EULA Compliance** | Requires an authenticated Microsoft account verified to own Minecraft Java Edition (`Owning`); offline Demo/bypass launches are disabled. |
| **Microsoft OAuth Client ID** | No upstream/third-party MSA Client ID is bundled (`Launcher_MSA_CLIENT_ID=""` by default). Supply `-DLauncher_MSA_CLIENT_ID=<uuid>` at CMake configure time (or `LAUNCHER_MSA_CLIENT_ID` secret in Release CI), or enter your Azure AD Application Client ID when prompted on login / in **Settings → APIs**. |
| **macOS Apple Silicon (`arm64`)** | Native Qt 6 + C++ bundle distributed unsigned (ad-hoc signed) via Homebrew Cask and release `.zip` archives with self-contained frameworks and bundled licenses. |
| **Linux (`arm64` / `amd64`, Untested)** | Automated Debian (`.deb`), Fedora/DNF (`.rpm`), and Homebrew Linux Formula builds compiled and unit-tested (`QT_QPA_PLATFORM=offscreen`) in CI. **Untested on real Linux desktops as of now.** |
| **Windows (`amd64` / `arm64`, Untested)** | Automated MSVC + vcpkg (`x64-windows` / `arm64-windows`) `.zip` builds compiled and unit-tested (`QT_QPA_PLATFORM=offscreen`) in CI via [`scripts/windows_package.ps1`](scripts/windows_package.ps1). **Untested on real Windows machines as of now.** |
| **Automated Quality & Audits** | Every commit and release validates unit tests (`ctest`), Homebrew Cask & Formula syntax, and automated legal/EULA checks ([`scripts/legal_audit.py`](scripts/legal_audit.py)). |

---

## 🍺 Install via Homebrew

This repository serves as a unified Homebrew tap for both **macOS** ([`Casks/prisma-launcher.rb`](Casks/prisma-launcher.rb)) and **Linux** ([`Formula/prisma-launcher.rb`](Formula/prisma-launcher.rb)).

```bash
# Add this repository as a Homebrew tap (explicit URL is required because the tap lives in this repo)
brew tap tuxpepe1893/prisma-launcher https://github.com/tuxpepe1893/prisma-launcher

# On Homebrew 7+, trust the third-party tap if prompted
brew trust tuxpepe1893/prisma-launcher
```

### macOS (Apple Silicon `arm64`)

> [!NOTE]
> Always include `--cask` on macOS. Because this tap also provides a Linux-only formula with the same name (`Formula/prisma-launcher.rb`), omitting `--cask` causes Homebrew to attempt loading the Linux formula instead.

```bash
# Install Prisma Launcher (unsigned / ad-hoc signed cask)
brew install --cask tuxpepe1893/prisma-launcher/prisma-launcher

# Upgrade to the latest release
brew upgrade --cask tuxpepe1893/prisma-launcher/prisma-launcher

# Uninstall (add --zap to remove preferences & caches)
brew uninstall --cask prisma-launcher
```

### Linux (`arm64` / `amd64` — Untested)

> [!CAUTION]
> Installing and running via Homebrew on Linux (`arm64` / `amd64`) is **untested as of now**. Once a tagged release is published, `brew install prisma-launcher` builds from the tagged tarball; before the first release tag, use `--HEAD`.

```bash
# Install stable release build on Linux (once a vX.Y.Z release is published)
brew install prisma-launcher

# Or build latest main branch directly
brew install --HEAD prisma-launcher

# Upgrade
brew upgrade prisma-launcher
```

> [!NOTE]
> Automated release archives and Homebrew tap updates (`.zip`, `.deb`, `.rpm`, `Casks/prisma-launcher.rb`, and `Formula/prisma-launcher.rb`) are generated by [`.github/workflows/release.yml`](.github/workflows/release.yml).

---

## 🐧 Native Linux Packages (Debian & DNF — Untested)

> [!WARNING]
> **Untested Builds:** Debian (`.deb`) and Fedora/DNF (`.rpm`) packages for `amd64` / `x86_64` and `arm64` / `aarch64` are built in GitHub CI, but **are untested on target Linux systems as of now**.

### Debian / Ubuntu (`.deb` — `amd64` & `arm64`)

Download `PrismaLauncher-<version>-debian-<arch>.deb` from [GitHub Releases](https://github.com/tuxpepe1893/prisma-launcher/releases) (or CI workflow artifacts), then install with `apt`:

```bash
# amd64 (x86_64) or arm64 (aarch64)
sudo apt update
sudo apt install ./PrismaLauncher-<version>-debian-<arch>.deb
```

### Fedora / RHEL-family (`.rpm` — `x86_64` & `aarch64`)

Download `PrismaLauncher-<version>-dnf-<arch>.rpm` from [GitHub Releases](https://github.com/tuxpepe1893/prisma-launcher/releases) (or CI workflow artifacts), then install with `dnf`:

```bash
# x86_64 or aarch64
sudo dnf install ./PrismaLauncher-<version>-dnf-<arch>.rpm
```

---

## 🪟 Windows Builds (`amd64` & `arm64` — Untested)

> [!WARNING]
> **Untested Builds:** Windows `.zip` archives (`PrismaLauncher-<version>-windows-amd64.zip` and `PrismaLauncher-<version>-windows-arm64.zip`) are built and unit-tested in GitHub CI, but **are untested on physical Windows machines as of now**.

Download the archive for your architecture from [GitHub Releases](https://github.com/tuxpepe1893/prisma-launcher/releases) (or CI workflow artifacts), extract it, and run `prismalauncher.exe`.

---

## 🔐 Opening Unsigned Builds on macOS

> [!WARNING]
> macOS builds are **unsigned (ad-hoc signed only)** — there is no Apple Developer ID certificate or Apple notarization. macOS Gatekeeper will block the app on first launch until you manually allow it in **Privacy & Security**.

1. Install **Prisma Launcher** via Homebrew or copy `Prisma Launcher.app` into `/Applications`.
2. Attempt to open **Prisma Launcher** once (e.g., double-click in `/Applications` or run `open -a "Prisma Launcher"`), then click **Done** or **OK** on the security prompt.
3. Open **System Settings → Privacy & Security**.
4. Scroll to the **Security** section and click **Open Anyway** next to *"Prisma Launcher.app" was blocked to protect your Mac*.
5. Confirm **Open** and authenticate with Touch ID or your macOS password.

See [`docs/RELEASES.md`](docs/RELEASES.md) for full release packaging and verification details.

---

## 🛠 Build from Source

<details>
<summary><strong>macOS Apple Silicon (13+) — Homebrew dependencies, package & test commands</strong></summary>

### 1. Install build dependencies

```bash
brew install \
  qtbase qtnetworkauth qtsvg qtimageformats \
  extra-cmake-modules cmark qrencode tomlplusplus \
  libarchive scdoc pkgconf ninja openjdk@17
```

### 2. Build, bundle, ad-hoc sign, and install locally

```bash
./scripts/macos_build_install.sh
```

Or produce just the standalone release archive (`dist/PrismaLauncher-<version>-macos-arm64.zip` + `.sha256`):

```bash
./scripts/macos_package.sh
```

### 3. Run unit tests & legal/tap checks

```bash
export JAVA_HOME="/opt/homebrew/opt/openjdk@17"
export PKG_CONFIG_PATH="/opt/homebrew/opt/libarchive/lib/pkgconfig:/opt/homebrew/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtnetworkauth;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/qtimageformats;/opt/homebrew/opt/libarchive;/opt/homebrew/opt/extra-cmake-modules;/opt/homebrew"

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DBUILD_TESTING=ON \
  -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF \
  -DJava_JAVA_EXECUTABLE="$JAVA_HOME/bin/java" \
  -DJava_JAVAC_EXECUTABLE="$JAVA_HOME/bin/javac" \
  -DJava_JAR_EXECUTABLE="$JAVA_HOME/bin/jar"

cmake --build build --parallel
ctest --test-dir build --output-on-failure

python3 scripts/legal_audit.py
ruby -c Casks/prisma-launcher.rb Formula/prisma-launcher.rb
```

</details>

<details>
<summary><strong>Linux (Debian Trixie & Fedora / DNF, arm64 / amd64 — Untested)</strong></summary>

### Debian (`amd64` / `arm64`)

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake cmark dpkg-dev extra-cmake-modules fakeroot \
  libcmark-dev libarchive-dev libgl-dev libqrencode-dev libtomlplusplus-dev \
  ninja-build openjdk-21-jdk pkg-config python3 \
  qt6-base-dev qt6-base-dev-tools qt6-image-formats-plugins \
  qt6-l10n-tools qt6-networkauth-dev qt6-svg-dev scdoc zlib1g-dev

./scripts/linux_package_deb.sh
```

### Fedora / DNF (`x86_64` / `aarch64`)

```bash
sudo dnf install -y \
  cmake cmark-devel extra-cmake-modules gcc-c++ java-21-openjdk-devel \
  libarchive-devel ninja-build pkgconf-pkg-config python3 qrencode-devel \
  qt6-qtbase-devel qt6-qtimageformats qt6-qtnetworkauth-devel qt6-qtsvg-devel \
  rpm-build scdoc tomlplusplus-devel zlib-devel

./scripts/linux_package_rpm.sh
```

</details>

---

## 📜 Compliance & Licenses

- **License**: Distributed under [`GPL-3.0-only`](LICENSE). Full third-party license notices and texts are preserved in [`COPYING.md`](COPYING.md) and [`LICENSES/`](LICENSES/).
- **Attribution**: Fork of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher), itself derived from [PolyMC](https://github.com/PolyMC/PolyMC) and [MultiMC](https://github.com/MultiMC/Launcher).
- **Architecture & Legal Notes**: See [`HORIZON.md`](HORIZON.md) for Horizon-specific architectural decisions, clean-room asset policy, and Mojang EULA compliance safeguards.
