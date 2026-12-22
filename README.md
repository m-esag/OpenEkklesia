# ⛪ OpenEkklesia — Modern Church Management System (ChMS)

> **Current release: `v26.12.14` (14 December 2026).** Versions follow CalVer
> `YY.MM.DD` — a version number is a release date, not a sequence. Offline-first
> desktop for 1–2 admins.
> No encryption, tax/IRS compliance, or WCAG AAA claims — `SECURITY.md` is
> authoritative on scope; the in-app manual documents the current product only,
> and `NOTES.md` holds the roadmap.

OpenEkklesia is a modern, high-performance C++20 / Qt6 desktop software application designed for church administration, congregation management, financial accounting, worship service planning, and pastoral care tracking.

OpenEkklesia is one of the only open-source church management systems that runs **fully offline as a native desktop app** — no server, no hosting, no telemetry, and pastoral records never leave the machine. The current wave of open-source ChMS projects is web-based or self-hosted; OpenEkklesia is a local application a small church can run on one laptop.

## 📦 Downloads

Prebuilt, self-contained artifacts are attached to each
[GitHub Release](../../releases) — no development tools needed to run the app.
The `v26.12.14` release page is being finalized; these are the artifact names
that ship:

| Platform | Artifact | Notes |
|---|---|---|
| Windows 10+ (x64) | `OpenEkklesia-26.12.14-win64-setup.exe` | Installer with Start Menu shortcut + uninstaller; data in `%APPDATA%\OpenEkklesia` |
| Windows 10+ (x64) | `OpenEkklesia-26.12.14-win64-portable.zip` | No install; extract and run. Keep the folder together — the exe needs its Qt DLLs |
| Linux (x86_64) | `OpenEkklesia-x86_64.AppImage` | glibc ≥ 2.35 (Ubuntu 22.04+, Fedora 36+, Mint 21+). Mark executable and run |

Artifacts are unsigned; Windows SmartScreen shows a one-time
*"More info → Run anyway"* warning.

## 🔐 First-Run Access

Sign-in is PIN-based (personal/small-church scope — see the security notes in
`SECURITY.md`). A fresh database seeds four accounts, all shipped publicly by
design and changeable in **Settings → Access PINs**:

| Account | Default PIN | Role |
|---|---|---|
| Admin | `1234` | Full access |
| Pastor | `5555` | Pastoral modules |
| Finance | `7777` | Giving & finance |
| Guest | `0000` | Read-only |

**Change these before real use.**

The first-run setup wizard also offers the interface language (English or
Español). The same choice lives in **Settings → Localization & Region**; a
language change applies after restarting OpenEkklesia.

---

## 🏗️ Architecture & Project Structure

The project follows a clean, domain-driven modular structure:

