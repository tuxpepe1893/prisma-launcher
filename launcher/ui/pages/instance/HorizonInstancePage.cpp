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

#include "HorizonInstancePage.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "horizon/HorizonConfig.h"
#include "minecraft/MinecraftInstance.h"

HorizonInstancePage::HorizonInstancePage(MinecraftInstance* instance, QWidget* parent)
    : QWidget(parent), m_instance(instance)
{
    setObjectName(QStringLiteral("horizonInstancePage"));

    auto* mainLayout = new QVBoxLayout(this);

    m_overrideCheck = new QCheckBox(tr("Override global Horizon settings for this instance"), this);
    mainLayout->addWidget(m_overrideCheck);

    m_settingsGroup = new QGroupBox(tr("Instance Horizon Settings"), this);
    auto* form = new QFormLayout(m_settingsGroup);

    m_releaseTagEdit = new QLineEdit(m_settingsGroup);
    m_releaseTagEdit->setPlaceholderText(QString::fromLatin1(Horizon::DEFAULT_RELEASE_TAG));
    form->addRow(tr("Release tag:"), m_releaseTagEdit);

    m_autoUpdateCheck = new QCheckBox(tr("Automatically check for Horizon updates on launch"), m_settingsGroup);
    form->addRow(m_autoUpdateCheck);

    auto* buildRow = new QHBoxLayout();
    m_customBuildEdit = new QLineEdit(m_settingsGroup);
    m_browseBuildBtn = new QPushButton(tr("Browse..."), m_settingsGroup);
    buildRow->addWidget(m_customBuildEdit);
    buildRow->addWidget(m_browseBuildBtn);
    form->addRow(tr("Custom build folder:"), buildRow);

    auto* resRow = new QHBoxLayout();
    m_customResourcesEdit = new QLineEdit(m_settingsGroup);
    m_browseResourcesBtn = new QPushButton(tr("Browse..."), m_settingsGroup);
    resRow->addWidget(m_customResourcesEdit);
    resRow->addWidget(m_browseResourcesBtn);
    form->addRow(tr("Custom resources folder:"), resRow);

    mainLayout->addWidget(m_settingsGroup);
    mainLayout->addStretch();

    connect(m_overrideCheck, &QCheckBox::toggled, this, [this]() { updateOverrideState(); });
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

    connect(APPLICATION, &Application::globalSettingsAboutToOpen, this, &HorizonInstancePage::apply);
    connect(APPLICATION, &Application::globalSettingsApplied, this, &HorizonInstancePage::loadSettings);

    loadSettings();
}

void HorizonInstancePage::loadSettings()
{
    auto s = m_instance->settings();
    m_overrideCheck->setChecked(s->get(QString::fromLatin1(Horizon::SETTING_OVERRIDE_INSTANCE)).toBool());
    m_releaseTagEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_RELEASE_TAG)).toString());
    m_autoUpdateCheck->setChecked(s->get(QString::fromLatin1(Horizon::SETTING_AUTO_UPDATE)).toBool());
    m_customBuildEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_CUSTOM_BUILD_PATH)).toString());
    m_customResourcesEdit->setText(s->get(QString::fromLatin1(Horizon::SETTING_CUSTOM_RESOURCES_PATH)).toString());
    updateOverrideState();
}

void HorizonInstancePage::updateOverrideState()
{
    m_settingsGroup->setEnabled(m_overrideCheck->isChecked());
}

bool HorizonInstancePage::apply()
{
    auto s = m_instance->settings();
    SettingsObject::Lock lock(s);

    const bool overrideEnabled = m_overrideCheck->isChecked();
    s->set(QString::fromLatin1(Horizon::SETTING_OVERRIDE_INSTANCE), overrideEnabled);
    if (overrideEnabled) {
        s->set(QString::fromLatin1(Horizon::SETTING_ENABLED), true);
        const QString tag = m_releaseTagEdit->text().trimmed();
        s->set(QString::fromLatin1(Horizon::SETTING_RELEASE_TAG),
               tag.isEmpty() ? QString::fromLatin1(Horizon::DEFAULT_RELEASE_TAG) : tag);
        s->set(QString::fromLatin1(Horizon::SETTING_AUTO_UPDATE), m_autoUpdateCheck->isChecked());
        s->set(QString::fromLatin1(Horizon::SETTING_CUSTOM_BUILD_PATH), m_customBuildEdit->text().trimmed());
        s->set(QString::fromLatin1(Horizon::SETTING_CUSTOM_RESOURCES_PATH), m_customResourcesEdit->text().trimmed());
    } else {
        s->reset(QString::fromLatin1(Horizon::SETTING_ENABLED));
        s->reset(QString::fromLatin1(Horizon::SETTING_RELEASE_TAG));
        s->reset(QString::fromLatin1(Horizon::SETTING_AUTO_UPDATE));
        s->reset(QString::fromLatin1(Horizon::SETTING_CUSTOM_BUILD_PATH));
        s->reset(QString::fromLatin1(Horizon::SETTING_CUSTOM_RESOURCES_PATH));
    }
    return true;
}
