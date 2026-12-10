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
class QListWidget;
class QListWidgetItem;

class HorizonModsPage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit HorizonModsPage(MinecraftInstance* instance, QWidget* parent = nullptr);
    ~HorizonModsPage() override = default;

    QString displayName() const override { return tr("Horizon Mods"); }
    QIcon icon() const override { return QIcon::fromTheme("loadermods"); }
    QString id() const override { return QStringLiteral("horizon-mods"); }
    QString helpPage() const override { return QStringLiteral("Horizon"); }

    void openedImpl() override;

   private:
    QString modsDirPath() const;
    QString modsConfigPath() const;
    void refreshList();
    void saveEnabledState();
    void addModFiles();
    void removeSelectedMods();
    void downloadFromHorizon(const QStringList& kinds, const QString& title);

    MinecraftInstance* m_instance = nullptr;
    QListWidget* m_list = nullptr;
    bool m_loading = false;
};
