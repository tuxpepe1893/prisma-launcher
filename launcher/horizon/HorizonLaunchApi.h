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

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <optional>

#include "minecraft/auth/AuthSession.h"

namespace Horizon {

struct ClientApiInfo {
    QString launchApi;
    QString horizonVersion;
    QString minecraftVersion;
    QString crashReportLine = QStringLiteral("Horizon: crash report saved to ");
    QList<int> exitCodes;
    QSet<QString> options;
    QStringList contentModApi;
    QStringList contentShaderApi;
    int contentShaderSchema = 0;

    bool hasOption(const QString& optionName) const { return options.contains(optionName); }
    bool isValid() const { return !launchApi.isEmpty() && !options.isEmpty(); }
};

struct PrepareApiInfo {
    QString launchApi;
    QString horizonVersion;
    QString minecraftVersion;
    int javaMajor = 25;
    QString schema;
    QString outputVersion;
    QSet<QString> options;
    QList<int> exitCodes;

    bool hasOption(const QString& optionName) const { return options.contains(optionName); }
    bool isValid() const { return !launchApi.isEmpty() && !options.isEmpty(); }
};

struct ResearchLock {
    QString minecraftVersion;
    QString manifestSha1;
    QStringList acceptedManifestSha1;
    QString clientSha1;
    QString serverSha1;
    int javaMajor = 25;

    bool isValid() const { return !minecraftVersion.isEmpty() && !manifestSha1.isEmpty() && !clientSha1.isEmpty(); }
    bool acceptsManifestSha1(const QString& sha1) const
    {
        const QString lower = sha1.toLower();
        return lower == manifestSha1.toLower() || acceptedManifestSha1.contains(lower, Qt::CaseInsensitive);
    }
};

struct ProgressEvent {
    std::optional<QString> message;
    std::optional<double> fraction;
    std::optional<QString> error;
};

struct LaunchParams {
    QString resourcesDir;
    QString gameDir;
    QString homeDir;
    int width = 0;
    int height = 0;
    bool fullscreen = false;
    bool useSessionStdin = false;
    bool developerSinglePlayer = false;
    QString quickPlaySingleplayer;
    QString quickPlayMultiplayer;
};

struct PrepareParams {
    bool checkOnly = false;
    bool prepare = false;
    bool complete = false;
    bool progressJson = false;
    QString outputDir;
    QString versionJson;
    QString clientJar;
    QString serverJar;
    QString librariesDir;
    QString assetsDir;
    QString javaHome;
};

std::optional<ClientApiInfo> parseClientLaunchApi(const QByteArray& json, QString* errorOut = nullptr);
std::optional<PrepareApiInfo> parsePrepareLaunchApi(const QByteArray& json, QString* errorOut = nullptr);
std::optional<ResearchLock> parseResearchLock(const QByteArray& json, QString* errorOut = nullptr);

QHash<QString, QString> parseSha256Sums(const QByteArray& text);
std::optional<ProgressEvent> parseProgressJsonLine(const QByteArray& line);

struct SessionAuthorizationResult {
    bool allowed = false;
    bool useOnlineSessionStdin = false;
    bool useOfflineSinglePlayer = false;
    QString errorMessage;
};

SessionAuthorizationResult authorizeLaunchSession(const AuthSessionPtr& session, bool hasVerifiedOwnerAccount, const ClientApiInfo& api);

QByteArray buildSessionJson(const AuthSessionPtr& session);
QStringList buildClientArguments(const ClientApiInfo& api, const LaunchParams& params);
QStringList buildPrepareArguments(const PrepareApiInfo& api, const PrepareParams& params);

QString extractCrashReportPath(const QStringList& stderrLines,
                               const QString& prefix = QStringLiteral("Horizon: crash report saved to "));
QString describeExitCode(int exitCode, const QString& crashReportPath = QString());

std::optional<ClientApiInfo> probeClientLaunchApi(const QString& clientExe, QString* errorOut = nullptr, int timeoutMs = 15000);
std::optional<PrepareApiInfo> probePrepareLaunchApi(const QString& prepareExe, QString* errorOut = nullptr, int timeoutMs = 15000);

}  // namespace Horizon
