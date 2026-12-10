// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher (Horizon Edition)
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QStringList>
#include <memory>

#include "HorizonBuildManager.h"
#include "LoggedProcess.h"
#include "launch/LaunchStep.h"
#include "minecraft/auth/AuthSession.h"
#include "minecraft/launch/MinecraftTarget.h"

namespace Horizon {

class HorizonLaunchStep : public LaunchStep {
    Q_OBJECT
   public:
    HorizonLaunchStep(LaunchTask* parent,
                      std::shared_ptr<LaunchContext> ctx,
                      AuthSessionPtr session,
                      MinecraftTarget::Ptr targetToJoin);
    ~HorizonLaunchStep() override = default;

    void executeTask() override;
    bool abort() override;
    void proceed() override;
    bool canAbort() const override { return true; }

    void setWorkingDirectory(const QString& wd);

   private slots:
    void onState(LoggedProcess::State state);

   private:
    std::shared_ptr<LaunchContext> m_ctx;
    AuthSessionPtr m_session;
    MinecraftTarget::Ptr m_targetToJoin;
    LoggedProcess m_process;
    QStringList m_recentStderr;
    bool m_sendSessionStdin = false;
};

}  // namespace Horizon
