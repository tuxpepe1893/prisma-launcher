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

#include "HorizonBuildManager.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUrl>
#include <QtConcurrent>

#include "Application.h"
#include "FileSystem.h"
#include "HorizonConfig.h"
#include "MMCZip.h"
#include "launch/LaunchTask.h"
#include "net/ChecksumValidator.h"
#include "net/RawHeaderProxy.h"
#include "net/Request.h"

namespace Horizon {

namespace {

QString metadataPointerPath(const QString& buildsDir, const QString& releaseTag)
{
    QString safeTag = releaseTag;
    safeTag.replace('/', '_').replace('\\', '_').replace(':', '_');
    return FS::PathCombine(buildsDir, QStringLiteral("current-%1.json").arg(safeTag));
}

std::optional<BuildInfo> checkSingleDir(const QString& dir,
                                        const QString& releaseTag,
                                        const QString& releaseName,
                                        const QString& archiveSha256)
{
    const QString clientExe = FS::PathCombine(dir, clientExecutableName());
    const QString prepareExe = FS::PathCombine(dir, prepareExecutableName());
    const QString lockPath = FS::PathCombine(dir, QStringLiteral("research-lock.json"));

    if (QFileInfo::exists(clientExe) && QFileInfo::exists(prepareExe) && QFileInfo::exists(lockPath)) {
        BuildInfo info;
        info.buildDir = QDir(dir).absolutePath();
        info.clientExe = clientExe;
        info.prepareExe = prepareExe;
        info.researchLockPath = lockPath;
        info.releaseTag = releaseTag;
        info.releaseName = releaseName;
        info.archiveSha256 = archiveSha256;
        return info;
    }
    return std::nullopt;
}

void ensureExecutableAndUnquarantined(const BuildInfo& info)
{
#if defined(Q_OS_UNIX)
    const QFileDevice::Permissions execPerms = QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
                                               QFileDevice::ReadGroup | QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                               QFileDevice::ExeOther;
    QFile::setPermissions(info.clientExe, execPerms);
    QFile::setPermissions(info.prepareExe, execPerms);
#endif
#if defined(Q_OS_MACOS)
    QProcess xattr;
    xattr.start(QStringLiteral("xattr"), { QStringLiteral("-dr"), QStringLiteral("com.apple.quarantine"), info.buildDir });
    xattr.waitForFinished(5000);
#endif
}

bool writeBuildPointer(const QString& buildsDir, const BuildInfo& info)
{
    FS::ensureFolderPathExists(buildsDir);
    QJsonObject obj;
    obj.insert(QStringLiteral("buildDir"), info.buildDir);
    obj.insert(QStringLiteral("releaseTag"), info.releaseTag);
    obj.insert(QStringLiteral("releaseName"), info.releaseName);
    obj.insert(QStringLiteral("archiveSha256"), info.archiveSha256);

    const QString pointerPath = metadataPointerPath(buildsDir, info.releaseTag);
    return FS::write(pointerPath, QJsonDocument(obj).toJson(QJsonDocument::Indented)).has_value();
}

}  // namespace

bool BuildInfo::isValid() const
{
    return !buildDir.isEmpty() && QFileInfo::exists(clientExe) && QFileInfo::exists(prepareExe) && QFileInfo::exists(researchLockPath);
}

std::optional<BuildInfo> resolveBuildInDirectory(const QString& dir,
                                                 const QString& releaseTag,
                                                 const QString& releaseName,
                                                 const QString& archiveSha256)
{
    if (dir.isEmpty() || !QFileInfo::exists(dir)) {
        return std::nullopt;
    }

    if (auto direct = checkSingleDir(dir, releaseTag, releaseName, archiveSha256)) {
        return direct;
    }

    QDir root(dir);
    const auto entries = root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& entry : entries) {
        if (auto nested = checkSingleDir(entry.absoluteFilePath(), releaseTag, releaseName, archiveSha256)) {
            return nested;
        }
    }
    return std::nullopt;
}

std::optional<BuildInfo> loadCachedBuild(const QString& buildsDir, const QString& releaseTag)
{
    const QString pointerPath = metadataPointerPath(buildsDir, releaseTag);
    QFile file(pointerPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return std::nullopt;
    }

    const QJsonObject obj = doc.object();
    const QString buildDir = obj.value(QStringLiteral("buildDir")).toString();
    const QString releaseName = obj.value(QStringLiteral("releaseName")).toString();
    const QString sha256 = obj.value(QStringLiteral("archiveSha256")).toString();

    return resolveBuildInDirectory(buildDir, releaseTag, releaseName, sha256);
}

