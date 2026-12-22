#include "traymanager.h"
#include "appsettings.h"
#include "apptranslator.h"

#include <QAction>
#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QMenu>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTime>
#include <QVariant>
#include <QSystemTrayIcon>
#include <QTimeZone>
#include <algorithm>

#include "databasemanager.h"
#include "iconmanager.h"
#include "thememanager.h"
#include "mainwindow.h"

TrayManager::TrayManager(MainWindow* window, QObject* parent)
    : QObject(parent), m_window(window), m_tray(nullptr), m_menu(nullptr),
      m_show(nullptr), m_refresh(nullptr), m_toggle(nullptr), m_quit(nullptr),
      m_timer(nullptr), m_enabled(true), m_leadMinutes(30) {
}

TrayManager::~TrayManager() {
    // QSystemTrayIcon::setContextMenu() does not take ownership and a QMenu
    // needs a QWidget parent, so TrayManager deletes its menu explicitly.
    delete m_menu;
    m_menu = nullptr;
}

bool TrayManager::isSystemTrayAvailable() {
    return QSystemTrayIcon::isSystemTrayAvailable();
}

bool TrayManager::initialize() {
    if (!isSystemTrayAvailable())
        return false;

    if (!loadConfig())
        return false;

    m_tray = new QSystemTrayIcon(this);
    m_tray->setIcon(IconManager::instance().getIcon("calendar", QColor(), 16));
    m_tray->setToolTip("OpenEkklesia");

    buildMenu();
    m_tray->setContextMenu(m_menu);

    connect(m_tray, &QSystemTrayIcon::activated, this, &TrayManager::showMainWindow);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &TrayManager::refreshReminders);
    m_timer->setInterval(15 * 60 * 1000);

    m_tray->show();
    // Note (documented in SECURITY.md): the tray initializes before
    // promptLogin(), so with tray/pastoralFollowUps opted in, reminders can
    // appear here before anyone signs in and during Guest sessions. Member
    // names in pastoral reminders are count-only unless
    // tray/pastoralNames is enabled (default off).
    m_timer->start();
    refreshReminders();
    return true;
}

bool TrayManager::loadConfig() {
    AppSettings settings;
    m_enabled = settings.value("tray/enabled", true).toBool();
    m_leadMinutes = qBound(1, settings.value("tray/leadMinutes", 30).toInt(), 120);
    return true;
}

void TrayManager::buildMenu() {
    m_menu = new QMenu();
    m_show = m_menu->addAction(AppTranslator::t("Show OpenEkklesia"));
    connect(m_show, &QAction::triggered, this, &TrayManager::showMainWindow);

    m_menu->addSeparator();
    m_upcomingMenu = m_menu->addMenu(AppTranslator::t("Coming up"));
    rebuildUpcomingMenu();

    m_menu->addSeparator();
    m_refresh = m_menu->addAction(AppTranslator::t("Refresh Reminders"));
    connect(m_refresh, &QAction::triggered, this, &TrayManager::refreshReminders);

    m_menu->addSeparator();
    m_toggle = m_menu->addAction(AppTranslator::t("Disable Reminder Notifications"));
    m_toggle->setCheckable(true);
    m_toggle->setChecked(!m_enabled);
    connect(m_toggle, &QAction::triggered, this, &TrayManager::toggleEnabled);

    m_menu->addSeparator();
    m_quit = m_menu->addAction(AppTranslator::t("Quit OpenEkklesia"));
    connect(m_quit, &QAction::triggered, this, &TrayManager::quit);
}

void TrayManager::showMainWindow() {
    if (!m_window)
        return;
    m_window->show();
    m_window->raise();
    m_window->activateWindow();
}

void TrayManager::toggleEnabled() {
    m_enabled = !m_toggle->isChecked();
    AppSettings settings;
    settings.setValue("tray/enabled", m_enabled);
    if (!m_enabled)
        m_notified.clear();
}

void TrayManager::quit() {
    QApplication::quit();
}

