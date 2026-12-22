#include "appsettings.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QDebug>

#include <memory>

namespace {

QString settingsFilePath()
{
    const QString envDir = qEnvironmentVariable("OPENEKKLESIA_SETTINGS_DIR");
    if (!envDir.isEmpty())
        return envDir + "/OpenEkklesia/CHMS.json";

#if defined(Q_OS_WIN) || defined(Q_OS_MAC)
    const QString portableMarker =
        QCoreApplication::applicationDirPath() + "/.portable";
    if (QFile::exists(portableMarker))
        return QCoreApplication::applicationDirPath() + "/data/settings.json";
#endif

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return appData + "/settings.json";
}

// Every build up to 6fb2095 kept preferences in QSettings:
//     QSettings(NativeFormat, UserScope, "OpenEkklesia", "CHMS")
// which is HKCU\Software\OpenEkklesia\CHMS on Windows and
// ~/.config/OpenEkklesia/CHMS.conf on Unix. That store is invisible to the
// JSON store, so it has to be imported once, when the JSON store does not
// exist yet.
//
// OPENEKKLESIA_LEGACY_SETTINGS_INI names a specific INI file instead of the
// platform store: the suite uses it to exercise the import without reading the
// developer's real preferences, and it doubles as a manual recovery path.
//
// Returns null when no legacy store may be read at all.
std::unique_ptr<QSettings> legacySettingsSource()
{
    const QString iniPath = qEnvironmentVariable("OPENEKKLESIA_LEGACY_SETTINGS_INI");
    if (!iniPath.isEmpty())
        return std::make_unique<QSettings>(iniPath, QSettings::IniFormat);

    // The harness points the live store at a scratch directory and must never
    // reach the developer's real preferences through the back door.
    if (!qEnvironmentVariableIsEmpty("OPENEKKLESIA_SETTINGS_DIR"))
        return nullptr;

    return std::make_unique<QSettings>(QSettings::NativeFormat, QSettings::UserScope,
                                       QStringLiteral("OpenEkklesia"),
                                       QStringLiteral("CHMS"));
}

// Resilient JSON settings store. Backed by QSaveFile (write to temp, atomic
// rename) so a crash mid-write never corrupts the store. Loads lazily once
// per process; every write commits immediately.
class JsonSettingsStore
{
public:
    static JsonSettingsStore& instance()
    {
        static JsonSettingsStore store;
        return store;
    }

    static void resetForTesting()
    {
        JsonSettingsStore& s = instance();
        s.m_values.clear();
        s.m_loaded = false;
        s.m_writeBlocked = false;
        s.m_path = settingsFilePath();
    }

    void setValue(const QString& key, const QVariant& value)
    {
        load();
        if (value.isValid())
            m_values.insert(key, value);
        else
            m_values.remove(key);
        save();
    }

    QVariant value(const QString& key, const QVariant& fallback) const
    {
        load();
        return m_values.value(key, fallback);
    }

    void remove(const QString& key)
    {
        load();
        m_values.remove(key);
        save();
    }

    bool contains(const QString& key)
    {
        load();
        return m_values.contains(key);
    }

    QStringList keys() const
    {
        load();
        return m_values.keys();
    }

    void clear()
    {
        load();
        m_values.clear();
        save();
    }

private:
    JsonSettingsStore() { load(); }

    void load() const
    {
        if (m_loaded) return;
        m_loaded = true;

        // No store yet: the user may be upgrading from the QSettings era, so
        // try to carry their preferences across before reporting defaults.
        if (!QFileInfo::exists(m_path)) {
            importLegacy();
            return;
        }

        QFile f(m_path);
        if (!f.open(QIODevice::ReadOnly)) {
            quarantine(QStringLiteral("cannot open: %1").arg(f.errorString()));
            return;
        }
        const QByteArray raw = f.readAll();
        f.close();

        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            quarantine(QStringLiteral("invalid JSON: %1 at offset %2")
                           .arg(parseError.errorString())
                           .arg(parseError.offset));
            return;
        }
        if (!doc.isObject()) {
            quarantine(QStringLiteral("top-level value is not a JSON object"));
            return;
        }

        const QJsonObject obj = doc.object();
        for (auto it = obj.begin(); it != obj.end(); ++it)
            m_values.insert(it.key(), it.value().toVariant());
    }

