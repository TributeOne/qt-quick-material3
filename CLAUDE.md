# qt-quick-material3

Material 3 for Qt Quick: a Qt Quick Controls style on `QtQuick.Templates` plus extra types,
ported from the Material library of Flutter at a pinned version. BSD-3-Clause.

This repo is public. Treat everything written into it as public at all times.

## Rules

- The conventions in @CONTRIBUTING.md are binding: layout, naming, code style, parts,
  source references, tests, commits. When they are silent, do what Qt itself does. Do not
  invent a new pattern when the repo already has one.
- Everything written into the repo is English, including commit messages, even when the
  conversation with the user is in another language.
- Commits only after the user approved them in the current task. Show the diff summary
  and the commit message first. Never push or change anything on GitHub without being
  asked.
- No personal data in any file or commit: no real names, email addresses, Apple team IDs,
  personal bundle IDs or absolute home paths.
- A value is ported, not designed: it comes from the source at the version in
  `cmake/SourcePin.cmake` and carries its file and line as a comment.
- Add nothing in advance. A component enters the repo when an app needs it.
- Before adding a file or directory, check where CONTRIBUTING.md puts it. If no rule
  fits, ask instead of creating a new place.
- When a decision that shapes the project is made with the user, add a record to
  `docs/decisions/` (context, decision, consequences) in the same task.
- If a convention turns out to be wrong or missing, propose a change to CONTRIBUTING.md
  instead of deviating silently.

## Verifying a change

- Desktop: build for macOS, run `ctest` and the `all_qmllint` target (README.md, "Build
  and test"). Configure with `MATERIAL3_SOURCE_DIR` when the source is on the machine;
  without it the two checks against the source are skipped, and the report says so.
- iOS: the gallery must build for the simulator with the static Qt and start with the
  style `Material3` (its first log line says so).
- Report what was run and what was not.
