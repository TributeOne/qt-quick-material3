# 0028. A popup's Theme hears of every input change of its source, without a signal

Status: accepted (2026-12-21)

Adds to [0010](0010-theme-propagation-and-popups.md) and
[0017](0017-popups-follow-their-parent.md).

## Context

A popup's Theme follows the Theme of its parent item, its source (0017), which is not its
attached parent and does not push its changes to it. It listened to the source's change
signals of the inputs. With the inputs of 0026 and 0027 that is not enough: a density or tap
target size set on the source equal to the platform's changes nothing the source resolves and
emits no signal, but holds in a popup whose own platform has other values.

Two ways were open: one signal on the source for every change of an input, or a list on the
source of the Themes that follow it. A signal of the attached type is part of its meta-object:
QML sees it and it lands in the type's description, though no app has a use for it.

## Decision

- The source keeps a list of the popups' Themes that follow it (`QList<QPointer<Theme>>`),
  added in `setSource()` and taken away when the follower changes its source; a follower that
  is gone leaves a null, which is skipped and taken away at the next addition.
- Every change of an input of the source, whatever it resolves to, calls `inheritFromSource()`
  on each follower, once per change, from the one path every change takes (`setInputs()`). A
  value set again is no change and reaches no follower.
- The attached type has no signal for it.

## Consequences

- A popup takes an input of its parent item also when the parent's resolved values stay the
  same, and keeps the inputs it sets itself.
- Nothing of the mechanism is visible from QML.
