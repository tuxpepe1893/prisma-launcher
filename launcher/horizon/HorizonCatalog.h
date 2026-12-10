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

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace Horizon {

inline const QString DEFAULT_CATALOG_INDEX_URL = QStringLiteral("https://horizon-rust.github.io/horizon-mods/index.json");

struct CatalogFile {
    QString name;
    QString url;
    qint64 size = 0;
    QString sha256;
};

struct CatalogVersion {
    QString version;
    QString published;
    QString changelog;
    QString api;
    QString game;
    QString side;
    QStringList capabilities;
    CatalogFile file;
};

struct CatalogProject {
    QString id;
    QString kind;
    QString name;
    QString summary;
    QString description;
    QStringList authors;
    QString license;
    QString source;
    QString iconUrl;
    QStringList categories;
    QStringList tags;
    qint64 downloads = 0;
    qint64 stars = 0;
    QList<CatalogVersion> versions;
};

enum class CatalogSort { Downloads, Stars, Updated, Name };

std::optional<QList<CatalogProject>> parseCatalogIndex(const QByteArray& json, QString* errorOut = nullptr);
QString installSubdirForKind(const QString& kind);
QString readableKindName(const QString& kind);
QList<CatalogProject> filterCatalogProjects(const QList<CatalogProject>& projects,
                                            const QStringList& allowedKinds,
                                            const QString& query,
                                            const QString& category = {},
                                            CatalogSort sort = CatalogSort::Downloads);

}  // namespace Horizon
