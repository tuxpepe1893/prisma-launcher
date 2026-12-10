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

#include "HorizonConfig.h"

#include <QSysInfo>

#include "Application.h"
#include "FileSystem.h"

namespace Horizon {

QString platformArchiveName()
{
    const QString arch = QSysInfo::currentCpuArchitecture().toLower();
    const bool isArm64 = (arch == "arm64" || arch == "aarch64");
#if defined(Q_OS_MACOS)
    return isArm64 ? QStringLiteral("horizon-macos-arm64.zip") : QStringLiteral("horizon-macos-x64.zip");
#elif defined(Q_OS_WIN)
    return isArm64 ? QStringLiteral("horizon-windows-arm64.zip") : QStringLiteral("horizon-windows-x64.zip");
#else
    Q_UNUSED(isArm64)
    return QStringLiteral("horizon-linux-x86_64.tar.gz");
#endif
}

QString clientExecutableName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("horizon-client.exe");
#else
    return QStringLiteral("horizon-client");
#endif
}

QString prepareExecutableName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("horizon-prepare.exe");
#else
    return QStringLiteral("horizon-prepare");
#endif
}

QString defaultBuildsDir()
{
    return FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("horizon"), QStringLiteral("builds"));
}

QString defaultPreparedDir()
{
    return FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("horizon"), QStringLiteral("prepared"));
}

QString defaultMojangCacheDir()
{
    return FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("horizon"), QStringLiteral("mojang"));
}

QString defaultJavaCacheDir()
{
    return FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("horizon"), QStringLiteral("java"));
}

}  // namespace Horizon
