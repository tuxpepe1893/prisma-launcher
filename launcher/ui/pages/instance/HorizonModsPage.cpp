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

#include "HorizonModsPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "DesktopServices.h"
#include "FileSystem.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/dialogs/HorizonCatalogDialog.h"

HorizonModsPage::HorizonModsPage(MinecraftInstance* instance, QWidget* parent)
    : QWidget(parent), m_instance(instance)
{
    setObjectName(QStringLiteral("horizonModsPage"));

    auto* mainLayout = new QVBoxLayout(this);

    auto* infoLabel = new QLabel(
        tr("Manage Horizon <code>.hmod</code> mods in <code>horizon-mods/</code>. "
           "Browse Horizon mods at <a href=\"https://playhorizon.dev/mods\">playhorizon.dev/mods</a>."),
        this);
    infoLabel->setWordWrap(true);
    infoLabel->setOpenExternalLinks(true);
    mainLayout->addWidget(infoLabel);

    auto* contentRow = new QHBoxLayout();
    m_list = new QListWidget(this);
    m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    contentRow->addWidget(m_list, 1);

    auto* btnCol = new QVBoxLayout();
    auto* downloadBtn = new QPushButton(tr("Download Mods..."), this);
    auto* browseAllBtn = new QPushButton(tr("Browse All Horizon Content..."), this);
    auto* addBtn = new QPushButton(tr("Add .hmod..."), this);
    auto* removeBtn = new QPushButton(tr("Remove"), this);
    auto* browseBtn = new QPushButton(tr("Open playhorizon.dev"), this);
    auto* folderBtn = new QPushButton(tr("View Folder"), this);
    auto* refreshBtn = new QPushButton(tr("Refresh"), this);

    btnCol->addWidget(downloadBtn);
    btnCol->addWidget(browseAllBtn);
    btnCol->addSpacing(8);
    btnCol->addWidget(addBtn);
    btnCol->addWidget(removeBtn);
    btnCol->addSpacing(8);
    btnCol->addWidget(browseBtn);
    btnCol->addWidget(folderBtn);
    btnCol->addWidget(refreshBtn);
    btnCol->addStretch();
    contentRow->addLayout(btnCol);

    mainLayout->addLayout(contentRow, 1);

    connect(downloadBtn, &QPushButton::clicked, this, [this]() {
        downloadFromHorizon({ QStringLiteral("mod"), QStringLiteral("native-mod") }, tr("Download Horizon Mods"));
    });
    connect(browseAllBtn, &QPushButton::clicked, this, [this]() {
        downloadFromHorizon({ QStringLiteral("mod"), QStringLiteral("native-mod"), QStringLiteral("shader"),
                              QStringLiteral("shaderpack"), QStringLiteral("resourcepack"), QStringLiteral("datapack") },
                            tr("Browse Horizon Content Catalog"));
    });
    connect(addBtn, &QPushButton::clicked, this, &HorizonModsPage::addModFiles);
    connect(removeBtn, &QPushButton::clicked, this, &HorizonModsPage::removeSelectedMods);
    connect(browseBtn, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://playhorizon.dev/mods")));
    });
    connect(folderBtn, &QPushButton::clicked, this, [this]() {
        FS::ensureFolderPathExists(modsDirPath());
        DesktopServices::openPath(modsDirPath());
    });
    connect(refreshBtn, &QPushButton::clicked, this, &HorizonModsPage::refreshList);
    connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem*) {
        if (!m_loading) {
            saveEnabledState();
        }
    });
}

QString HorizonModsPage::modsDirPath() const
{
    return FS::PathCombine(m_instance->gameRoot(), QStringLiteral("horizon-mods"));
}

QString HorizonModsPage::modsConfigPath() const
{
    return FS::PathCombine(m_instance->gameRoot(), QStringLiteral("horizon-mods.txt"));
}

