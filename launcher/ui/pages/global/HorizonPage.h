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

#include <QWidget>

#include "ui/pages/BasePage.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

class HorizonPage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit HorizonPage(QWidget* parent = nullptr);
    ~HorizonPage() override = default;

    QString displayName() const override { return tr("Horizon"); }
    QIcon icon() const override { return QIcon::fromTheme("minecraft"); }
    QString id() const override { return QStringLiteral("horizon"); }
    QString helpPage() const override { return QStringLiteral("Horizon"); }
    bool apply() override;
    void retranslate() override;

   private:
    void loadSettings();
    void applySettings();
    void updateCachedStatus();

    QLineEdit* m_releaseTagEdit = nullptr;
    QCheckBox* m_autoUpdateCheck = nullptr;
    QLineEdit* m_customBuildEdit = nullptr;
    QPushButton* m_browseBuildBtn = nullptr;
    QLineEdit* m_customResourcesEdit = nullptr;
    QPushButton* m_browseResourcesBtn = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_infoLabel = nullptr;
};
