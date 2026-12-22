#include "usermanualdialog.h"
#include "thememanager.h"
#include "iconmanager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTextBrowser>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QToolBar>
#include <QPrinter>
#include <QPrintDialog>
#include <QKeySequence>
#include <QShortcut>
#include <QRegularExpression>
#include <QScrollBar>
#include <QBuffer>

UserManualDialog::UserManualDialog(QWidget* parent, const QString& initialSection)
    : QDialog(parent), m_currentFontSize(13) {
    setupUI();
    populateTopics();

    if (!initialSection.isEmpty()) {
        selectSection(initialSection);
    } else {
        selectSection("intro");
    }
}

void UserManualDialog::showManual(QWidget* parent, const QString& initialSection) {
    UserManualDialog* dlg = new UserManualDialog(parent, initialSection);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->show();
    dlg->raise();
    dlg->activateWindow();
}

QList<ManualTopic> UserManualDialog::getTopicList() {
    return {
        {"intro", "1. Executive Overview & Quick Start", "compass"},
        {"shortcuts", "2. Keyboard Shortcuts & Command Palette", "command"},
        {"people", "3. People & 360° Pastoral Dossier", "users"},
        {"groups", "4. Fixed Ministries & Serving Groups", "layers"},
        {"smartbridge", "5. Smart Bridge v2.0 & Synergy Engine", "sparkles"},
        {"graph", "6. Connection Graph & Relational Visualizer", "network"},
        {"shepherd", "7. Shepherd's Workbench & Pastoral Care", "heart-handshake"},
        {"service", "8. Service Liturgy Builder & Run-Sheet", "list-music"},
        {"planning", "9. Ministry Planning Matrix", "calendar"},
        {"facilities", "10. Facilities Matrix & Asset Inventory", "landmark"},
        {"finance", "11. Giving, Contributions & Double-Entry Ledger", "hand-coins"},
        {"vault", "12. Document Vault & Data Hygiene", "shield-check"},
        {"settings", "13. Settings, RBAC & Theme Contrast Guardian", "settings"}
    };
}

QString UserManualDialog::getLucideDataUri(const QString& name, const QColor& color, int size) {
    QPixmap px = IconManager::instance().getPixmap(name, color, size * 2); // 2x for retina crispness
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    px.save(&buffer, "PNG");
    return QString("data:image/png;base64,%1").arg(QString::fromLatin1(bytes.toBase64()));
}

void UserManualDialog::setupUI() {
    setWindowTitle("OpenEkklesia — Comprehensive User Manual & Help Center");
    resize(1150, 780);

    ThemeTokens tok = ThemeManager::instance().currentTokens();
    const QString onAccent = ThemeManager::textOn(tok.accentPrimary).name();
    setStyleSheet(QString(
        "QDialog { background-color: %1; color: %2; }"
        "QSplitter::handle { background-color: %3; width: 1px; }"
        "QListWidget { background-color: %4; border: 1px solid %3; border-radius: 8px; color: %2; padding: 4px; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 6px; margin: 2px 0px; font-size: 12px; }"
        "QListWidget::item:hover { background-color: palette(mid); }"
        "QListWidget::item:selected { background-color: %5; color: %6; font-weight: bold; }"
        "QTextBrowser { background-color: %4; border: 1px solid %3; border-radius: 8px; color: %2; padding: 16px; selection-background-color: %5; }"
        "QLineEdit { background-color: %4; border: 1px solid %3; border-radius: 6px; padding: 6px 10px; color: %2; font-size: 12px; }"
        "QPushButton { background-color: %4; border: 1px solid %3; border-radius: 6px; padding: 6px 12px; color: %2; font-size: 12px; font-weight: 500; }"
        "QPushButton:hover { background-color: palette(mid); border-color: %5; }"
        "QPushButton#primaryBtn { background-color: %5; color: %6; font-weight: bold; border: none; }"
        "QPushButton#primaryBtn:hover { background-color: %7; }"
    ).arg(tok.bgBase.name(), tok.textPrimary.name(), tok.borderColor.name(), tok.bgSurface.name(), tok.accentPrimary.name(), onAccent, tok.accentPrimary.darker(115).name()));

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(12);

    // --- Header & Navigation Toolbar ---
    QHBoxLayout* topBar = new QHBoxLayout();
    topBar->setSpacing(8);

    m_btnBack = new QPushButton(" Back", this);
    m_btnBack->setIcon(IconManager::instance().getIcon("arrow-left", tok.textPrimary, 14));
    m_btnBack->setToolTip("Navigate to previous section (Alt+Left)");

    m_btnForward = new QPushButton("Forward ", this);
    m_btnForward->setIcon(IconManager::instance().getIcon("arrow-right", tok.textPrimary, 14));
    m_btnForward->setLayoutDirection(Qt::RightToLeft);
    m_btnForward->setToolTip("Navigate to next section (Alt+Right)");

    m_btnHome = new QPushButton(" Home", this);
    m_btnHome->setIcon(IconManager::instance().getIcon("home", tok.textPrimary, 14));
    m_btnHome->setToolTip("Return to Executive Overview");

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search user manual topics or keywords (Ctrl+F)...");
    m_searchEdit->setClearButtonEnabled(true);

    m_btnZoomIn = new QPushButton(this);
    m_btnZoomIn->setIcon(IconManager::instance().getIcon("zoom-in", tok.textPrimary, 14));
    m_btnZoomIn->setToolTip("Increase font size (Ctrl++)");
    m_btnZoomIn->setFixedWidth(36);

    m_btnZoomOut = new QPushButton(this);
    m_btnZoomOut->setIcon(IconManager::instance().getIcon("zoom-out", tok.textPrimary, 14));
    m_btnZoomOut->setToolTip("Decrease font size (Ctrl+-)");
    m_btnZoomOut->setFixedWidth(36);

    m_btnPrint = new QPushButton(" Print", this);
    m_btnPrint->setIcon(IconManager::instance().getIcon("printer", tok.textPrimary, 14));
    m_btnPrint->setToolTip("Print or export manual documentation to PDF");

    QPushButton* btnClose = new QPushButton(" Close", this);
    btnClose->setIcon(IconManager::instance().getPrimaryIcon("x", 14));
    btnClose->setObjectName("primaryBtn");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    topBar->addWidget(m_btnBack);
    topBar->addWidget(m_btnForward);
    topBar->addWidget(m_btnHome);
    topBar->addWidget(m_searchEdit, 1);
    topBar->addWidget(m_btnZoomIn);
    topBar->addWidget(m_btnZoomOut);
    topBar->addWidget(m_btnPrint);
    topBar->addWidget(btnClose);

    rootLayout->addLayout(topBar);

    // --- Main Content Splitter ---
    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    // Left Panel: Table of Contents
    QWidget* leftPanel = new QWidget(splitter);
    QVBoxLayout* leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(6);

    QLabel* lblToc = new QLabel("<b>Table of Contents</b>", leftPanel);
    lblToc->setStyleSheet(QString("font-size: 13px; color: %1;").arg(tok.accentPrimary.name()));
    leftLay->addWidget(lblToc);

    m_topicList = new QListWidget(leftPanel);
    m_topicList->setMinimumWidth(270);
    m_topicList->setIconSize(QSize(16, 16));
    leftLay->addWidget(m_topicList, 1);

    m_lblStatus = new QLabel("13 Chapters Available", leftPanel);
    m_lblStatus->setStyleSheet(QString("font-size: 11px; color: %1; opacity: 0.8;").arg(tok.textSecondary.name()));
    leftLay->addWidget(m_lblStatus);

    splitter->addWidget(leftPanel);

    // Right Panel: Rich Documentation Browser
    m_contentBrowser = new QTextBrowser(splitter);
    m_contentBrowser->setOpenExternalLinks(false);
    m_contentBrowser->setHtml(getFullManualHtml());
    splitter->addWidget(m_contentBrowser);

    splitter->setSizes({280, 840});
    rootLayout->addWidget(splitter, 1);

    // --- Signal Wiring ---
    connect(m_topicList, &QListWidget::itemClicked, this, &UserManualDialog::onTopicSelected);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &UserManualDialog::onSearchTextChanged);
    connect(m_contentBrowser, &QTextBrowser::anchorClicked, this, &UserManualDialog::onAnchorClicked);
    connect(m_btnBack, &QPushButton::clicked, m_contentBrowser, &QTextBrowser::backward);
    connect(m_btnForward, &QPushButton::clicked, m_contentBrowser, &QTextBrowser::forward);
    connect(m_btnHome, &QPushButton::clicked, this, [this]() { selectSection("intro"); });
    connect(m_btnZoomIn, &QPushButton::clicked, this, &UserManualDialog::onZoomIn);
    connect(m_btnZoomOut, &QPushButton::clicked, this, &UserManualDialog::onZoomOut);
    connect(m_btnPrint, &QPushButton::clicked, this, &UserManualDialog::onPrint);

    // Keyboard Shortcuts
    new QShortcut(QKeySequence::Find, this, [this]() { m_searchEdit->setFocus(); m_searchEdit->selectAll(); });
    new QShortcut(QKeySequence::ZoomIn, this, this, &UserManualDialog::onZoomIn);
    new QShortcut(QKeySequence::ZoomOut, this, this, &UserManualDialog::onZoomOut);
    new QShortcut(QKeySequence::Back, this, [this]() { m_contentBrowser->backward(); });
    new QShortcut(QKeySequence::Forward, this, [this]() { m_contentBrowser->forward(); });
}

