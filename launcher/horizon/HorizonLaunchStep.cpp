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

#include "HorizonLaunchStep.h"

#include <QStandardPaths>

#include "Application.h"
#include "FileSystem.h"
#include "launch/LaunchTask.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"

#if defined(Q_OS_LINUX) && defined(ENABLE_GAMEMODE)
#include "gamemode_client.h"
#endif

namespace Horizon {

HorizonLaunchStep::HorizonLaunchStep(LaunchTask* parent,
                                     std::shared_ptr<LaunchContext> ctx,
                                     AuthSessionPtr session,
                                     MinecraftTarget::Ptr targetToJoin)
    : LaunchStep(parent)
    , m_ctx(std::move(ctx))
    , m_session(std::move(session))
    , m_targetToJoin(std::move(targetToJoin))
    , m_process(QStringConverter::Utf8)
{
    connect(&m_process, &LoggedProcess::log, this, [this](QStringList lines, MessageLevel level) {
        if (level == MessageLevel::StdErr) {
            for (const QString& line : lines) {
                m_recentStderr.append(line);
            }
            while (m_recentStderr.size() > 30) {
                m_recentStderr.removeFirst();
            }
        }
        emit logLines(lines, level);
    });
    connect(&m_process, &LoggedProcess::stateChanged, this, &HorizonLaunchStep::onState);
}

void HorizonLaunchStep::setWorkingDirectory(const QString& wd)
{
    m_process.setWorkingDirectory(wd);
}

void HorizonLaunchStep::executeTask()
{
    if (!m_ctx || !m_ctx->build.isValid() || !m_ctx->clientApi.isValid()) {
        emitFailed(tr("Horizon client is not ready to launch."));
        return;
    }

    auto* instance = m_parent->instance();
    const QString gameDir = instance->gameRoot();
    FS::ensureFolderPathExists(FS::PathCombine(gameDir, QStringLiteral("horizon-mods")));
    FS::ensureFolderPathExists(FS::PathCombine(gameDir, QStringLiteral("shaderpacks")));

    LaunchParams params;
    params.resourcesDir = m_ctx->preparedDir;
    params.gameDir = gameDir;
    params.homeDir = gameDir;

    auto instSettings = instance->settings();
    if (instSettings->get(QStringLiteral("LaunchMaximized")).toBool()) {
        params.fullscreen = true;
    } else {
        params.width = instSettings->get(QStringLiteral("MinecraftWinWidth")).toInt();
        params.height = instSettings->get(QStringLiteral("MinecraftWinHeight")).toInt();
    }

    if (m_targetToJoin) {
        if (!m_targetToJoin->world.isEmpty()) {
            params.quickPlaySingleplayer = m_targetToJoin->world;
        } else if (!m_targetToJoin->address.isEmpty()) {
            params.quickPlayMultiplayer =
                m_targetToJoin->port == 25565 ? m_targetToJoin->address
                                              : QStringLiteral("%1:%2").arg(m_targetToJoin->address).arg(m_targetToJoin->port);
        }
    }

    const bool hasVerifiedOwner = APPLICATION && APPLICATION->accounts() && APPLICATION->accounts()->anyAccountIsValid();
    const SessionAuthorizationResult auth = authorizeLaunchSession(m_session, hasVerifiedOwner, m_ctx->clientApi);
    if (!auth.allowed) {
        emit logLine(auth.errorMessage, MessageLevel::Fatal);
        emitFailed(auth.errorMessage);
        return;
    }

    if (auth.useOnlineSessionStdin) {
        params.useSessionStdin = true;
        m_sendSessionStdin = true;
    } else if (auth.useOfflineSinglePlayer) {
        params.developerSinglePlayer = true;
        emit logLine(tr("Launching Horizon in authorized offline single-player mode (--developer-single-player)."),
                     MessageLevel::Launcher);
    }

    QStringList args = buildClientArguments(m_ctx->clientApi, params);
    emit logLine(tr("Launching Horizon (%1):\n  %2 %3\n")
                     .arg(m_ctx->clientApi.horizonVersion, m_ctx->build.clientExe, m_parent->censorPrivateInfo(args.join(' '))),
                 MessageLevel::Launcher);

    m_process.setProcessEnvironment(instance->createLaunchEnvironment());
    m_process.setDetachable(true);

    QString wrapperCommandStr = instance->getWrapperCommand().trimmed();
    if (!wrapperCommandStr.isEmpty()) {
        auto wrapperArgs = m_parent->substituteVariables(wrapperCommandStr);
        if (!wrapperArgs.isEmpty()) {
            auto wrapperCommand = wrapperArgs.takeFirst();
            auto realWrapperCommand = QStandardPaths::findExecutable(wrapperCommand);
            if (realWrapperCommand.isEmpty()) {
                const QString reason = tr("The wrapper command \"%1\" couldn't be found.").arg(wrapperCommand);
                emit logLine(reason, MessageLevel::Fatal);
                emitFailed(reason);
                return;
            }
            emit logLine(tr("Wrapper command is:\n%1\n\n").arg(wrapperCommandStr), MessageLevel::Launcher);
            args.prepend(m_ctx->build.clientExe);
            m_process.start(wrapperCommand, wrapperArgs + args);
        } else {
            m_process.start(m_ctx->build.clientExe, args);
        }
    } else {
        m_process.start(m_ctx->build.clientExe, args);
    }

#if defined(Q_OS_LINUX) && defined(ENABLE_GAMEMODE)
    if (instance->settings()->get(QStringLiteral("EnableFeralGamemode")).toBool() &&
        APPLICATION->capabilities() & Application::SupportsGameMode) {
        auto pid = m_process.processId();
        if (pid != 0) {
            gamemode_request_start_for(static_cast<pid_t>(pid));
        }
    }
#endif
}

void HorizonLaunchStep::onState(LoggedProcess::State state)
{
    switch (state) {
        case LoggedProcess::FailedToStart: {
            const QString reason = tr("Could not launch Horizon: %1").arg(m_process.errorString());
            emit logLine(reason, MessageLevel::Fatal);
            emitFailed(reason);
            return;
        }
        case LoggedProcess::Aborted:
        case LoggedProcess::Crashed: {
            m_parent->setPid(-1);
            m_parent->instance()->setMinecraftRunning(false);
            const QString crashPath = extractCrashReportPath(m_recentStderr, m_ctx->clientApi.crashReportLine);
            const QString msg = describeExitCode(m_process.exitCode(), crashPath);
            emit logLine(msg, MessageLevel::Fatal);
            emitFailed(msg);
            return;
        }
        case LoggedProcess::Finished: {
            auto* instance = m_parent->instance();
            if (instance->settings()->get(QStringLiteral("CloseAfterLaunch")).toBool()) {
                APPLICATION->showMainWindow();
            }

            m_parent->setPid(-1);
            m_parent->instance()->setMinecraftRunning(false);

            const int exitCode = m_process.exitCode();
            if (exitCode != 0) {
                const QString crashPath = extractCrashReportPath(m_recentStderr, m_ctx->clientApi.crashReportLine);
                const QString msg = describeExitCode(exitCode, crashPath);
                emit logLine(msg, MessageLevel::Fatal);
                emitFailed(msg);
                return;
            }
            emitSucceeded();
            return;
        }
        case LoggedProcess::Running: {
            emit logLine(tr("Horizon process ID: %1\n\n").arg(m_process.processId()), MessageLevel::Launcher);
            m_parent->setPid(m_process.processId());
            m_parent->instance()->setMinecraftRunning(true);

            if (m_sendSessionStdin) {
                m_process.write(buildSessionJson(m_session));
                m_process.closeWriteChannel();
                m_sendSessionStdin = false;
            }

            if (m_parent->instance()->settings()->get(QStringLiteral("CloseAfterLaunch")).toBool()) {
                APPLICATION->closeAllWindows();
            }
            emit readyForLaunch();
            return;
        }
        default:
            break;
    }
}

void HorizonLaunchStep::proceed()
{
    // Horizon starts directly without an intermediate Java launcher handshake.
    if (m_parent && m_parent->instance()) {
        m_parent->instance()->setMinecraftRunning(true);
    }
}

bool HorizonLaunchStep::abort()
{
    auto state = m_process.state();
    if (state == LoggedProcess::Running || state == LoggedProcess::Starting) {
        m_process.kill();
    }
    return true;
}

}  // namespace Horizon
