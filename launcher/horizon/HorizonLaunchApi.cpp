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

#include "HorizonLaunchApi.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>

#include "LaunchMode.h"

namespace Horizon {

namespace {

QSet<QString> parseOptionsArray(const QJsonArray& arr)
{
    QSet<QString> result;
    for (const auto& item : arr) {
        if (item.isObject()) {
            const QString name = item.toObject().value(QStringLiteral("name")).toString();
            if (!name.isEmpty()) {
                result.insert(name);
            }
        } else if (item.isString()) {
            const QString name = item.toString();
            if (!name.isEmpty()) {
                result.insert(name);
            }
        }
    }
    return result;
}

QList<int> parseIntArray(const QJsonArray& arr)
{
    QList<int> result;
    for (const auto& item : arr) {
        if (item.isDouble()) {
            result.append(item.toInt());
        }
    }
    return result;
}

QStringList parseStringArray(const QJsonArray& arr)
{
    QStringList result;
    for (const auto& item : arr) {
        if (item.isString()) {
            result.append(item.toString());
        }
    }
    return result;
}

QByteArray runLaunchApiProbe(const QString& executablePath, QString* errorOut, int timeoutMs)
{
    if (executablePath.isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Horizon executable path is empty.");
        }
        return {};
    }

    QProcess proc;
    proc.setProgram(executablePath);
    proc.setArguments({ QStringLiteral("--launch-api") });
    proc.start();
    if (!proc.waitForStarted(timeoutMs)) {
        if (errorOut) {
            *errorOut = QStringLiteral("Failed to start %1: %2").arg(executablePath, proc.errorString());
        }
        return {};
    }
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(2000);
        if (errorOut) {
            *errorOut = QStringLiteral("Timed out waiting for %1 --launch-api").arg(executablePath);
        }
        return {};
    }
    if (proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0) {
        const QString stderrText = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        if (errorOut) {
            *errorOut = QStringLiteral("%1 --launch-api exited with code %2%3")
                            .arg(executablePath)
                            .arg(proc.exitCode())
                            .arg(stderrText.isEmpty() ? QString() : QStringLiteral(": ") + stderrText);
        }
        return {};
    }
    return proc.readAllStandardOutput();
}

}  // namespace

std::optional<ClientApiInfo> parseClientLaunchApi(const QByteArray& json, QString* errorOut)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Invalid horizon-client --launch-api JSON: %1").arg(parseError.errorString());
        }
        return std::nullopt;
    }

    const QJsonObject obj = doc.object();
    ClientApiInfo info;
    info.launchApi = obj.value(QStringLiteral("launch_api")).toString();
    info.horizonVersion = obj.value(QStringLiteral("horizon")).toString();
    info.minecraftVersion = obj.value(QStringLiteral("minecraft")).toString();
    if (obj.contains(QStringLiteral("crash_report_line")) && obj.value(QStringLiteral("crash_report_line")).isString()) {
        info.crashReportLine = obj.value(QStringLiteral("crash_report_line")).toString();
    }
    info.exitCodes = parseIntArray(obj.value(QStringLiteral("exit_codes")).toArray());
    info.options = parseOptionsArray(obj.value(QStringLiteral("options")).toArray());

    const QJsonObject content = obj.value(QStringLiteral("content")).toObject();
    if (!content.isEmpty()) {
        info.contentModApi = parseStringArray(content.value(QStringLiteral("mod")).toObject().value(QStringLiteral("api")).toArray());
        const QJsonObject shader = content.value(QStringLiteral("shader")).toObject();
        info.contentShaderApi = parseStringArray(shader.value(QStringLiteral("api")).toArray());
        info.contentShaderSchema = shader.value(QStringLiteral("schema")).toInt(0);
    }

    if (!info.isValid()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Incomplete horizon-client --launch-api response (missing launch_api or options).");
        }
        return std::nullopt;
    }
    return info;
}