EnsureHorizonBuild::EnsureHorizonBuild(LaunchTask* parent,
                                       std::shared_ptr<LaunchContext> ctx,
                                       QString releaseTag,
                                       QString customBuildPath,
                                       bool autoUpdate)
    : LaunchStep(parent)
    , m_ctx(std::move(ctx))
    , m_releaseTag(releaseTag.isEmpty() ? QString::fromLatin1(DEFAULT_RELEASE_TAG) : std::move(releaseTag))
    , m_customBuildPath(std::move(customBuildPath))
    , m_autoUpdate(autoUpdate)
{}

void EnsureHorizonBuild::executeTask()
{
    if (m_state == Task::State::AbortedByUser) {
        emitFailed(tr("Task aborted."));
        return;
    }
    setStatus(tr("Locating Horizon build..."));
    emit progressReportingRequest();
}

void EnsureHorizonBuild::proceed()
{
    if (m_aborted) {
        emitAborted();
        return;
    }
    setStatus(tr("Locating Horizon build..."));

    if (!m_customBuildPath.isEmpty()) {
        auto custom = resolveBuildInDirectory(m_customBuildPath, m_releaseTag, QStringLiteral("custom"), {});
        if (!custom) {
            const QString msg = tr("Custom Horizon build path \"%1\" is missing %2, %3, or research-lock.json.")
                                    .arg(m_customBuildPath, clientExecutableName(), prepareExecutableName());
            emit logLine(msg, MessageLevel::Fatal);
            emitFailed(msg);
            return;
        }
        ensureExecutableAndUnquarantined(*custom);
        m_ctx->build = *custom;
        emit logLine(tr("Using custom Horizon build: %1").arg(custom->buildDir), MessageLevel::Launcher);
        emitSucceeded();
        return;
    }

    m_cachedBuild = loadCachedBuild(defaultBuildsDir(), m_releaseTag);
    if (m_cachedBuild && !m_autoUpdate) {
        ensureExecutableAndUnquarantined(*m_cachedBuild);
        m_ctx->build = *m_cachedBuild;
        emit logLine(tr("Using cached Horizon build (%1): %2")
                         .arg(m_cachedBuild->releaseName.isEmpty() ? m_releaseTag : m_cachedBuild->releaseName,
                              m_cachedBuild->buildDir),
                     MessageLevel::Launcher);
        emitSucceeded();
        return;
    }

    fetchReleaseMetadata();
}

bool EnsureHorizonBuild::abort()
{
    m_aborted = true;
    if (m_activeJob) {
        m_activeJob->abort();
    }
    if (m_extractWatcher && m_extractWatcher->isRunning()) {
        m_extractWatcher->cancel();
    }
    return true;
}

bool EnsureHorizonBuild::fallbackToCachedOrFail(const QString& reason)
{
    if (m_cachedBuild && m_cachedBuild->isValid()) {
        emit logLine(tr("Warning: %1. Falling back to cached Horizon build at %2.").arg(reason, m_cachedBuild->buildDir),
                     MessageLevel::Warning);
        ensureExecutableAndUnquarantined(*m_cachedBuild);
        m_ctx->build = *m_cachedBuild;
        emitSucceeded();
        return true;
    }
    qWarning() << "EnsureHorizonBuild failed:" << reason;
    emit logLine(reason, MessageLevel::Fatal);
    emitFailed(reason);
    return false;
}

