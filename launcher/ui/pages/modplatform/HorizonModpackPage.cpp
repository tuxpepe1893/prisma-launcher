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

#include "HorizonModpackPage.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceImportTask.h"
#include "Markdown.h"
#include "StringUtils.h"
#include "net/Request.h"
#include "ui/dialogs/NewInstanceDialog.h"

HorizonModpackPage::HorizonModpackPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_dialog(dialog)
{
    auto* root = new QVBoxLayout(this);

    auto* topBar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Search Horizon modpacks and catalog..."));
    m_searchEdit->setClearButtonEnabled(true);
    topBar->addWidget(m_searchEdit, 1);

    m_scopeCombo = new QComboBox(this);
    m_scopeCombo->addItem(tr("Modpacks"), QStringLiteral("modpack"));
    m_scopeCombo->addItem(tr("All Horizon Content (Preview)"), QString());
    topBar->addWidget(m_scopeCombo);

    m_refreshButton = new QPushButton(tr("Refresh"), this);
    topBar->addWidget(m_refreshButton);
    root->addLayout(topBar);

    m_statusLabel = new QLabel(tr("Open this tab to load the Horizon catalog."), this);
    m_statusLabel->setWordWrap(true);
    root->addWidget(m_statusLabel);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    m_listWidget = new QListWidget(splitter);
    splitter->addWidget(m_listWidget);

    auto* rightPane = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(4, 0, 0, 0);

    m_detailsBrowser = new QTextBrowser(rightPane);
    m_detailsBrowser->setOpenExternalLinks(true);
    rightLayout->addWidget(m_detailsBrowser, 1);

    auto* verRow = new QHBoxLayout();
    verRow->addWidget(new QLabel(tr("Version:"), rightPane));
    m_versionCombo = new QComboBox(rightPane);
    verRow->addWidget(m_versionCombo, 1);
    rightLayout->addLayout(verRow);

    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    root->addWidget(splitter, 1);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &HorizonModpackPage::applyFilters);
    connect(m_scopeCombo, &QComboBox::currentIndexChanged, this, &HorizonModpackPage::applyFilters);
    connect(m_refreshButton, &QPushButton::clicked, this, &HorizonModpackPage::fetchCatalog);
    connect(m_listWidget, &QListWidget::currentRowChanged, this, &HorizonModpackPage::updateSelection);
    connect(m_versionCombo, &QComboBox::currentIndexChanged, this, [this]() {
        const int row = m_listWidget->currentRow();
        const int verIdx = m_versionCombo->currentIndex();
        if (row < 0 || row >= m_filteredProjects.size() || verIdx < 0) {
            return;
        }
        const auto& proj = m_filteredProjects.at(row);
        if (proj.kind == QStringLiteral("modpack") && verIdx < proj.versions.size()) {
            const auto& ver = proj.versions.at(verIdx);
            m_dialog->setSuggestedPack(proj.name, ver.version, new InstanceImportTask(ver.file.url, true, this));
        }
    });
}

QIcon HorizonModpackPage::icon() const
{
    return APPLICATION->logo();
}

void HorizonModpackPage::openedImpl()
{
    if (!m_loaded) {
        fetchCatalog();
    } else {
        updateSelection();
    }
}