std::optional<PrepareApiInfo> parsePrepareLaunchApi(const QByteArray& json, QString* errorOut)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Invalid horizon-prepare --launch-api JSON: %1").arg(parseError.errorString());
        }
        return std::nullopt;
    }

    const QJsonObject obj = doc.object();
    PrepareApiInfo info;
    info.launchApi = obj.value(QStringLiteral("launch_api")).toString();
    info.horizonVersion = obj.value(QStringLiteral("horizon")).toString();
    info.minecraftVersion = obj.value(QStringLiteral("minecraft")).toString();
    info.javaMajor = obj.value(QStringLiteral("java_major")).toInt(25);
    const QJsonValue schemaVal = obj.value(QStringLiteral("schema"));
    info.schema = schemaVal.isString() ? schemaVal.toString() : QString::number(schemaVal.toInt(1));
    const QJsonValue outputVal = obj.value(QStringLiteral("output_version"));
    info.outputVersion = outputVal.isString() ? outputVal.toString() : QString::number(outputVal.toInt(1));
    info.options = parseOptionsArray(obj.value(QStringLiteral("options")).toArray());
    info.exitCodes = parseIntArray(obj.value(QStringLiteral("exit_codes")).toArray());

    if (!info.isValid()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Incomplete horizon-prepare --launch-api response (missing launch_api or options).");
        }
        return std::nullopt;
    }
    return info;
}

std::optional<ResearchLock> parseResearchLock(const QByteArray& json, QString* errorOut)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Invalid research-lock.json: %1").arg(parseError.errorString());
        }
        return std::nullopt;
    }

    const QJsonObject mc = doc.object().value(QStringLiteral("minecraft")).toObject();
    if (mc.isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("research-lock.json is missing the 'minecraft' section.");
        }
        return std::nullopt;
    }

    ResearchLock lock;
    lock.minecraftVersion = mc.value(QStringLiteral("version")).toString();
    lock.manifestSha1 = mc.value(QStringLiteral("manifest_sha1")).toString().toLower();
    for (const QString& sha : parseStringArray(mc.value(QStringLiteral("accepted_manifest_sha1")).toArray())) {
        lock.acceptedManifestSha1.append(sha.toLower());
    }
    lock.clientSha1 = mc.value(QStringLiteral("client_sha1")).toString().toLower();
    lock.serverSha1 = mc.value(QStringLiteral("server_sha1")).toString().toLower();
    lock.javaMajor = mc.value(QStringLiteral("java_major")).toInt(25);

    if (!lock.isValid()) {
        if (errorOut) {
            *errorOut = QStringLiteral("research-lock.json is missing required minecraft fields.");
        }
        return std::nullopt;
    }
    return lock;
}

QHash<QString, QString> parseSha256Sums(const QByteArray& text)
{
    QHash<QString, QString> sums;
    static const QRegularExpression lineRe(QStringLiteral("^([0-9a-fA-F]{64})\\s+\\*?(.+)$"));
    const QString content = QString::fromUtf8(text);
    for (const QString& rawLine : content.split(QChar::LineFeed)) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        const auto match = lineRe.match(line);
        if (match.hasMatch()) {
            sums.insert(match.captured(2).trimmed(), match.captured(1).toLower());
        }
    }
    return sums;
}

std::optional<ProgressEvent> parseProgressJsonLine(const QByteArray& line)
{
    const QByteArray trimmed = line.trimmed();
    if (trimmed.isEmpty() || !trimmed.startsWith('{')) {
        return std::nullopt;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return std::nullopt;
    }

    const QJsonObject obj = doc.object();
    ProgressEvent ev;
    bool hasKnownKey = false;

    if (obj.contains(QStringLiteral("message")) && obj.value(QStringLiteral("message")).isString()) {
        ev.message = obj.value(QStringLiteral("message")).toString();
        hasKnownKey = true;
    }
    if (obj.contains(QStringLiteral("fraction")) && obj.value(QStringLiteral("fraction")).isDouble()) {
        ev.fraction = obj.value(QStringLiteral("fraction")).toDouble();
        hasKnownKey = true;
    }
    if (obj.contains(QStringLiteral("error")) && obj.value(QStringLiteral("error")).isString()) {
        ev.error = obj.value(QStringLiteral("error")).toString();
        hasKnownKey = true;
    }

    if (!hasKnownKey) {
        return std::nullopt;
    }
    return ev;
}

