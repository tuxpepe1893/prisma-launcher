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

#include "HorizonCatalogDialog.h"

#include <QComboBox>
#include <QCryptographicHash>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include "Application.h"
#include "FileSystem.h"
#include "Markdown.h"
#include "StringUtils.h"
#include "minecraft/MinecraftInstance.h"
#include "net/ChecksumValidator.h"
#include "net/Request.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ProgressDialog.h"

HorizonCatalogDialog::HorizonCatalogDialog(MinecraftInstance* instance,
                                           QStringList allowedKinds,
                                           const QString& title,
                                           QWidget* parent)
    : QDialog(parent), m_instance(instance), m_allowedKinds(std::move(allowedKinds))
{
    setWindowTitle(title);
    resize(980, 660);

    auto* rootLayout = new QVBoxLayout(this);

    auto* topBar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Search Horizon catalog by name, author, tag, or description..."));
    m_searchEdit->setClearButtonEnabled(true);
    topBar->addWidget(m_searchEdit, 1);

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(tr("All Types"), QString());
    if (m_allowedKinds.isEmpty() || m_allowedKinds.size() > 1) {
        const QStringList kindsToShow = m_allowedKinds.isEmpty()
                                            ? QStringList{ QStringLiteral("mod"),
                                                           QStringLiteral("native-mod"),
                                                           QStringLiteral("shader"),
                                                           QStringLiteral("shaderpack"),
                                                           QStringLiteral("resourcepack"),
                                                           QStringLiteral("datapack") }
                                            : m_allowedKinds;
        for (const QString& k : kindsToShow) {
            m_kindCombo->addItem(Horizon::readableKindName(k), k);
        }
    } else {
        m_kindCombo->hide();
    }
    topBar->addWidget(m_kindCombo);

    m_sortCombo = new QComboBox(this);
    m_sortCombo->addItem(tr("Sort: Downloads"), static_cast<int>(Horizon::CatalogSort::Downloads));
    m_sortCombo->addItem(tr("Sort: Stars"), static_cast<int>(Horizon::CatalogSort::Stars));
    m_sortCombo->addItem(tr("Sort: Recently Updated"), static_cast<int>(Horizon::CatalogSort::Updated));
    m_sortCombo->addItem(tr("Sort: Name"), static_cast<int>(Horizon::CatalogSort::Name));
    topBar->addWidget(m_sortCombo);

    m_refreshButton = new QPushButton(tr("Refresh"), this);
    topBar->addWidget(m_refreshButton);
    rootLayout->addLayout(topBar);

    m_statusLabel = new QLabel(tr("Loading Horizon catalog..."), this);
    rootLayout->addWidget(m_statusLabel);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    m_listWidget = new QListWidget(splitter);
    m_listWidget->setIconSize(QSize(36, 36));
    m_listWidget->setUniformItemSizes(false);
    splitter->addWidget(m_listWidget);

    auto* rightPane = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(4, 0, 0, 0);

    m_detailsBrowser = new QTextBrowser(rightPane);
    m_detailsBrowser->setOpenExternalLinks(true);
    rightLayout->addWidget(m_detailsBrowser, 1);

    auto* versionRow = new QHBoxLayout();
    versionRow->addWidget(new QLabel(tr("Version:"), rightPane));
    m_versionCombo = new QComboBox(rightPane);
    versionRow->addWidget(m_versionCombo, 1);
    rightLayout->addLayout(versionRow);

    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    rootLayout->addWidget(splitter, 1);

    auto* bottomBar = new QHBoxLayout();
    bottomBar->addStretch(1);
    m_installButton = new QPushButton(tr("Install Selected"), this);
    m_installButton->setEnabled(false);
    m_installButton->setDefault(true);
    auto* closeButton = new QPushButton(tr("Close"), this);
    bottomBar->addWidget(m_installButton);
    bottomBar->addWidget(closeButton);
    rootLayout->addLayout(bottomBar);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &HorizonCatalogDialog::applyFilters);
    connect(m_kindCombo, &QComboBox::currentIndexChanged, this, &HorizonCatalogDialog::applyFilters);
    connect(m_sortCombo, &QComboBox::currentIndexChanged, this, &HorizonCatalogDialog::applyFilters);
    connect(m_refreshButton, &QPushButton::clicked, this, &HorizonCatalogDialog::fetchCatalog);
    connect(m_listWidget, &QListWidget::currentRowChanged, this, &HorizonCatalogDialog::updateDetails);
    connect(m_versionCombo, &QComboBox::currentIndexChanged, this, [this]() {
        const int row = m_listWidget->currentRow();
        m_installButton->setEnabled(row >= 0 && row < m_filteredProjects.size() && m_versionCombo->currentIndex() >= 0);
    });
    connect(m_installButton, &QPushButton::clicked, this, &HorizonCatalogDialog::installSelected);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    fetchCatalog();
}

