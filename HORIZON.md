# Prisma Launcher — Horizon Edition

This open-source fork of **Prism Launcher** replaces the default Java Minecraft launch pipeline with **[Horizon](https://playhorizon.dev/)** (`horizon-rust/horizon`), an open-source rewrite of **Minecraft: Java Edition 26.3** in Rust.

## How It Works

When launching an instance (with **Horizon** enabled by default):

1. **Build Management (`EnsureHorizonBuild`)**:
   - Downloads the platform-native Horizon release (`horizon-macos-arm64.zip`, `horizon-macos-x64.zip`, `horizon-linux-x86_64.tar.gz`, `horizon-windows-x64.zip`, or `horizon-windows-arm64.zip`) from `horizon-rust/horizon` (default tag: `nightly`).
   - Verifies the archive against `SHA256SUMS` before extracting, clears macOS quarantine (`com.apple.quarantine`), and falls back to the cached build when offline.
2. **Resource Preparation (`HorizonPrepareStep`)**:
   - Queries `horizon-prepare --launch-api` and `horizon-client --launch-api` (Launch API `0.1.x`) and reads `research-lock.json`.
   - Runs `horizon-prepare --check --output <preparedDir>`.
   - If resources are missing or outdated, locates or downloads (only for an authenticated Microsoft account that owns Minecraft: Java Edition) the pinned 26.3 version JSON, client jar, server jar, libraries, and assets, locates or downloads a Java 25 runtime, and runs `horizon-prepare --prepare --complete --progress json`.
3. **Native Launch (`HorizonLaunchStep`)**:
   - Launches `horizon-client` directly without a JVM, passing `--resources`, `--game-dir`, `--home`, window size/fullscreen, QuickPlay targets, and either `--session-stdin` (JSON piped to stdin and closed, never on the command line) for online MSA accounts or `--developer-single-player` for offline single-player.
   - Isolates `saves/`, `horizon-mods/`, `shaderpacks/`, `logs/`, and `crash-reports/` per instance, and parses `Horizon: crash report saved to <path>` on non-zero exit codes.

## Configuration & Horizon-Only Ecosystem

This fork removes Java Minecraft launching, Java mod loaders (Forge/NeoForge/Fabric/Quilt/LiteLoader), Java mod folders, and Java modpack platforms (Modrinth/CurseForge/FTB/ATLauncher/Technic), relying exclusively on the **[Horizon](https://playhorizon.dev/)** ecosystem:

- **Global Settings → Horizon**: Configure Horizon release tag (`nightly`), auto-update, or custom build / prepared resources folders.
- **Instance → Horizon Mods**: Manage `.hmod` mods in `horizon-mods/` and `horizon-mods.txt`, with direct access to `https://playhorizon.dev/mods`.
- **Instance → Horizon**: Override release tag, auto-update, or custom paths per instance.
- **macOS Packaging & Signing**: Run `./scripts/macos_build_sign_install.sh` to build Release, bundle Qt/Homebrew dependencies, sign (ad-hoc by default, or pass `SIGN_ID="..."` for Developer ID signing), verify, and install to `/Applications/Prisma Launcher.app`.

## Building on macOS (Apple Silicon)

```sh
brew install qtbase qtnetworkauth qtsvg qtimageformats extra-cmake-modules cmark qrencode tomlplusplus scdoc pkgconf openjdk@17
export JAVA_HOME=/opt/homebrew/opt/openjdk@17
export PKG_CONFIG_PATH="/opt/homebrew/opt/libarchive/lib/pkgconfig:/opt/homebrew/lib/pkgconfig:$PKG_CONFIG_PATH"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtnetworkauth;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/qtimageformats;/opt/homebrew/opt/libarchive;/opt/homebrew/opt/extra-cmake-modules;/opt/homebrew"

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=ON \
  -DJava_JAVA_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/java \
  -DJava_JAVAC_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/javac \
  -DJava_JAR_EXECUTABLE=/opt/homebrew/opt/openjdk@17/bin/jar

cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
