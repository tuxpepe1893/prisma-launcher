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

#include "HorizonPage.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "horizon/HorizonBuildManager.h"
#include "horizon/HorizonConfig.h"
#include "settings/SettingsObject.h"

HorizonPage::HorizonPage(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("horizonPage"));

    auto* mainLayout = new QVBoxLayout(this);

    auto* runtimeGroup = new QGroupBox(tr("Horizon Runtime (Minecraft in Rust)"), this);
    auto* form = new QFormLayout(runtimeGroup);

    m_releaseTagEdit = new QLineEdit(runtimeGroup);
    m_releaseTagEdit->setPlaceholderText(QString::fromLatin1(Horizon::DEFAULT_RELEASE_TAG));
    form->addRow(tr("Release tag:"), m_releaseTagEdit);

    m_autoUpdateCheck = new QCheckBox(tr("Automatically check for Horizon updates on launch"), runtimeGroup);
    form->addRow(m_autoUpdateCheck);

    auto* buildRow = new QHBoxLayout();
    m_customBuildEdit = new QLineEdit(runtimeGroup);
    m_customBuildEdit->setPlaceholderText(tr("Leave empty to download and manage automatically"));
    m_browseBuildBtn = new QPushButton(tr("Browse..."), runtimeGroup);
    buildRow->addWidget(m_customBuildEdit);
    buildRow->addWidget(m_browseBuildBtn);
    form->addRow(tr("Custom build folder:"), buildRow);

    auto* resRow = new QHBoxLayout();
    m_customResourcesEdit = new QLineEdit(runtimeGroup);
    m_customResourcesEdit->setPlaceholderText(tr("Leave empty to prepare automatically"));
    m_browseResourcesBtn = new QPushButton(tr("Browse..."), runtimeGroup);
    resRow->addWidget(m_customResourcesEdit);
    resRow->addWidget(m_browseResourcesBtn);
    form->addRow(tr("Custom resources folder:"), resRow);

    m_statusLabel = new QLabel(runtimeGroup);
    m_statusLabel->setWordWrap(true);
    form->addRow(tr("Cached build:"), m_statusLabel);

    mainLayout->addWidget(runtimeGroup);

    m_infoLabel = new QLabel(
        tr("Horizon is an open-source rewrite of Minecraft: Java Edition %1 in Rust "
           "(<a href=\"%2\">%2</a>). It prepares game resources from your own Minecraft copy "
           "and launches natively without a JVM.")
            .arg(QString::fromLatin1(Horizon::DEFAULT_MC_VERSION), QString::fromLatin1(Horizon::HOMEPAGE_URL)),
        this);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setOpenExternalLinks(true);
    mainLayout->addWidget(m_infoLabel);
    mainLayout->addStretch();

    connect(m_browseBuildBtn, &QPushButton::clicked, this, [this]() {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Select Horizon Build Folder"), m_customBuildEdit->text());
        if (!dir.isEmpty()) {
            m_customBuildEdit->setText(dir);
        }
    });
    connect(m_browseResourcesBtn, &QPushButton::clicked, this, [this]() {
        const QString dir =
            QFileDialog::getExistingDirectory(this, tr("Select Horizon Prepared Resources Folder"), m_customResourcesEdit->text());
        if (!dir.isEmpty()) {
            m_customResourcesEdit->setText(dir);
        }
    });
    connect(m_releaseTagEdit, &QLineEdit::textChanged, this, [this]() { updateCachedStatus(); });

    loadSettings();
}

void HorizonPage::loadSettings()
{
    auto s = APPLICATION->settings();
    m_releaseTagEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_RELEASE_TAG)).toString());
    m_autoUpdateCheck->setChecked(s->get(QString::fromLatin1(Horizon::SETTING_AUTO_UPDATE)).toBool());
    m_customBuildEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_CUSTOM_BUILD_PATH)).toString());
    m_customResourcesEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_CUSTOM_RESOURCES_PATH)).toString());
    updateCachedStatus();
}

void HorizonPage::applySettings()
{
    auto s = APPLICATION->settings();
    s->set(QString::fromLatin1(Horizon::SETTING_ENABLED), true);
    const QString tag = m_releaseTagEdit->text().trimmed();
    s->set(QString::fromLatin1(Horizon::SETTING_RELEASE_TAG),
           tag.isEmpty() ? QString::fromLatin1(Horizon::DEFAULT_RELEASE_TAG) : tag);
    s->set(QString::fromLatin1(Horizon::SETTING_AUTO_UPDATE), m_autoUpdateCheck->isChecked());
    s->set(QString::fromLatin1(Horizon::SETTING_CUSTOM_BUILD_PATH), m_customBuildEdit->text().trimmed());
    s->set(QString::fromLatin1(Horizon::SETTING_CUSTOM_RESOURCES_PATH), m_customResourcesEdit->text().trimmed());
}

void HorizonPage::updateCachedStatus()
{
    const QString tag = m_releaseTagEdit->text().trimmed().isEmpty() ? QString::fromLatin1(Horizon::DEFAULT_RELEASE_TAG)
                                                                     : m_releaseTagEdit->text().trimmed();
    if (auto cached = Horizon::loadCachedBuild(Horizon::defaultBuildsDir(), tag)) {
        m_statusLabel->setText(
            tr("%1 (%2)").arg(cached->releaseName.isEmpty() ? tag : cached->releaseName, cached->buildDir));
    } else {
        m_statusLabel->setText(tr("Not downloaded yet (will download automatically on first launch)"));
    }
}

bool HorizonPage::apply()
{
    applySettings();
    return true;
}

void HorizonPage::retranslate()
{
    // Constructed strings are initialized with tr() in constructor.
}
