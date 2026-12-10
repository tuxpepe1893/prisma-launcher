# Prisma Launcher — Horizon Edition

> **Disclaimer:** **NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT.**

This open-source fork of **Prism Launcher** integrates **[Horizon](https://playhorizon.dev/)** (`horizon-rust/horizon`), an open-source client/server ecosystem built around Minecraft: Java Edition 26.3.

## How It Works

When launching an instance (with **Horizon** enabled by default):

1. **Account & Ownership Enforcement**:
   - Demo Mode is disabled. Launching Horizon requires a Microsoft account signed into Prisma Launcher that owns **Minecraft: Java Edition**.
   - Offline single-player (`--developer-single-player`) is only permitted when at least one verified owning Microsoft account exists in Prisma Launcher and Horizon resources are already prepared locally.
   - Downloading Mojang version manifests, jars, libraries, or assets strictly requires an active online Microsoft owning-account session.
2. **Build Management (`EnsureHorizonBuild`)**:
   - Downloads the platform-native Horizon release (`horizon-macos-arm64.zip`, `horizon-macos-x64.zip`, `horizon-linux-x86_64.tar.gz`, `horizon-windows-x64.zip`, or `horizon-windows-arm64.zip`) from `horizon-rust/horizon` (default tag: `nightly`).
   - Verifies the archive against `SHA256SUMS` before extracting, clears macOS quarantine (`com.apple.quarantine`), and falls back to the cached build when offline.
3. **Resource Preparation (`HorizonPrepareStep`)**:
   - Enforces the Microsoft ownership check before running `horizon-prepare --check --output <preparedDir>`.
   - Queries `horizon-prepare --launch-api` and `horizon-client --launch-api` (Launch API `0.1.x`) and reads `research-lock.json`.
   - If resources are missing or outdated, requires an authenticated online Microsoft owning account to locate/download the pinned 26.3 version JSON, client/server jars, libraries, assets, and Java 25 runtime, then runs `horizon-prepare --prepare --complete --progress json`.
4. **Native Launch (`HorizonLaunchStep`)**:
   - Validates `Horizon::authorizeLaunchSession(...)` before spawning `horizon-client`.
   - Passes `--resources`, `--game-dir`, `--home`, window size/fullscreen, QuickPlay targets, and either `--session-stdin` (JSON piped securely via stdin, never via CLI arguments) for online MSA accounts or `--developer-single-player` for authorized offline single-player.
   - Isolates `saves/`, `horizon-mods/`, `shaderpacks/`, `logs/`, and `crash-reports/` per instance, and parses `Horizon: crash report saved to <path>` on non-zero exit codes.

## Configuration & Horizon-Only Ecosystem

This fork removes legacy Java Minecraft launching, Java mod loaders (Forge/NeoForge/Fabric/Quilt/LiteLoader), legacy metadata server dependencies, and legacy modpack platform downloads/exports, relying on the **[Horizon](https://playhorizon.dev/)** ecosystem:

- **Global Settings → Horizon**: Configure Horizon release tag (`nightly`), auto-update, or custom build / prepared resources folders.
- **Global Settings → APIs → Microsoft Authentication**: Configure an Azure / Microsoft OAuth Client ID (`MSAClientIDOverride`), applied immediately when saved.
- **Instance → Horizon Mods**: Manage `.hmod` mods in `horizon-mods/` and `horizon-mods.txt`, with direct access to `https://playhorizon.dev/mods`.
- **Instance → Horizon**: Override release tag, auto-update, or custom paths per instance.
- **macOS & Linux Packaging + Unsigned/Untested Releases**: Run `./scripts/macos_package.sh` (or `./scripts/macos_build_install.sh`) on macOS to build Release, bundle dependencies and [`LICENSES/`](LICENSES/), apply ad-hoc signing (`codesign --sign -`), and archive `dist/PrismaLauncher-<version>-macos-arm64.zip`. Linux Debian (`.deb`) and DNF (`.rpm`) packages (`arm64` / `amd64`, currently untested) are built via `./scripts/linux_package_deb.sh` and `./scripts/linux_package_rpm.sh`, alongside [`Formula/prisma-launcher.rb`](Formula/prisma-launcher.rb) for Homebrew on Linux. See [`docs/RELEASES.md`](docs/RELEASES.md) for CI release workflows, Homebrew tap distribution, and macOS Privacy & Security approval instructions.

## Building on macOS (Apple Silicon)

```sh
brew install qtbase qtnetworkauth qtsvg qtimageformats extra-cmake-modules cmark qrencode tomlplusplus libarchive scdoc pkgconf openjdk@17 ninja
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