void HorizonCatalogDialog::fetchCatalog()
{
    m_refreshButton->setEnabled(false);
    m_statusLabel->setText(tr("Fetching Horizon catalog from %1...").arg(Horizon::DEFAULT_CATALOG_INDEX_URL));

    auto [req, response] = Net::Request::makeByteArray(QUrl(Horizon::DEFAULT_CATALOG_INDEX_URL));
    req->enableAutoRetry(true);
    m_fetchJob.reset(new NetJob(QStringLiteral("HorizonCatalogFetch"), APPLICATION->network()));
    m_fetchJob->setAskRetry(false);
    m_fetchJob->addNetAction(req);

    connect(m_fetchJob.get(), &Task::succeeded, this, [this, response]() {
        m_refreshButton->setEnabled(true);
        QString err;
        auto parsed = Horizon::parseCatalogIndex(*response, &err);
        if (!parsed) {
            m_statusLabel->setText(tr("Failed to parse catalog: %1").arg(err));
            return;
        }
        m_allProjects = *parsed;
        applyFilters();
    });
    connect(m_fetchJob.get(), &Task::failed, this, [this](const QString& reason) {
        m_refreshButton->setEnabled(true);
        m_statusLabel->setText(tr("Failed to load Horizon catalog: %1").arg(reason));
    });
    m_fetchJob->start();
}

void HorizonCatalogDialog::applyFilters()
{
    QStringList kinds = m_allowedKinds;
    const QString selectedKind = m_kindCombo->currentData().toString();
    if (!selectedKind.isEmpty()) {
        kinds = { selectedKind };
    }
    const auto sortMode = static_cast<Horizon::CatalogSort>(m_sortCombo->currentData().toInt());
    m_filteredProjects = Horizon::filterCatalogProjects(m_allProjects, kinds, m_searchEdit->text(), {}, sortMode);

    m_listWidget->clear();
    for (const auto& proj : m_filteredProjects) {
        const QString authors = proj.authors.isEmpty() ? tr("Unknown") : proj.authors.join(QStringLiteral(", "));
        const QString label = QStringLiteral("%1\n%2 • %3").arg(proj.name, Horizon::readableKindName(proj.kind), authors);
        auto* item = new QListWidgetItem(label, m_listWidget);
        item->setData(Qt::UserRole, proj.id);
        if (m_iconCache.contains(proj.id)) {
            item->setIcon(m_iconCache.value(proj.id));
        } else {
            item->setIcon(QIcon::fromTheme(QStringLiteral("loadermods")));
            if (!proj.iconUrl.isEmpty()) {
                requestIcon(proj.id, proj.iconUrl);
            }
        }
    }

    m_statusLabel->setText(tr("Showing %1 item(s) from the Horizon catalog.").arg(m_filteredProjects.size()));
    if (!m_filteredProjects.isEmpty()) {
        m_listWidget->setCurrentRow(0);
    } else {
        updateDetails();
    }
}

void HorizonCatalogDialog::requestIcon(const QString& projectId, const QString& iconUrl)
{
    if (m_pendingIcons.contains(projectId)) {
        return;
    }
    m_pendingIcons.insert(projectId, true);

    auto [req, data] = Net::Request::makeByteArray(QUrl(iconUrl));
    auto job = makeShared<NetJob>(QStringLiteral("HorizonIcon_%1").arg(projectId), APPLICATION->network());
    job->setAskRetry(false);
    job->addNetAction(req);
    connect(job.get(), &Task::succeeded, this, [this, projectId, data, job]() {
        QPixmap pix;
        if (pix.loadFromData(*data)) {
            QIcon icon(pix);
            m_iconCache.insert(projectId, icon);
            for (int i = 0; i < m_listWidget->count(); ++i) {
                if (m_listWidget->item(i)->data(Qt::UserRole).toString() == projectId) {
                    m_listWidget->item(i)->setIcon(icon);
                }
            }
        }
    });
    job->start();
}