void EnsureHorizonBuild::fetchReleaseMetadata()
{
    setStatus(tr("Checking Horizon release \"%1\"...").arg(m_releaseTag));
    emit logLine(tr("Checking Horizon release \"%1\" on GitHub...").arg(m_releaseTag), MessageLevel::Launcher);

    const QUrl apiUrl(QStringLiteral("%1/tags/%2").arg(QString::fromLatin1(RELEASES_API_URL), m_releaseTag));
    auto [req, bytes] = Net::Request::makeByteArray(apiUrl, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);

    auto job = makeShared<NetJob>(tr("Fetch Horizon release metadata"), APPLICATION->network());
    req->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(QList<Net::HeaderPair>{
        { QByteArrayLiteral("Accept"), QByteArrayLiteral("application/vnd.github+json") },
        { QByteArrayLiteral("User-Agent"), QByteArrayLiteral("PrismaLauncher-Horizon") },
    }));

    m_releaseJsonBytes.clear();
    job->addNetAction(req);
    job->setAskRetry(false);
    m_activeJob = job;

    connect(job.get(), &Task::succeeded, this, [this, bytes]() {
        m_releaseJsonBytes = *bytes;
        onReleaseMetadataFinished();
    });
    connect(job.get(), &Task::failed, this, [this](QString reason) {
        m_activeJob.reset();
        if (m_aborted) {
            emitAborted();
            return;
        }
        fallbackToCachedOrFail(tr("Failed to fetch Horizon release metadata: %1").arg(reason));
    });
    job->start();
}

void EnsureHorizonBuild::onReleaseMetadataFinished()
{
    m_activeJob.reset();
    if (m_aborted) {
        emitAborted();
        return;
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(m_releaseJsonBytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        fallbackToCachedOrFail(tr("Invalid Horizon release JSON: %1").arg(err.errorString()));
        return;
    }

    const QJsonObject rel = doc.object();
    const QString releaseName = rel.value(QStringLiteral("name")).toString(m_releaseTag);
    const QString targetAsset = platformArchiveName();
    QString assetUrl;
    QString shaSumsUrl;

    const QJsonArray assets = rel.value(QStringLiteral("assets")).toArray();
    for (const auto& item : assets) {
        const QJsonObject asset = item.toObject();
        const QString name = asset.value(QStringLiteral("name")).toString();
        const QString url = asset.value(QStringLiteral("browser_download_url")).toString();
        if (name == targetAsset) {
            assetUrl = url;
        } else if (name == QStringLiteral("SHA256SUMS")) {
            shaSumsUrl = url;
        }
    }

    if (assetUrl.isEmpty() || shaSumsUrl.isEmpty()) {
        fallbackToCachedOrFail(
            tr("Horizon release \"%1\" is missing required asset \"%2\" or SHA256SUMS.").arg(releaseName, targetAsset));
        return;
    }

    downloadSha256Sums(shaSumsUrl, assetUrl, releaseName);
}

void EnsureHorizonBuild::downloadSha256Sums(const QString& shaSumsUrl, const QString& assetUrl, const QString& releaseName)
{
    setStatus(tr("Downloading Horizon SHA256SUMS..."));
    m_shaSumsBytes.clear();

    auto [req, bytes] = Net::Request::makeByteArray(QUrl(shaSumsUrl), Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);

    auto job = makeShared<NetJob>(tr("Fetch Horizon SHA256SUMS"), APPLICATION->network());
    job->addNetAction(req);
    job->setAskRetry(false);
    m_activeJob = job;

    connect(job.get(), &Task::succeeded, this, [this, bytes, assetUrl, releaseName]() {
        m_shaSumsBytes = *bytes;
        m_activeJob.reset();
        if (m_aborted) {
            emitAborted();
            return;
        }

        const QHash<QString, QString> sums = parseSha256Sums(m_shaSumsBytes);
        const QString expectedSha256 = sums.value(platformArchiveName());
        if (expectedSha256.isEmpty()) {
            fallbackToCachedOrFail(tr("SHA256SUMS did not list %1.").arg(platformArchiveName()));
            return;
        }

        if (m_cachedBuild && m_cachedBuild->isValid() &&
            m_cachedBuild->archiveSha256.compare(expectedSha256, Qt::CaseInsensitive) == 0) {
            emit logLine(tr("Horizon build is up to date (%1, sha256:%2).")
                             .arg(releaseName, expectedSha256.left(12)),
                         MessageLevel::Launcher);
            ensureExecutableAndUnquarantined(*m_cachedBuild);
            m_ctx->build = *m_cachedBuild;
            emitSucceeded();
            return;
        }

        downloadAndExtractArchive(assetUrl, expectedSha256, releaseName);
    });
    connect(job.get(), &Task::failed, this, [this](QString reason) {
        m_activeJob.reset();
        if (m_aborted) {
            emitAborted();
            return;
        }
        fallbackToCachedOrFail(tr("Failed to download Horizon SHA256SUMS: %1").arg(reason));
    });
    job->start();
}

void EnsureHorizonBuild::downloadAndExtractArchive(const QString& assetUrl,
                                                     const QString& expectedSha256,
                                                     const QString& releaseName)
{
    const QString buildsDir = defaultBuildsDir();
    const QString stagingDir = FS::PathCombine(buildsDir, QStringLiteral(".staging"));
    FS::ensureFolderPathExists(stagingDir);

    const QString archivePath = FS::PathCombine(stagingDir, platformArchiveName());
    QFile::remove(archivePath);

    setStatus(tr("Downloading Horizon (%1)...").arg(releaseName));
    emit logLine(tr("Downloading Horizon build \"%1\" (%2)...").arg(releaseName, platformArchiveName()), MessageLevel::Launcher);

    auto req = Net::Request::makeFile(QUrl(assetUrl), archivePath, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
    req->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha256, expectedSha256));

    auto job = makeShared<NetJob>(tr("Download Horizon build"), APPLICATION->network());
    job->addNetAction(req);
    job->setAskRetry(false);
    m_activeJob = job;

    connect(job.get(), &Task::progress, this, [this](qint64 current, qint64 total) {
        if (total > 0) {
            setProgress(current, total);
        }
    });
    connect(job.get(), &Task::succeeded, this, [this, archivePath, buildsDir, expectedSha256, releaseName]() {
        m_activeJob.reset();
        if (m_aborted) {
            QFile::remove(archivePath);
            emitAborted();
            return;
        }

        QString safeTag = m_releaseTag;
        safeTag.replace('/', '_').replace('\\', '_').replace(':', '_');
        const QString targetDir = FS::PathCombine(buildsDir, QStringLiteral("%1-%2").arg(safeTag, expectedSha256.left(12)));
        extractArchiveAsync(archivePath, targetDir, expectedSha256, releaseName);
    });
    connect(job.get(), &Task::failed, this, [this, archivePath](QString reason) {
        m_activeJob.reset();
        QFile::remove(archivePath);
        if (m_aborted) {
            emitAborted();
            return;
        }
        fallbackToCachedOrFail(tr("Failed to download or verify Horizon archive: %1").arg(reason));
    });
    job->start();
}

