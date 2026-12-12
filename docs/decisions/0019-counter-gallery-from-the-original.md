# 0019. A counter gallery built from the original

Status: accepted (2026-12-12)

## Context

The image comparison (`tools/golden`, `tools/compare`) checks looks with numbers, scene by
scene. What it does not show is how a control feels in use on a device: the press, the
ripple, motion, sheets and dialogs in a running app. That is judged by hand, and by hand
only side by side: the gallery (`examples/gallery`) and the same pages built from the
original, on the same phone. Such a second app is only useful while it shows the same
pages; a page added on one side only makes the comparison miss it.

## Decision

- The counter gallery is a Flutter app in `tools/gallery_reference`, beside the other
  tools that compare the port with the original. It uses the original package at the
  version and on the SDK that `tools/golden` pins, and its own runners for iOS and
  macOS. Its package is `material3_gallery_reference`, its display name "M3 Reference".
- It has the gallery's pages: the same titles in the same order, each page with the same
  controls, states and texts, the original's widget for the port's control of the same
  name. Its start page has the same controls for the whole app: brightness and platform.
- A new or changed gallery page gets its counterpart in the same commit (CONTRIBUTING.md,
  "Gallery"). The CTest entry `gallery/pages` (`tools/gallery_reference/check_pages.py`)
  fails when the page lists differ, when a page's counterpart is missing, or when its
  fixed texts differ. A page not mirrored yet is marked pending and opens a placeholder.
- The theme is the platform and the brightness only, with the platform's own font, as the
  gallery and apps have it, and not Roboto as the references of `tools/golden`. The text
  size follows the system's, unclamped, as in the gallery.
- Bundle identifier and team are placeholders in the repository; one's own go into a
  local file that git ignores.

## Consequences

- The gallery's pages scroll with Qt Quick's `Flickable`, the counter gallery's with the
  original's scroll physics. Components are judged side by side; page scrolling is not
  part of the comparison.
- A gallery page costs a second file, in Dart. The check catches a missing page and
  changed headings, not a changed control: that stays with review.
- Pages without fixed texts on them are checked for their title and file only.
- The counter gallery needs the Flutter SDK; the style's build and tests do not. The
  CTest entry needs only Python 3.
