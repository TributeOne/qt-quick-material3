# 0035. The rest of the component library enters before an app needs it

Status: accepted (2026-12-28)

Adds an exception to the rule that nothing enters in advance, beside those of
[0025](0025-parts-the-source-lacks.md) and
[0032](0032-material-3-expressive-as-a-second-level.md). The rule stays for everything that
is not named here.

## Context

A component entered this project when an app needed it. About half of the source's component
library is ported that way, and with it the expensive half: theme, ink, shadow, text, motion.
What is missing is spread over every family, so that whoever builds an app with this style
meets a gap early: there is no elevated button, no navigation rail, no date picker.

The options were:

- Keep the rule and let the gaps close as apps ask.
- Port what is missing of Material 3 now, as a named list.

## Decision

The following components of the source are ported now, whether an app needs them or not:

- **Gaps in families that exist:** ElevatedButton; the regular, small and large
  FloatingActionButton; the filled and the outlined Card; Chip, ActionChip, ChoiceChip and
  InputChip; Badge; CircleAvatar; RangeSlider.
- **New families:** NavigationRail; Drawer and NavigationDrawer; MenuAnchor, MenuBar and
  submenus; DropdownMenu; SearchAnchor and its search view; the carousel; the medium and the
  large AppBar with their flexible space.
- **Large components:** the date pickers; the time picker; DataTable and PaginatedDataTable;
  Stepper; ExpansionPanel; Autocomplete; ReorderableListView; the page transitions.

Each has both levels when it enters, as 0032 asks: its Expressive form from the source, else
from Compose Material 3, else "no difference" in the table of docs/expressive.md.

Not planned are the components the source keeps for Material 2 (BottomNavigationBar,
ToggleButtons, DropdownButton, ButtonBar, MaterialButton), and MaterialApp, Scaffold as a
whole, the localizations, the form fields, AboutDialog and LicensePage, for which Qt has
its own concepts or which are no components.

## Consequences

- A move of the pin has to look at every component, also at those no app uses.
- A component nobody uses yet was only seen by its tests and the image comparison. Its
  interface can change when the first app uses it.
