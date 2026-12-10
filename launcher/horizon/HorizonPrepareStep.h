// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher (Horizon Edition)
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QFutureWatcher>
#include <QProcess>
#include <QString>
#include <memory>

#include "HorizonBuildManager.h"
#include "Result.h"
#include "launch/LaunchStep.h"
#include "minecraft/auth/AuthSession.h"
#include "net/NetJob.h"

namespace Horizon {

class HorizonPrepareStep : public LaunchStep {
    Q_OBJECT
   public:
    HorizonPrepareStep(LaunchTask* parent,
                       std::shared_ptr<LaunchContext> ctx,
                       AuthSessionPtr session,
                       QString customResourcesPath);
    ~HorizonPrepareStep() override = default;

    void executeTask() override;
    void proceed() override;
    bool canAbort() const override { return true; }
    bool abort() override;

   private:
    bool hasValidOwnerSession() const;
    void ensureMojangFilesAndJava();
    void ensureLibrariesAndAssets();
    void ensureJavaRuntime();
    void downloadJavaRuntime();
    void runHorizonPrepare();

    std::shared_ptr<LaunchContext> m_ctx;
    AuthSessionPtr m_session;
    QString m_customResourcesPath;

    QString m_versionJsonPath;
    QString m_clientJarPath;
    QString m_serverJarPath;
    QString m_librariesDir;
    QString m_assetsDir;
    QString m_javaHome;

    NetJob::Ptr m_activeJob;
    QProcess* m_prepareProc = nullptr;
    QFutureWatcher<Result<QStringList>>* m_extractWatcher = nullptr;
    QByteArray m_stdoutBuffer;
    QString m_lastPrepareError;
    bool m_aborted = false;
};

}  // namespace Horizon