void UserManualDialog::populateTopics() {
    m_topicList->clear();
    ThemeTokens tok = ThemeManager::instance().currentTokens();
    const auto topics = getTopicList();
    for (const auto& t : topics) {
        QListWidgetItem* item = new QListWidgetItem(t.title, m_topicList);
        item->setData(Qt::UserRole, t.id);
        item->setIcon(IconManager::instance().getIcon(t.lucideIcon, tok.accentPrimary, 16));
    }
}

void UserManualDialog::selectSection(const QString& sectionId) {
    for (int i = 0; i < m_topicList->count(); ++i) {
        QListWidgetItem* item = m_topicList->item(i);
        if (item->data(Qt::UserRole).toString() == sectionId) {
            m_topicList->setCurrentItem(item);
            break;
        }
    }
    m_contentBrowser->scrollToAnchor(sectionId);
}

void UserManualDialog::onTopicSelected(QListWidgetItem* item) {
    if (!item) return;
    QString sectionId = item->data(Qt::UserRole).toString();
    m_contentBrowser->scrollToAnchor(sectionId);
}

void UserManualDialog::onSearchTextChanged(const QString& query) {
    QString q = query.trimmed().toLower();
    int visibleCount = 0;
    for (int i = 0; i < m_topicList->count(); ++i) {
        QListWidgetItem* item = m_topicList->item(i);
        bool matches = q.isEmpty() || item->text().toLower().contains(q) || item->data(Qt::UserRole).toString().toLower().contains(q);
        item->setHidden(!matches);
        if (matches) visibleCount++;
    }

    if (!q.isEmpty()) {
        m_lblStatus->setText(QString("%1 matching chapters").arg(visibleCount));
        m_contentBrowser->find(q);
    } else {
        m_lblStatus->setText("13 Chapters Available");
    }
}

void UserManualDialog::onAnchorClicked(const QUrl& url) {
    QString fragment = url.fragment();
    if (fragment.isEmpty()) {
        fragment = url.toString();
        if (fragment.startsWith("#")) fragment = fragment.mid(1);
    }

    if (!fragment.isEmpty()) {
        selectSection(fragment);
    }
}

void UserManualDialog::onZoomIn() {
    m_currentFontSize += 1;
    if (m_currentFontSize > 22) m_currentFontSize = 22;
    m_contentBrowser->zoomIn(1);
}

void UserManualDialog::onZoomOut() {
    m_currentFontSize -= 1;
    if (m_currentFontSize < 9) m_currentFontSize = 9;
    m_contentBrowser->zoomOut(1);
}

void UserManualDialog::onPrint() {
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName("OpenEkklesia_User_Manual");
    QPrintDialog dlg(&printer, this);
    dlg.setWindowTitle("Print OpenEkklesia User Manual");
    if (dlg.exec() == QDialog::Accepted) {
        m_contentBrowser->print(&printer);
    }
}