QList<Reminder> TrayManager::collectReminders(const QSqlDatabase& db,
                                              const AppSettings& settings) {
    QList<Reminder> reminders;
    if (!db.isOpen())
        return reminders;

    const bool servicesEnabled = settings.value("tray/services", true).toBool();
    const bool eventsEnabled = settings.value("tray/ministryEvents", true).toBool();
    const bool tasksEnabled = settings.value("tray/ministryTasks", true).toBool();
    const bool reservationsEnabled = settings.value("tray/facilityReservations", true).toBool();
    const bool pastoralEnabled = settings.value("tray/pastoralFollowUps", false).toBool();

    const QDate today = QDate::currentDate();
    const QDate horizon = today.addDays(7);
    const QString todayText = today.toString(Qt::ISODate);
    const QString horizonText = horizon.toString(Qt::ISODate);

    if (servicesEnabled) {
        QSqlQuery q(db);
        q.prepare("SELECT id, date, title, leader, start_time FROM services "
                  "WHERE date >= ? AND date <= ? ORDER BY date ASC, start_time ASC");
        q.addBindValue(todayText);
        q.addBindValue(horizonText);
        if (q.exec()) {
            while (q.next()) {
                const int id = q.value(0).toInt();
                const QDate serviceDate = QDate::fromString(q.value(1).toString(), Qt::ISODate);
                const QString title = q.value(2).toString().trimmed();
                const QString leader = q.value(3).toString().trimmed();
                const QTime start = QTime::fromString(q.value(4).toString(), "HH:mm");
                if (!serviceDate.isValid() || title.isEmpty())
                    continue;
                if (!start.isValid())
                    continue;
                QDateTime due(serviceDate, start.isValid() ? start : QTime(0, 0), Qt::LocalTime);
                const QString displayName = leader.isEmpty() ? title : title + " (" + leader + ")";
                reminders.append({"service", id, displayName, due});
            }
        }
    }

    if (eventsEnabled) {
        QSqlQuery q(db);
        q.prepare("SELECT id, start_datetime, end_datetime, title, event_type, facility_name, status "
                  "FROM ministry_events "
                  "WHERE start_datetime >= datetime('now','localtime') "
                  "  AND start_datetime <= datetime('now','localtime','+7 days') "
                  "  AND status <> 'Cancelled' ORDER BY start_datetime ASC");
        if (q.exec()) {
            while (q.next()) {
                const int id = q.value(0).toInt();
                const QDateTime due = QDateTime::fromString(q.value(1).toString(), Qt::ISODate);
                if (!due.isValid())
                    continue;
                const QString title = q.value(3).toString().trimmed();
                const QString type = q.value(4).toString().trimmed();
                const QString facility = q.value(5).toString().trimmed();
                QString displayName = title.isEmpty() ? "Untitled Event" : title;
                if (!type.isEmpty())
                    displayName += " [" + type + "]";
                if (!facility.isEmpty())
                    displayName += " - " + facility;
                reminders.append({"ministry_event", id, displayName, due});
            }
        }
    }

    if (tasksEnabled) {
        QSqlQuery q(db);
        q.prepare("SELECT id, title, owner, status, start_date FROM ministry_tasks "
                  "WHERE status <> ? AND start_date IS NOT NULL "
                  "  AND start_date >= ? AND start_date <= ? "
                  "ORDER BY start_date ASC");
        q.addBindValue("Completed");
        q.addBindValue(todayText);
        q.addBindValue(horizonText);
        if (q.exec()) {
            while (q.next()) {
                const int id = q.value(0).toInt();
                const QString title = q.value(1).toString().trimmed();
                const QString owner = q.value(2).toString().trimmed();
                const QDate dueDate = QDate::fromString(q.value(4).toString(), Qt::ISODate);
                if (!dueDate.isValid())
                    continue;
                const QDateTime due(dueDate, QTime(0, 0), Qt::LocalTime);
                const QString displayName = owner.isEmpty() ? title : title + " (" + owner + ")";
                reminders.append({"ministry_task", id, displayName, due});
            }
        }
    }

    if (reservationsEnabled) {
        QSqlQuery q(db);
        q.prepare("SELECT id, reservation_date, start_time, end_time, event_name, facility_name, reserved_by "
                  "FROM facility_reservations "
                  "WHERE reservation_date >= ? AND reservation_date <= ? "
                  "ORDER BY reservation_date ASC, start_time ASC");
        q.addBindValue(todayText);
        q.addBindValue(horizonText);
        if (q.exec()) {
            while (q.next()) {
                const int id = q.value(0).toInt();
                const QDate resDate = QDate::fromString(q.value(1).toString(), Qt::ISODate);
                const QTime start = QTime::fromString(q.value(2).toString(), "HH:mm");
                if (!resDate.isValid())
                    continue;
                const QDateTime due(resDate, start.isValid() ? start : QTime(0, 0), Qt::LocalTime);
                const QString eventName = q.value(4).toString().trimmed();
                const QString facility = q.value(5).toString().trimmed();
                const QString displayName = facility.isEmpty() ? eventName : eventName + " - " + facility;
                reminders.append({"facility_reservation", id, displayName, due});
            }
        }
    }

    if (pastoralEnabled) {
        QSqlQuery q(db);
        q.prepare("SELECT pa.id, pa.follow_up_date, pa.activity_type, "
                  "       p.first_name, p.last_name "
                  "FROM pastoral_activities pa "
                  "JOIN people p ON p.id = pa.person_id "
                  "WHERE pa.follow_up_done = 0 AND pa.follow_up_date IS NOT NULL "
                  "  AND pa.follow_up_date >= ? AND pa.follow_up_date <= ? "
                  "ORDER BY pa.follow_up_date ASC");
        q.addBindValue(todayText);
        q.addBindValue(horizonText);
        if (q.exec()) {
            while (q.next()) {
                const int id = q.value(0).toInt();
                const QDate followDate = QDate::fromString(q.value(1).toString(), Qt::ISODate);
                if (!followDate.isValid())
                    continue;
                const QString type = q.value(2).toString().trimmed();
                const QString displayName = type + " follow-up: " + q.value(3).toString().trimmed()
                                            + " " + q.value(4).toString().trimmed();
                reminders.append({"pastoral_followup", id, displayName,
                                 QDateTime(followDate, QTime(0, 0), Qt::LocalTime)});
            }
        }
    }

    return reminders;
}