```
OpenEkklesia/
├── CMakeLists.txt              # Primary CMake Build Configuration
├── .clangd                     # Language Server Configuration
├── .gitattributes              # Line-ending normalisation (LF in the repo)
├── README.md                   # Architecture & Developer Documentation
├── NOTES.md                    # Future roadmap & decision log
├── DEVELOPMENT_GUIDELINES.md   # Code conventions every contributor follows
├── .github/workflows/          # CI (Linux + Windows) and the promotion gate
├── assets/i18n/es.json         # Spanish dictionary (staged with the binaries)
├── tests/                      # Integration tests covering the full app surface (ctest)
└── src/
    ├── main.cpp                # Application Entry Point & Bootstrap
    ├── common/                 # Shared app utilities
    │   ├── appcurrency.h       # Currency symbol helper (Settings → Localization)
    │   ├── appsettings.h / .cpp # JSON preference store (atomic writes)
    │   ├── apptranslator.h / .cpp # Dictionary translator (assets/i18n/es.json)
    │   ├── appdateformatter.h / .cpp   # Date formatting per the date-format setting
    │   ├── churchprofile.h / .cpp       # Church metadata & PDF letterhead
    │   ├── emptystateoverlay.h / .cpp   # "No X yet — <action>" empty states
    │   ├── flowlayout.h / .cpp          # Wrapping row/flow layout
    │   ├── tableutil.h         # Shared table conventions
    │   ├── givingstatementgenerator.h / .cpp  # Donor contribution statements
    │   └── icalgenerator.h / .cpp        # Shared iCalendar (RFC 5545) writer
    ├── database/               # Persistence & data sharing
    │   ├── databasemanager.h / .cpp   # SQLite, migrations, backup/restore
    │   └── datasharing.h / .cpp       # Scoped export/import ("split sharing")
    ├── integrations/           # Third-party service integrations
    │   ├── planningcenterclient.h / .cpp
    │   └── planningcenterdialog.h / .cpp
    └── ui/                     # Graphical User Interface Modules
        ├── core/               # App shell, navigation, command palette, kiosk, tray & theme engine
        │   ├── mainwindow.h / .cpp
        │   ├── commandpalette.h / .cpp
        │   ├── kioskwindow.h / .cpp
        │   ├── setupwizard.h / .cpp      # First-run church profile & language
        │   ├── traymanager.h / .cpp     # System tray icon & reminder collection
        │   ├── startuplaunchmanager.h / .cpp  # Start-at-login (Windows/macOS/Linux)
        │   ├── touchhelper.h / .cpp      # Touchscreen & pen detection
        │   ├── iconmanager.h / .cpp
        │   ├── usermanualdialog.h / .cpp
        │   └── thememanager.h / .cpp
        ├── people/             # Congregation directory & pastoral analytics
        │   ├── peoplewidget.h / .cpp
        │   ├── peoplecardutils.h / .cpp
        │   ├── tagchiputils.h / .cpp
        │   ├── givingsummaryservice.h / .cpp
        │   ├── pastoralhistoryservice.h / .cpp
        │   └── pastoralanalyticswidget.h / .cpp
        ├── finance/            # Giving batches, chart of accounts & inventory
        │   ├── contributionswidget.h / .cpp
        │   ├── inventorywidget.h / .cpp
        │   └── transactiondialog.h / .cpp
        ├── ministry/           # Service builder, planning, facilities, graph & Shepherd
        │   ├── servicebuilderwidget.h / .cpp
        │   ├── planningwidget.h / .cpp
        │   ├── facilitieswidget.h / .cpp
        │   ├── graphwidget.h / .cpp
        │   ├── shepherdwidget.h / .cpp
        │   ├── ministrymatch.h / .cpp
        │   ├── matchdialog.h / .cpp
        │   ├── ministryarchetypes.h
        │   └── synergyengine.h / .cpp
        └── admin/              # Settings & document vault
            ├── settingswidget.h / .cpp
            └── vaultwidget.h / .cpp
```

---

## 🚀 Building & Running

### Requirements
- **C++ Compiler**: GCC 13+ or Clang 16+ supporting C++20
- **Build System**: CMake 3.16+
- **Framework**: Qt 6.x (Modules: `Core`, `Widgets`, `Sql`, `Charts`, `PrintSupport`)

### Build Steps

```bash
# 1. Configure the build with CMake
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# 2. Compile the executable
cmake --build build

# 3. Launch OpenEkklesia
./build/OpenEkklesia
```

On Windows, `build-windows.ps1` does all of the above (build, deploy the Qt
runtime next to the binary, run the test suite):

```powershell
powershell -ExecutionPolicy Bypass -File .\build-windows.ps1
```

