// The counterpart of examples/gallery/pages/ScrollbarPage.qml.
//
// Scrollbar: lists that show where they are, and are moved by it: while they
// move, always, with a track, sideways, and shown only. The boxes are the
// QML page's Rows: 40 lines of text with a frame around them.
//
// The scroll behavior of the app puts a Scrollbar of its own into a vertical
// list on the desktop (material_ui app.dart:800-819): these lists leave it out
// and have the one that the section names.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ScrollbarPage extends StatefulWidget {
  const ScrollbarPage({super.key});

  @override
  State<ScrollbarPage> createState() => _ScrollbarPageState();
}

class _ScrollbarPageState extends State<ScrollbarPage> {
  int _taps = 0;

  void _tap() => setState(() => ++_taps);

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 8,
        children: <Widget>[
          const PageText('while it moves'),
          _Rows(onTap: _tap),
          const PageText('always, with a track'),
          _Rows(onTap: _tap, always: true),
          const PageText('shown only'),
          _Rows(onTap: _tap, interactive: false),
          const PageText('sideways'),
          _Rows(onTap: _tap, axis: Axis.horizontal),
          PageText('Taps on rows: $_taps'),
        ],
      ),
    );
  }
}

class _Rows extends StatefulWidget {
  const _Rows({
    required this.onTap,
    this.interactive,
    this.always = false,
    this.axis = Axis.vertical,
  });

  /// A tap on a row.
  final VoidCallback onTap;
  final bool? interactive;

  /// Whether the bar and its track are always there.
  final bool always;
  final Axis axis;

  @override
  State<_Rows> createState() => _RowsState();
}

class _RowsState extends State<_Rows> {
  final ScrollController _controller = ScrollController();

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final bool sideways = widget.axis == Axis.horizontal;
    return Container(
      height: sideways ? 56 : 160,
      foregroundDecoration: BoxDecoration(
        border: Border.all(color: Theme.of(context).colorScheme.outlineVariant),
      ),
      child: ScrollConfiguration(
        behavior: ScrollConfiguration.of(context).copyWith(scrollbars: false),
        child: Scrollbar(
          controller: _controller,
          interactive: widget.interactive,
          thumbVisibility: widget.always,
          trackVisibility: widget.always,
          child: ListView.builder(
            controller: _controller,
            scrollDirection: widget.axis,
            padding: EdgeInsets.zero,
            itemCount: 40,
            itemExtent: sideways ? 80 : null,
            itemBuilder: (BuildContext context, int index) => GestureDetector(
              behavior: HitTestBehavior.opaque,
              onTap: widget.onTap,
              child: Padding(
                padding: EdgeInsets.only(left: 16, top: sideways ? 8 : 0),
                child: PageText('Row ${index + 1}'),
              ),
            ),
          ),
        ),
      ),
    );
  }
}