void HorizonModsPage::openedImpl()
{
    refreshList();
}

void HorizonModsPage::refreshList()
{
    m_loading = true;
    m_list->clear();

    QMap<QString, bool> enabledMap;
    QFile cfg(modsConfigPath());
    if (cfg.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!cfg.atEnd()) {
            const QString line = QString::fromUtf8(cfg.readLine()).trimmed();
            if (line.startsWith(QStringLiteral("mod."))) {
                const int colon = line.indexOf(':');
                if (colon > 4) {
                    const QString id = line.mid(4, colon - 4).trimmed();
                    const bool enabled = (line.mid(colon + 1).trimmed().compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
                    enabledMap.insert(id, enabled);
                }
            }
        }
    }

    QDir dir(modsDirPath());
    if (dir.exists()) {
        const auto entries = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo& fi : entries) {
            const bool isHmodFile = fi.isFile() && fi.suffix().compare(QStringLiteral("hmod"), Qt::CaseInsensitive) == 0;
            const bool isHmodDir = fi.isDir() && QFileInfo::exists(FS::PathCombine(fi.absoluteFilePath(), QStringLiteral("horizon-mod.toml")));
            if (!isHmodFile && !isHmodDir) {
                continue;
            }
            const QString modId = isHmodFile ? fi.completeBaseName() : fi.fileName();
            auto* item = new QListWidgetItem(fi.fileName(), m_list);
            item->setData(Qt::UserRole, modId);
            item->setData(Qt::UserRole + 1, fi.absoluteFilePath());
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(enabledMap.value(modId, false) ? Qt::Checked : Qt::Unchecked);
        }
    }

    m_loading = false;
}

void HorizonModsPage::saveEnabledState()
{
    FS::ensureFolderPathExists(m_instance->gameRoot());
    QStringList lines;
    for (int i = 0; i < m_list->count(); ++i) {
        const auto* item = m_list->item(i);
        const QString modId = item->data(Qt::UserRole).toString();
        const bool enabled = (item->checkState() == Qt::Checked);
        lines << QStringLiteral("mod.%1:%2").arg(modId, enabled ? QStringLiteral("true") : QStringLiteral("false"));
    }
    (void)FS::write(modsConfigPath(), (lines.join('\n') + (lines.isEmpty() ? QString() : QStringLiteral("\n"))).toUtf8());
}

void HorizonModsPage::addModFiles()
{
    const QStringList files =
        QFileDialog::getOpenFileNames(this, tr("Add Horizon Mods"), QString(), tr("Horizon Mods (*.hmod);;All Files (*)"));
    if (files.isEmpty()) {
        return;
    }

    FS::ensureFolderPathExists(modsDirPath());
    for (const QString& src : files) {
        QFileInfo fi(src);
        const QString dest = FS::PathCombine(modsDirPath(), fi.fileName());
        QFile::remove(dest);
        QFile::copy(src, dest);
    }
    refreshList();
    // Enable newly added mods by default
    m_loading = true;
    for (const QString& src : files) {
        const QString base = QFileInfo(src).completeBaseName();
        for (int i = 0; i < m_list->count(); ++i) {
            if (m_list->item(i)->data(Qt::UserRole).toString() == base) {
                m_list->item(i)->setCheckState(Qt::Checked);
            }
        }
    }
    m_loading = false;
    saveEnabledState();
}

void HorizonModsPage::removeSelectedMods()
{
    const auto selected = m_list->selectedItems();
    if (selected.isEmpty()) {
        return;
    }
    for (const auto* item : selected) {
        const QString path = item->data(Qt::UserRole + 1).toString();
        FS::deletePath(path);
    }
    refreshList();
    saveEnabledState();
}

void HorizonModsPage::downloadFromHorizon(const QStringList& kinds, const QString& title)
{
    HorizonCatalogDialog dlg(m_instance, kinds, title, this);
    dlg.exec();
    refreshList();
}