void TrayManager::refreshReminders() {
    if (!m_tray || !m_tray->isVisible())
        return;
    if (!loadConfig())
        return;

    // The "Coming up" list is informational, so it stays accurate even while
    // reminder notifications are switched off. Only the toasts below honour
    // the enabled flag.
    const QList<Reminder> reminders =
        collectReminders(DatabaseManager::instance().database(), AppSettings());
    m_lastReminders = reminders;
    rebuildUpcomingMenu();

    if (!m_enabled)
        return;

    notifyReminders(reminders);
    notifyDailyDigest(reminders);
}

void TrayManager::notifyReminders(const QList<Reminder>& reminders) {
    if (!m_tray || !m_enabled)
        return;

    const QDateTime now = QDateTime::currentDateTime();
    int leadMinutes = qMax(1, m_leadMinutes);
    QStringList dueMessages;
    int pastoralDue = 0;
    for (const Reminder& reminder : reminders) {
        if (!reminder.dueAt.isValid())
            continue;

        // Calendar events toast a day ahead; other reminders keep the short lead.
        const int lead = (reminder.type == "ministry_event") ? qMax(leadMinutes, 24 * 60) : leadMinutes;
        const QDateTime threshold = reminder.dueAt.addSecs(-lead * 60);
        if (now < threshold)
            continue;
        if (now > reminder.dueAt.addSecs(60 * 60)) // max age one hour
            continue;

        QString key = reminder.type + ":" + QString::number(reminder.recordId) + ":" +
                      reminder.dueAt.toString(Qt::ISODate);
        if (m_notified.contains(key))
            continue;

        // With tray/pastoralNames off (default), pastoral follow-ups are
        // summarized count-only: care-related names must not persist in
        // the OS notification center / lock screen.
        if (reminder.type == "pastoral_followup"
            && !AppSettings().value("tray/pastoralNames", false).toBool()) {
            ++pastoralDue;
            if (m_notified.size() > 300)
                m_notified.clear();
            m_notified.insert(key);
            continue;
        }

        const int minutes = static_cast<int>(now.secsTo(reminder.dueAt) / 60.0);
        QString eta;
        if (minutes <= 0)
            eta = "now";
        else if (minutes < 24 * 60)
            eta = "in " + QString::number(minutes) + " min";
        else
            eta = "in " + QString::number(minutes / (24 * 60)) + " d (" +
                  reminder.dueAt.toString("ddd HH:mm") + ")";
        dueMessages << eta + " - " + reminder.title;
        if (m_notified.size() > 300)
            m_notified.clear();
        m_notified.insert(key);
    }

    if (pastoralDue > 0) {
        m_tray->showMessage(AppTranslator::t("OpenEkklesia Reminder"),
                            AppTranslator::t("%1 pastoral follow-up(s) due").arg(pastoralDue),
                            QSystemTrayIcon::Information, 5000);
    }

    if (dueMessages.isEmpty())
        return;

    QString title = AppTranslator::t("OpenEkklesia Reminder");
    if (dueMessages.size() > 1)
        title = AppTranslator::t("OpenEkklesia - %1 reminders").arg(dueMessages.size());
    m_tray->showMessage(title, dueMessages.join("\n"),
                        QSystemTrayIcon::Information, 5000);
}