void EnsureHorizonBuild::extractArchiveAsync(const QString& archivePath,
                                               const QString& targetDir,
                                               const QString& expectedSha256,
                                               const QString& releaseName)
{
    setStatus(tr("Extracting Horizon build..."));
    FS::deletePath(targetDir);
    FS::ensureFolderPathExists(targetDir);
    const QString canonicalTargetDir = QFileInfo(targetDir).canonicalFilePath().isEmpty()
                                           ? targetDir
                                           : QFileInfo(targetDir).canonicalFilePath();

    m_extractWatcher = new QFutureWatcher<Result<QStringList>>(this);
    connect(m_extractWatcher, &QFutureWatcher<Result<QStringList>>::finished, this,
            [this, archivePath, canonicalTargetDir, expectedSha256, releaseName]() {
                const auto result = m_extractWatcher->result();
                m_extractWatcher->deleteLater();
                m_extractWatcher = nullptr;
                QFile::remove(archivePath);

                if (m_aborted) {
                    FS::deletePath(canonicalTargetDir);
                    emitAborted();
                    return;
                }
                if (!result) {
                    FS::deletePath(canonicalTargetDir);
                    fallbackToCachedOrFail(tr("Failed to extract Horizon archive: %1").arg(result.error()));
                    return;
                }

                auto build = resolveBuildInDirectory(canonicalTargetDir, m_releaseTag, releaseName, expectedSha256);
                if (!build) {
                    FS::deletePath(canonicalTargetDir);
                    fallbackToCachedOrFail(tr("Extracted Horizon archive is missing %1, %2, or research-lock.json.")
                                               .arg(clientExecutableName(), prepareExecutableName()));
                    return;
                }

                ensureExecutableAndUnquarantined(*build);
                writeBuildPointer(defaultBuildsDir(), *build);
                m_ctx->build = *build;
                emit logLine(tr("Horizon build ready at: %1").arg(build->buildDir), MessageLevel::Launcher);
                emitSucceeded();
            });

    m_extractWatcher->setFuture(QtConcurrent::run(QThreadPool::globalInstance(),
                                                  QOverload<QString, QString>::of(MMCZip::extractDir), archivePath,
                                                  canonicalTargetDir));
}

}  // namespace Horizon
