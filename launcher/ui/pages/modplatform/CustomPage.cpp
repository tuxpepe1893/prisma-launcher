// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Modified 2026 by Prisma Launcher Contributors.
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "CustomPage.h"
#include "ui_CustomPage.h"

#include <QLabel>
#include <QRadioButton>
#include <QTabBar>
#include <QtAssert>
#include <utility>

#include "Application.h"
#include "Filter.h"
#include "horizon/HorizonConfig.h"
#include "minecraft/ModLoaderType.h"
#include "minecraft/VanillaInstanceCreationTask.h"
#include "ui/dialogs/NewInstanceDialog.h"

namespace {
class HorizonGameVersion final : public BaseVersion {
   public:
    QString descriptor() const override { return QString::fromLatin1(Horizon::DEFAULT_MC_VERSION); }
    QString name() const override { return QStringLiteral("Horizon %1").arg(QString::fromLatin1(Horizon::DEFAULT_MC_VERSION)); }
    QString typeString() const override { return QObject::tr("Release"); }
};
}  // namespace

CustomPage::CustomPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_dialog(dialog), m_ui(new Ui::CustomPage)
{
    m_ui->setupUi(this);

    auto* horizonInfoLabel = new QLabel(
        tr("Create a new Horizon %1 instance.\n\n"
           "Horizon uses the native Rust client/server runtime and does not require downloading legacy version metadata from external "
           "metadata servers. Required game files are verified and prepared when launching with an authorized Microsoft account.")
            .arg(QString::fromLatin1(Horizon::DEFAULT_MC_VERSION)),
        m_ui->content);
    horizonInfoLabel->setWordWrap(true);
    m_ui->verticalLayout_3->insertWidget(0, horizonInfoLabel);

    m_ui->versionList->hide();
    m_ui->label->hide();
    m_ui->releaseFilter->hide();
    m_ui->snapshotFilter->hide();
    m_ui->betaFilter->hide();
    m_ui->alphaFilter->hide();
    m_ui->experimentsFilter->hide();
    m_ui->refreshBtn->hide();

    // Horizon does not use Java mod loaders (Forge/NeoForge/Fabric/Quilt/LiteLoader).
    m_selectedLoaderVersion = nullptr;
    m_selectedLoader = ModLoaderType::Invalid;
    m_ui->line->hide();
    m_ui->loaderLabel->hide();
    m_ui->loaderVersionList->hide();
    m_ui->loaderRefreshBtn->hide();
}

void CustomPage::openedImpl()
{
    if (!m_initialized) {
        m_selectedVersion = std::make_shared<HorizonGameVersion>();
        m_initialized = true;
    }
    suggestCurrent();
}

void CustomPage::refresh()
{
    suggestCurrent();
}

void CustomPage::loaderRefresh()
{
    if (!m_selectedLoader.isValid()) {
        return;
    }
    m_ui->loaderVersionList->loadList(true);
}

void CustomPage::filterChanged()
{
    QStringList out;
    if (m_ui->alphaFilter->isChecked()) {
        out << "(alpha)";
    }
    if (m_ui->betaFilter->isChecked()) {
        out << "(beta)";
    }
    if (m_ui->snapshotFilter->isChecked()) {
        out << "(snapshot)";
    }
    if (m_ui->releaseFilter->isChecked()) {
        out << "(release)";
    }
    if (m_ui->experimentsFilter->isChecked()) {
        out << "(experiment)";
    }
    auto regexp = out.join('|');
    m_ui->versionList->setFilter(BaseVersionList::TypeRole, Filters::regexp(QRegularExpression(regexp)));
}

void CustomPage::updateLoaderList()
{
    if (m_selectedVersion == nullptr) {
        // HACK: empty the list
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");
        m_ui->loaderVersionList->setEmptyString(tr("No Minecraft version is selected."));
        m_ui->loaderVersionList->setEmptyMode(VersionListView::String);
        return;
    }

    if (m_selectedLoader.isValid()) {
        m_ui->loaderVersionList->setEmptyString(
            tr("No versions are currently available for Minecraft %1.").arg(m_selectedVersion->descriptor()));
        if (const auto minGameVersion = m_selectedLoader.minGameVersion();
            minGameVersion.has_value() && Version(m_selectedVersion->descriptor()) < minGameVersion.value()) {
            // HACK: empty the list
            m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");
        } else {
            m_ui->loaderVersionList->setExactIfPresentFilter(BaseVersionList::ParentVersionRole, m_selectedVersion->descriptor());
        }
        m_ui->loaderVersionList->selectRecommended();
    } else {
        // HACK: empty the list
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");
        m_ui->loaderVersionList->setEmptyString(tr("No mod loader is selected."));
        m_ui->loaderVersionList->setEmptyMode(VersionListView::String);
    }
}

CustomPage::~CustomPage()
{
    delete m_ui;
}

bool CustomPage::shouldDisplay() const
{
    return true;
}

void CustomPage::retranslate()
{
    m_ui->retranslateUi(this);
}

void CustomPage::suggestCurrent()
{
    if (!isOpened) {
        return;
    }

    if (!m_selectedVersion) {
        m_dialog->setSuggestedPack();
        return;
    }

    // There isn't a selected version if the version list is empty
    if (m_selectedLoaderVersion == nullptr) {
        m_dialog->setSuggestedPack(QStringLiteral("Horizon %1").arg(m_selectedVersion->descriptor()),
                                   new VanillaCreationTask(m_selectedVersion));
    } else {
        QString suggestedName = QString("%1 %2").arg(m_selectedVersion->descriptor(), m_selectedLoader.displayName());
        const auto componentId = m_selectedLoader.componentId();
        Q_ASSERT(componentId.has_value());
        m_dialog->setSuggestedPack(suggestedName, new VanillaCreationTask(m_selectedVersion, componentId.value(), m_selectedLoaderVersion));
    }
    m_dialog->setSuggestedIcon("default");
}

void CustomPage::setSelectedVersion(BaseVersion::Ptr version)
{
    m_selectedVersion = std::move(version);
    suggestCurrent();
    updateLoaderList();
}

void CustomPage::setSelectedLoaderVersion(BaseVersion::Ptr version)
{
    m_selectedLoaderVersion = std::move(version);
    suggestCurrent();
}
