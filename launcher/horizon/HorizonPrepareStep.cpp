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

#include "HorizonPrepareStep.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>
#include <QtConcurrent>

#include "Application.h"
#include "FileSystem.h"
#include "HorizonConfig.h"
#include "MMCZip.h"
#include "java/JavaInstall.h"
#include "java/JavaInstallList.h"
#include "launch/LaunchTask.h"
#include "minecraft/auth/AccountList.h"
#include "net/ChecksumValidator.h"
#include "net/Request.h"

namespace Horizon {

namespace {

QString sha1FileHex(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha1);
    if (!hash.addData(&file)) {
        return {};
    }
    return QString::fromLatin1(hash.result().toHex()).toLower();
}

QString officialMinecraftDir()
{
#if defined(Q_OS_MACOS)
    return FS::PathCombine(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), QStringLiteral("minecraft"));
#elif defined(Q_OS_WIN)
    return FS::PathCombine(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), QStringLiteral(".minecraft"));
#else
    return FS::PathCombine(QDir::homePath(), QStringLiteral(".minecraft"));
#endif
}

QString currentMojangOs()
{
#if defined(Q_OS_MACOS)
    return QStringLiteral("osx");
#elif defined(Q_OS_WIN)
    return QStringLiteral("windows");
#else
    return QStringLiteral("linux");
#endif
}

bool isLibraryAllowedForCurrentOs(const QJsonObject& lib)
{
    const QJsonArray rules = lib.value(QStringLiteral("rules")).toArray();
    if (rules.isEmpty()) {
        return true;
    }
    const QString osName = currentMojangOs();
    bool allowed = false;
    for (const auto& rVal : rules) {
        const QJsonObject rule = rVal.toObject();
        const QString action = rule.value(QStringLiteral("action")).toString();
        const QJsonObject osObj = rule.value(QStringLiteral("os")).toObject();
        const bool osMatches = osObj.isEmpty() || osObj.value(QStringLiteral("name")).toString() == osName;
        if (osMatches) {
            allowed = (action == QStringLiteral("allow"));
        }
    }
    return allowed;
}

int probeJavaMajorVersion(const QString& javaHome)
{
    if (javaHome.isEmpty()) {
        return 0;
    }
#if defined(Q_OS_WIN)
    const QString javaExe = FS::PathCombine(javaHome, QStringLiteral("bin"), QStringLiteral("java.exe"));
#else
    const QString javaExe = FS::PathCombine(javaHome, QStringLiteral("bin"), QStringLiteral("java"));
#endif
    if (!QFileInfo::exists(javaExe)) {
        return 0;
    }

    QProcess proc;
    proc.setProgram(javaExe);
    proc.setArguments({ QStringLiteral("-version") });
    proc.start();
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        return 0;
    }
    const QString output = QString::fromUtf8(proc.readAllStandardError() + proc.readAllStandardOutput());
    static const QRegularExpression verRe(QStringLiteral("version\\s+\"(\\d+)(?:\\.(\\d+))?"));
    const auto match = verRe.match(output);
    if (!match.hasMatch()) {
        return 0;
    }
    int major = match.captured(1).toInt();
    if (major == 1 && !match.captured(2).isEmpty()) {
        major = match.captured(2).toInt();
    }
    return major;
}

QString resolveJavaHomeFromExecutable(const QString& javaExePath)
{
    if (javaExePath.isEmpty()) {
        return {};
    }
    QFileInfo fi(javaExePath);
    QDir binDir(fi.canonicalPath());
    if (binDir.dirName() == QStringLiteral("bin")) {
        binDir.cdUp();
        return binDir.absolutePath();
    }
    return {};
}

