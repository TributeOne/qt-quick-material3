# 0027. The visual density and the tap target size can be set on Theme

Status: accepted (2026-12-21)

Adds to [0010](0010-theme-propagation-and-popups.md) (inherited inputs).

## Context

The source's `ThemeData` takes a `visualDensity` and a `materialTapTargetSize` and uses the
platform's only when none is given (`theme_data.dart:479-491`). The style handed out the
platform's and nothing else, read-only.

From QML a value type is set by a JavaScript object, property by property
(`QML_STRUCTURED_VALUE`), or by a primitive value through an invokable constructor that takes
one argument (`QML_CONSTRUCTIBLE_VALUE`). The source's named densities are constants
(`VisualDensity.compact`, ...), which QML has no way to name on a value type but a string. The
constructor that takes the string cannot refuse it: QML builds the value and hands it to the
property's setter.

## Decision

- `Theme.visualDensity` and `Theme.tapTargetSize` can be set, and are inherited and reset like
  the other inputs. Not set, they are the platform's, as `ThemeData`'s `??=` takes them.
- From QML a density is set by the name of one of the source's (`"standard"`,
  `"comfortable"`, `"compact"`) or by its two numbers, in an assignment or as a binding
  declared on an item; numbers outside -4 to 4 are moved to the nearer bound with a warning,
  where the source asserts.
- A name the source does not have is refused, and the density stays, set or the platform's, as
  a refused text scale stays (0026): the constructor that takes a string marks such a density
  as not valid (`VisualDensity::isValid()`, the numbers of the standard one) and warns, and
  `Theme.setVisualDensity()` refuses a density that is not valid with a warning of its own.

## Consequences

- A density or tap target size set on an item holds below it whatever platform is set further
  down, as in the source, where a `ThemeData` that is given one keeps it.
- A `visualDensity` value made from an unknown name and used outside Theme (a property of an
  app's own) has the standard density's numbers; only the Theme refuses it.
- An unknown name is a known difference: the source has no names to get wrong (README).