void HorizonCatalogDialog::updateDetails()
{
    m_versionCombo->clear();
    const int row = m_listWidget->currentRow();
    if (row < 0 || row >= m_filteredProjects.size()) {
        m_detailsBrowser->clear();
        m_installButton->setEnabled(false);
        return;
    }

    const auto& proj = m_filteredProjects.at(row);
    for (const auto& ver : proj.versions) {
        const QString verLabel = QStringLiteral("%1 (%2) — %3")
                                     .arg(ver.version, ver.published.isEmpty() ? tr("Unknown date") : ver.published, ver.file.name);
        m_versionCombo->addItem(verLabel);
    }
    m_installButton->setEnabled(!proj.versions.isEmpty());

    QString html;
    html += QStringLiteral("<h2>%1</h2>").arg(proj.name.toHtmlEscaped());
    html += QStringLiteral("<p><b>%1:</b> %2 | <b>%3:</b> %4 | <b>%5:</b> %6</p>")
                .arg(tr("Type"), Horizon::readableKindName(proj.kind).toHtmlEscaped(), tr("Author(s)"),
                     proj.authors.join(QStringLiteral(", ")).toHtmlEscaped(), tr("License"),
                     (proj.license.isEmpty() ? tr("Unspecified") : proj.license).toHtmlEscaped());
    if (!proj.source.isEmpty()) {
        html += QStringLiteral("<p><a href=\"%1\">%2</a></p>").arg(proj.source.toHtmlEscaped(), tr("Project Source"));
    }
    if (!proj.summary.isEmpty()) {
        html += QStringLiteral("<p><i>%1</i></p>").arg(proj.summary.toHtmlEscaped());
    }
    html += QStringLiteral("<hr/>");
    if (!proj.description.isEmpty()) {
        html += StringUtils::htmlListPatch(markdownToHTML(proj.description.toUtf8()));
    }
    if (!proj.versions.isEmpty() && !proj.versions.first().changelog.isEmpty()) {
        html += QStringLiteral("<hr/><h4>%1</h4>").arg(tr("Latest Changelog"));
        html += StringUtils::htmlListPatch(markdownToHTML(proj.versions.first().changelog.toUtf8()));
    }
    m_detailsBrowser->setHtml(html);
}

void HorizonCatalogDialog::enableHorizonMod(const QString& modId)
{
    const QString cfgPath = FS::PathCombine(m_instance->gameRoot(), QStringLiteral("horizon-mods.txt"));
    QStringList lines;
    bool updated = false;
    QFile f(cfgPath);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!f.atEnd()) {
            const QString line = QString::fromUtf8(f.readLine()).trimmed();
            if (line.isEmpty()) {
                continue;
            }
            if (line.startsWith(QStringLiteral("mod.%1:").arg(modId))) {
                lines << QStringLiteral("mod.%1:true").arg(modId);
                updated = true;
            } else {
                lines << line;
            }
        }
        f.close();
    }
    if (!updated) {
        lines << QStringLiteral("mod.%1:true").arg(modId);
    }
    (void)FS::write(cfgPath, (lines.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8());
}

void HorizonCatalogDialog::installSelected()
{
    const int row = m_listWidget->currentRow();
    const int verIdx = m_versionCombo->currentIndex();
    if (row < 0 || row >= m_filteredProjects.size() || verIdx < 0) {
        return;
    }

    const auto& proj = m_filteredProjects.at(row);
    if (verIdx >= proj.versions.size()) {
        return;
    }
    const auto& ver = proj.versions.at(verIdx);

    const QString subdir = Horizon::installSubdirForKind(proj.kind);
    if (subdir.isEmpty()) {
        CustomMessageBox::selectable(this, tr("Unsupported Type"),
                                     tr("Items of type '%1' cannot be installed directly into this folder.").arg(proj.kind),
                                     QMessageBox::Warning)
            ->exec();
        return;
    }

    const QString destDir = FS::PathCombine(m_instance->gameRoot(), subdir);
    FS::ensureFolderPathExists(destDir);
    const QString destPath = FS::PathCombine(destDir, ver.file.name);

    auto req = Net::Request::makeFile(QUrl(ver.file.url), destPath, Net::Request::Option::MakeEternal | Net::Request::Option::AutoRetry);
    if (!ver.file.sha256.isEmpty()) {
        req->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha256, ver.file.sha256));
    }

    auto job = makeShared<NetJob>(tr("Install %1").arg(proj.name), APPLICATION->network());
    job->setAskRetry(false);
    job->addNetAction(req);

    ProgressDialog prog(this);
    prog.setWindowTitle(tr("Downloading %1").arg(proj.name));
    if (prog.execWithTask(job.get()) != QDialog::Accepted) {
        CustomMessageBox::selectable(this, tr("Download Failed"), tr("Could not download %1.").arg(ver.file.name), QMessageBox::Critical)
            ->exec();
        return;
    }

    if (proj.kind == QStringLiteral("mod") || proj.kind == QStringLiteral("native-mod")) {
        enableHorizonMod(proj.id);
    }

    m_installedAny = true;
    CustomMessageBox::selectable(this, tr("Installed"),
                                 tr("Successfully installed %1 (%2) to %3/.").arg(proj.name, ver.version, subdir),
                                 QMessageBox::Information)
        ->exec();
}