QString findInstalledJavaHome(int requiredMajor)
{
    QStringList candidates;

    const QString envHome = qEnvironmentVariable("JAVA_HOME");
    if (!envHome.isEmpty()) {
        candidates << envHome;
    }

    const QString pathJava = QStandardPaths::findExecutable(QStringLiteral("java"));
    if (!pathJava.isEmpty()) {
        candidates << resolveJavaHomeFromExecutable(pathJava);
    }

    if (auto* javaList = APPLICATION->javalist(); javaList && javaList->isLoaded()) {
        for (int i = 0; i < javaList->count(); ++i) {
            auto javaVer = std::dynamic_pointer_cast<JavaInstall>(javaList->at(i));
            if (javaVer && javaVer->id.major() == requiredMajor) {
                candidates << resolveJavaHomeFromExecutable(javaVer->path);
            }
        }
    }

#if defined(Q_OS_MACOS)
    candidates << QStringLiteral("/opt/homebrew/opt/openjdk@%1/libexec/openjdk.jdk/Contents/Home").arg(requiredMajor);
    candidates << QStringLiteral("/opt/homebrew/opt/openjdk/libexec/openjdk.jdk/Contents/Home");
    QDir jvmDir(QStringLiteral("/Library/Java/JavaVirtualMachines"));
    for (const QFileInfo& entry : jvmDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        candidates << FS::PathCombine(entry.absoluteFilePath(), QStringLiteral("Contents"), QStringLiteral("Home"));
    }
#elif defined(Q_OS_LINUX)
    QDir jvmDir(QStringLiteral("/usr/lib/jvm"));
    for (const QFileInfo& entry : jvmDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        candidates << entry.absoluteFilePath();
    }
#endif

    // Check Horizon-managed JRE cache
    const QString cachedRoot = FS::PathCombine(defaultJavaCacheDir(), QStringLiteral("jre-%1").arg(requiredMajor));
    if (QFileInfo::exists(cachedRoot)) {
        candidates << cachedRoot;
        candidates << FS::PathCombine(cachedRoot, QStringLiteral("Contents"), QStringLiteral("Home"));
        QDir cachedDir(cachedRoot);
        for (const QFileInfo& entry : cachedDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            candidates << entry.absoluteFilePath();
            candidates << FS::PathCombine(entry.absoluteFilePath(), QStringLiteral("Contents"), QStringLiteral("Home"));
        }
    }

    for (const QString& home : candidates) {
        if (!home.isEmpty() && probeJavaMajorVersion(home) == requiredMajor) {
            return QDir(home).absolutePath();
        }
    }
    return {};
}

QString adoptiumPlatformOs()
{
#if defined(Q_OS_MACOS)
    return QStringLiteral("mac");
#elif defined(Q_OS_WIN)
    return QStringLiteral("windows");
#else
    return QStringLiteral("linux");
#endif
}

QString adoptiumPlatformArch()
{
    const QString arch = QSysInfo::currentCpuArchitecture().toLower();
    if (arch == QStringLiteral("arm64") || arch == QStringLiteral("aarch64")) {
        return QStringLiteral("aarch64");
    }
    return QStringLiteral("x64");
}

}  // namespace

HorizonPrepareStep::HorizonPrepareStep(LaunchTask* parent,
                                       std::shared_ptr<LaunchContext> ctx,
                                       AuthSessionPtr session,
                                       QString customResourcesPath)
    : LaunchStep(parent)
    , m_ctx(std::move(ctx))
    , m_session(std::move(session))
    , m_customResourcesPath(std::move(customResourcesPath))
{}

bool HorizonPrepareStep::hasValidOwnerSession() const
{
    return m_session && m_session->launchMode == LaunchMode::Normal &&
           m_session->user_type.compare(QStringLiteral("msa"), Qt::CaseInsensitive) == 0 &&
           !m_session->access_token.isEmpty();
}

void HorizonPrepareStep::executeTask()
{
    if (m_state == Task::State::AbortedByUser) {
        emitFailed(tr("Task aborted."));
        return;
    }
    setStatus(tr("Checking Horizon Launch API & prepared resources..."));
    emit progressReportingRequest();
}

