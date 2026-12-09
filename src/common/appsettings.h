#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QString>
#include <QStringList>
#include <QVariant>

// Central access point for the application's stored preferences.
//
// Storage is a JSON document at the first resolvable-writable location:
//   1. OPENEKKLESIA_SETTINGS_DIR env (test harness hermeticity)
//   2. <exe dir>/data/settings.json  when a .portable marker exists
//   3. <APPDATA>/<org>/settings.json otherwise
//
// Why not QSettings: on Windows build 26300 both QSettings backends
// (registry and INI) fail with AccessError for this application while plain
// file I/O from the same process works — silently breaking every preference
// write (module toggles, themes, church profile). This store writes with
// QSaveFile and verifies each commit.
//
// Two data-safety rules, both prompted by the store shipped in 6fb2095:
//   * No store yet means the user may be upgrading from the QSettings era, so
//     the old keys are imported once from
//     QSettings(NativeFormat, UserScope, "OpenEkklesia", "CHMS") — i.e.
//     HKCU\Software\OpenEkklesia\CHMS on Windows and
//     ~/.config/OpenEkklesia/CHMS.conf elsewhere — before defaults are
//     reported. Without that an upgrade silently resets every preference.
//   * A store that exists but cannot be parsed is never treated as empty: it
//     is renamed to "<file>.corrupt-<timestamp>" with a logged warning, so the
//     next write cannot destroy the user's only copy.
//
// Key semantics match QSettings: "/" in a key is a group separator, stored
// here as literal "group/key" strings in a flat JSON map.
class AppSettings
{
public:
    AppSettings();

    void setValue(const QString& key, const QVariant& value);
    QVariant value(const QString& key, const QVariant& fallback = QVariant()) const;
    void remove(const QString& key);
    bool contains(const QString& key) const;
    QStringList allKeys() const;
    void clear();

    void sync() {}

    // Absolute path of the JSON store file, resolved with the same precedence
    // used for reads/writes. Exposed so Settings can display the location.
    static QString storagePath();

    // Drops the process-wide cached store so the next access re-resolves the
    // path and re-reads from disk. Used by the test suite only; the
    // application never calls it.
    static void resetForTesting();
};

// Inline helper for one-shot preference reads.
inline QVariant appSetting(const QString& key, const QVariant& fallback = QVariant()) {
    AppSettings s;
    return s.value(key, fallback);
}

#endif // APPSETTINGS_H
