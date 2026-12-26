// The counterpart of examples/gallery/pages/ThemePage.qml.
//
// The values of the theme as this page has them: inherited from the app, where the start
// page sets brightness and platform.
//
// The Qt side's Theme.brightness has System, Light and Dark. The original's ThemeData has
// only light and dark: System is the app's ThemeMode, which MaterialApp resolves to one
// of its two themes (app.dart:938-945). So brightness shows the themeMode of the
// MaterialApp above the page, which the start page sets; dark is ThemeData.brightness,
// which the Qt side's Theme.dark resolves to. The Qt side's Theme.fontFamily is the
// original's ThemeData(fontFamily:), which ThemeData applies to its text themes and does
// not keep (theme_data.dart:606-609): the app passes none, so the value is the Qt page's
// text for an empty family.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ThemePage extends StatelessWidget {
  const ThemePage({super.key});

  // in the order and with the names of the Qt side's enumerators
  static const Map<ThemeMode, String> brightnessNames = <ThemeMode, String>{
    ThemeMode.system: 'System',
    ThemeMode.light: 'Light',
    ThemeMode.dark: 'Dark',
  };
  static const Map<TargetPlatform, String> platformNames =
      <TargetPlatform, String>{
        TargetPlatform.android: 'Android',
        TargetPlatform.fuchsia: 'Fuchsia',
        TargetPlatform.iOS: 'IOS',
        TargetPlatform.linux: 'Linux',
        TargetPlatform.macOS: 'MacOS',
        TargetPlatform.windows: 'Windows',
      };

  @override
  Widget build(BuildContext context) {
    final ThemeData theme = Theme.of(context);
    final bool dark = theme.brightness == Brightness.dark;
    final ThemeMode? mode = context
        .findAncestorWidgetOfExactType<MaterialApp>()
        ?.themeMode;
    final String brightness = mode != null
        ? brightnessNames[mode]!
        : (dark ? 'Dark' : 'Light');
    // A grid of two columns, 24 apart, its rows 8 apart, in a page that scrolls
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Table(
        columnWidths: const <int, TableColumnWidth>{
          0: IntrinsicColumnWidth(),
          1: FlexColumnWidth(),
        },
        children: <TableRow>[
          _row(const PageText('brightness'), brightness),
          _row(const PageText('dark'), dark ? 'true' : 'false'),
          _row(const PageText('platform'), platformNames[theme.platform]!),
          _row(const PageText('fontFamily'), "(empty: the platform's family)"),
        ],
      ),
    );
  }

  static TableRow _row(Widget name, String value) {
    return TableRow(
      children: <Widget>[
        Padding(
          padding: const EdgeInsetsDirectional.only(end: 24, bottom: 8),
          child: name,
        ),
        Padding(
          padding: const EdgeInsets.only(bottom: 8),
          child: PageText(value),
        ),
      ],
    );
  }
}
