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
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#include "horizon/HorizonCatalog.h"
#include "minecraft/mod/tasks/LocalShaderPackParseTask.h"

class HorizonCatalogTest : public QObject {
    Q_OBJECT
   private slots:
    void test_parseCatalogIndex()
    {
        const QByteArray sample = R"({
            "schema": 1,
            "generated": "2026-12-10T18:55:01Z",
            "projects": [
                {
                    "id": "additional_lights",
                    "kind": "mod",
                    "name": "Additional Lights",
                    "summary": "80 decorative lamps and torches.",
                    "authors": ["mgen256", "AdLf0208"],
                    "license": "MIT",
                    "categories": ["decoration"],
                    "tags": ["lighting", "blocks"],
                    "downloads": 150,
                    "stars": 12,
                    "versions": [
                        {
                            "version": "3.1.4",
                            "published": "2026-11-09",
                            "api": "0.2",
                            "game": "26.3",
                            "file": {
                                "name": "additional_lights.hmod",
                                "url": "https://example.invalid/additional_lights.hmod",
                                "size": 262863,
                                "sha256": "9fc4f2f9e2a259d475202749c269673301da13a9d2ff0cec6346947becaacb83"
                            }
                        }
                    ]
                },
                {
                    "id": "alvorada",
                    "kind": "shader",
                    "name": "Alvorada",
                    "summary": "Shader for Horizon",
                    "authors": ["Fooyer"],
                    "categories": ["shadows"],
                    "tags": ["shader"],
                    "downloads": 420,
                    "stars": 45,
                    "versions": [
                        {
                            "version": "1.6.3",
                            "published": "2026-11-23",
                            "file": {
                                "name": "alvorada-1.6.3.hshader",
                                "url": "https://example.invalid/alvorada-1.6.3.hshader",
                                "size": 132686,
                                "sha256": "3e578f5b16437479b17f162497e48ee04b92b956e0b06f75e5dbe7a1b4c63bbf"
                            }
                        }
                    ]
                }
            ]
        })";

        QString err;
        auto parsed = Horizon::parseCatalogIndex(sample, &err);
        QVERIFY2(parsed.has_value(), qPrintable(err));
        QCOMPARE(parsed->size(), 2);
        QCOMPARE(parsed->at(0).id, QStringLiteral("additional_lights"));
        QCOMPARE(parsed->at(0).versions.first().file.name, QStringLiteral("additional_lights.hmod"));
        QCOMPARE(parsed->at(1).kind, QStringLiteral("shader"));

        QVERIFY(!Horizon::parseCatalogIndex("{invalid", &err).has_value());
        QVERIFY(!Horizon::parseCatalogIndex(R"({"schema":1})", &err).has_value());
    }

    void test_installSubdirAndFilters()
    {
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("mod")), QStringLiteral("horizon-mods"));
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("native-mod")), QStringLiteral("horizon-mods"));
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("shader")), QStringLiteral("shaderpacks"));
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("shaderpack")), QStringLiteral("shaderpacks"));
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("resourcepack")), QStringLiteral("resourcepacks"));
        QCOMPARE(Horizon::installSubdirForKind(QStringLiteral("datapack")), QStringLiteral("datapacks"));

        Horizon::CatalogProject p1;
        p1.id = QStringLiteral("a");
        p1.kind = QStringLiteral("mod");
        p1.name = QStringLiteral("Alpha Mod");
        p1.authors = { QStringLiteral("Alice") };
        p1.categories = { QStringLiteral("utility") };
        p1.downloads = 10;
        p1.stars = 5;

        Horizon::CatalogProject p2;
        p2.id = QStringLiteral("b");
        p2.kind = QStringLiteral("native-mod");
        p2.name = QStringLiteral("Beta Native");
        p2.authors = { QStringLiteral("Bob") };
        p2.tags = { QStringLiteral("performance") };
        p2.downloads = 200;
        p2.stars = 2;

        const QList<Horizon::CatalogProject> all{ p1, p2 };
        const auto mods = Horizon::filterCatalogProjects(all, { QStringLiteral("mod"), QStringLiteral("native-mod") }, QString(),
                                                         QString(), Horizon::CatalogSort::Downloads);
        QCOMPARE(mods.size(), 2);
        QCOMPARE(mods.first().id, QStringLiteral("b"));

        const auto byStars = Horizon::filterCatalogProjects(all, {}, QString(), QString(), Horizon::CatalogSort::Stars);
        QCOMPARE(byStars.first().id, QStringLiteral("a"));

        const auto byTag = Horizon::filterCatalogProjects(all, {}, QStringLiteral("performance"));
        QCOMPARE(byTag.size(), 1);
        QCOMPARE(byTag.first().id, QStringLiteral("b"));

        const auto byCat = Horizon::filterCatalogProjects(all, {}, QString(), QStringLiteral("utility"));
        QCOMPARE(byCat.size(), 1);
        QCOMPARE(byCat.first().id, QStringLiteral("a"));
    }

    void test_hshaderValidation()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString hshaderPath = dir.filePath(QStringLiteral("alvorada-1.6.3.hshader"));
        QFile f(hshaderPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("hshader-stub");
        f.close();

        QVERIFY(ShaderPackUtils::validate(QFileInfo(hshaderPath)));
    }
};

QTEST_GUILESS_MAIN(HorizonCatalogTest)
#include "HorizonCatalog_test.moc"
