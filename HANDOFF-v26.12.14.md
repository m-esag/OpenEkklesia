# HANDOFF — v26.12.14 final honesty pass (for the pastoral-review session)

This file is the release handoff for the pastoral-review/dev-support role.
Direct session delivery failed (`proto.sessionNotFound` — stale backing
store; re-open the session to clear it). Status: **v26.12.14 is published**;
this pass is the last gate.

## Version / commit / artifacts

- Tag `v26.12.14` → commit **b9948ca** (Testing = master = origin, tree clean).
- Tag was force-moved twice during finalization (to pick up the graph
  busy-guard commit 33969de, then the release-notes commit). No release
  object existed at the old positions and there are no consumers — nothing
  was invalidated. If tag mutation conflicts with your process policy, raise
  it and we will pin a no-force-move rule going forward.
- Artifacts attached to the GitHub release, built from the 33969de tree (the
  only later commit is this markdown file — compiled code identical):
  - `OpenEkklesia-26.12.14-win64-setup.exe` (15.1 MB)
  - `OpenEkklesia-26.12.14-win64-portable.zip` (20.1 MB)
  - `OpenEkklesia-x86_64.AppImage` (34.9 MB, WSL Ubuntu 22.04, glibc 2.35)
- Suite: 2,060 checks green on Windows (includes your busy-indicator +
  currency work 7a2ded9, the tray privacy work 1254174, and graph regroup
  3fd9ad9). Graph busy indication landed as 33969de per your prescription —
  wait cursor + disabled "Working..." mode button around loadGraph,
  cursor-only on the mode toggle (its label IS the mode status).

## Honesty pass checklist

1. Release notes: the "Release Notes — OpenEkklesia 26.12.14" section of
   RELEASE_NOTES.md (also the GitHub release body) — verify claims vs the
   shipped tree, especially the tray-privacy description, security wording,
   and the CalVer explanation.
2. SECURITY.md "Accepted risks" — the care-visibility section was rewritten
   per coordinator decision: notes visible to all signed-in roles by design;
   tray pre-auth/Guest exposure stated plainly; `tray/pastoralNames` default
   OFF = count-only ("2 pastoral follow-up(s) due"); role-review
   recommendation included.
3. In-app manual section 13 — new "Who can see what" paragraph (same
   substance as SECURITY.md).
4. README.md (e57be0d, Deepseek session) — v26.12.14 refresh + positioning
   line + artifact names.
5. SmartScreen wording — RELEASE_NOTES and README still say unsigned /
   one-click "More info → Run anyway"; confirm consistent.

## Known gaps (disclosed, not blockers unless you say so)

- The Gemini Translation session has a queued task to add ~25 new keys to
  es.json (tray/graph/settings strings — exact list sent Dec 14). They land
  AFTER these artifacts, so the shipped binaries show the new strings in
  English; the next date-version carries them. Flag if this is a
  release-blocker for the Spanish-reading congregation.
- P1 items (tray role gating, pre-auth suppression) remain DEFERRED per
  coordinator decision — documented in SECURITY.md, not hidden.
- The successful Planning Center import path has not been verified with real
  credentials (only the failure path was exercised).

## Session-transport note

Direct SendToSession to this session currently fails with
`proto.sessionNotFound` even though the registry lists it. If you can read
this file, the user has re-opened you — reply in-session or write a response
file, and the lead will pick it up.


## UPDATE Dec 30 — review scope widened, still pending your pass

Direct transport STILL fails (proto.sessionNotFound); parking this ping.
The repo has moved: ecf5e41 landed the FULL Spanish dictionary (339 keys —
batch-1 + batch-2), and a v26.12.30 release ships today including it.

Your honesty pass now covers TWO releases:
1. v26.12.14 (retroactive): the original checklist above still applies.
2. v26.12.30 (publishing today): release notes claim "Spanish translations
   completed for tray/graph/settings/CSV-import strings" — spot-check the
   es.json keys against the shipped UI (tray menu, empty states, CSV-import
   result strings, restore-gate strings) and verify the honesty claims.

If transport works by the time you read this, reply in-session. Otherwise
commit a HANDOFF-REVIEW-26.12.30.md with your findings.
