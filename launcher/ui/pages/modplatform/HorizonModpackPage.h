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

#include <QList>
#include <QWidget>

#include "horizon/HorizonCatalog.h"
#include "net/NetJob.h"
#include "ui/pages/BasePage.h"

class NewInstanceDialog;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;

class HorizonModpackPage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit HorizonModpackPage(NewInstanceDialog* dialog, QWidget* parent = nullptr);
    ~HorizonModpackPage() override = default;

    QString displayName() const override { return tr("Horizon"); }
    QIcon icon() const override;
    QString id() const override { return QStringLiteral("horizon"); }
    QString helpPage() const override { return QStringLiteral("Horizon"); }

    void openedImpl() override;

   private:
    void fetchCatalog();
    void applyFilters();
    void updateSelection();

    NewInstanceDialog* m_dialog = nullptr;
    QList<Horizon::CatalogProject> m_allProjects;
    QList<Horizon::CatalogProject> m_filteredProjects;
    NetJob::Ptr m_fetchJob;
    bool m_loaded = false;

    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_scopeCombo = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QLabel* m_statusLabel = nullptr;
    QListWidget* m_listWidget = nullptr;
    QTextBrowser* m_detailsBrowser = nullptr;
    QComboBox* m_versionCombo = nullptr;
};
