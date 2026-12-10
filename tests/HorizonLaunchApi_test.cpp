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

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include "horizon/HorizonBuildManager.h"
#include "horizon/HorizonConfig.h"
#include "horizon/HorizonLaunchApi.h"

class HorizonLaunchApiTest : public QObject {
    Q_OBJECT
   private slots:
    void test_parseClientLaunchApi()
    {
        const QByteArray sample = R"({
            "content": {
                "datapack": { "format": [121, 0] },
                "index": { "schema": 1 },
                "mod": { "api": ["0.2"] },
                "modpack": { "format": 1 },
                "native_mod": { "exact_build": true, "rebuild": true },
                "resourcepack": { "format": [97, 1] },
                "shader": { "api": ["0.2"], "schema": 1 }
            },
            "crash_report_line": "Horizon: crash report saved to ",
            "exit_codes": [0, 1, 2, 101, 75],
            "horizon": "nightly-2026-11-22-f1bb66f",
            "launch_api": "0.1.1",
            "minecraft": "26.3",
            "extra_future_field": true,
            "options": [
                { "name": "--developer-single-player", "value": null },
                { "name": "--resources", "value": "DIR" },
                { "name": "--game-dir", "value": "DIR" },
                { "name": "--home", "value": "DIR" },
                { "name": "--width", "value": "N" },
                { "name": "--height", "value": "N" },
                { "name": "--fullscreen", "value": null },
                { "name": "--session-stdin", "value": null },
                { "name": "--quickPlaySingleplayer", "value": "WORLD" },
                { "name": "--quickPlayMultiplayer", "value": "HOST[:PORT]" },
                { "name": "--launch-api", "value": null }
            ]
        })";

        QString err;
        auto api = Horizon::parseClientLaunchApi(sample, &err);
        QVERIFY2(api.has_value(), qPrintable(err));
        QCOMPARE(api->launchApi, QStringLiteral("0.1.1"));
        QCOMPARE(api->horizonVersion, QStringLiteral("nightly-2026-11-22-f1bb66f"));
        QCOMPARE(api->minecraftVersion, QStringLiteral("26.3"));
        QCOMPARE(api->crashReportLine, QStringLiteral("Horizon: crash report saved to "));
        QVERIFY(api->hasOption(QStringLiteral("--session-stdin")));
        QVERIFY(api->hasOption(QStringLiteral("--developer-single-player")));
        QVERIFY(!api->hasOption(QStringLiteral("--unknown-flag")));
        QCOMPARE(api->contentModApi, QStringList{ QStringLiteral("0.2") });
        QCOMPARE(api->contentShaderSchema, 1);

        QVERIFY(!Horizon::parseClientLaunchApi("{not json", &err).has_value());
    }

    void test_parsePrepareLaunchApi()
    {
        const QByteArray sample = R"({
            "launch_api": "0.1.1",
            "horizon": "nightly-2026-11-22",
            "minecraft": "26.3",
            "java_major": 25,
            "schema": 2,
            "output_version": 5,
            "exit_codes": [0, 1, 2],
            "options": [
                { "name": "--prepare", "value": null },
                { "name": "--check", "value": null },
                { "name": "--output", "value": "DIR" },
                { "name": "--version-json", "value": "PATH" },
                { "name": "--client-jar", "value": "PATH" },
                { "name": "--server-jar", "value": "PATH" },
                { "name": "--libraries-dir", "value": "DIR" },
                { "name": "--assets-dir", "value": "DIR" },
                { "name": "--java-home", "value": "PATH" },
                { "name": "--complete", "value": null },
                { "name": "--progress", "value": "FORMAT" }
            ]
        })";

        QString err;
        auto api = Horizon::parsePrepareLaunchApi(sample, &err);
        QVERIFY2(api.has_value(), qPrintable(err));
        QCOMPARE(api->launchApi, QStringLiteral("0.1.1"));
        QCOMPARE(api->minecraftVersion, QStringLiteral("26.3"));
        QCOMPARE(api->javaMajor, 25);
        QCOMPARE(api->schema, QStringLiteral("2"));
        QCOMPARE(api->outputVersion, QStringLiteral("5"));
        QVERIFY(api->hasOption(QStringLiteral("--complete")));
        QVERIFY(api->hasOption(QStringLiteral("--progress")));
    }

    void test_parseResearchLock()
    {
        const QByteArray sample = R"({
            "minecraft": {
                "version": "26.3",
                "manifest_sha1": "11f1aefe473eefba0af62e3286c33b692807b2eb",
                "accepted_manifest_sha1": [
                    "4fe1aa1ef8da1cb95c5bad1fb98890ca56dd8ca3"
                ],
                "client_sha1": "e877b6a07acd633fb3bb475002175cec036e7b87",
                "server_sha1": "33680f5f2ac32864d6d7cf5e56a705fdb3e05f4c",
                "java_major": 25
            }
        })";

        QString err;
        auto lock = Horizon::parseResearchLock(sample, &err);
        QVERIFY2(lock.has_value(), qPrintable(err));
        QCOMPARE(lock->minecraftVersion, QStringLiteral("26.3"));
        QCOMPARE(lock->javaMajor, 25);
        QVERIFY(lock->acceptsManifestSha1(QStringLiteral("11f1aefe473eefba0af62e3286c33b692807b2eb")));
        QVERIFY(lock->acceptsManifestSha1(QStringLiteral("4FE1AA1EF8DA1CB95C5BAD1FB98890CA56DD8CA3")));
        QVERIFY(!lock->acceptsManifestSha1(QStringLiteral("0000000000000000000000000000000000000000")));
    }

    void test_parseSha256Sums()
    {
        const QByteArray sumsText =
            "654784fb2bf234d8c1889fc06fae6ce8792b6476d726ca5acc36e66023fb12c3  horizon-macos-arm64.zip\n"
            "55b17afb54469b2075951b6085d99e8410319af52eb7426c141decb8d168cf7b *horizon-linux-x86_64.tar.gz\n";
        const auto sums = Horizon::parseSha256Sums(sumsText);
        QCOMPARE(sums.value(QStringLiteral("horizon-macos-arm64.zip")),
                 QStringLiteral("654784fb2bf234d8c1889fc06fae6ce8792b6476d726ca5acc36e66023fb12c3"));
        QCOMPARE(sums.value(QStringLiteral("horizon-linux-x86_64.tar.gz")),
                 QStringLiteral("55b17afb54469b2075951b6085d99e8410319af52eb7426c141decb8d168cf7b"));
        QVERIFY(!sums.contains(QStringLiteral("nonexistent.zip")));
    }

    void test_buildClientArguments_filtersUnsupported()
    {
        Horizon::ClientApiInfo api;
        api.launchApi = QStringLiteral("0.1.1");
        api.options = { QStringLiteral("--resources"), QStringLiteral("--game-dir"), QStringLiteral("--session-stdin"),
                        QStringLiteral("--width") };

        Horizon::LaunchParams params;
        params.resourcesDir = QStringLiteral("/tmp/res");
        params.gameDir = QStringLiteral("/tmp/game");
        params.homeDir = QStringLiteral("/tmp/home");
        params.width = 1280;
        params.height = 720;
        params.fullscreen = true;
        params.useSessionStdin = true;
        params.quickPlayMultiplayer = QStringLiteral("play.example.com");

        const QStringList args = Horizon::buildClientArguments(api, params);
        QVERIFY(args.contains(QStringLiteral("--resources")));
        QVERIFY(args.contains(QStringLiteral("--game-dir")));
        QVERIFY(args.contains(QStringLiteral("--width")));
        QVERIFY(args.contains(QStringLiteral("--session-stdin")));
        // Options not listed in api.options must NOT be emitted
        QVERIFY(!args.contains(QStringLiteral("--home")));
        QVERIFY(!args.contains(QStringLiteral("--height")));
        QVERIFY(!args.contains(QStringLiteral("--fullscreen")));
        QVERIFY(!args.contains(QStringLiteral("--quickPlayMultiplayer")));
    }

    void test_buildPrepareArguments()
    {
        Horizon::PrepareApiInfo api;
        api.launchApi = QStringLiteral("0.1.1");
        api.options = { QStringLiteral("--check"), QStringLiteral("--prepare"), QStringLiteral("--output"),
                        QStringLiteral("--complete"), QStringLiteral("--progress") };

        Horizon::PrepareParams checkParams;
        checkParams.checkOnly = true;
        checkParams.outputDir = QStringLiteral("/tmp/prep");
        QCOMPARE(Horizon::buildPrepareArguments(api, checkParams),
                 (QStringList{ QStringLiteral("--check"), QStringLiteral("--output"), QStringLiteral("/tmp/prep") }));

        Horizon::PrepareParams prepParams;
        prepParams.prepare = true;
        prepParams.complete = true;
        prepParams.progressJson = true;
        prepParams.outputDir = QStringLiteral("/tmp/prep");
        const QStringList prepArgs = Horizon::buildPrepareArguments(api, prepParams);
        QVERIFY(prepArgs.contains(QStringLiteral("--prepare")));
        QVERIFY(prepArgs.contains(QStringLiteral("--complete")));
        QVERIFY(prepArgs.contains(QStringLiteral("--progress")));
        QVERIFY(prepArgs.contains(QStringLiteral("json")));
    }

    void test_buildSessionJson()
    {
        auto session = std::make_shared<AuthSession>();
        session->player_name = QStringLiteral("Alex");
        session->uuid = QStringLiteral("069a79f444e94726a5befca90e38aaf5");
        session->access_token = QStringLiteral("secret-token-value");
        session->user_type = QStringLiteral("msa");

        const QByteArray json = Horizon::buildSessionJson(session);
        const QJsonObject obj = QJsonDocument::fromJson(json).object();
        QCOMPARE(obj.value(QStringLiteral("name")).toString(), QStringLiteral("Alex"));
        QCOMPARE(obj.value(QStringLiteral("uuid")).toString(), QStringLiteral("069a79f444e94726a5befca90e38aaf5"));
        QCOMPARE(obj.value(QStringLiteral("access_token")).toString(), QStringLiteral("secret-token-value"));
        QCOMPARE(obj.value(QStringLiteral("user_type")).toString(), QStringLiteral("msa"));
    }

    void test_progressAndCrashReport()
    {
        auto ev1 = Horizon::parseProgressJsonLine(R"({"message":"Generating tables","unknown":123})");
        QVERIFY(ev1.has_value());
        QCOMPARE(*ev1->message, QStringLiteral("Generating tables"));

        auto ev2 = Horizon::parseProgressJsonLine(R"({"fraction":0.5})");
        QVERIFY(ev2.has_value());
        QCOMPARE(*ev2->fraction, 0.5);

        auto ev3 = Horizon::parseProgressJsonLine(R"({"error":"Missing server jar"})");
        QVERIFY(ev3.has_value());
        QCOMPARE(*ev3->error, QStringLiteral("Missing server jar"));

        QVERIFY(!Horizon::parseProgressJsonLine("not json").has_value());
        QVERIFY(!Horizon::parseProgressJsonLine(R"({"unrelated":"x"})").has_value());

        const QStringList stderrLines = {
            QStringLiteral("thread 'main' panicked"),
            QStringLiteral("Horizon: crash report saved to /tmp/inst/crash-reports/crash-2026.txt"),
        };
        const QString crashPath = Horizon::extractCrashReportPath(stderrLines);
        QCOMPARE(crashPath, QStringLiteral("/tmp/inst/crash-reports/crash-2026.txt"));
        QVERIFY(Horizon::describeExitCode(101, crashPath).contains(crashPath));
        QVERIFY(Horizon::describeExitCode(2).contains(QStringLiteral("exit code 2")));
    }

    void test_mockExecutableProbeAndBuildResolution()
    {
#if defined(Q_OS_UNIX)
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString nested = tempDir.filePath(QStringLiteral("horizon-pkg"));
        QVERIFY(QDir().mkpath(nested));

        const QString clientPath = nested + QStringLiteral("/horizon-client");
        const QString preparePath = nested + QStringLiteral("/horizon-prepare");
        const QString lockPath = nested + QStringLiteral("/research-lock.json");

        {
            QFile f(clientPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("#!/bin/sh\n"
                    "if [ \"$1\" = \"--launch-api\" ]; then\n"
                    "  echo '{\"launch_api\":\"0.1.1\",\"horizon\":\"mock\",\"minecraft\":\"26.3\",\"options\":[{\"name\":\"--session-stdin\",\"value\":null}]}'\n"
                    "  exit 0\n"
                    "fi\n"
                    "exit 0\n");
            f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        }
        {
            QFile f(preparePath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("#!/bin/sh\n"
                    "echo '{\"launch_api\":\"0.1.1\",\"horizon\":\"mock\",\"minecraft\":\"26.3\",\"java_major\":25,\"schema\":1,\"output_version\":1,\"options\":[{\"name\":\"--check\",\"value\":null}]}'\n");
            f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        }
        {
            QFile f(lockPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({"minecraft":{"version":"26.3","manifest_sha1":"abc","client_sha1":"def","server_sha1":"ghi","java_major":25}})");
        }

        auto build = Horizon::resolveBuildInDirectory(tempDir.path(), QStringLiteral("nightly"), QStringLiteral("Mock"), {});
        QVERIFY(build.has_value());
        QVERIFY(build->isValid());

        QString err;
        auto clientApi = Horizon::probeClientLaunchApi(build->clientExe, &err);
        QVERIFY2(clientApi.has_value(), qPrintable(err));
        QCOMPARE(clientApi->horizonVersion, QStringLiteral("mock"));

        auto prepareApi = Horizon::probePrepareLaunchApi(build->prepareExe, &err);
        QVERIFY2(prepareApi.has_value(), qPrintable(err));
        QCOMPARE(prepareApi->javaMajor, 25);
#endif
    }

    void test_authorizeLaunchSession()
    {
        Horizon::ClientApiInfo api;
        api.launchApi = QStringLiteral("0.1.1");
        api.options = { QStringLiteral("--session-stdin"), QStringLiteral("--developer-single-player") };

        // Null session rejected
        QVERIFY(!Horizon::authorizeLaunchSession(nullptr, false, api).allowed);

        // Online MSA session allowed with --session-stdin
        auto msaSession = std::make_shared<AuthSession>();
        msaSession->launchMode = LaunchMode::Normal;
        msaSession->user_type = QStringLiteral("msa");
        msaSession->access_token = QStringLiteral("token");
        const auto msaRes = Horizon::authorizeLaunchSession(msaSession, true, api);
        QVERIFY(msaRes.allowed);
        QVERIFY(msaRes.useOnlineSessionStdin);
        QVERIFY(!msaRes.useOfflineSinglePlayer);

        // MSA session missing token rejected
        auto missingToken = std::make_shared<AuthSession>();
        missingToken->launchMode = LaunchMode::Normal;
        missingToken->user_type = QStringLiteral("msa");
        QVERIFY(!Horizon::authorizeLaunchSession(missingToken, true, api).allowed);

        // Demo mode rejected even if verified account exists
        auto demoSession = std::make_shared<AuthSession>();
        demoSession->MakeDemo(QStringLiteral("Player"), QStringLiteral("00000000000000000000000000000000"));
        QVERIFY(!Horizon::authorizeLaunchSession(demoSession, true, api).allowed);

        // Offline mode rejected without verified owning account
        auto offlineSession = std::make_shared<AuthSession>();
        offlineSession->MakeOffline(QStringLiteral("Player"));
        offlineSession->launchMode = LaunchMode::Offline;
        QVERIFY(!Horizon::authorizeLaunchSession(offlineSession, false, api).allowed);

        // Offline mode allowed with verified owning account
        const auto offlineOk = Horizon::authorizeLaunchSession(offlineSession, true, api);
        QVERIFY(offlineOk.allowed);
        QVERIFY(!offlineOk.useOnlineSessionStdin);
        QVERIFY(offlineOk.useOfflineSinglePlayer);

        // Online MSA rejected if client lacks --session-stdin
        Horizon::ClientApiInfo noStdinApi;
        noStdinApi.launchApi = QStringLiteral("0.1.1");
        noStdinApi.options = { QStringLiteral("--developer-single-player") };
        QVERIFY(!Horizon::authorizeLaunchSession(msaSession, true, noStdinApi).allowed);
    }
};

QTEST_GUILESS_MAIN(HorizonLaunchApiTest)
#include "HorizonLaunchApi_test.moc"
