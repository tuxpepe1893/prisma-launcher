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

#include <QFutureWatcher>
#include <QString>
#include <memory>
#include <optional>

#include "HorizonLaunchApi.h"
#include "Result.h"
#include "launch/LaunchStep.h"
#include "net/NetJob.h"

namespace Horizon {

struct BuildInfo {
    QString buildDir;
    QString clientExe;
    QString prepareExe;
    QString researchLockPath;
    QString releaseTag;
    QString releaseName;
    QString archiveSha256;

    bool isValid() const;
};

struct LaunchContext {
    BuildInfo build;
    ClientApiInfo clientApi;
    PrepareApiInfo prepareApi;
    ResearchLock researchLock;
    QString preparedDir;
};

/// Resolves a Horizon build inside `dir` (checking both `dir` and one level of subdirectories).
std::optional<BuildInfo> resolveBuildInDirectory(const QString& dir,
                                                 const QString& releaseTag = {},
                                                 const QString& releaseName = {},
                                                 const QString& archiveSha256 = {});

/// Loads the currently active cached build for `releaseTag` from `buildsDir`, if present and valid.
std::optional<BuildInfo> loadCachedBuild(const QString& buildsDir, const QString& releaseTag);

class EnsureHorizonBuild : public LaunchStep {
    Q_OBJECT
   public:
    EnsureHorizonBuild(LaunchTask* parent,
                       std::shared_ptr<LaunchContext> ctx,
                       QString releaseTag,
                       QString customBuildPath,
                       bool autoUpdate);
    ~EnsureHorizonBuild() override = default;

    void executeTask() override;
    void proceed() override;
    bool canAbort() const override { return true; }
    bool abort() override;

   private:
    void fetchReleaseMetadata();
    void onReleaseMetadataFinished();
    void downloadSha256Sums(const QString& shaSumsUrl, const QString& assetUrl, const QString& releaseName);
    void downloadAndExtractArchive(const QString& assetUrl, const QString& expectedSha256, const QString& releaseName);
    void extractArchiveAsync(const QString& archivePath, const QString& targetDir, const QString& expectedSha256, const QString& releaseName);
    bool fallbackToCachedOrFail(const QString& reason);

    std::shared_ptr<LaunchContext> m_ctx;
    QString m_releaseTag;
    QString m_customBuildPath;
    bool m_autoUpdate = true;
    std::optional<BuildInfo> m_cachedBuild;

    NetJob::Ptr m_activeJob;
    QByteArray m_releaseJsonBytes;
    QByteArray m_shaSumsBytes;
    QFutureWatcher<Result<QStringList>>* m_extractWatcher = nullptr;
    bool m_aborted = false;
};

}  // namespace Horizon