void HorizonPrepareStep::proceed()
{
    if (m_aborted) {
        emitAborted();
        return;
    }
    setStatus(tr("Checking Horizon Launch API & prepared resources..."));

    if (!m_ctx || !m_ctx->build.isValid()) {
        emitFailed(tr("Horizon build is not available."));
        return;
    }

    QString err;
    auto clientApi = probeClientLaunchApi(m_ctx->build.clientExe, &err);
    if (!clientApi) {
        emit logLine(err, MessageLevel::Fatal);
        emitFailed(err);
        return;
    }
    m_ctx->clientApi = *clientApi;

    auto prepareApi = probePrepareLaunchApi(m_ctx->build.prepareExe, &err);
    if (!prepareApi) {
        emit logLine(err, MessageLevel::Fatal);
        emitFailed(err);
        return;
    }
    m_ctx->prepareApi = *prepareApi;

    QFile lockFile(m_ctx->build.researchLockPath);
    if (!lockFile.open(QIODevice::ReadOnly)) {
        const QString msg = tr("Failed to open research-lock.json at %1").arg(m_ctx->build.researchLockPath);
        emit logLine(msg, MessageLevel::Fatal);
        emitFailed(msg);
        return;
    }
    auto lock = parseResearchLock(lockFile.readAll(), &err);
    if (!lock) {
        emit logLine(err, MessageLevel::Fatal);
        emitFailed(err);
        return;
    }
    m_ctx->researchLock = *lock;

    const QString mcVersion = m_ctx->prepareApi.minecraftVersion.isEmpty() ? m_ctx->researchLock.minecraftVersion
                                                                           : m_ctx->prepareApi.minecraftVersion;
    if (!m_customResourcesPath.isEmpty()) {
        m_ctx->preparedDir = QDir(m_customResourcesPath).absolutePath();
    } else {
        m_ctx->preparedDir = FS::PathCombine(
            defaultPreparedDir(),
            QStringLiteral("%1-s%2-v%3").arg(mcVersion, m_ctx->prepareApi.schema, m_ctx->prepareApi.outputVersion));
    }

    const bool hasVerifiedOwner = APPLICATION && APPLICATION->accounts() && APPLICATION->accounts()->anyAccountIsValid();
    const bool isAuthorizedSession =
        hasValidOwnerSession() || (m_session && m_session->launchMode == LaunchMode::Offline && hasVerifiedOwner);
    if (!isAuthorizedSession) {
        const QString msg =
            tr("Launching Horizon requires signing in with a Microsoft account that owns Minecraft: Java Edition.");
        emit logLine(msg, MessageLevel::Fatal);
        emitFailed(msg);
        return;
    }

    // Fast check before preparing
    PrepareParams checkParams;
    checkParams.checkOnly = true;
    checkParams.outputDir = m_ctx->preparedDir;

    QProcess checkProc;
    checkProc.setProgram(m_ctx->build.prepareExe);
    checkProc.setArguments(buildPrepareArguments(m_ctx->prepareApi, checkParams));
    checkProc.setWorkingDirectory(m_ctx->build.buildDir);
    checkProc.start();
    if (checkProc.waitForFinished(15000) && checkProc.exitStatus() == QProcess::NormalExit && checkProc.exitCode() == 0) {
        emit logLine(tr("Horizon resources are ready and verified at %1").arg(m_ctx->preparedDir), MessageLevel::Launcher);
        emitSucceeded();
        return;
    }

    emit logLine(tr("Horizon resources need preparation (%1). Checking local Minecraft %2 files...")
                     .arg(m_ctx->preparedDir, mcVersion),
                 MessageLevel::Launcher);
    ensureMojangFilesAndJava();
}

void HorizonPrepareStep::ensureMojangFilesAndJava()
{
    const ResearchLock& lock = m_ctx->researchLock;
    const QString mcVersion = lock.minecraftVersion;
    const QString mojangDir = FS::PathCombine(defaultMojangCacheDir(), mcVersion);
    const QString officialDir = officialMinecraftDir();

    m_librariesDir = FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("libraries"));
    m_assetsDir = FS::PathCombine(APPLICATION->dataRoot(), QStringLiteral("assets"));
    FS::ensureFolderPathExists(mojangDir);
    FS::ensureFolderPathExists(m_librariesDir);
    FS::ensureFolderPathExists(m_assetsDir);

    // 1. Locate or download pinned version JSON
    const QString cachedJson = FS::PathCombine(mojangDir, QStringLiteral("%1.json").arg(mcVersion));
    const QString officialJson = FS::PathCombine(officialDir, QStringLiteral("versions"), mcVersion, QStringLiteral("%1.json").arg(mcVersion));

    if (QFileInfo::exists(cachedJson) && lock.acceptsManifestSha1(sha1FileHex(cachedJson))) {
        m_versionJsonPath = cachedJson;
    } else if (QFileInfo::exists(officialJson) && lock.acceptsManifestSha1(sha1FileHex(officialJson))) {
        m_versionJsonPath = officialJson;
    }

    if (m_versionJsonPath.isEmpty()) {
        if (!hasValidOwnerSession()) {
            const QString msg = tr("Minecraft %1 files are not prepared yet, and downloading Mojang files requires signing in with a Microsoft account that owns Minecraft: Java Edition.").arg(mcVersion);
            emit logLine(msg, MessageLevel::Fatal);
            emitFailed(msg);
            return;
        }

        setStatus(tr("Downloading Minecraft %1 manifest...").arg(mcVersion));
        const QUrl manifestUrl(QStringLiteral("https://piston-meta.mojang.com/v1/packages/%1/%2.json").arg(lock.manifestSha1, mcVersion));
        auto req = Net::Request::makeFile(manifestUrl, cachedJson, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
        req->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha1, lock.manifestSha1));
        auto job = makeShared<NetJob>(tr("Download Minecraft %1 manifest").arg(mcVersion), APPLICATION->network());
        job->addNetAction(req);
        job->setAskRetry(false);
        m_activeJob = job;

        connect(job.get(), &Task::succeeded, this, [this, cachedJson]() {
            m_activeJob.reset();
            if (m_aborted) {
                emitAborted();
                return;
            }
            m_versionJsonPath = cachedJson;
            ensureLibrariesAndAssets();
        });
        connect(job.get(), &Task::failed, this, [this](QString reason) {
            m_activeJob.reset();
            emitFailed(tr("Failed to download pinned Minecraft manifest: %1").arg(reason));
        });
        job->start();
        return;
    }

    ensureLibrariesAndAssets();
}

