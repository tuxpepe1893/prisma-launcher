<p align="center">
  <img src="program_info/org.prismalauncher.PrismaLauncher.svg" alt="Prisma Launcher" width="128" height="128">
</p>

<h1 align="center">Prisma Launcher</h1>

<p align="center">
  An open-source, Horizon-native Minecraft launcher for macOS.
</p>

---

## Overview

**Prisma Launcher** is an independent open-source fork of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) (itself a fork of PolyMC and MultiMC) tailored for the **[Horizon](https://playhorizon.dev/)** (`horizon-rust/horizon`) ecosystem.

> **Upstream & Trademark Notice**
> Prisma Launcher is an independent project and is **not affiliated with, endorsed by, or supported by** Prism Launcher, PolyMC, MultiMC, Mojang AB, or Microsoft. All upstream code attributions and licenses are preserved in [`LICENSE`](LICENSE) and [`COPYING.md`](COPYING.md).

See [`HORIZON.md`](HORIZON.md) for architecture details on the Horizon launch pipeline, resource preparation, and `.hmod` management.

## Building on macOS (Apple Silicon)

### Prerequisites

```sh
brew install qtbase qtnetworkauth qtsvg qtimageformats extra-cmake-modules cmark qrencode tomlplusplus scdoc pkgconf openjdk@17 ninja
```

### Build & Test

```sh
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

### Packaging & Installing Locally

```sh
./scripts/macos_build_sign_install.sh
```

By default this performs ad-hoc code signing (`SIGN_ID="-"`). To sign with a Developer ID certificate, pass `SIGN_ID="Developer ID Application: ..."` in the environment.

## Contributing

Contributions are welcome via Pull Requests! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) and [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) before opening a PR.

## Security

Please report security vulnerabilities privately as described in [`SECURITY.md`](SECURITY.md).

## License

Prisma Launcher is licensed under the **GNU General Public License v3.0 only (`GPL-3.0-only`)**. See [`LICENSE`](LICENSE) and [`COPYING.md`](COPYING.md) for full license texts and third-party attributions.
