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

#include "HorizonCatalog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

namespace Horizon {

namespace {

QStringList parseStringList(const QJsonArray& arr)
{
    QStringList out;
    out.reserve(arr.size());
    for (const auto& val : arr) {
        if (val.isString()) {
            const QString s = val.toString().trimmed();
            if (!s.isEmpty()) {
                out.append(s);
            }
        }
    }
    return out;
}

}  // namespace

std::optional<QList<CatalogProject>> parseCatalogIndex(const QByteArray& json, QString* errorOut)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Invalid Horizon catalog JSON: %1").arg(parseError.errorString());
        }
        return std::nullopt;
    }

    const QJsonObject root = doc.object();
    const QJsonValue projectsVal = root.value(QStringLiteral("projects"));
    if (!projectsVal.isArray()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Horizon catalog JSON is missing 'projects' array.");
        }
        return std::nullopt;
    }

    QList<CatalogProject> projects;
    const QJsonArray projectsArr = projectsVal.toArray();
    projects.reserve(projectsArr.size());

    for (const auto& pVal : projectsArr) {
        if (!pVal.isObject()) {
            continue;
        }
        const QJsonObject obj = pVal.toObject();
        CatalogProject proj;
        proj.id = obj.value(QStringLiteral("id")).toString().trimmed();
        proj.kind = obj.value(QStringLiteral("kind")).toString().trimmed();
        proj.name = obj.value(QStringLiteral("name")).toString().trimmed();
        if (proj.id.isEmpty() || proj.kind.isEmpty() || proj.name.isEmpty()) {
            continue;
        }
        proj.summary = obj.value(QStringLiteral("summary")).toString();
        proj.description = obj.value(QStringLiteral("description")).toString();
        proj.authors = parseStringList(obj.value(QStringLiteral("authors")).toArray());
        proj.license = obj.value(QStringLiteral("license")).toString();
        proj.source = obj.value(QStringLiteral("source")).toString();
        proj.iconUrl = obj.value(QStringLiteral("icon")).toString();
        proj.categories = parseStringList(obj.value(QStringLiteral("categories")).toArray());
        proj.tags = parseStringList(obj.value(QStringLiteral("tags")).toArray());
        proj.downloads = obj.value(QStringLiteral("downloads")).toInteger(0);
        proj.stars = obj.value(QStringLiteral("stars")).toInteger(0);

        const QJsonArray versionsArr = obj.value(QStringLiteral("versions")).toArray();
        for (const auto& vVal : versionsArr) {
            if (!vVal.isObject()) {
                continue;
            }
            const QJsonObject vObj = vVal.toObject();
            const QJsonObject fObj = vObj.value(QStringLiteral("file")).toObject();

            CatalogVersion ver;
            ver.version = vObj.value(QStringLiteral("version")).toString();
            ver.published = vObj.value(QStringLiteral("published")).toString();
            ver.changelog = vObj.value(QStringLiteral("changelog")).toString();
            ver.api = vObj.value(QStringLiteral("api")).toString();
            ver.game = vObj.value(QStringLiteral("game")).toString();
            ver.side = vObj.value(QStringLiteral("side")).toString();
            ver.capabilities = parseStringList(vObj.value(QStringLiteral("capabilities")).toArray());
            ver.file.name = fObj.value(QStringLiteral("name")).toString();
            ver.file.url = fObj.value(QStringLiteral("url")).toString();
            ver.file.size = fObj.value(QStringLiteral("size")).toInteger(0);
            ver.file.sha256 = fObj.value(QStringLiteral("sha256")).toString().toLower();

            if (!ver.file.name.isEmpty() && !ver.file.url.isEmpty()) {
                proj.versions.append(std::move(ver));
            }
        }

        if (!proj.versions.isEmpty()) {
            projects.append(std::move(proj));
        }
    }

    return projects;
}

QString installSubdirForKind(const QString& kind)
{
    if (kind == QStringLiteral("mod") || kind == QStringLiteral("native-mod")) {
        return QStringLiteral("horizon-mods");
    }
    if (kind == QStringLiteral("shader") || kind == QStringLiteral("shaderpack")) {
        return QStringLiteral("shaderpacks");
    }
    if (kind == QStringLiteral("resourcepack")) {
        return QStringLiteral("resourcepacks");
    }
    if (kind == QStringLiteral("datapack")) {
        return QStringLiteral("datapacks");
    }
    return {};
}

QString readableKindName(const QString& kind)
{
    if (kind == QStringLiteral("mod")) {
        return QStringLiteral("Mod (.hmod)");
    }
    if (kind == QStringLiteral("native-mod")) {
        return QStringLiteral("Native Mod (.hmod)");
    }
    if (kind == QStringLiteral("shader")) {
        return QStringLiteral("Horizon Shader (.hshader)");
    }
    if (kind == QStringLiteral("shaderpack")) {
        return QStringLiteral("Shader Pack (.zip)");
    }
    if (kind == QStringLiteral("resourcepack")) {
        return QStringLiteral("Resource Pack (.zip)");
    }
    if (kind == QStringLiteral("datapack")) {
        return QStringLiteral("Data Pack (.zip)");
    }
    if (kind == QStringLiteral("modpack")) {
        return QStringLiteral("Modpack");
    }
    return kind;
}

QList<CatalogProject> filterCatalogProjects(const QList<CatalogProject>& projects,
                                            const QStringList& allowedKinds,
                                            const QString& query,
                                            const QString& category,
                                            CatalogSort sort)
{
    const QString trimmedQuery = query.trimmed();
    const QString trimmedCategory = category.trimmed();
    QList<CatalogProject> filtered;
    filtered.reserve(projects.size());

    for (const auto& proj : projects) {
        if (!allowedKinds.isEmpty() && !allowedKinds.contains(proj.kind)) {
            continue;
        }
        if (!trimmedCategory.isEmpty() && !proj.categories.contains(trimmedCategory, Qt::CaseInsensitive)) {
            continue;
        }
        if (!trimmedQuery.isEmpty()) {
            const bool matches = proj.name.contains(trimmedQuery, Qt::CaseInsensitive) ||
                                 proj.id.contains(trimmedQuery, Qt::CaseInsensitive) ||
                                 proj.summary.contains(trimmedQuery, Qt::CaseInsensitive) ||
                                 proj.authors.join(QLatin1Char(' ')).contains(trimmedQuery, Qt::CaseInsensitive) ||
                                 proj.tags.join(QLatin1Char(' ')).contains(trimmedQuery, Qt::CaseInsensitive);
            if (!matches) {
                continue;
            }
        }
        filtered.append(proj);
    }

    std::sort(filtered.begin(), filtered.end(), [sort](const CatalogProject& a, const CatalogProject& b) {
        switch (sort) {
            case CatalogSort::Downloads:
                if (a.downloads != b.downloads) {
                    return a.downloads > b.downloads;
                }
                break;
            case CatalogSort::Stars:
                if (a.stars != b.stars) {
                    return a.stars > b.stars;
                }
                break;
            case CatalogSort::Updated: {
                const QString da = a.versions.isEmpty() ? QString() : a.versions.first().published;
                const QString db = b.versions.isEmpty() ? QString() : b.versions.first().published;
                if (da != db) {
                    return da > db;
                }
                break;
            }
            case CatalogSort::Name:
                break;
        }
        return QString::compare(a.name, b.name, Qt::CaseInsensitive) < 0;
    });

    return filtered;
}

}  // namespace Horizon