With the Visual Studio generator the app lands in
`build-windows\Release\OpenEkklesia.exe` (`build-windows\Debug\...` for
`-Config Debug`); single-config generators put it in `build-windows\`. The
script prints the absolute path as soon as the link step finishes, and
`windeployqt` copies the Qt DLLs/plugins next to it so it can be started by
double-click. Optional switches: `-SkipTests`, `-NoDeploy`, `-Run` (launch it
when done). On Linux, `build-linux-appimage.sh` produces the AppImage.

For a distributable Windows build, `build-windows-installer.ps1` validates the
deployed Release tree, then produces either an Inno Setup installer or a
portable ZIP:

```powershell
powershell -ExecutionPolicy Bypass -File .\build-windows-installer.ps1
#   dist\OpenEkklesia-26.12.14-win64-setup.exe   (requires Inno Setup 6; the
#   script auto-detects it, or pass -IsccPath)
powershell -ExecutionPolicy Bypass -File .\build-windows-installer.ps1 -Portable
#   dist\OpenEkklesia-26.12.14-win64-portable.zip
```

The installer creates a Start Menu shortcut that carries the app's
`OpenEkklesia.ChMS` AppUserModelID, which is what lets Windows deliver native
toasts (running the loose EXE without that shortcut falls back to a balloon).

### Running the tests

```bash
ctest --test-dir build --output-on-failure   # or run the test binary directly
```

The suite constructs real widgets, so it needs a display-less Qt platform
plugin: set `QT_QPA_PLATFORM=offscreen` on a headless machine. It currently
runs **over 2,000 checks, 0 failed required**. A run is hermetic: preferences
are redirected to a scratch settings directory (`OPENEKKLESIA_SETTINGS_DIR`)
and the database lives in a throwaway scratch directory, so your own saved
settings and data are never read or modified.

---

## 🌿 Branch flow

Three long-lived branches, promoted in this order:

```
Unstable   →   Testing   →   master
 (alpha)      (CI-verified)   (released)
```

Promotion is done with a **pull request**. The `Promotion` workflow builds
the *merge commit* and runs the test suite, and `ci.yml` runs the full
build matrix (Linux + Windows) on every push — read both results before
merging.

> GitHub branch protection is not available on private repositories for free
> plans, so the `Promotion` check is the only automated gate. Treat it as
> mandatory.

See `DEVELOPMENT_GUIDELINES.md` for the conventions to follow and `NOTES.md`
for the roadmap and current release state.

---

## 🗄️ Database Architecture

OpenEkklesia uses an embedded SQLite relational database (WAL mode, foreign-key
enforced, mmap + memory cached) with automatic versioned migrations and
scheduled backup snapshots (weekly by default):

- `people` / `households`: Member profiles, household groupings, membership lifecycle (Visitor → Regular Attender → Member → Inactive), spiritual gifts, tags, and contact details.
- `groups`: Ministries, small groups, serving teams, subgroup hierarchy, and meeting metadata.
- `entity_relationships`: Polymorphic connections (spouse, parent/child, household, and group membership/leadership) that power the Connection Graph.
- `accounts` / `transactions` / `splits` / `account_budgets`: Chart of accounts, fiscal budgets and double-entry ledger tables. Ledger entries are recorded from Finance → Contributions → “New Ledger Transaction” (balanced splits feed the dashboard “Total Assets” KPI); giving is tracked in `funds` / `contributions`.
- `funds` / `contributions`: Tithes, offerings, fund categories, and payment methods.
- `assets` / `checkout_logs`: Facilities and equipment inventory with serial numbers, conditions, and checkout history.
- `services` / `service_volunteers`: Worship service plans and volunteer scheduling.
- `attendance`: Kiosk self-service check-in ledger.
- `care_logs` / `member_history`: Pastoral care logs with follow-up flags, plus a unified activity/care timeline. History is pruned at startup according to the retention settings on the Database page.
- `ministry_tasks`: Planning initiatives and ministry roadmap tasks.
- `facility_reservations`: Room and equipment bookings.
- `board_motions`: Governance board minutes, motions, and votes.
- `vault_documents`: Document metadata, categories, and meeting records.
- `users`: Sign-in accounts with role-based access (admin, pastor, finance, readonly) and PINs.
- `member_skills`, `graph_layout`, `audit_log`, `schema_version`: Supporting skills, graph node-position cache, audit trail (auto-pruned per retention setting), and migration tracking.

> 🔐 On launch, OpenEkklesia prompts for a user PIN validated against `users`;
> the resolved role drives role-based access restrictions across modules
> (read-only Guest access is also available).

---

## 🎨 Theme Engine

Features a dynamic theme engine (`ThemeManager`) supporting:
- Dark Mode / Modern Themes (Catppuccin Macchiato inspired)
- Light Mode / System Theme Sync
- Dynamic Accent Color Palette
- Persistent theme state via the JSON settings store (`AppSettings`)

---

## 📜 License

OpenEkklesia is free software: you can redistribute it and/or modify it under
the terms of the **GNU General Public License v3.0** — see [LICENSE](LICENSE).
This program is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE. See the GNU GPL v3 for details.