// One digest toast a day covering today and tomorrow.
//
// notifyReminders() only fires inside a narrow window around a due time, so
// anything added after that window closed was never mentioned at all. The
// digest is the safety net. It is keyed on the local date (stored as seconds
// since the epoch, so there is no ISO string to misparse) and fires on the
// first refresh of a new day, but never before 06:00 and never within three
// hours of the previous one, so a restart either side of midnight cannot
// produce two digests back to back.
void TrayManager::notifyDailyDigest(const QList<Reminder>& reminders) {
    if (!m_tray || !m_enabled)
        return;

    AppSettings settings;
    if (!settings.value("tray/dailyDigest", true).toBool())
        return;

    const QDateTime now = QDateTime::currentDateTime();
    const qint64 lastSecs = settings.value("tray/lastDigestAt", 0).toLongLong();
    if (lastSecs > 0) {
        const QDateTime lastAt = QDateTime::fromSecsSinceEpoch(lastSecs);
        if (lastAt.date() == now.date())
            return;
        if (lastAt.secsTo(now) < 3 * 60 * 60)
            return;
    }
    if (now.time() < QTime(6, 0))
        return;

    const QString text = digestText(reminders, now,
                                    settings.value("tray/pastoralNames", false).toBool());
    if (text.isEmpty())
        return; // a quiet week should not cost anybody a toast

    const int split = text.indexOf('\n');
    const QString title = split >= 0 ? text.left(split) : text;
    const QString body = split >= 0 ? text.mid(split + 1) : QString();

    m_tray->showMessage(title, body, QSystemTrayIcon::Information, 10000);
    settings.setValue("tray/lastDigestAt", now.toSecsSinceEpoch());
}

