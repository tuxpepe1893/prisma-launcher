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

class MinecraftInstance;
class QCheckBox;
class QGroupBox;
class QLineEdit;
class QPushButton;

class HorizonInstancePage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit HorizonInstancePage(MinecraftInstance* instance, QWidget* parent = nullptr);
    ~HorizonInstancePage() override = default;

    QString displayName() const override { return tr("Horizon"); }
    QIcon icon() const override { return QIcon::fromTheme("minecraft"); }
    QString id() const override { return QStringLiteral("horizon"); }
    QString helpPage() const override { return QStringLiteral("Horizon"); }
    bool apply() override;

   private:
    void loadSettings();
    void updateOverrideState();

    MinecraftInstance* m_instance = nullptr;
    QCheckBox* m_overrideCheck = nullptr;
    QGroupBox* m_settingsGroup = nullptr;
    QLineEdit* m_releaseTagEdit = nullptr;
    QCheckBox* m_autoUpdateCheck = nullptr;
    QLineEdit* m_customBuildEdit = nullptr;
    QPushButton* m_browseBuildBtn = nullptr;
    QLineEdit* m_customResourcesEdit = nullptr;
    QPushButton* m_browseResourcesBtn = nullptr;
};
