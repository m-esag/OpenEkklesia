# Security Policy

## Scope: what OpenEkklesia is (and is not)

OpenEkklesia is an **offline-first, single-congregation desktop application**
built for small churches (1–2 administrators). Its security posture is scoped
to that reality:

- **Authentication is a 4-digit PIN gate** (seeded defaults `1234` / `5555` /
  `7777` / `0000`, all printed on the login screen by design and changeable in
  Settings → Access PINs). PINs are stored in the local `users` table and are
  not a substitute for OS-level account security.
- **The database is a local SQLite file** with no network listener, no cloud
  sync, and no telemetry. Whoever can read the machine's user profile can read
  the data; disk-level protection (BitLocker/LUKS) is the right layer for that.
- **No encryption of data at rest.** The README's honesty note applies: do not
  treat OpenEkklesia as an encrypted records system.
- **Not tax/IRS compliance software.** OpenEkklesia owns donor-level giving
  records and can emit contribution statements; the general ledger stays in a
  dedicated bookkeeping package (e.g. GnuCash).

## Accepted risks (product decisions, Nov 2026 audit)

- **PINs are stored in plaintext** in the local `users` table. This is a
  deliberate decision for the personal-tool threat model: protection of the
  database file is delegated to disk-level encryption (BitLocker/LUKS) and
  physical security of the machine. If the threat model ever includes a
  stolen or shared database file, this decision must be revisited (salted
  PIN hashing + online lockout).
- **Kiosk check-in requires no identity proof** beyond knowing a phone number
  or barcode. The kiosk is designed for unsupervised, low-friction nursery
  check-in; false attendance records are an accepted operational risk, and
  attendance history can be corrected by an admin.
- **Pastoral notes are visible to every signed-in role** (Admin, Pastor,
  Finance, Guest). Roles gate *editing*, not reading: the Admin Notes field
  on a member profile (care notes, prayer needs, counseling context) is
  intentionally readable by anyone who has signed in, on the model that
  anyone trusted with a church laptop is trusted with its records. The
  free-text notes are export-safe (never included in vCard/CSV exports).
  If a deployment ever needs per-role note confidentiality, this is the
  decision to revisit.

## Supported versions

Security fixes land on the latest release tag. As a pre-1.0 project we do not
backport to older tags.

## Reporting a vulnerability

Please **do not open a public issue** for something exploitable. Use GitHub's
*Report a vulnerability* flow (Security tab → Private vulnerability reporting)
so fixes can land before disclosure. Include the version, OS, and the minimum
steps to reproduce.

For non-sensitive bugs, regular issues are welcome.