// Builds the daily digest ("title" first line, body lines after) from the
// collected reminders. Static and side-effect-free so the suite can assert
// on the exact text: with tray/pastoralNames off (default), pastoral
// follow-ups appear as a count/summary line without member names, because
// the digest persists in the OS notification center / lock screen.
QString TrayManager::digestText(const QList<Reminder>& reminders,
                                const QDateTime& now, bool pastoralNames) {
    const QDate today = now.date();
    const QDate tomorrow = today.addDays(1);
    const QDateTime staleCutoff = now.addSecs(-60 * 60);

    QList<Reminder> sorted = reminders;
    std::sort(sorted.begin(), sorted.end(), [](const Reminder& a, const Reminder& b) {
        return a.dueAt < b.dueAt;
    });

    QStringList todayItems;
    QStringList tomorrowItems;
    int laterThisWeek = 0;
    int pastoralToday = 0;
    int pastoralTomorrow = 0;
    int pastoralLater = 0;
    int pastoralTotal = 0;

    for (const Reminder& r : sorted) {
        if (!r.dueAt.isValid())
            continue;
        // A task or follow-up carries a date but no time; it counts for its
        // whole day. Timed items drop out once they are an hour past.
        const bool allDay = (r.dueAt.time() == QTime(0, 0));
        if (!allDay && r.dueAt < staleCutoff)
            continue;
        const QDate dueDate = r.dueAt.date();
        const bool pastoral = (r.type == "pastoral_followup") && !pastoralNames;
        const QString label = pastoral
            ? QString()
            : (allDay ? r.title
                      : r.dueAt.toString("HH:mm") + "  " + r.title);
        if (pastoral) {
            if (dueDate <= today) ++pastoralToday;
            else if (dueDate == tomorrow) ++pastoralTomorrow;
            else ++pastoralLater;
            continue;
        }
        if (dueDate <= today)
            todayItems << label;
        else if (dueDate == tomorrow)
            tomorrowItems << label;
        else
            ++laterThisWeek;
    }

    if (todayItems.isEmpty() && tomorrowItems.isEmpty()
        && laterThisWeek == 0 && pastoralTotal == 0)
        return QString(); // a quiet week should not cost anybody a toast

    QStringList body;
    const int shownToday = qMin(todayItems.size(), 3);
    if (!todayItems.isEmpty()) {
        body << AppTranslator::t("Today (%1):").arg(todayItems.size());
        for (int i = 0; i < shownToday; ++i)
            body << "  " + todayItems.at(i);
        if (todayItems.size() > shownToday)
            body << QString("  ") + AppTranslator::t("and %1 more").arg(todayItems.size() - shownToday);
    }
    const int shownTomorrow = qMin(tomorrowItems.size(), 2);
    if (!tomorrowItems.isEmpty()) {
        body << AppTranslator::t("Tomorrow (%1):").arg(tomorrowItems.size());
        for (int i = 0; i < shownTomorrow; ++i)
            body << "  " + tomorrowItems.at(i);
        if (tomorrowItems.size() > shownTomorrow)
            body << QString("  ") + AppTranslator::t("and %1 more").arg(tomorrowItems.size() - shownTomorrow);
    }
    if (laterThisWeek > 0)
        body << AppTranslator::t("%1 more in the next 7 days").arg(laterThisWeek);
    pastoralTotal = pastoralToday + pastoralTomorrow + pastoralLater;
    if (pastoralTotal > 0)
        body << AppTranslator::t("%1 pastoral follow-up(s) due").arg(pastoralTotal);

    QString title;
    if (!todayItems.isEmpty())
        title = AppTranslator::t("OpenEkklesia - %1 today").arg(todayItems.size());
    else if (!tomorrowItems.isEmpty())
        title = AppTranslator::t("OpenEkklesia - %1 tomorrow").arg(tomorrowItems.size());
    else if (pastoralTotal > 0)
        title = AppTranslator::t("%1 pastoral follow-up(s) due").arg(pastoralTotal);
    else
        title = AppTranslator::t("OpenEkklesia - this week");

    return title + "\n" + body.join("\n");
}

void TrayManager::rebuildUpcomingMenu() {
    if (!m_upcomingMenu)
        return;
    m_upcomingMenu->clear();

    if (m_lastReminders.isEmpty()) {
        m_upcomingMenu->setTitle(AppTranslator::t("Coming up"));
        QAction* empty = m_upcomingMenu->addAction(AppTranslator::t("Nothing scheduled in the next 7 days"));
        empty->setEnabled(false);
        return;
    }

    m_upcomingMenu->setTitle(QString("Coming up (%1)").arg(m_lastReminders.size()));

    QList<Reminder> sorted = m_lastReminders;
    std::sort(sorted.begin(), sorted.end(), [](const Reminder& a, const Reminder& b) {
        return a.dueAt < b.dueAt;
    });

    const QDateTime now = QDateTime::currentDateTime();
    for (const Reminder& r : sorted) {
        const int minutes = static_cast<int>(now.secsTo(r.dueAt) / 60.0);
        QString eta;
        if (minutes <= 0) eta = "now";
        else if (minutes < 24 * 60) eta = QString("in %1 h").arg(QString::number(minutes / 60.0, 'f', 0));
        else eta = QString("in %1 d").arg(QString::number(minutes / (24 * 60.0), 'f', 0));

        QAction* a = m_upcomingMenu->addAction(eta + "  -  " + r.title);
        a->setEnabled(false); // informational; "Show OpenEkklesia" opens the app
    }
}