QString UserManualDialog::getFullManualHtml() {
    ThemeTokens tok = ThemeManager::instance().currentTokens();
    QString accent = tok.accentPrimary.name();
    QString textCol = tok.textPrimary.name();
    QString secText = tok.textSecondary.name();
    QString surface = tok.bgSurface.name();
    QString border = tok.borderColor.name();
    QString bgBase = tok.bgBase.name();

    // Lucide Icons as Embedded Data URIs
    QString iconCompass = getLucideDataUri("compass", tok.accentPrimary, 20);
    QString iconCommand = getLucideDataUri("command", tok.accentPrimary, 20);
    QString iconUsers = getLucideDataUri("users", tok.accentPrimary, 20);
    QString iconLayers = getLucideDataUri("layers", tok.accentPrimary, 20);
    QString iconSparkles = getLucideDataUri("sparkles", tok.accentPrimary, 20);
    QString iconNetwork = getLucideDataUri("network", tok.accentPrimary, 20);
    QString iconShepherd = getLucideDataUri("heart-handshake", tok.accentPrimary, 20);
    QString iconMusic = getLucideDataUri("list-music", tok.accentPrimary, 20);
    QString iconCalendar = getLucideDataUri("calendar", tok.accentPrimary, 20);
    QString iconLandmark = getLucideDataUri("landmark", tok.accentPrimary, 20);
    QString iconFinance = getLucideDataUri("hand-coins", tok.accentPrimary, 20);
    QString iconVault = getLucideDataUri("shield-check", tok.accentPrimary, 20);
    QString iconSettings = getLucideDataUri("settings", tok.accentPrimary, 20);
    // Alert/tip icons follow the active theme's accents instead of fixed
    // Catppuccin pastels (which vanish on light themes).
    QString iconAlert = getLucideDataUri("alert-triangle", tok.accentWarning, 18);
    QString iconTip = getLucideDataUri("sparkles", tok.accentSuccess, 18);

    // Archetype badges: filled with a theme accent and a textOn() foreground so
    // the label stays readable in both palettes (no hardcoded pastel text).
    auto badgeRule = [](const char* cls, const QColor& fill) {
        return QString("    .%1 { background-color: %2; color: %3; border: 1px solid %2; }\n")
            .arg(QString::fromLatin1(cls), fill.name(), ThemeManager::textOn(fill).name());
    };
    const QString badgeCss =
        badgeRule("badge-catalyst", tok.accentWarning) +
        badgeRule("badge-shepherd", tok.accentSuccess) +
        badgeRule("badge-architect", tok.accentPrimary) +
        badgeRule("badge-spark", tok.accentDanger) +
        badgeRule("badge-anchor", tok.textSecondary);
    // Inline emphasis colors (Smart Bridge scoring, graph legend) are token
    // accents too, so they remain legible on light themes.
    const QString spanSuccess = tok.accentSuccess.name();
    const QString spanDanger = tok.accentDanger.name();
    const QString spanWarning = tok.accentWarning.name();

    return QString(R"rawhtml(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<style>
    body {
        font-family: 'Segoe UI', -apple-system, BlinkMacSystemFont, Roboto, Helvetica, Arial, sans-serif;
        line-height: 1.6;
        color: %2;
        background-color: %6;
        padding: 10px 20px;
    }
    h1 {
        font-size: 26px;
        color: %1;
        border-bottom: 2px solid %1;
        padding-bottom: 8px;
        margin-top: 20px;
        margin-bottom: 12px;
    }
    h2 {
        font-size: 19px;
        color: %1;
        border-bottom: 1px solid %5;
        padding-bottom: 6px;
        margin-top: 32px;
        margin-bottom: 12px;
    }
    h3 {
        font-size: 15px;
        color: %2;
        margin-top: 18px;
        margin-bottom: 8px;
        font-weight: bold;
    }
    p, li {
        font-size: 13px;
        color: %2;
    }
    a {
        color: %1;
        text-decoration: none;
        font-weight: bold;
    }
    a:hover {
        text-decoration: underline;
    }
    .badge {
        display: inline-block;
        padding: 2px 8px;
        border-radius: 4px;
        font-size: 11px;
        font-weight: bold;
        margin-right: 4px;
    }
%22
    
    .alert-card {
        background-color: %4;
        border-left: 4px solid %1;
        border-radius: 6px;
        padding: 12px 16px;
        margin: 14px 0;
    }
    .alert-warning {
        background-color: rgba(249, 226, 175, 0.1);
        border-left: 4px solid %25;
        border-radius: 6px;
        padding: 12px 16px;
        margin: 14px 0;
    }
    .alert-tip {
        background-color: rgba(166, 227, 161, 0.1);
        border-left: 4px solid %23;
        border-radius: 6px;
        padding: 12px 16px;
        margin: 14px 0;
    }
    table {
        width: 100%;
        border-collapse: collapse;
        margin: 14px 0;
        font-size: 12px;
    }
    th, td {
        border: 1px solid %5;
        padding: 8px 12px;
        text-align: left;
    }
    th {
        background-color: %4;
        color: %1;
        font-weight: bold;
    }
    tr:nth-child(even) {
        background-color: rgba(255, 255, 255, 0.02);
    }
    kbd {
        background-color: %4;
        border: 1px solid %5;
        border-radius: 4px;
        padding: 2px 6px;
        font-family: 'Consolas', 'Courier New', monospace;
        font-size: 11px;
        font-weight: bold;
        color: %1;
    }
    .nav-grid {
        margin: 16px 0;
    }
    .nav-item {
        display: inline-block;
        width: 48%;
        margin-bottom: 8px;
    }
    .header-icon {
        vertical-align: middle;
        margin-right: 8px;
        width: 20px;
        height: 20px;
    }
</style>
</head>
<body>

<a name="intro"></a>
<h1><img class="header-icon" src="%7"> OpenEkklesia — Comprehensive User Manual</h1>
<p>Welcome to the official operating guide for <b>OpenEkklesia</b>, an offline-first desktop Church Management System (ChMS) for small churches (1–2 administrators). It uses a 4-digit PIN sign-in (seeded defaults, changeable in Settings → Access PINs), a local SQLite database, no network listener, no telemetry, and no encryption of data at rest; see <b>SECURITY.md</b> for scope. This manual documents the current release only.</p>

<p>Modules: Dashboard, People, Connection Graph, Pastoral Analytics, Shepherd's Workbench, Groups &amp; Ministries, Service Builder, Facilities Matrix, Ministry Planning, Giving &amp; Batches, Asset Inventory, Document Vault, and Settings.</p>
<!-- nav modules: Dashboard, People, Connection Graph, Pastoral Analytics, Shepherd's Workbench, Groups & Ministries, Service Builder, Facilities Matrix, Ministry Planning, Giving & Batches, Asset Inventory, Document Vault -->

<h3>Getting started</h3>
<ul>
    <li><b>First-run setup wizard:</b> church profile fields (name, tagline, denomination, address, phone, email, website, Tax ID). They print on giving statements. <b>Skip for Now</b> never nags again; the giving page nudges until an address exists. Completing via Settings also marks it done.</li>
    <li><b>First-run sign-in:</b> four seeded accounts — Admin <kbd>1234</kbd>, Pastor <kbd>5555</kbd>, Finance <kbd>7777</kbd>, Guest <kbd>0000</kbd>. Change these in Settings → Access PINs before real use.</li>
    <li><b>Language selection:</b> English / Español on first run; restart applies. Settings changes restart-apply too.</li>
    <li><b>Theme selection:</b> system light/dark default, Catppuccin presets, custom brand colors, and the Contrast Guardian.</li>
</ul>

<div class="alert-tip">
    <img src="%21" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Quick Navigation Index:</b> Click any of the topics below to jump directly to that chapter:
    <div class="nav-grid">
        <div class="nav-item">👉 <a href="#intro">1. Executive Overview & Quick Start</a></div>
        <div class="nav-item">👉 <a href="#shortcuts">2. Keyboard Shortcuts & Command Palette</a></div>
        <div class="nav-item">👉 <a href="#people">3. People & 360° Pastoral Dossier</a></div>
        <div class="nav-item">👉 <a href="#groups">4. Fixed Ministries & Serving Groups</a></div>
        <div class="nav-item">👉 <a href="#smartbridge">5. Smart Bridge v2.0 & Synergy Engine</a></div>
        <div class="nav-item">👉 <a href="#graph">6. Connection Graph & Visualizer</a></div>
        <div class="nav-item">👉 <a href="#shepherd">7. Shepherd's Workbench & Care</a></div>
        <div class="nav-item">👉 <a href="#service">8. Service Liturgy Builder & Run-Sheet</a></div>
        <div class="nav-item">👉 <a href="#planning">9. Ministry Planning Matrix</a></div>
        <div class="nav-item">👉 <a href="#facilities">10. Facilities Matrix & Inventory</a></div>
        <div class="nav-item">👉 <a href="#finance">11. Giving & Double-Entry Ledger</a></div>
        <div class="nav-item">👉 <a href="#vault">12. Document Vault & Data Hygiene</a></div>
        <div class="nav-item">👉 <a href="#settings">13. Settings, Security & RBAC</a></div>
    </div>
</div>

<hr>

<a name="shortcuts"></a>
<h2><img class="header-icon" src="%8"> <span class="badge">[Available]</span> 2. Keyboard Shortcuts & Command Palette</h2>
<p>OpenEkklesia provides high-speed keyboard shortcuts for pastors, administrators, and volunteers to navigate without taking their hands off the keyboard:</p>

<table>
    <tr><th>Shortcut</th><th>Action</th><th>Description</th></tr>
    <tr><td><kbd>Ctrl+K</kbd></td><td>Command Palette</td><td>Fuzzy search across all people, groups, services, and commands</td></tr>
<tr><td><kbd>Ctrl+T</kbd></td><td>Theme Toggle</td><td>Toggle Dark / Light Theme</td></tr>
    <tr><td><kbd>Ctrl+S</kbd></td><td>Save</td><td>Save in Settings pages</td></tr>
    <tr><td><kbd>F1</kbd></td><td>User Manual</td><td>Open this interactive in-app help manual from anywhere</td></tr>
    <tr><td><kbd>Ctrl+1</kbd></td><td>Dashboard</td><td>Switch to Main Executive KPI & Summary Dashboard</td></tr>
    <tr><td><kbd>Ctrl+2</kbd></td><td>People</td><td>Open Congregation Directory & Member Dossier</td></tr>
    <tr><td><kbd>Ctrl+3</kbd></td><td>Groups & Ministries</td><td>Open Fixed Ministry Hierarchy & Active Serving Rosters</td></tr>
    <tr><td><kbd>Ctrl+4</kbd></td><td>Giving & Batches</td><td>Open Contributions, Batches, and Financial Ledger</td></tr>
    <tr><td><kbd>Ctrl+5</kbd></td><td>Service Builder</td><td>Open Liturgy Flow Designer & Volunteer Run-Sheet</td></tr>
    <tr><td><kbd>Ctrl+Q</kbd></td><td>Exit Program</td><td>Safely save state and close OpenEkklesia</td></tr>
</table>

<hr>

<a name="people"></a>
<h2><img class="header-icon" src="%9"> <span class="badge">[Available]</span> 3. People & 360° Pastoral Dossier</h2>
<p>The <b>People Module</b> is the central repository for member records, growth tracking, spiritual gifts assessment, behavioral ministry profiling, and relational connection mapping.</p>
<h3>Membership &amp; care</h3>
<ul>
    <li><b>Membership lifecycle:</b> Visitor → Regular Attender → Member → Inactive.</li>
    <li><b>Care flags:</b> Normal, Needs Contact, Follow-up, At-Risk, Grief Support, Leader.</li>
    <li><b>Member history:</b> timestamped care notes and milestones.</li>
    <li><b>Tag chips:</b> interest tags and labels.</li>
    <li><b>Visitor management:</b> track visitors through engagement.</li>
</ul>

<h3>Key Dossier Views:</h3>
<ul>
    <li><b>Identity (Tab 0):</b> Core personal information, profile photo/avatar, contact channels (phone, validated email, physical address), birthdate, household mapping, family role (Head, Spouse, Child, Other), and membership lifecycle stage (Member, Regular Attender, Visitor, Inactive).</li>
    <li><b>Pastoral (Tab 1):</b> Comprehensive pastoral care history, timestamped care notes, next scheduled follow-up dates, care flags (<code>Normal</code>, <code>Needs Contact</code>, <code>Follow-up</code>, <code>At-Risk</code>, <code>Grief Support</code>, <code>Leader</code>), and spiritual milestone logging.</li>
    <li><b>Groups (Tab 2):</b> Active ministry assignments, small group enrollments, leadership roles, meeting schedules, and serving history.</li>
    <li><b>Giving (Tab 3):</b> YTD giving summary, contribution frequency, multi-fund distribution breakdown, and recent batch transaction history.</li>
    <li><b>Gifts & Tags (Tab 4):</b> Complete spiritual gifts assessment, ministry archetype behavioral DNA, relational style, and custom interest tags that power the Smart Bridge v2.0 volunteer placement engine.</li>
</ul>

<h3>Deep Dive: Gifts & Tags (Ministry Fit & Behavioral DNA)</h3>
<p>Tab 4 models each individual's unique God-given design to facilitate thoughtful volunteer placement, team synergy calculation, and fruitful discipleship pathways.</p>

<h4>1. Ministry Calling & Behavioral Archetypes</h4>
<p>OpenEkklesia categorizes spiritual and leadership behavioral postures into 5 core archetypes:</p>
<table>
    <tr>
        <th style="width: 18%;">Archetype</th>
        <th style="width: 28%;">Core Behavioral Traits</th>
        <th style="width: 28%;">Optimal Ministry Placement</th>
        <th style="width: 26%;">Synergy Role in Teams</th>
    </tr>
    <tr>
        <td><span class="badge badge-catalyst">🔥 Catalyst</span></td>
        <td>Visionary, pioneer, initiator, high-drive risk taker. Thrives on launching new efforts and challenging the status quo.</td>
        <td>Church Planting, Community Outreach, Evangelism, Creative Launch Teams</td>
        <td>Ignites initial momentum; pairs exceptionally well with an <b>Architect</b> or <b>Anchor</b> to ground ideas in reality.</td>
    </tr>
    <tr>
        <td><span class="badge badge-shepherd">🌿 Shepherd</span></td>
        <td>Relational caregiver, empathetic listener, community builder. Prioritizes individual pastoral care and emotional safety.</td>
        <td>Small Group Facilitation, Pastoral Care, Hospitality, Bereavement, Welcome</td>
        <td>Nurtures member retention and creates safe circles; fills relational voids on task-heavy teams.</td>
    </tr>
    <tr>
        <td><span class="badge badge-architect">📐 Architect</span></td>
        <td>Strategic thinker, systems designer, logistical coordinator. Craves clear workflows, orderly processes, and structured blueprints.</td>
        <td>Administration, Operations, Service Liturgy Flow, Finance, Scheduling</td>
        <td>Translates vision into sustainable operational systems; prevents burnout by organizing logistics.</td>
    </tr>
    <tr>
        <td><span class="badge badge-spark">⚡ Spark</span></td>
        <td>High-energy motivator, enthusiastic communicator, dynamic activator. Rallies crowds and injects joy and positive morale.</td>
        <td>Youth Ministry, Children's Ministry, Worship Arts, Event MC / Hosting</td>
        <td>Brings infectious enthusiasm and lifts team morale; balances well with steady <b>Anchor</b> co-leaders.</td>
    </tr>
    <tr>
        <td><span class="badge badge-anchor">⚓ Anchor</span></td>
        <td>Faithful finisher, steady executor, dependable guardian. Exceptional follow-through, high integrity, and calm resilience under pressure.</td>
        <td>Media & AV Tech, Facilities & Setup, Nursery Safety / Security, Audit Ledger</td>
        <td>Provides structural stability and week-in, week-out execution; ensures nothing falls through the cracks.</td>
    </tr>
</table>

<div class="alert-tip">
    <img src="%21" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Primary vs. Secondary Archetype:</b>
    The <i>Primary Archetype</i> defines a person's dominant natural posture. The <i>Secondary Archetype</i> represents an optional complementary strength (e.g. a <i>Catalyst</i> with an <i>Anchor</i> secondary produces a visionary who also possesses execution discipline).
</div>

<h4>2. Spiritual Gifts Assessment (Max 4 Primary Gifts)</h4>
<p>Members can select up to <b>4 primary spiritual gifts</b> from the 10 canonical biblical gifts:</p>
<ul>
    <li><b>Administration:</b> Ability to coordinate, organize, and direct resources, people, and details effectively for kingdom ministry.</li>
    <li><b>Evangelism:</b> Special passion and clarity to proclaim the Gospel and lead non-believers to personal faith in Jesus Christ.</li>
    <li><b>Helps:</b> Willingness to serve quietly behind the scenes, performing practical tasks that support leaders and church life.</li>
    <li><b>Hospitality:</b> Gift of creating a warm, welcoming environment where visitors, newcomers, and members feel genuinely valued.</li>
    <li><b>Leadership:</b> Capacity to cast biblical vision, motivate volunteers, and guide ministries toward shared spiritual objectives.</li>
    <li><b>Mercy:</b> Deep empathy and compassionate practical action toward those suffering physical, emotional, or financial hardship.</li>
    <li><b>Pastoral Care:</b> Long-term commitment to counsel, nurture, guide, and protect the spiritual growth of fellow believers.</li>
    <li><b>Prophecy:</b> Boldness to speak biblical truth into specific cultural and personal situations to bring conviction and encouragement.</li>
    <li><b>Teaching:</b> Ability to study, explain, and communicate biblical scripture with doctrinal clarity, depth, and practical relevance.</li>
    <li><b>Worship / Music:</b> Musical and artistic skill dedicated to leading congregations into heartfelt corporate prayer and praise.</li>
</ul>

<div class="alert-warning">
    <img src="%20" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Why the 4-Gift Limit?</b>
    Allowing unrestricted gift selection leads to data dilution where members check every box. Capping primary gifts at 4 ensures high data quality and allows the <b>Smart Bridge v2.0</b> engine to accurately identify genuine core strengths.
</div>

<h4>3. Relational Style Vector</h4>
<p>Each person is assigned a single primary <b>Relational Style</b> to model interpersonal dynamics in group settings:</p>
<ul>
    <li><b>Organizer:</b> Systematic, process-driven, tracks action items and timelines.</li>
    <li><b>Listener:</b> Patient, reflective, holds space for deep sharing and active listening.</li>
    <li><b>Doer:</b> Action-oriented, rolls up sleeves to execute hands-on tasks immediately.</li>
    <li><b>Energizer:</b> Upbeat, communicative, brings laughter, energy, and excitement.</li>
    <li><b>Strategist:</b> Big-picture analyst who evaluates long-term goals and systemic impacts.</li>
    <li><b>Connector:</b> Relational hub who connects disparate people and builds social bridges.</li>
</ul>

<h4>4. Interest Tags & Search Scoping</h4>
<p>Interest tags (e.g. <code>Young Families</code>, <code>AV / Tech</code>, <code>College Ministry</code>, <code>Men's Fellowship</code>, <code>Outreach</code>) allow flexible, free-form categorization. When matching candidates in the Smart Bridge engine, matching declared interest tags awards up to <b>+15 synergy points</b>.</p>

<h4>5. Care Flags & Export Tools</h4>
<ul>
    <li><b>Pastoral Care Flags:</b> Tag individuals as <code>Normal</code>, <code>Needs Contact</code>, <code>Follow-up</code>, <code>At-Risk</code>, <code>Grief Support</code>, or <code>Leader</code>. Flags synchronize directly with the Shepherd's Workbench queue and dashboard alerts.</li>
    <li><b>vCard Export:</b> One-click contact card generation compatible with mobile address books and email clients.</li>
</ul>

<hr>

)rawhtml")
    // The manual is split across two literals because a single string literal
    // may not exceed 16384 characters (C++ implementation limit), and this
    // document is longer than that. MSVC 14.44 (VS 2022) rejects it with
    // "string too big, trailing characters truncated".
    + QString(R"rawhtml(<a name="groups"></a>
<h2><img class="header-icon" src="%10"> <span class="badge">[Available]</span> 4. Fixed Ministries & Serving Groups</h2>
<p>OpenEkklesia implements a <b>"Ministry = Blueprint, Group = Roster + Override"</b> dual-layer hierarchy.</p>

<h3>Architecture Overview:</h3>
<ul>
    <li><b>Primary blueprints on fresh installs:</b> Worship, Children's Ministry, Ushers &amp; Greeters, and Multimedia &amp; AV Tech ship enabled; other canonical blueprints materialize on demand. Archived/hidden groups are available via the Show Archived toggle; the blueprint manager creates, edits, and archives blueprints.</li>
    <li><b>Level 1+ (Dynamic Child Serving Teams):</b> Serving sub-teams (e.g. <i>"Band A"</i> under <i>Worship & Creative Arts</i>, or <i>"Sunday Tech Crew"</i> under <i>Media & AV Tech</i>) are nested underneath their parent root ministry.</li>
    <li><b>Automatic Blueprint Inheritance:</b> When creating a new serving group under a parent ministry, it automatically inherits the parent blueprint's category, ideal archetypes, target vector, and required spiritual gifts.</li>
    <li><b>Macro Department Aggregation:</b> Selecting a root ministry aggregates all active volunteers across its child teams, displaying a combined department roster and macro-level archetype composition.</li>
</ul>

<hr>

<a name="smartbridge"></a>
<h2><img class="header-icon" src="%11"> <span class="badge">[Available]</span> 5. Smart Bridge v2.0 & Synergy Engine</h2>
<p>The <b>Smart Bridge v2.0</b> engine calculates mathematical chemistry and relational equilibrium when placing volunteers onto ministry teams.</p>

<h3>Chemistry Scoring (0–100, clamped to 15–98):</h3>
<ol>
    <li><b>Void Law (+30 / +25 / +20):</b> Awarded when a candidate fills a critical missing role — <span style="color:%23;">+30</span> for an Anchor/Architect joining a team with zero execution backbone, <span style="color:%23;">+25</span> for a Shepherd joining a team with no relational care, and <span style="color:%23;">+20</span> for a strong secondary-archetype complement.</li>
    <li><b>Clash Law (<span style="color:%24;">−20 / −15 Penalty</span>):</b> Applied when the team is over-saturated with competing visionaries (&ge;3 Catalysts, −20) or high-energy surges (half or more of the roster as Energizers, −15) without sufficient grounding.</li>
    <li><b>Equilibrium Law:</b> Measures the Euclidean distance delta between the current team's relational vector and the canonical target blueprint (&times;50 pts). Positive delta indicates improved balance.</li>
    <li><b>Gifts &amp; Interests Match (&le; +35 Boost):</b> Proportional bonus for matching required spiritual gifts (max +20) and declared ministry interests (max +15).</li>
    <li><b>Co-Leadership Pairing (+15 Boost):</b> High-synergy pairing bonus for complementary leadership models (Catalyst + Architect, Shepherd + Spark, or Spark + Anchor).</li>
    <li><b>Additional Adjustments:</b> Household family tie (+15), geographic proximity (+10), isolation magnetism for unconnected members (+20), pastoral-care routing into small supportive circles (+15), and a sabbatical guardrail that strongly discourages high-stress placements during a rest period.</li>
</ol>

<div class="alert-warning">
    <img src="%20" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Structural Gatekeeper (hard block):</b>
    Candidates are never recommended for <b>elected governance bodies</b> (Church Board, Elders, Deacons, Director-led bodies) or <b>Closed / Seasonal cohorts</b> — the cohort itself is not open to placement.
</div>

<div class="alert-tip">
    <img src="%21" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Advisory Warnings — pastor review, not blocks:</b>
    The engine flags — but never silently hides — a candidate when:
    <ul>
        <li><b>Serving Overload:</b> already active in 3 or more serving groups (threshold configurable in Settings).</li>
        <li><b>Schedule Conflict:</b> group meeting day and time clashes with an existing commitment.</li>
        <li><b>Stale Group:</b> no logged activity in over 180 days.</li>
        <li><b>Leader Under Care:</b> the group leader carries an <code>At-Risk</code> or <code>Needs Contact</code> care flag.</li>
        <li><b>Oversaturation:</b> &ge;3 Catalysts or &ge;4 Sparks already on the team.</li>
        <li><b>Pastoral Care Safety:</b> the candidate is in active care and the team is currently understaffed.</li>
    </ul>
    Each flag appears as a yellow warning on the candidate card; "⚡ Connect" stays enabled, and connecting despite a warning is logged as an override in the audit trail.
</div>

<div class="alert-tip">
    <img src="%21" width="16" height="16" style="vertical-align: middle; margin-right: 6px;"> <b>Always Advisory:</b> Smart Bridge only makes <i>recommendations</i> — it never edits the roster itself. Every candidate card shows its fit score, the specific reason, and any pastor-review flags; a pastor or administrator can always add any member to any group directly from group management, regardless of the engine's suggestion.
</div>

<hr>

<a name="graph"></a>
<h2><img class="header-icon" src="%12"> <span class="badge">[Available]</span> 6. Connection Graph & Relational Visualizer</h2>
<p>The <b>Connection Graph</b> renders force-directed physics visualizations of household and relationship networks, small group clusters, and Smart Bridge recommendations.</p>

<h3>Canvas Features:</h3>
<ul>
    <li><b>Node Interaction:</b> Click on any Person or Group to inspect relational ties and open the Smart Bridge match panel.</li>
    <li><b>Hover detail cards:</b> hover a node to see summary details.</li>
    <li><b>Filters:</b> filter people, households, groups, burnout, isolation, hygiene, bridge, family.</li>
    <li><b>Physics pause:</b> physics pauses when leaving the page.</li>
    <li><b>Spotlight / Context Inspector:</b> focused inspection of a selected node.</li>
    <li><b>Relational Edge Legend:</b>
        <ul>
            <li><span style="color:%25;">Gold Solid</span>: Verified household family relationships.</li>
            <li><span style="color:%1;">Cyan Solid</span>: Ministry leadership ties (e.g. group Leader).</li>
            <li><span style="color:%3;">Gray Dashed</span>: General member-to-group connections.</li>
            <li><span style="color:%24;">Red Dashed</span>: Burnout-risk links.</li>
            <li><span style="color:%1;">Cyan Dashed</span>: Algorithmic Smart Bridge synergy match recommendations.</li>
        </ul>
    </li>
    <li><b>1-Click "⚡ Connect":</b> Instant group placement with automated audit logging (<code>connection_source = 'smart_bridge'</code>, fit score, and timestamp).</li>
    <li><b>Layout Controls:</b> Freeze / unfreeze the force-directed physics, switch between Force-Directed and Clustered layouts, toggle all relational links on/off, and choose connector thickness (Thin / Normal / Bold).</li>
    <li><b>Working View Persistence:</b> Filter toggles (people, households, groups, burnout, isolation, hygiene, bridge, family) and the chosen layout are remembered between sessions.</li>
</ul>

<hr>

<a name="shepherd"></a>
<h2><img class="header-icon" src="%13"> <span class="badge">[Available]</span> 7. Shepherd's Workbench & Pastoral Care</h2>
<p>The <b>Shepherd's Workbench</b> gives pastoral staff a focused, privacy-conscious cockpit for member care and follow-up.</p>

<ul>
    <li><b>Daily Pastoral Queue:</b> Automatically surfaces members with pending follow-up dates due today or overdue.</li>
    <li><b>Touchpoint Logging:</b> Record pastoral visits, phone calls, counseling sessions, hospital visitations, and prayer requests.</li>
    <li><b>Confidentiality:</b> Pastoral care notes are strictly segregated from general volunteer member dossiers.</li>
    <li><b>Care Flag Synchronization:</b> Updating a care status automatically synchronizes across the People module and Shepherd queue.</li>
</ul>

<hr>

<a name="service"></a>
<h2><img class="header-icon" src="%14"> <span class="badge">[Available]</span> 8. Service Liturgy Builder & Run-Sheet</h2>
<p>Plan weekly worship services, order of liturgy, sermon elements, and volunteer production rosters.</p>

<ul>
    <li><b>Drag-and-Drop Liturgy Flow:</b> Drag reusable elements (Songs, Scripture, Media, Text / Liturgy) into the run sheet, or double-click to add — including Worship, Welcome, Sermon, Communion, Offering, and Benediction items.</li>
    <li><b>Element Library:</b> Reusable catalog of songs, liturgical prayers, and video cues with pre-set standard durations, live type filtering, search, and element-usage statistics.</li>
    <li><b>Live Timer & Duration Tracking:</b> Total service duration calculates in real time, with per-item start times and over-time warnings (amber above target, red on overrun).</li>
    <li><b>Volunteer Run-Sheet:</b> Assign roles (Worship Leader, Audio Engineer, Video Switcher, Scripture Reader, Usher, and more), mark attendance, export formatted printable run-sheets (PDF), and generate volunteer calendar exports.</li>
</ul>

<hr>

<a name="planning"></a>
<h2><img class="header-icon" src="%15"> <span class="badge">[Available]</span> 9. Ministry Planning Matrix</h2>
<p>The <b>Ministry Planning Matrix</b> coordinates ministry initiatives, leadership retreats, seasonal programs, and volunteer schedules on a shared timeline.</p>

<ul>
    <li><b>Strategic Roadmap:</b> horizons and quarter chips with themed status colors.</li>
    <li><b>Kanban drag &amp; drop:</b> stage columns; status persists; Completed auto-sets 100%.</li>
    <li><b>Event Project Gantt:</b> 20-day rolling window; owner, status, start/end.</li>
    <li><b>Ministry OKRs:</b> objectives and key results tracking.</li>
    <li><b>Add Initiative/Task/Church Event dialogs:</b> create roadmap items.</li>
    <li><b>Ministry Product Roadmap:</b> 12-month initiative benchmarks organized by Ministry / Team, with quarterly milestone coloring.</li>
    <li><b>Event Project Gantt Chart:</b> A 20-day rolling window anchored to a real calendar date (or a dated service event) showing each activity's owner, status, and start/end span.</li>
    <li><b>Task Lifecycle:</b> Add, edit, and remove initiatives with assigned ministry team, owner, planned vs. actual dates, and status transitions (Planned → In-Progress → Completed).</li>
    <li><b>Event Anchoring:</b> Link a task to a dated service from the Service Builder so the Gantt window follows real worship dates.</li>
</ul>

<hr>

<a name="facilities"></a>
<h2><img class="header-icon" src="%16"> <span class="badge">[Available]</span> 10. Facilities Matrix & Asset Inventory</h2>
<p>Track church buildings, rooms, AV equipment, vehicles, and loanable assets.</p>

<ul>
    <li><b>Facility Booking Matrix:</b> Schedule sanctuaries, fellowship halls, classrooms, and equipment with automated collision prevention — double-bookings of the same space, date, and time are rejected, and reservations export to calendar (.ics).</li>
    <li><b>Asset Barcode Checkout:</b> Scan or log equipment check-outs with condition notes and return dates, plus a full chain-of-custody log per asset.</li>
    <li><b>Asset Tracking:</b> Manage serial numbers, purchase dates, locations, and current condition for every piece of equipment.</li>
    <li><b>Kiosk:</b> nursery check-in, timeout, and exit PIN.</li>
</ul>

<hr>

<a name="finance"></a>
<h2><img class="header-icon" src="%17"> <span class="badge">[Available]</span> 11. Giving, Contributions & Double-Entry Ledger</h2>
<p>OpenEkklesia contains a full <b>double-entry accounting engine</b> for tithes, offerings, and church financial stewardship.</p>

<ul>
    <li><b>Multi-Fund Contributions:</b> Record gifts split across General Fund, Building Fund, Missions, and Youth Ministries.</li>
    <li><b>Batch Entry:</b> Rapid envelope number entry for Sunday counting teams with batch reconciliation before posting.</li>
    <li><b>Anonymous plate offerings:</b> record anonymous offerings while maintaining balanced books.</li>
    <li><b>Planning Center import:</b> import gifts, including split-gift designations.</li>
    <li><b>GnuCash CSV export:</b> bridge to the dedicated bookkeeping package.</li>
    <li><b>General Ledger:</b> Complete Chart of Accounts (Assets, Liabilities, Equity, Income, Expenses).</li>
    <li><b>Annual donor contribution statements:</b> Generate annual donor contribution statements with configurable church letterhead and Tax ID line. OpenEkklesia is not tax/IRS compliance software; the general ledger lives in a dedicated bookkeeping package (e.g. GnuCash) — CSV export is provided as the bridge.</li>
    <li><b>Anonymous Giving Support:</b> Record anonymous offerings while maintaining balanced double-entry ledger books.</li>
</ul>

<hr>

<a name="vault"></a>
<h2><img class="header-icon" src="%18"> <span class="badge">[Configurable]</span> 12. Document Vault & Data Hygiene</h2>
<p>The <b>Document Vault</b> provides local, privacy-first document storage linked to people, households, or ministry teams.</p>

<ul>
    <li><b>Document Categories:</b> Membership, Meeting Minutes, Legal, Financial, Sign-up Sheets, or Other — each document can be linked to a person, a group, or neither.</li>
    <li><b>Linking:</b> link documents to people, groups, or households.</li>
    <li><b>Database Backup &amp; Restore:</b> Create full WAL-aware SQLite snapshots (manual export, or scheduled daily / weekly / monthly with retention pruning) or export portable JSON archives. Restore replaces the working database from a chosen backup.</li>
    <li><b>Export Database Backup, Restore, Purge Demo Data:</b> Purge Demo Data clears all content tables, keeps users/funds/accounts/audit trail. Danger Zone factory reset requires Administrator and typed ERASE confirmation.</li>
    <li><b>Erase All Ministry Records (Factory Reset):</b> There is no demo/sample data in the database. This action permanently erases every ministry and operational record — people, households, groups, services, giving batches and contributions, ledger transactions, assets, vault documents, events, tasks, reservations, board motions, and care logs — and keeps only the structural scaffold: chart of accounts, funds, login users, ministry blueprints, the service library, and the audit trail. It requires the Administrator role and a typed <kbd>ERASE</kbd> confirmation, and a database backup should be exported first — the action cannot be undone.</li>
</ul>

<hr>

<a name="settings"></a>
<h2><img class="header-icon" src="%19"> <span class="badge">[Configurable]</span> 13. Settings, Security & RBAC</h2>
<p>Customize OpenEkklesia to your church's governance and visual preferences.</p>

<h3>Settings guide</h3>
<ul>
    <li><b>Modules &amp; presets:</b> All / Standard / Minimal. Fresh installs open with four primary ministries: Worship, Children's, Ushers, and AV.</li>
    <li><b>Unsaved-changes guard:</b> Save / Discard / Cancel when leaving the page; Ctrl+S saves; a save toast confirms.</li>
    <li><b>Regional formats:</b> currency and date formatting per settings.</li>
    <li><b>Retention settings:</b> audit/history retention windows.</li>
    <li><b>Access PIN manager:</b> change the four role PINs.</li>
    <li><b>Data page:</b> auto-backup schedule, snapshot retention, and the displayed database + settings.json paths.</li>
</ul>

<h3>Who can see what (important for care notes)</h3>
<p>Roles limit <b>editing</b>, not reading: every signed-in role (Admin, Pastor,
Finance, Guest read-only) can read the confidential <b>Admin Notes</b> on a
member profile, and Guest sessions need no PIN beyond entry. The system tray
is also available before sign-in. Pastoral tray reminders are <b>off by
default</b>; if you enable them, follow-ups appear in the tray and
notifications with <b>member names hidden</b> (shown as a count, e.g. "2
pastoral follow-up(s) due") unless you turn on "Show member names in pastoral
reminders" in Settings &rarr; Kiosk &amp; Nursery Security. If this computer is
shared, review who uses it before keeping confidential care notes here, and
prefer disk encryption (BitLocker/LUKS) for protection of the database file
itself.</p>

<h3>Where your data lives</h3>
<ul>
    <li><b>Installed flavor:</b> %APPDATA%\OpenEkklesia (database + settings.json + backups/).</li>
    <li><b>Portable flavor:</b> next to the exe when a .portable marker exists.</li>
    <li><b>Backups:</b> weekly auto-snapshots by default; manual export/restore; retention pruning.</li>
</ul>

<ul>
    <li><b>Role-Based Access Control (RBAC):</b>
        <table>
            <tr><th>Role</th><th>PIN</th><th>Permissions</th></tr>
            <tr><td><b>Administrator</b></td><td><kbd>1234</kbd></td><td>Full access to every module — People, Shepherd's Workbench, Groups, Services, Planning, Facilities, Inventory, Giving &amp; Ledger, Vault, and Settings.</td></tr>
            <tr><td><b>Pastor</b></td><td><kbd>5555</kbd></td><td>Full access to People, Shepherd's Workbench, Groups, Services, and Care Logs, plus the financial ledger and giving module.</td></tr>
            <tr><td><b>Finance</b></td><td><kbd>7777</kbd></td><td>Full access to contributions, batches, funds, and the double-entry ledger, alongside the other ministry modules.</td></tr>
            <tr><td><b>Guest</b></td><td><kbd>0000</kbd></td><td>Read-only mode: record-editing and destructive controls are disabled across the application (create, edit, delete, restore, JSON import, erase, and PIN changes). Viewing, searching, and local theme/view preferences remain available; changing data requires an Administrator sign-in.</td></tr>
        </table>
    </li>
    <li><b>Theme Contrast Guardian:</b> Engineered for WCAG 2.1 AA contrast across light and dark palettes via the automated Theme Contrast Guardian.</li>
    <li><b>KPI Card Customizer:</b> Configure 2 to 8 key metrics on your main dashboard for personalized ministry monitoring.</li>
    <li><b>Troubleshooting:</b> Windows SmartScreen one-time "More info → Run anyway" (unsigned build); database errors show the real error + attempted path; Linux requires glibc ≥ 2.35; report issues via GitHub, private vulnerability reporting for security.</li>
</ul>

<hr>
<p style="text-align: center; color: %3; font-size: 11px; margin-top: 30px;">
    OpenEkklesia Church Management System • Built with C++20, Qt 6 & Lucide Icons • Soli Deo Gloria
</p>

</body>
</html>
)rawhtml")
    .arg(accent, textCol, secText, surface, border, bgBase)
    .arg(iconCompass, iconCommand, iconUsers, iconLayers, iconSparkles, iconNetwork, iconShepherd)
    .arg(iconMusic, iconCalendar, iconLandmark, iconFinance, iconVault, iconSettings, iconAlert)
    .arg(iconTip)
    // Theme-derived badge rules and inline emphasis colors (computed above).
    .arg(badgeCss)
    .arg(spanSuccess)
    .arg(spanDanger)
    .arg(spanWarning);
}