// The counter gallery: the pages of examples/gallery built from the original,
// material_ui at the version tools/golden pins. The start page and the frame
// follow examples/gallery/Main.qml and StartPage.qml.

import 'package:flutter/foundation.dart';
import 'package:material_ui/material_ui.dart';

import 'pages.dart';
import 'section.dart';

void main() {
  runApp(const GalleryApp());
}

/// The theme: ThemeData with the platform and the brightness, and nothing
/// else. It differs on purpose from buildTheme in tools/golden/lib/capture.dart,
/// which sets the font family Roboto: the gallery has the platform's own font,
/// as the Qt gallery and apps have it (docs/decisions/0019).
ThemeData buildTheme(TargetPlatform platform, Brightness brightness) {
  return ThemeData(
    platform: platform,
    brightness: brightness == Brightness.dark ? Brightness.dark : null,
  );
}

class GalleryApp extends StatefulWidget {
  const GalleryApp({super.key});

  @override
  State<GalleryApp> createState() => _GalleryAppState();
}

class _GalleryAppState extends State<GalleryApp> {
  ThemeMode _themeMode = ThemeMode.system;
  // As the Qt gallery's: the platform the app runs on, until one is chosen
  TargetPlatform _platform = defaultTargetPlatform;

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'M3 Reference',
      debugShowCheckedModeBanner: false,
      theme: buildTheme(_platform, Brightness.light),
      darkTheme: buildTheme(_platform, Brightness.dark),
      themeMode: _themeMode,
      home: StartPage(
        themeMode: _themeMode,
        platform: _platform,
        onThemeModeSelected: (ThemeMode mode) =>
            setState(() => _themeMode = mode),
        onPlatformSelected: (TargetPlatform platform) =>
            setState(() => _platform = platform),
      ),
    );
  }
}

/// The start page: what holds for the whole app, and the list of pages.
class StartPage extends StatelessWidget {
  const StartPage({
    super.key,
    required this.themeMode,
    required this.platform,
    required this.onThemeModeSelected,
    required this.onPlatformSelected,
  });

  final ThemeMode themeMode;
  final TargetPlatform platform;
  final ValueChanged<ThemeMode> onThemeModeSelected;
  final ValueChanged<TargetPlatform> onPlatformSelected;

  // In the order and with the names of the Qt gallery's boxes
  static const Map<ThemeMode, String> _brightnesses = <ThemeMode, String>{
    ThemeMode.system: 'System',
    ThemeMode.light: 'Light',
    ThemeMode.dark: 'Dark',
  };
  static const Map<TargetPlatform, String> _platforms =
      <TargetPlatform, String>{
        TargetPlatform.android: 'Android',
        TargetPlatform.fuchsia: 'Fuchsia',
        TargetPlatform.iOS: 'IOS',
        TargetPlatform.linux: 'Linux',
        TargetPlatform.macOS: 'MacOS',
        TargetPlatform.windows: 'Windows',
      };

  void _open(BuildContext context, GalleryPage page) {
    Navigator.of(context).push(
      MaterialPageRoute<void>(
        builder: (BuildContext context) => Scaffold(
          appBar: AppBar(title: Text(page.title)),
          body:
              page.builder?.call(context) ??
              (page.absent ? const _AbsentPage() : const _PendingPage()),
        ),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Material 3 gallery')),
      body: ListView(
        padding: const EdgeInsets.symmetric(vertical: 16),
        children: <Widget>[
          _Choice<ThemeMode>(
            label: 'Brightness',
            names: _brightnesses,
            value: themeMode,
            onChanged: onThemeModeSelected,
          ),
          _Choice<TargetPlatform>(
            label: 'Platform',
            names: _platforms,
            value: platform,
            onChanged: onPlatformSelected,
          ),
          const SizedBox(height: 12),
          for (final GalleryPage page in galleryPages)
            ListTile(
              title: Text(page.title),
              subtitle: page.pending
                  ? const Text('Not mirrored yet')
                  : page.absent
                  ? const Text('Not in the original')
                  : null,
              onTap: () => _open(context, page),
            ),
        ],
      ),
    );
  }
}

/// A label and a box to choose one of [names], a row of the start page.
class _Choice<T> extends StatelessWidget {
  const _Choice({
    required this.label,
    required this.names,
    required this.value,
    required this.onChanged,
  });

  final String label;
  final Map<T, String> names;
  final T value;
  final ValueChanged<T> onChanged;

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 4),
      child: Row(
        spacing: 12,
        children: <Widget>[
          SizedBox(width: 96, child: PageText(label)),
          Expanded(
            child: DropdownButton<T>(
              isExpanded: true,
              value: value,
              items: <DropdownMenuItem<T>>[
                for (final MapEntry<T, String> entry in names.entries)
                  DropdownMenuItem<T>(
                    value: entry.key,
                    child: Text(entry.value),
                  ),
              ],
              onChanged: (T? chosen) {
                if (chosen != null) {
                  onChanged(chosen);
                }
              },
            ),
          ),
        ],
      ),
    );
  }
}

/// What a page without a counterpart yet shows.
/// The placeholder of a page whose component the original lacks: it comes
/// from another origin (docs/decisions/0025).
class _AbsentPage extends StatelessWidget {
  const _AbsentPage();

  @override
  Widget build(BuildContext context) {
    return const Center(
      child: Padding(
        padding: EdgeInsets.all(16),
        child: PageText(
          'The original has no such component. The page in the Qt gallery '
          'shows one from another origin.',
        ),
      ),
    );
  }
}

class _PendingPage extends StatelessWidget {
  const _PendingPage();

  @override
  Widget build(BuildContext context) {
    return const Center(
      child: Padding(
        padding: EdgeInsets.all(16),
        child: PageText('This page is not mirrored here yet.'),
      ),
    );
  }
}
