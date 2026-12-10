<p align="center">
  <img src="program_info/io.github.tuxpepe1893.PrismaLauncher.svg" alt="Prisma Launcher" width="128" height="128">
</p>

<h1 align="center">Prisma Launcher</h1>

<p align="center">
  An independent, open-source launcher for the Horizon ecosystem on macOS.
</p>

---

> **Disclaimer:** **NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT.**

## Overview

**Prisma Launcher** is an independent open-source fork of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) (itself derived from PolyMC and MultiMC) built specifically for the **[Horizon](https://playhorizon.dev/)** (`horizon-rust/horizon`) ecosystem.

- **Ownership Requirement (Mojang EULA Compliance):** Prisma Launcher does not include copyrighted Minecraft assets or binaries, and Demo Mode is disabled. Preparing and launching instances requires authenticating with a Microsoft account that owns **Minecraft: Java Edition** (offline single-player also requires at least one verified owning Microsoft account in Prisma Launcher).
- **Upstream & Trademark Notice:** Prisma Launcher is an independent project and is **not affiliated with, endorsed by, or supported by** Mojang Synergies AB, Microsoft Corporation, Prism Launcher, PolyMC, or MultiMC. All upstream copyrights and third-party notices are preserved in [`LICENSE`](LICENSE), [`COPYING.md`](COPYING.md), and [`LICENSES/`](LICENSES/).

See [`HORIZON.md`](HORIZON.md) for architecture details on the Horizon launch pipeline, authenticated resource preparation, and `.hmod` management.

## Install / Update via Homebrew (macOS Apple Silicon)

macOS releases are signed via GitHub Actions using `Developer ID Application: FINDEAT LTD (48R46AVQST)` (see [`docs/RELEASE_SIGNING.md`](docs/RELEASE_SIGNING.md)) and distributed directly through this repository's built-in Homebrew tap ([`Casks/prisma-launcher.rb`](Casks/prisma-launcher.rb)):

```sh
brew tap tuxpepe1893/prisma-launcher https://github.com/tuxpepe1893/prisma-launcher
brew trust tuxpepe1893/prisma-launcher
brew install --cask tuxpepe1893/prisma-launcher/prisma-launcher
```

To upgrade to the latest release:

```sh
brew upgrade --cask prisma-launcher
```

## Building on macOS (Apple Silicon)

### Prerequisites

```sh
brew install qtbase qtnetworkauth qtsvg qtimageformats extra-cmake-modules cmark qrencode tomlplusplus libarchive scdoc pkgconf openjdk@17 ninja
```

### Build & Test

```sh
export JAVA_HOME=/opt/homebrew/opt/openjdk@17
export PKG_CONFIG_PATH="/opt/homebrew/opt/libarchive/lib/pkgconfig:/opt/homebrew/lib/pkgconfig:$PKG_CONFIG_PATH"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtnetworkauth;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/qtimageformats;/opt/homebrew/opt/libarchive;/opt/homebrew/opt/extra-cmake-modules;/opt/homebrew"

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DBUILD_TESTING=ON \
  -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF \
  -DJava_JAVA_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/java \
  -DJava_JAVAC_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/javac \
  -DJava_JAR_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/jar

cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Packaging, Signing & Installing Locally

Build, bundle dependencies and license files, sign, and produce `dist/PrismaLauncher-<version>-macos-arm64.zip` + `.sha256`:

```sh
# FINDEAT Developer ID Release archive:
REQUIRE_FINDEAT_SIGN=1 SIGN_ID="Developer ID Application: FINDEAT LTD (48R46AVQST)" ./scripts/macos_package_sign.sh

# Or build, sign, and install into /Applications/Prisma Launcher.app:
./scripts/macos_build_sign_install.sh
```

See [`docs/RELEASE_SIGNING.md`](docs/RELEASE_SIGNING.md) for CI certificate secret configuration and optional notarization details.

## Contributing

Contributions are welcome via Pull Requests! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md), [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md), and [`AGENTS.md`](AGENTS.md) before opening a PR.

## Security

Please report security vulnerabilities privately as described in [`SECURITY.md`](SECURITY.md).

## License

Prisma Launcher is licensed under the **GNU General Public License v3.0 only (`GPL-3.0-only`)**. See [`LICENSE`](LICENSE), [`COPYING.md`](COPYING.md), and [`LICENSES/`](LICENSES/) for full license texts and third-party attributions.