void HorizonPrepareStep::ensureLibrariesAndAssets()
{
    const ResearchLock& lock = m_ctx->researchLock;
    const QString mcVersion = lock.minecraftVersion;
    const QString mojangDir = FS::PathCombine(defaultMojangCacheDir(), mcVersion);
    const QString officialDir = officialMinecraftDir();

    QFile jsonFile(m_versionJsonPath);
    if (!jsonFile.open(QIODevice::ReadOnly)) {
        emitFailed(tr("Failed to read Minecraft version JSON at %1").arg(m_versionJsonPath));
        return;
    }
    const QJsonObject manifest = QJsonDocument::fromJson(jsonFile.readAll()).object();

    // Ensure asset index is downloaded first before queueing the main download batch
    const QJsonObject assetIndex = manifest.value(QStringLiteral("assetIndex")).toObject();
    const QString assetIndexId = assetIndex.value(QStringLiteral("id")).toString();
    const QString assetIndexUrl = assetIndex.value(QStringLiteral("url")).toString();
    const QString assetIndexSha1 = assetIndex.value(QStringLiteral("sha1")).toString().toLower();
    const QString assetIndexPath = FS::PathCombine(m_assetsDir, QStringLiteral("indexes"), QStringLiteral("%1.json").arg(assetIndexId));

    if (!QFileInfo::exists(assetIndexPath) || (!assetIndexSha1.isEmpty() && sha1FileHex(assetIndexPath) != assetIndexSha1)) {
        if (!hasValidOwnerSession()) {
            emitFailed(tr("Downloading Minecraft %1 assets requires signing in with a Microsoft account that owns Minecraft: Java Edition.").arg(mcVersion));
            return;
        }
        FS::ensureFilePathExists(assetIndexPath);
        auto idxReq = Net::Request::makeFile(QUrl(assetIndexUrl), assetIndexPath, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
        if (!assetIndexSha1.isEmpty()) {
            idxReq->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha1, assetIndexSha1));
        }
        auto idxJob = makeShared<NetJob>(tr("Download Minecraft %1 asset index").arg(mcVersion), APPLICATION->network());
        idxJob->addNetAction(idxReq);
        idxJob->setAskRetry(false);
        m_activeJob = idxJob;

        connect(idxJob.get(), &Task::succeeded, this, [this]() {
            m_activeJob.reset();
            if (!m_aborted) {
                ensureLibrariesAndAssets();
            } else {
                emitAborted();
            }
        });
        connect(idxJob.get(), &Task::failed, this, [this](QString reason) {
            m_activeJob.reset();
            emitFailed(tr("Failed to download Minecraft asset index: %1").arg(reason));
        });
        idxJob->start();
        return;
    }

    m_clientJarPath.clear();
    m_serverJarPath.clear();

    // Locate client jar
    const QString prismClientJar = FS::PathCombine(m_librariesDir, QStringLiteral("com/mojang/minecraft/%1/minecraft-%1-client.jar").arg(mcVersion));
    const QString officialClientJar = FS::PathCombine(officialDir, QStringLiteral("versions/%1/%1.jar").arg(mcVersion));
    const QString cachedClientJar = FS::PathCombine(mojangDir, QStringLiteral("%1.jar").arg(mcVersion));

    for (const QString& candidate : { prismClientJar, officialClientJar, cachedClientJar }) {
        if (QFileInfo::exists(candidate) && sha1FileHex(candidate) == lock.clientSha1) {
            m_clientJarPath = candidate;
            break;
        }
    }

    // Locate server jar
    const QString cachedServerJar = FS::PathCombine(mojangDir, QStringLiteral("server.jar"));
    if (QFileInfo::exists(cachedServerJar) && sha1FileHex(cachedServerJar) == lock.serverSha1) {
        m_serverJarPath = cachedServerJar;
    }

    auto job = makeShared<NetJob>(tr("Download Minecraft %1 files for Horizon").arg(mcVersion), APPLICATION->network());
    int downloadCount = 0;

    auto queueFile = [&](const QUrl& url, const QString& destPath, const QString& expectedSha1) {
        FS::ensureFilePathExists(destPath);
        auto req = Net::Request::makeFile(url, destPath, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
        if (!expectedSha1.isEmpty()) {
            req->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha1, expectedSha1));
        }
        job->addNetAction(req);
        ++downloadCount;
    };

    if (m_clientJarPath.isEmpty()) {
        const QJsonObject clientDl = manifest.value(QStringLiteral("downloads")).toObject().value(QStringLiteral("client")).toObject();
        m_clientJarPath = prismClientJar;
        queueFile(QUrl(clientDl.value(QStringLiteral("url")).toString()), m_clientJarPath, lock.clientSha1);
    }

    if (m_serverJarPath.isEmpty()) {
        const QJsonObject serverDl = manifest.value(QStringLiteral("downloads")).toObject().value(QStringLiteral("server")).toObject();
        m_serverJarPath = cachedServerJar;
        queueFile(QUrl(serverDl.value(QStringLiteral("url")).toString()), m_serverJarPath, lock.serverSha1);
    }

    // Check libraries
    const QJsonArray libs = manifest.value(QStringLiteral("libraries")).toArray();
    for (const auto& libVal : libs) {
        const QJsonObject lib = libVal.toObject();
        if (!isLibraryAllowedForCurrentOs(lib)) {
            continue;
        }
        const QJsonObject artifact = lib.value(QStringLiteral("downloads")).toObject().value(QStringLiteral("artifact")).toObject();
        const QString relPath = artifact.value(QStringLiteral("path")).toString();
        const QString url = artifact.value(QStringLiteral("url")).toString();
        const QString sha1 = artifact.value(QStringLiteral("sha1")).toString().toLower();
        if (relPath.isEmpty() || url.isEmpty()) {
            continue;
        }
        const QString destPath = FS::PathCombine(m_librariesDir, relPath);
        if (!QFileInfo::exists(destPath)) {
            queueFile(QUrl(url), destPath, sha1);
        }
    }

    // Queue missing asset objects
    {
        QFile idxFile(assetIndexPath);
        if (idxFile.open(QIODevice::ReadOnly)) {
            const QJsonObject objects = QJsonDocument::fromJson(idxFile.readAll()).object().value(QStringLiteral("objects")).toObject();
            for (auto it = objects.begin(); it != objects.end(); ++it) {
                const QString hash = it.value().toObject().value(QStringLiteral("hash")).toString().toLower();
                if (hash.size() < 2) {
                    continue;
                }
                const QString rel = QStringLiteral("%1/%2").arg(hash.left(2), hash);
                const QString objPath = FS::PathCombine(m_assetsDir, QStringLiteral("objects"), rel);
                if (!QFileInfo::exists(objPath)) {
                    queueFile(QUrl(QStringLiteral("https://resources.download.minecraft.net/%1").arg(rel)), objPath, hash);
                }
            }
        }
    }

    if (downloadCount == 0) {
        ensureJavaRuntime();
        return;
    }

    if (!hasValidOwnerSession()) {
        emitFailed(tr("Missing %1 Minecraft %2 files; sign in with a Microsoft account that owns Minecraft: Java Edition to download them.")
                       .arg(downloadCount)
                       .arg(mcVersion));
        return;
    }

    setStatus(tr("Downloading %1 Minecraft %2 files...").arg(downloadCount).arg(mcVersion));
    emit logLine(tr("Downloading %1 Minecraft %2 files (client, server, libraries, assets)...")
                     .arg(downloadCount)
                     .arg(mcVersion),
                 MessageLevel::Launcher);

    job->setAskRetry(false);
    m_activeJob = job;

    connect(job.get(), &Task::progress, this, [this](qint64 current, qint64 total) {
        if (total > 0) {
            setProgress(current, total);
        }
    });
    connect(job.get(), &Task::succeeded, this, [this]() {
        m_activeJob.reset();
        if (m_aborted) {
            emitAborted();
            return;
        }
        ensureJavaRuntime();
    });
    connect(job.get(), &Task::failed, this, [this](QString reason) {
        m_activeJob.reset();
        emitFailed(tr("Failed to download Minecraft files for Horizon: %1").arg(reason));
    });
    job->start();
}

