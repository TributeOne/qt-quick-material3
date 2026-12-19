// What the pages share: the texts that lie directly on a page, and the frame of a page.

import 'package:material_ui/material_ui.dart';

/// Text that lies directly on a page: examples/gallery/PageText.qml, the
/// style's Label with the size 16. The Label has the text theme's bodyMedium,
/// and a size of its own keeps bodyMedium's line height multiple.
///
/// A [PageText] with a literal string is one of the page's fixed texts, which
/// check_pages.py compares with the QML page. [fontSize] and [bold] are the
/// QML's `font.pixelSize` and `font.bold` where a page sets them.
class PageText extends StatelessWidget {
  const PageText(this.text, {super.key, this.fontSize = 16, this.bold = false});

  final String text;
  final double fontSize;
  final bool bold;

  @override
  Widget build(BuildContext context) {
    return Text(
      text,
      style: Theme.of(context).textTheme.bodyMedium!.copyWith(
        fontSize: fontSize,
        fontWeight: bold ? FontWeight.bold : null,
      ),
    );
  }
}

/// The heading of a section: a [PageText] with the top margin 8 of the QML
/// pages' headings (`Layout.topMargin: 8`), or [topMargin] where the page has
/// another one. A [titleSmall] heading has the text theme's titleSmall, as the
/// QML pages' own `Heading` components set it, and [sideMargin] is their
/// `Layout.leftMargin` and `Layout.rightMargin` where a page has them.
class SectionTitle extends StatelessWidget {
  const SectionTitle(
    this.text, {
    super.key,
    this.topMargin = 8,
    this.sideMargin = 0,
    this.bold = false,
    this.titleSmall = false,
  });

  final String text;
  final double topMargin;
  final double sideMargin;
  final bool bold;
  final bool titleSmall;

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: EdgeInsets.fromLTRB(sideMargin, topMargin, sideMargin, 0),
      child: titleSmall
          ? Text(text, style: Theme.of(context).textTheme.titleSmall)
          : PageText(text, bold: bold),
    );
  }
}

/// The frame of a page that scrolls: the QML pages' Flickable with a column
/// inside, [margin] (16) from the edges, its items [spacing] (8) apart and at
/// its start: the column's `anchors.margins` and `spacing` where a page has
/// others. [sideMargin] replaces [margin] at the left and the right where the
/// QML column only has a top margin. [bottomExtra] is room below the column
/// that the page scrolls into view, the QML Flickable's `bottomMargin`.
class PageColumn extends StatelessWidget {
  const PageColumn({
    super.key,
    this.margin = 16,
    this.sideMargin,
    this.spacing = 8,
    this.bottomExtra = 0,
    required this.children,
  });

  final double margin;
  final double? sideMargin;
  final double spacing;
  final double bottomExtra;
  final List<Widget> children;

  @override
  Widget build(BuildContext context) {
    final double side = sideMargin ?? margin;
    return SingleChildScrollView(
      padding: EdgeInsets.fromLTRB(side, margin, side, margin + bottomExtra),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: spacing,
        children: children,
      ),
    );
  }
}

/// A row of buttons: the QML pages' Flow, its items 16 apart. A row that is
/// wider than the page continues on the next line, 16 below, as the Flow's
/// does.
class ButtonRow extends StatelessWidget {
  const ButtonRow({super.key, required this.children});

  final List<Widget> children;

  @override
  Widget build(BuildContext context) {
    return Wrap(spacing: 16, runSpacing: 16, children: children);
  }
}
