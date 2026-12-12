// The counterpart of examples/gallery/pages/TypographyPage.qml.
//
// The text theme: one line per style of the theme's textTheme, in its style, with its
// numbers and the family it names. The font family typed here is set on this page, as
// ThemeData(fontFamily:); the lines without a style keep the app's font.
//
// The field is the original's TextField, which the Qt side's TextField ports; its family
// is taken when editing finishes, on submit or when the field loses the focus, as Qt's
// editingFinished. The Clear button is Qt's Basic Button on the Qt page (the style has
// none yet, docs/decisions/0007); here it is the closest control of the original, an
// ElevatedButton. The family is set as the Qt side's Theme.fontFamily ports it: a
// ThemeData of the app's platform and brightness with fontFamily, which applies it to the
// text themes (theme_data.dart:604-607).
//
// The numbers are the TextStyle's: fontSize, the weight's value, the height of a line in
// pixels, the multiple height and letterSpacing. The height of a line in pixels is what
// the original lays a line of the style out with (TextPainter.preferredLineHeight, flutter:
// painting/text_painter.dart:1129), at the text scale 1 as on the Qt page. The original
// has no public way to ask which family the system really draws with: the last value is
// the family the style names, which the engine resolves (the platform's family names of
// typography.dart, such as Roboto or CupertinoSystemText).

import 'package:material_ui/material_ui.dart';

import '../values.dart';

class TypographyPage extends StatefulWidget {
  const TypographyPage({super.key});

  // in the order of the source's TextTheme
  static const List<String> styleNames = <String>[
    'displayLarge',
    'displayMedium',
    'displaySmall',
    'headlineLarge',
    'headlineMedium',
    'headlineSmall',
    'titleLarge',
    'titleMedium',
    'titleSmall',
    'bodyLarge',
    'bodyMedium',
    'bodySmall',
    'labelLarge',
    'labelMedium',
    'labelSmall',
  ];

  @override
  State<TypographyPage> createState() => _TypographyPageState();
}

TextStyle _style(TextTheme theme, String name) {
  final TextStyle? style = switch (name) {
    'displayLarge' => theme.displayLarge,
    'displayMedium' => theme.displayMedium,
    'displaySmall' => theme.displaySmall,
    'headlineLarge' => theme.headlineLarge,
    'headlineMedium' => theme.headlineMedium,
    'headlineSmall' => theme.headlineSmall,
    'titleLarge' => theme.titleLarge,
    'titleMedium' => theme.titleMedium,
    'titleSmall' => theme.titleSmall,
    'bodyLarge' => theme.bodyLarge,
    'bodyMedium' => theme.bodyMedium,
    'bodySmall' => theme.bodySmall,
    'labelLarge' => theme.labelLarge,
    'labelMedium' => theme.labelMedium,
    'labelSmall' => theme.labelSmall,
    _ => throw ArgumentError.value(name, 'name', 'not a style'),
  };
  return style!;
}

/// The height of a line of [style] as the original lays it out, at the text
/// scale 1.
double _lineHeight(TextStyle style) {
  final TextPainter painter = TextPainter(
    text: TextSpan(text: 'x', style: style),
    textDirection: TextDirection.ltr,
  );
  final double height = painter.preferredLineHeight;
  painter.dispose();
  return height;
}

class _TypographyPageState extends State<TypographyPage> {
  final TextEditingController _field = TextEditingController();
  final FocusNode _fieldFocus = FocusNode();
  String? _fontFamily;

  @override
  void initState() {
    super.initState();
    _fieldFocus.addListener(() {
      // the page may be on its way out when the field loses the focus
      if (!_fieldFocus.hasFocus && mounted) {
        _selectFontFamily(_field.text);
      }
    });
  }

  @override
  void dispose() {
    _fieldFocus.dispose();
    _field.dispose();
    super.dispose();
  }

  void _selectFontFamily(String family) {
    setState(() => _fontFamily = family.isEmpty ? null : family);
  }

  @override
  Widget build(BuildContext context) {
    final ThemeData appTheme = Theme.of(context);
    // The family holds for this page only, as Theme.fontFamily on the Qt page's root
    final ThemeData theme = _fontFamily == null
        ? appTheme
        : ThemeData(
            platform: appTheme.platform,
            brightness: appTheme.brightness,
            fontFamily: _fontFamily,
          );
    return Theme(
      data: theme,
      child: Builder(
        builder: (BuildContext context) => _content(Theme.of(context)),
      ),
    );
  }

  Widget _content(ThemeData theme) {
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 12,
        children: <Widget>[
          Row(
            spacing: 12,
            children: <Widget>[
              Expanded(
                child: TextField(
                  controller: _field,
                  focusNode: _fieldFocus,
                  decoration: const InputDecoration(
                    hintText: "Font family (empty: the platform's)",
                  ),
                  onSubmitted: _selectFontFamily,
                ),
              ),
              ElevatedButton(
                onPressed: () {
                  _field.clear();
                  _selectFontFamily('');
                },
                child: const Text('Clear'),
              ),
            ],
          ),
          const Text(
            'size / weight / line height in pixels (and as a multiple of the '
            'size) / letter spacing, and the family in use',
          ),
          for (final String name in TypographyPage.styleNames)
            _StyleEntry(
              name: name,
              style: _style(theme.textTheme, name),
              valuesColor: theme.colorScheme.onSurfaceVariant,
            ),
        ],
      ),
    );
  }
}

/// One style: its name in the style, and its numbers below in onSurfaceVariant.
class _StyleEntry extends StatelessWidget {
  const _StyleEntry({
    required this.name,
    required this.style,
    required this.valuesColor,
  });

  final String name;
  final TextStyle style;
  final Color valuesColor;

  @override
  Widget build(BuildContext context) {
    final double size = style.fontSize!;
    final String values =
        '${qmlNumber(size)} / ${style.fontWeight!.value} / '
        '${qmlNumber(_lineHeight(style))} (${qmlNumber(style.height!)}) / '
        '${qmlNumber(style.letterSpacing!)}   ${style.fontFamily ?? ''}';
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: <Widget>[
        Text(
          name,
          style: style,
          maxLines: 1,
          softWrap: false,
          overflow: TextOverflow.ellipsis,
        ),
        Text(
          values,
          style: TextStyle(color: valuesColor),
          maxLines: 1,
          softWrap: false,
          overflow: TextOverflow.ellipsis,
        ),
      ],
    );
  }
}