void HorizonPrepareStep::ensureJavaRuntime()
{
    const int requiredMajor = m_ctx->prepareApi.javaMajor > 0 ? m_ctx->prepareApi.javaMajor : m_ctx->researchLock.javaMajor;
    m_javaHome = findInstalledJavaHome(requiredMajor);
    if (!m_javaHome.isEmpty()) {
        emit logLine(tr("Using Java %1 at %2").arg(requiredMajor).arg(m_javaHome), MessageLevel::Launcher);
        runHorizonPrepare();
        return;
    }

    downloadJavaRuntime();
}

void HorizonPrepareStep::downloadJavaRuntime()
{
    const int requiredMajor = m_ctx->prepareApi.javaMajor > 0 ? m_ctx->prepareApi.javaMajor : m_ctx->researchLock.javaMajor;
    setStatus(tr("Downloading Java %1 runtime for Horizon preparation...").arg(requiredMajor));
    emit logLine(tr("No Java %1 runtime found locally. Downloading Temurin %1 JRE from Adoptium...").arg(requiredMajor),
                 MessageLevel::Launcher);

    const QString javaCacheDir = defaultJavaCacheDir();
    FS::ensureFolderPathExists(javaCacheDir);
#if defined(Q_OS_WIN)
    const QString archiveName = QStringLiteral("jre-%1.zip").arg(requiredMajor);
#else
    const QString archiveName = QStringLiteral("jre-%1.tar.gz").arg(requiredMajor);
#endif
    const QString archivePath = FS::PathCombine(javaCacheDir, archiveName);
    QFile::remove(archivePath);

    const QUrl url(QStringLiteral("https://api.adoptium.net/v3/binary/latest/%1/ga/%2/%3/jre/hotspot/normal/eclipse")
                       .arg(requiredMajor)
                       .arg(adoptiumPlatformOs(), adoptiumPlatformArch()));

    auto req = Net::Request::makeFile(url, archivePath, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
    auto job = makeShared<NetJob>(tr("Download Java %1 runtime").arg(requiredMajor), APPLICATION->network());
    job->addNetAction(req);
    job->setAskRetry(false);
    m_activeJob = job;

    connect(job.get(), &Task::progress, this, [this](qint64 current, qint64 total) {
        if (total > 0) {
            setProgress(current, total);
        }
    });
    connect(job.get(), &Task::succeeded, this, [this, archivePath, javaCacheDir, requiredMajor]() {
        m_activeJob.reset();
        if (m_aborted) {
            QFile::remove(archivePath);
            emitAborted();
            return;
        }
        const QString targetDir = FS::PathCombine(javaCacheDir, QStringLiteral("jre-%1").arg(requiredMajor));
        FS::deletePath(targetDir);
        FS::ensureFolderPathExists(targetDir);
        const QString canonicalTargetDir = QFileInfo(targetDir).canonicalFilePath().isEmpty()
                                               ? targetDir
                                               : QFileInfo(targetDir).canonicalFilePath();

        setStatus(tr("Extracting Java %1 runtime...").arg(requiredMajor));
        m_extractWatcher = new QFutureWatcher<Result<QStringList>>(this);
        connect(m_extractWatcher, &QFutureWatcher<Result<QStringList>>::finished, this,
                [this, archivePath, canonicalTargetDir, requiredMajor]() {
                    const auto result = m_extractWatcher->result();
                    m_extractWatcher->deleteLater();
                    m_extractWatcher = nullptr;
                    QFile::remove(archivePath);

                    if (m_aborted) {
                        emitAborted();
                        return;
                    }
                    if (!result) {
                        emitFailed(tr("Failed to extract Java %1 runtime: %2").arg(requiredMajor).arg(result.error()));
                        return;
                    }
                    m_javaHome = findInstalledJavaHome(requiredMajor);
                    if (m_javaHome.isEmpty()) {
                        emitFailed(tr("Downloaded Java %1 runtime, but could not locate a valid bin/java inside %2.")
                                       .arg(requiredMajor)
                                       .arg(canonicalTargetDir));
                        return;
                    }
                    runHorizonPrepare();
                });
        m_extractWatcher->setFuture(QtConcurrent::run(QThreadPool::globalInstance(),
                                                      QOverload<QString, QString>::of(MMCZip::extractDir), archivePath,
                                                      canonicalTargetDir));
    });
    connect(job.get(), &Task::failed, this, [this, archivePath, requiredMajor](QString reason) {
        m_activeJob.reset();
        QFile::remove(archivePath);
        emitFailed(tr("Failed to download Java %1 runtime: %2").arg(requiredMajor).arg(reason));
    });
    job->start();
}

void HorizonPrepareStep::runHorizonPrepare()
{
    PrepareParams params;
    params.prepare = true;
    params.complete = true;
    params.progressJson = true;
    params.outputDir = m_ctx->preparedDir;
    params.versionJson = m_versionJsonPath;
    params.clientJar = m_clientJarPath;
    params.serverJar = m_serverJarPath;
    params.librariesDir = m_librariesDir;
    params.assetsDir = m_assetsDir;
    params.javaHome = m_javaHome;

    const QStringList args = buildPrepareArguments(m_ctx->prepareApi, params);
    setStatus(tr("Preparing Horizon resources..."));
    emit logLine(tr("Running horizon-prepare %1").arg(args.join(' ')), MessageLevel::Launcher);

    m_prepareProc = new QProcess(this);
    m_prepareProc->setProgram(m_ctx->build.prepareExe);
    m_prepareProc->setArguments(args);
    m_prepareProc->setWorkingDirectory(m_ctx->build.buildDir);

    connect(m_prepareProc, &QProcess::readyReadStandardOutput, this, [this]() {
        m_stdoutBuffer.append(m_prepareProc->readAllStandardOutput());
        while (true) {
            const int nl = m_stdoutBuffer.indexOf('\n');
            if (nl < 0) {
                break;
            }
            const QByteArray line = m_stdoutBuffer.left(nl);
            m_stdoutBuffer.remove(0, nl + 1);
            if (auto ev = parseProgressJsonLine(line)) {
                if (ev->message) {
                    setStatus(*ev->message);
                    emit logLine(*ev->message, MessageLevel::StdOut);
                }
                if (ev->fraction) {
                    const int pct = qBound(0, static_cast<int>(*ev->fraction * 100.0), 100);
                    setProgress(pct, 100);
                }
                if (ev->error) {
                    m_lastPrepareError = *ev->error;
                    emit logLine(*ev->error, MessageLevel::Error);
                }
            }
        }
    });

    connect(m_prepareProc, &QProcess::readyReadStandardError, this, [this]() {
        const QString text = QString::fromUtf8(m_prepareProc->readAllStandardError());
        for (const QString& line : text.split(QChar::LineFeed, Qt::SkipEmptyParts)) {
            emit logLine(line, MessageLevel::StdErr);
        }
    });

    connect(m_prepareProc, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        if (m_aborted) {
            emitAborted();
            return;
        }
        if (status == QProcess::NormalExit && exitCode == 0) {
            emit logLine(tr("Horizon resource preparation completed."), MessageLevel::Launcher);
            emitSucceeded();
            return;
        }
        const QString msg = !m_lastPrepareError.isEmpty()
                                ? m_lastPrepareError
                                : tr("horizon-prepare failed with exit code %1.").arg(exitCode);
        emitFailed(msg);
    });

    connect(m_prepareProc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            emitFailed(tr("Failed to start horizon-prepare: %1").arg(m_prepareProc->errorString()));
        }
    });

    m_prepareProc->start();
}

bool HorizonPrepareStep::abort()
{
    m_aborted = true;
    if (m_activeJob) {
        m_activeJob->abort();
    }
    if (m_extractWatcher && m_extractWatcher->isRunning()) {
        m_extractWatcher->cancel();
    }
    if (m_prepareProc && m_prepareProc->state() != QProcess::NotRunning) {
        m_prepareProc->kill();
    }
    return true;
}

}  // namespace Horizon
