// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prisma Launcher - Fork of Prism Launcher
 *  Copyright (C) 2026 Prisma Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <QString>

namespace Horizon {

inline constexpr auto GITHUB_REPO = "horizon-rust/horizon";
inline constexpr auto RELEASES_API_URL = "https://api.github.com/repos/horizon-rust/horizon/releases";
inline constexpr auto DEFAULT_RELEASE_TAG = "nightly";
inline constexpr auto DEFAULT_MC_VERSION = "26.3";
inline constexpr auto HOMEPAGE_URL = "https://playhorizon.dev/";

inline constexpr auto SETTING_ENABLED = "HorizonEnabled";
inline constexpr auto SETTING_RELEASE_TAG = "HorizonReleaseTag";
inline constexpr auto SETTING_CUSTOM_BUILD_PATH = "HorizonCustomBuildPath";
inline constexpr auto SETTING_CUSTOM_RESOURCES_PATH = "HorizonCustomResourcesPath";
inline constexpr auto SETTING_AUTO_UPDATE = "HorizonAutoUpdate";
inline constexpr auto SETTING_OVERRIDE_INSTANCE = "OverrideHorizon";

/// Returns the GitHub release asset archive name for the current OS and CPU architecture.
QString platformArchiveName();

/// Returns the Horizon client executable filename for the current OS.
QString clientExecutableName();

/// Returns the Horizon resource preparer executable filename for the current OS.
QString prepareExecutableName();

/// Returns the default directory where downloaded Horizon builds are stored.
QString defaultBuildsDir();

/// Returns the default directory where prepared Horizon resources are stored.
QString defaultPreparedDir();

/// Returns the default directory where cached Mojang 26.3 files (JSON, server jar, etc.) are stored.
QString defaultMojangCacheDir();

/// Returns the default directory where Horizon-managed Java 25 runtimes are stored.
QString defaultJavaCacheDir();

}  // namespace Horizon