void HorizonModpackPage::fetchCatalog()
{
    m_refreshButton->setEnabled(false);
    m_statusLabel->setText(tr("Fetching Horizon catalog from %1...").arg(Horizon::DEFAULT_CATALOG_INDEX_URL));

    auto [req, response] = Net::Request::makeByteArray(QUrl(Horizon::DEFAULT_CATALOG_INDEX_URL));
    req->enableAutoRetry(true);
    m_fetchJob.reset(new NetJob(QStringLiteral("HorizonModpackCatalog"), APPLICATION->network()));
    m_fetchJob->setAskRetry(false);
    m_fetchJob->addNetAction(req);

    connect(m_fetchJob.get(), &Task::succeeded, this, [this, response]() {
        m_refreshButton->setEnabled(true);
        m_loaded = true;
        QString err;
        auto parsed = Horizon::parseCatalogIndex(*response, &err);
        if (!parsed) {
            m_statusLabel->setText(tr("Failed to load Horizon catalog: %1").arg(err));
            return;
        }
        m_allProjects = *parsed;
        const bool hasModpacks = std::any_of(m_allProjects.cbegin(), m_allProjects.cend(),
                                             [](const Horizon::CatalogProject& p) { return p.kind == QStringLiteral("modpack"); });
        if (!hasModpacks && m_scopeCombo->currentData().toString() == QStringLiteral("modpack")) {
            m_scopeCombo->setCurrentIndex(1);
        } else {
            applyFilters();
        }
    });
    connect(m_fetchJob.get(), &Task::failed, this, [this](const QString& reason) {
        m_refreshButton->setEnabled(true);
        m_statusLabel->setText(tr("Failed to load Horizon catalog: %1").arg(reason));
    });
    m_fetchJob->start();
}

void HorizonModpackPage::applyFilters()
{
    const QString scope = m_scopeCombo->currentData().toString();
    const QStringList kinds = scope.isEmpty() ? QStringList{} : QStringList{ scope };
    m_filteredProjects = Horizon::filterCatalogProjects(m_allProjects, kinds, m_searchEdit->text());

    m_listWidget->clear();
    for (const auto& proj : m_filteredProjects) {
        const QString authors = proj.authors.isEmpty() ? tr("Unknown") : proj.authors.join(QStringLiteral(", "));
        const QString label = QStringLiteral("%1 (%2) — %3").arg(proj.name, Horizon::readableKindName(proj.kind), authors);
        m_listWidget->addItem(label);
    }

    if (scope == QStringLiteral("modpack") && m_filteredProjects.isEmpty()) {
        m_statusLabel->setText(tr("No Horizon modpacks are published in the catalog yet. Switch to 'All Horizon Content (Preview)' to "
                                  "browse %1 Horizon items, or use the Modrinth tab for Modrinth modpacks.")
                                   .arg(m_allProjects.size()));
    } else {
        m_statusLabel->setText(tr("Showing %1 Horizon catalog item(s). Create an instance in Custom, then install Horizon mods, shaders, "
                                  "and packs directly from Edit Instance.")
                                   .arg(m_filteredProjects.size()));
    }

    if (!m_filteredProjects.isEmpty()) {
        m_listWidget->setCurrentRow(0);
    } else {
        updateSelection();
    }
}

void HorizonModpackPage::updateSelection()
{
    m_versionCombo->clear();
    const int row = m_listWidget->currentRow();
    if (row < 0 || row >= m_filteredProjects.size()) {
        m_detailsBrowser->clear();
        m_dialog->setSuggestedPack();
        return;
    }

    const auto& proj = m_filteredProjects.at(row);
    for (const auto& ver : proj.versions) {
        m_versionCombo->addItem(QStringLiteral("%1 (%2)").arg(ver.version, ver.published));
    }

    QString html;
    html += QStringLiteral("<h2>%1</h2>").arg(proj.name.toHtmlEscaped());
    html += QStringLiteral("<p><b>%1:</b> %2 | <b>%3:</b> %4</p>")
                .arg(tr("Type"), Horizon::readableKindName(proj.kind).toHtmlEscaped(), tr("Author(s)"),
                     proj.authors.join(QStringLiteral(", ")).toHtmlEscaped());
    if (!proj.summary.isEmpty()) {
        html += QStringLiteral("<p><i>%1</i></p>").arg(proj.summary.toHtmlEscaped());
    }
    html += QStringLiteral("<hr/>");
    if (!proj.description.isEmpty()) {
        html += StringUtils::htmlListPatch(markdownToHTML(proj.description.toUtf8()));
    }
    m_detailsBrowser->setHtml(html);

    if (proj.kind == QStringLiteral("modpack") && !proj.versions.isEmpty()) {
        const auto& ver = proj.versions.first();
        m_dialog->setSuggestedPack(proj.name, ver.version, new InstanceImportTask(ver.file.url, true, this));
    } else {
        m_dialog->setSuggestedPack();
    }
}
