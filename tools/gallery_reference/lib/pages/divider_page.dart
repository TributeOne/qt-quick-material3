// The counterpart of examples/gallery/pages/DividerPage.qml.
//
// Divider and VerticalDivider: the default line, indents, a hairline, and vertical ones
// between pieces of text.
//
// The vertical ones stand in a row at least 48 high, the dividers as high as the row. The
// long text between them keeps its line while it fits and wraps when the row does not fit
// the page, as the Qt page's RowText (a PageText as wide as its line at most); like that
// one it is no PageText, so its text is not one of the fixed texts.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class DividerPage extends StatelessWidget {
  const DividerPage({super.key});

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const PageText('default'),
        const Divider(),
        const PageText('indent 16, end indent 24'),
        const Divider(indent: 16, endIndent: 24),
        const PageText('thickness 4, radius 2'),
        const Divider(
          thickness: 4,
          radius: BorderRadius.all(Radius.circular(2)),
        ),
        const PageText('thickness 0: a hairline, one pixel of the screen'),
        const Divider(thickness: 0),
        const PageText('vertical'),
        const Padding(padding: EdgeInsets.only(top: 8), child: _VerticalRow()),
      ],
    );
  }
}

/// The row of vertical dividers between pieces of text, at least 48 high.
///
/// Where the row does not fit even with the long text wrapped at its widest
/// word, its pieces wrap to the next line instead of running past the edge
/// (the Qt page's row runs past it there). That happens at no phone's width
/// with the platform's font, only with a wider one, such as the one of the
/// widget tests.
class _VerticalRow extends StatelessWidget {
  const _VerticalRow();

  static const String _longText = 'indent 8, end indent 8';
  static const List<String> _shortTexts = <String>[
    'default',
    'hairline',
    'end',
  ];

  // three dividers, 16 wide each (divider.dart, VerticalDivider.width)
  static const double _dividers = 3 * 16;

  @override
  Widget build(BuildContext context) {
    final TextStyle style = Theme.of(context).textTheme.bodyMedium!
        .copyWith(fontSize: 16);
    final TextScaler textScaler = MediaQuery.textScalerOf(context);
    final TextDirection textDirection = Directionality.of(context);
    double widthOf(String text) => TextPainter.computeWidth(
      text: TextSpan(text: text, style: style),
      textDirection: textDirection,
      textScaler: textScaler,
    );
    double needed = _dividers;
    for (final String text in _shortTexts) {
      needed += widthOf(text);
    }
    double widestWord = 0;
    for (final String word in _longText.split(' ')) {
      final double width = widthOf(word);
      if (width > widestWord) {
        widestWord = width;
      }
    }
    needed += widestWord;
    return LayoutBuilder(
      builder: (BuildContext context, BoxConstraints constraints) {
        if (constraints.maxWidth < needed) {
          return Wrap(
            crossAxisAlignment: WrapCrossAlignment.center,
            children: _pieces(wrapped: true),
          );
        }
        return ConstrainedBox(
          constraints: const BoxConstraints(minHeight: 48),
          child: IntrinsicHeight(child: Row(children: _pieces(wrapped: false))),
        );
      },
    );
  }

  // The pieces in their order. In a wrapped row a divider is 48 high; in the
  // row it is as high as the row, and the long text takes what is left.
  static List<Widget> _pieces({required bool wrapped}) {
    Widget divider(VerticalDivider divider) =>
        wrapped ? SizedBox(height: 48, child: divider) : divider;
    const Widget longText = _RowText(_longText);
    return <Widget>[
      const PageText('default'),
      divider(const VerticalDivider()),
      if (wrapped) longText else const Flexible(child: longText),
      divider(const VerticalDivider(indent: 8, endIndent: 8)),
      const PageText('hairline'),
      divider(const VerticalDivider(thickness: 0)),
      const PageText('end'),
    ];
  }
}

/// The long text between the vertical dividers: the Qt page's RowText, a page
/// text that wraps when its row gives it less than its line.
class _RowText extends StatelessWidget {
  const _RowText(this.text);

  final String text;

  @override
  Widget build(BuildContext context) => PageText(text);
}