QByteArray buildSessionJson(const AuthSessionPtr& session)
{
    QJsonObject obj;
    if (session) {
        obj.insert(QStringLiteral("name"), session->player_name);
        obj.insert(QStringLiteral("uuid"), session->uuid);
        obj.insert(QStringLiteral("access_token"), session->access_token);
        obj.insert(QStringLiteral("user_type"), session->user_type.isEmpty() ? QStringLiteral("msa") : session->user_type);
    }
    return QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

SessionAuthorizationResult authorizeLaunchSession(const AuthSessionPtr& session,
                                                  bool hasVerifiedOwnerAccount,
                                                  const ClientApiInfo& api)
{
    SessionAuthorizationResult result;
    if (!session) {
        result.errorMessage = QStringLiteral(
            "Horizon cannot launch without a verified Minecraft: Java Edition account. Please sign in with Microsoft in Accounts.");
        return result;
    }

    if (session->launchMode == LaunchMode::Demo) {
        result.errorMessage = QStringLiteral(
            "Demo mode is disabled in Prisma Launcher. Please sign in with a Microsoft account owning Minecraft: Java Edition.");
        return result;
    }

    const bool hasMsaSession = session->launchMode == LaunchMode::Normal &&
                               session->user_type.compare(QStringLiteral("msa"), Qt::CaseInsensitive) == 0 &&
                               !session->access_token.isEmpty();

    if (hasMsaSession) {
        if (!api.hasOption(QStringLiteral("--session-stdin"))) {
            result.errorMessage = QStringLiteral(
                "Horizon client does not advertise --session-stdin; refusing unauthenticated launch.");
            return result;
        }
        result.allowed = true;
        result.useOnlineSessionStdin = true;
        return result;
    }

    if (session->launchMode == LaunchMode::Offline) {
        if (!hasVerifiedOwnerAccount) {
            result.errorMessage = QStringLiteral(
                "Offline launch requires at least one Microsoft account in Prisma Launcher that owns Minecraft: Java Edition.");
            return result;
        }
        if (!api.hasOption(QStringLiteral("--developer-single-player"))) {
            result.errorMessage = QStringLiteral(
                "Horizon client does not support offline single-player mode (--developer-single-player).");
            return result;
        }
        result.allowed = true;
        result.useOfflineSinglePlayer = true;
        return result;
    }

    result.errorMessage = QStringLiteral(
        "A valid Microsoft account session owning Minecraft: Java Edition is required to launch Horizon.");
    return result;
}

QStringList buildClientArguments(const ClientApiInfo& api, const LaunchParams& params)
{
    QStringList args;
    auto addValueOpt = [&](const QString& opt, const QString& val) {
        if (!val.isEmpty() && api.hasOption(opt)) {
            args << opt << val;
        }
    };
    auto addFlagOpt = [&](const QString& opt, bool enabled) {
        if (enabled && api.hasOption(opt)) {
            args << opt;
        }
    };

    addValueOpt(QStringLiteral("--resources"), params.resourcesDir);
    addValueOpt(QStringLiteral("--game-dir"), params.gameDir);
    addValueOpt(QStringLiteral("--home"), params.homeDir);

    if (params.width > 0 && api.hasOption(QStringLiteral("--width"))) {
        args << QStringLiteral("--width") << QString::number(params.width);
    }
    if (params.height > 0 && api.hasOption(QStringLiteral("--height"))) {
        args << QStringLiteral("--height") << QString::number(params.height);
    }
    addFlagOpt(QStringLiteral("--fullscreen"), params.fullscreen);

    if (params.useSessionStdin) {
        addFlagOpt(QStringLiteral("--session-stdin"), true);
    } else if (params.developerSinglePlayer) {
        addFlagOpt(QStringLiteral("--developer-single-player"), true);
    }

    addValueOpt(QStringLiteral("--quickPlaySingleplayer"), params.quickPlaySingleplayer);
    addValueOpt(QStringLiteral("--quickPlayMultiplayer"), params.quickPlayMultiplayer);

    return args;
}

QStringList buildPrepareArguments(const PrepareApiInfo& api, const PrepareParams& params)
{
    QStringList args;
    auto addFlagOpt = [&](const QString& opt, bool enabled) {
        if (enabled && api.hasOption(opt)) {
            args << opt;
        }
    };
    auto addValueOpt = [&](const QString& opt, const QString& val) {
        if (!val.isEmpty() && api.hasOption(opt)) {
            args << opt << val;
        }
    };

    if (params.checkOnly) {
        addFlagOpt(QStringLiteral("--check"), true);
        addValueOpt(QStringLiteral("--output"), params.outputDir);
        return args;
    }

    addFlagOpt(QStringLiteral("--prepare"), params.prepare);
    addValueOpt(QStringLiteral("--output"), params.outputDir);
    addValueOpt(QStringLiteral("--version-json"), params.versionJson);
    addValueOpt(QStringLiteral("--client-jar"), params.clientJar);
    addValueOpt(QStringLiteral("--server-jar"), params.serverJar);
    addValueOpt(QStringLiteral("--libraries-dir"), params.librariesDir);
    addValueOpt(QStringLiteral("--assets-dir"), params.assetsDir);
    addValueOpt(QStringLiteral("--java-home"), params.javaHome);
    addFlagOpt(QStringLiteral("--complete"), params.complete);
    if (params.progressJson && api.hasOption(QStringLiteral("--progress"))) {
        args << QStringLiteral("--progress") << QStringLiteral("json");
    }

    return args;
}

QString extractCrashReportPath(const QStringList& stderrLines, const QString& prefix)
{
    for (int i = stderrLines.size() - 1; i >= 0; --i) {
        const QString line = stderrLines.at(i).trimmed();
        const int idx = line.indexOf(prefix);
        if (idx >= 0) {
            return line.mid(idx + prefix.size()).trimmed();
        }
    }
    return {};
}

QString describeExitCode(int exitCode, const QString& crashReportPath)
{
    const QString reportSuffix =
        crashReportPath.isEmpty() ? QString() : QStringLiteral(" Crash report saved to: %1").arg(crashReportPath);

    switch (exitCode) {
        case 0:
            return QStringLiteral("Horizon exited normally.");
        case 1:
            return QStringLiteral("Horizon stopped with an error (exit code 1).") + reportSuffix;
        case 2:
            return QStringLiteral("Horizon refused the launcher command line (exit code 2).");
        case 101:
            return QStringLiteral("Horizon panicked (exit code 101).") + reportSuffix;
        case 75:
            return QStringLiteral("Horizon requested a restart (exit code 75).");
        default:
            return QStringLiteral("Horizon exited with code %1.").arg(exitCode) + reportSuffix;
    }
}

std::optional<ClientApiInfo> probeClientLaunchApi(const QString& clientExe, QString* errorOut, int timeoutMs)
{
    const QByteArray out = runLaunchApiProbe(clientExe, errorOut, timeoutMs);
    if (out.isEmpty()) {
        return std::nullopt;
    }
    return parseClientLaunchApi(out, errorOut);
}

std::optional<PrepareApiInfo> probePrepareLaunchApi(const QString& prepareExe, QString* errorOut, int timeoutMs)
{
    const QByteArray out = runLaunchApiProbe(prepareExe, errorOut, timeoutMs);
    if (out.isEmpty()) {
        return std::nullopt;
    }
    return parsePrepareLaunchApi(out, errorOut);
}

}  // namespace Horizon
