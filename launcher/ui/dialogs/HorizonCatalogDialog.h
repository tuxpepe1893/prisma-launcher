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

#include <QDialog>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QStringList>

#include "horizon/HorizonCatalog.h"
#include "net/NetJob.h"

class MinecraftInstance;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;

class HorizonCatalogDialog : public QDialog {
    Q_OBJECT

   public:
    explicit HorizonCatalogDialog(MinecraftInstance* instance,
                                  QStringList allowedKinds,
                                  const QString& title,
                                  QWidget* parent = nullptr);
    ~HorizonCatalogDialog() override = default;

    bool installedAny() const { return m_installedAny; }

   private:
    void fetchCatalog();
    void applyFilters();
    void updateDetails();
    void installSelected();
    void requestIcon(const QString& projectId, const QString& iconUrl);
    void enableHorizonMod(const QString& modId);

    MinecraftInstance* m_instance = nullptr;
    QStringList m_allowedKinds;
    QList<Horizon::CatalogProject> m_allProjects;
    QList<Horizon::CatalogProject> m_filteredProjects;
    QHash<QString, QIcon> m_iconCache;
    QHash<QString, bool> m_pendingIcons;
    NetJob::Ptr m_fetchJob;
    bool m_installedAny = false;

    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_kindCombo = nullptr;
    QComboBox* m_sortCombo = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QLabel* m_statusLabel = nullptr;
    QListWidget* m_listWidget = nullptr;
    QTextBrowser* m_detailsBrowser = nullptr;
    QComboBox* m_versionCombo = nullptr;
    QPushButton* m_installButton = nullptr;
};