    // One-time import of the pre-6fb2095 QSettings store. Writes only when
    // something was actually found, so a first run on a fresh machine does not
    // leave an empty settings.json behind.
    void importLegacy() const
    {
        // Explicit INI (suite + manual recovery) always wins — importing a
        // file the user named by hand is intentional on any flavor, portable
        // included.
        const bool explicitIni =
            !qEnvironmentVariableIsEmpty("OPENEKKLESIA_LEGACY_SETTINGS_INI");

        // Portable/USB runs never import the HOST machine's native store: it
        // belongs to the host, and copying it onto removable media would
        // propagate machine-local preferences (including Planning Center
        // credentials) without the user asking (P2, pastoral handoff review
        // — commit 8d573c1's message already claimed this exclusion).
#if defined(Q_OS_WIN) || defined(Q_OS_MAC)
        const QString portableMarker =
            QCoreApplication::applicationDirPath() + "/.portable";
        if (!explicitIni && QFile::exists(portableMarker))
            return;
#endif
        const std::unique_ptr<QSettings> legacy = legacySettingsSource();
        if (!legacy)
            return;

        const QStringList legacyKeys = legacy->allKeys();
        int imported = 0;
        for (const QString& key : legacyKeys) {
            // Credentials are machine-local too: Planning Center API keys
            // must never ride along with an imported preference set, on any
            // flavor of build.
            if (key.startsWith(QStringLiteral("pco/"), Qt::CaseInsensitive))
                continue;
            const QVariant v = legacy->value(key);
            if (!v.isValid())
                continue;
            m_values.insert(key, v);
            ++imported;
        }
        if (imported == 0)
            return;

        qInfo() << "AppSettings: imported" << imported
                << "preference(s) from the legacy QSettings store into" << m_path
                << "(pco/* credential keys excluded)";
        save();
    }

    // An existing store that cannot be parsed is user data, not an empty store:
    // move it aside and say so, so the next save writes a fresh file instead of
    // destroying the only copy.
    void quarantine(const QString& reason) const
    {
        const QString stamp =
            QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
        QString backup = m_path + QStringLiteral(".corrupt-") + stamp;
        for (int n = 1; QFile::exists(backup); ++n)
            backup = m_path + QStringLiteral(".corrupt-") + stamp
                     + QStringLiteral("-%1").arg(n);

        QFile existing(m_path);
        if (existing.rename(backup)) {
            qWarning() << "AppSettings: settings store unreadable (" << reason
                       << "); preserved it as" << backup
                       << "and continued with defaults";
            return;
        }

        // Cannot preserve the file: refuse to write, because the next commit
        // would destroy the user's only copy.
        m_writeBlocked = true;
        qWarning() << "AppSettings: settings store unreadable (" << reason
                   << ") and could not be preserved (" << existing.errorString()
                   << "); refusing to overwrite" << m_path;
    }

    void save() const
    {
        if (m_writeBlocked) {
            qWarning() << "AppSettings: not writing" << m_path
                       << "- the unreadable store could not be preserved";
            return;
        }
        QDir().mkpath(QFileInfo(m_path).absolutePath());
        QSaveFile f(m_path);
        if (!f.open(QIODevice::WriteOnly)) {
            qWarning() << "AppSettings: cannot write" << m_path << f.errorString();
            return;
        }
        QJsonObject obj;
        for (auto it = m_values.begin(); it != m_values.end(); ++it)
            obj.insert(it.key(), QJsonValue::fromVariant(it.value()));
        f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
        if (!f.commit())
            qWarning() << "AppSettings: commit failed for" << m_path;
    }

    QString m_path = settingsFilePath();
    mutable QMap<QString, QVariant> m_values;
    mutable bool m_loaded = false;
    mutable bool m_writeBlocked = false;
};

} // namespace

AppSettings::AppSettings() = default;

void AppSettings::setValue(const QString& key, const QVariant& value)
{
    JsonSettingsStore::instance().setValue(key, value);
}

QVariant AppSettings::value(const QString& key, const QVariant& fallback) const
{
    return JsonSettingsStore::instance().value(key, fallback);
}

void AppSettings::remove(const QString& key)
{
    JsonSettingsStore::instance().remove(key);
}

bool AppSettings::contains(const QString& key) const
{
    return JsonSettingsStore::instance().contains(key);
}

QStringList AppSettings::allKeys() const
{
    return JsonSettingsStore::instance().keys();
}

void AppSettings::clear()
{
    JsonSettingsStore::instance().clear();
}

QString AppSettings::storagePath()
{
    return settingsFilePath();
}

void AppSettings::resetForTesting()
{
    JsonSettingsStore::resetForTesting();
}
