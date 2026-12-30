import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:flutter/gestures.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';
import 'package:material3_gallery_reference/main.dart';
import 'package:material3_gallery_reference/pages.dart';

// A page of the list on its own, in a phone-sized surface that is tall enough
// for nearly all of the pages
Future<void> pumpPage(
  WidgetTester tester,
  String title, {
  ThemeData? theme,
}) async {
  await tester.binding.setSurfaceSize(const Size(400, 1600));
  addTearDown(() => tester.binding.setSurfaceSize(null));
  final GalleryPage page = galleryPages.singleWhere(
    (page) => page.title == title,
  );
  await tester.pumpWidget(
    MaterialApp(
      theme: theme,
      home: Scaffold(body: Builder(builder: page.builder!)),
    ),
  );
}

// The font files of tools/golden under a family of their own: under the name
// Roboto, the family of the default theme on Android, they would change the
// texts of the tests that run after this too, some of which count on the wide
// font of the tests.
const String _robotoFamily = 'Roboto of tools/golden';

Future<void> _loadRoboto() async {
  final FontLoader roboto = FontLoader(_robotoFamily);
  for (final String file in <String>[
    'Roboto-Regular.ttf',
    'Roboto-Medium.ttf',
  ]) {
    final Uint8List bytes = File('../golden/fonts/$file').readAsBytesSync();
    roboto.addFont(Future<ByteData>.value(ByteData.sublistView(bytes)));
  }
  await roboto.load();
}

void main() {
  testWidgets('a page opens from the list and goes back', (tester) async {
    // tall enough for the whole list, however many pages it has: a row with a
    // second line is 72 high, and what is above the rows takes less than 300
    await tester.binding.setSurfaceSize(
      Size(400, 300 + 72.0 * galleryPages.length),
    );
    addTearDown(() => tester.binding.setSurfaceSize(null));
    await tester.pumpWidget(const GalleryApp());
    expect(find.text('Material 3 gallery'), findsOneWidget);
    expect(
      find.text('Not mirrored yet'),
      findsNWidgets(galleryPages.where((page) => page.pending).length),
    );
    expect(
      find.text('Not in the original'),
      findsNWidgets(galleryPages.where((page) => page.absent).length),
    );

    await tester.tap(find.text('Buttons'));
    await tester.pumpAndSettle();
    expect(find.text('Clicks: 0'), findsOneWidget);

    await tester.tap(find.widgetWithText(TextButton, 'Label').first);
    await tester.pump();
    expect(find.text('Clicks: 1'), findsOneWidget);

    await tester.pageBack();
    await tester.pumpAndSettle();
    expect(find.text('Material 3 gallery'), findsOneWidget);
  });

  testWidgets('a toggle button selects itself and counts', (tester) async {
    await tester.binding.setSurfaceSize(const Size(400, 1200));
    addTearDown(() => tester.binding.setSurfaceSize(null));
    await tester.pumpWidget(const GalleryApp());
    await tester.tap(find.text('Buttons'));
    await tester.pumpAndSettle();

    expect(find.byIcon(Icons.bookmark), findsNothing);
    final Finder toggle = find.byIcon(Icons.bookmark_border).last;
    await tester.ensureVisible(toggle);
    await tester.pump();
    await tester.tap(toggle);
    await tester.pump();
    expect(find.byIcon(Icons.bookmark), findsOneWidget);
    expect(find.text('Clicks: 1'), findsOneWidget);
  });

  testWidgets('the brightness applies to the whole app', (tester) async {
    await tester.pumpWidget(const GalleryApp());
    await tester.tap(find.text('System'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Dark').last);
    await tester.pumpAndSettle();
    final BuildContext context = tester.element(find.text('Buttons'));
    expect(Theme.of(context).brightness, Brightness.dark);
  });

  group('pages Color Scheme to Menu', () {
    String primarySwatch(WidgetTester tester) {
      final Text swatch = tester.widget<Text>(
        find.textContaining(RegExp(r'^primary\n')),
      );
      return swatch.data!;
    }

    testWidgets('Color Scheme: a seed changes the scheme', (tester) async {
      await pumpPage(tester, 'Color Scheme');
      expect(find.text('Seed color'), findsOneWidget);
      expect(find.text('brightness: Light'), findsOneWidget);
      final String baseline = primarySwatch(tester);

      await tester.tap(find.text('None (baseline scheme)'));
      await tester.pumpAndSettle();
      await tester.tap(find.text('#4285f4').last);
      await tester.pumpAndSettle();
      expect(primarySwatch(tester), isNot(baseline));
    });

    testWidgets('Data Table: a heading sorts, a row is selected, a cell taps', (
      tester,
    ) async {
      await pumpPage(tester, 'Data Table');
      final Finder table = find.byType(DataTable).first;
      double at(String name) => tester
          .getTopLeft(find.descendant(of: table, matching: find.text(name)))
          .dy;
      expect(at('Alpha'), lessThan(at('Beta')));
      await tester.tap(find.text('Name').first);
      await tester.pumpAndSettle();
      expect(at('Alpha'), greaterThan(at('Beta')));

      Checkbox box(int index) => tester.widget<Checkbox>(
        find.descendant(of: table, matching: find.byType(Checkbox)).at(index),
      );
      expect(box(0).value, isNull);
      await tester.tap(find.byType(Checkbox).first);
      await tester.pump();
      expect(box(0).value, isTrue);

      await tester.tap(find.text('Tap to add'));
      await tester.pump();
      expect(find.text('A note'), findsOneWidget);

      // the grid has its width from the page
      await tester.binding.setSurfaceSize(const Size(320, 1600));
      await tester.pumpAndSettle();
      expect(tester.getSize(find.byType(DataTable).last).width, 288);
    });

    testWidgets('Paginated Data Table: pages, a selection, rows that come', (
      tester,
    ) async {
      await pumpPage(tester, 'Paginated Data Table');
      final Finder table = find.byType(PaginatedDataTable).first;
      final Finder slow = find.byType(PaginatedDataTable).last;
      Future<void> next(Finder of) => tester.tap(
        find.descendant(of: of, matching: find.byIcon(Icons.chevron_right)),
      );
      expect(find.text('1–5 of 53'), findsOneWidget);
      await tester.tap(find.text('Alpha 1'));
      await tester.pumpAndSettle();
      expect(find.text('1 item selected'), findsOneWidget);
      await next(table);
      await tester.pumpAndSettle();
      expect(find.text('6–10 of 53'), findsOneWidget);
      expect(find.text('1 item selected'), findsOneWidget);
      await tester.tap(find.byIcon(Icons.clear_all));
      await tester.pumpAndSettle();
      expect(find.text('Items'), findsOneWidget);

      await next(slow);
      await tester.pump();
      expect(find.byType(CircularProgressIndicator), findsOneWidget);
      await tester.pump(const Duration(seconds: 1));
      expect(find.byType(CircularProgressIndicator), findsNothing);
      expect(find.text('Row 6'), findsOneWidget);

      // narrower than the footer: it scrolls
      await tester.binding.setSurfaceSize(const Size(320, 1600));
      await tester.pumpAndSettle();
      expect(tester.getSize(table).width, 296);
    });

    testWidgets('Date Picker: a day and a year are chosen', (tester) async {
      await pumpPage(tester, 'Date Picker');
      // of the calendar, and of the dialog, which keeps it
      expect(find.text('Saturday, March 14, 2026'), findsNWidgets(2));
      final Finder calendar = find.byType(CalendarDatePicker).first;
      await tester.tap(
        find.descendant(of: calendar, matching: find.text('20')),
      );
      await tester.pumpAndSettle();
      expect(find.text('Saturday, March 14, 2026'), findsOneWidget);
      expect(find.text('Friday, March 20, 2026'), findsOneWidget);
      await tester.tap(
        find.descendant(of: calendar, matching: find.text('March 2026')),
      );
      await tester.pumpAndSettle();
      await tester.tap(
        find.descendant(of: calendar, matching: find.text('2027')),
      );
      await tester.pumpAndSettle();
      expect(find.text('Saturday, March 20, 2027'), findsOneWidget);
    });

    testWidgets('Density: the values of the theme', (tester) async {
      await pumpPage(tester, 'Density');
      expect(find.text('visualDensity'), findsOneWidget);
      // the test's platform is Android: the standard density, padded targets
      expect(find.text('horizontal 0, vertical 0'), findsOneWidget);
      expect(find.text('Padded'), findsOneWidget);
      expect(find.text('48'), findsOneWidget);
    });

    testWidgets('Dialog: accepted, and rejected by a tap beside', (
      tester,
    ) async {
      await pumpPage(tester, 'Dialog');
      expect(find.text('Each button opens a dialog.'), findsOneWidget);
      expect(find.text('Last result: none'), findsOneWidget);

      await tester.tap(find.text('Alert with actions'));
      await tester.pumpAndSettle();
      await tester.tap(find.text('OK'));
      await tester.pumpAndSettle();
      expect(find.text('Last result: accepted'), findsOneWidget);

      await tester.tap(find.text('Alert with actions'));
      await tester.pumpAndSettle();
      await tester.tapAt(const Offset(4, 4));
      await tester.pumpAndSettle();
      expect(find.text('Last result: rejected'), findsOneWidget);

      await tester.tap(find.text('Dialog with a text field'));
      await tester.pumpAndSettle();
      expect(find.text('Name'), findsOneWidget);
      await tester.enterText(find.byType(TextField), 'Night Drive');
      await tester.tap(find.text('Save'));
      await tester.pumpAndSettle();
      expect(find.text('Last result: saved'), findsOneWidget);
    });

    testWidgets('Simple Dialog: a row closes it', (tester) async {
      await pumpPage(tester, 'Simple Dialog');
      await tester.tap(find.text('Options'));
      await tester.pumpAndSettle();
      await tester.tap(find.text('Night Drive'));
      await tester.pumpAndSettle();
      expect(find.byType(SimpleDialog), findsNothing);
      expect(find.text('Last result: Night Drive'), findsOneWidget);
    });

    testWidgets('Divider: horizontal and vertical ones', (tester) async {
      await pumpPage(tester, 'Divider');
      expect(find.text('default'), findsNWidgets(2));
      expect(find.byType(Divider), findsNWidgets(4));
      expect(find.byType(VerticalDivider), findsNWidgets(3));

      // a row that fits keeps one line; with the wide font of the tests the row
      // at 400 does not fit and wraps
      expect(find.byType(Wrap), findsOneWidget);
      await tester.binding.setSurfaceSize(const Size(800, 1600));
      await tester.pump();
      expect(find.byType(Wrap), findsNothing);
      expect(find.byType(IntrinsicHeight), findsOneWidget);
    });

    testWidgets('Elevation: one surface per level', (tester) async {
      await pumpPage(tester, 'Elevation');
      expect(find.text('level0: 0'), findsOneWidget);
      expect(find.text('level5: 12'), findsOneWidget);
    });

    testWidgets('Icons: the field filters the icons', (tester) async {
      await pumpPage(tester, 'Icons');
      expect(find.text('Size'), findsOneWidget);
      expect(find.text('8825 of 8825 icons'), findsOneWidget);

      await tester.enterText(find.byType(TextField), 'Arrow Back ');
      await tester.pump();
      expect(find.textContaining(RegExp(r'^\d+ of 8825 icons$')), findsOne);
      expect(find.text('8825 of 8825 icons'), findsNothing);
      expect(find.byIcon(Icons.arrow_back), findsOneWidget);
    });

    testWidgets('List Tile: a tap selects, the switch tile toggles', (
      tester,
    ) async {
      await pumpPage(tester, 'List Tile');
      expect(find.text('One line'), findsOneWidget);
      // a tile that does nothing takes no tap, one in the app's colors does
      ListTile tile(String title) =>
          tester.widget<ListTile>(find.widgetWithText(ListTile, title));
      expect(tile('One line').onTap, isNull);
      expect(tile('Reorder').onTap, isNull);
      expect(tile('Delete').onTap, isNotNull);

      expect(tile('Selectable').selected, isTrue);
      await tester.tap(find.text('Selectable'));
      await tester.pump();
      expect(tile('Selectable').selected, isFalse);

      expect(find.text('Off'), findsOneWidget);
      await tester.tap(find.text('With a switch'));
      await tester.pump();
      expect(find.text('On'), findsOneWidget);
    });

    testWidgets('Material Banner: an answered one goes and comes back', (
      tester,
    ) async {
      await pumpPage(tester, 'Material Banner');
      expect(find.byType(MaterialBanner), findsNWidgets(3));
      await tester.tap(find.text('Dismiss'));
      await tester.pump();
      expect(find.byType(MaterialBanner), findsNWidgets(2));
      expect(find.text('Last answer: Dismiss'), findsOneWidget);
      await tester.tap(find.text('Show the banner again'));
      await tester.pump();
      expect(find.byType(MaterialBanner), findsNWidgets(3));
    });

    testWidgets('Menu: an entry is chosen, a menu is canceled', (tester) async {
      await pumpPage(tester, 'Menu');
      expect(find.text('chosen: nothing yet'), findsOneWidget);

      await tester.tap(find.byTooltip('More').first);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Rename'));
      await tester.pumpAndSettle();
      expect(find.text('chosen: Rename'), findsOneWidget);

      await tester.tap(find.byTooltip('More').last);
      await tester.pumpAndSettle();
      await tester.tapAt(const Offset(390, 1590));
      await tester.pumpAndSettle();
      expect(find.text('chosen: canceled'), findsOneWidget);

      await tester.tap(find.text('Open'));
      await tester.pumpAndSettle();
      await tester.tap(find.text('Entry 2'));
      await tester.pumpAndSettle();
      expect(find.text('chosen: Entry 2'), findsOneWidget);
    });
  });

  group('pages App Bar, Bottom Sheet, Checkbox, Radio, Slider', () {
    testWidgets('App Bar: the list under the bar scrolls', (tester) async {
      await pumpPage(tester, 'App Bar');
      expect(find.text('Title only'), findsOneWidget);
      // ten of the page, and one in each of its four SliverAppBars
      expect(find.byType(AppBar), findsNWidgets(14));
      // the original's own tooltips beside the page's
      expect(find.byTooltip('Back'), findsNWidgets(4));
      expect(find.byTooltip('Close'), findsOneWidget);
      expect(find.byTooltip('More'), findsOneWidget);
      expect(find.byTooltip('Add to queue'), findsOneWidget);
      // the list below the plain bar, before those of the SliverAppBars
      final Finder rows = find.descendant(
        of: find
            .ancestor(
              of: find.text('Scroll the list'),
              matching: find.byType(Scaffold),
            )
            .first,
        matching: find.byType(ListView),
      );
      final Finder first = find.descendant(
        of: rows,
        matching: find.text('Row 1'),
      );
      expect(first, findsOneWidget);

      await tester.drag(rows, const Offset(0, -200));
      await tester.pumpAndSettle();
      expect(first, findsNothing);
      // only the bar over the list is scrolled under
      final Finder scrolled = find.ancestor(
        of: find.text('Scroll the list'),
        matching: find.byType(Material),
      );
      final Finder plain = find.ancestor(
        of: find.text('Title'),
        matching: find.byType(Material),
      );
      expect(
        tester.widget<Material>(scrolled.first).color,
        isNot(tester.widget<Material>(plain.first).color),
      );
    });

    testWidgets('Bottom App Bar: the whole content of a bar takes a tap', (
      tester,
    ) async {
      await pumpPage(tester, 'Bottom App Bar');
      final Finder bars = find.byType(BottomAppBar);
      expect(bars, findsNWidgets(3));
      expect(tester.getSize(bars.first).height, 80);
      expect(find.text('Taps: 0'), findsOneWidget);

      final Rect bar = tester.getRect(bars.at(1));
      await tester.tapAt(bar.topLeft + const Offset(17, 13));
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1'), findsOneWidget);
      await tester.tapAt(bar.topLeft + const Offset(8, 40));
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1'), findsOneWidget);
    });

    testWidgets('Badge: the count follows the buttons, the switch hides', (
      tester,
    ) async {
      await pumpPage(tester, 'Badge');
      expect(find.byType(Badge), findsNWidgets(12));
      expect(find.text('98'), findsOneWidget);
      await tester.tap(find.text('More'));
      await tester.pump();
      expect(find.text('99'), findsOneWidget);
      await tester.tap(find.text('More'));
      await tester.pump();
      expect(find.text('99+'), findsOneWidget);

      await tester.tap(find.byTooltip('Notifications'));
      await tester.pump();
      expect(find.text('Taps: 1'), findsOneWidget);

      expect(find.text('new'), findsNWidgets(2));
      await tester.tap(find.byType(Switch));
      await tester.pumpAndSettle();
      expect(find.text('new'), findsOneWidget);
    });

    testWidgets('Circle Avatar: a button changes them, the places take a tap', (
      tester,
    ) async {
      await pumpPage(tester, 'Circle Avatar');
      expect(find.byType(CircleAvatar), findsNWidgets(14));
      final Finder changing = find.byType(CircleAvatar).at(9);
      expect(tester.getSize(changing), const Size.square(40));
      await tester.ensureVisible(find.text('Change'));
      await tester.tap(find.text('Change'));
      await tester.pumpAndSettle();
      expect(tester.getSize(changing), const Size.square(80));

      final Finder tile = find.widgetWithText(ListTile, 'Ada');
      await tester.ensureVisible(tile);
      await tester.tap(tile);
      await tester.pump();
      expect(find.text('Taps: 1'), findsOneWidget);
    });

    testWidgets('Carousel: a tap, a way to an item, a button in an item', (
      tester,
    ) async {
      await pumpPage(tester, 'Carousel');
      await tester.tapAt(
        tester.getTopLeft(find.byType(CarouselView).first) +
            const Offset(300, 80),
      );
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1, the last on item 2'), findsOneWidget);

      await tester.ensureVisible(find.text('Sixth'));
      await tester.tap(find.text('Sixth'));
      await tester.pumpAndSettle();
      expect(find.text('At the edge: 5'), findsOneWidget);

      final Finder mark = find.text('Mark').first;
      await tester.ensureVisible(mark);
      await tester.tap(mark);
      await tester.pump();
      expect(find.text('Marked: 1'), findsOneWidget);
    });

    testWidgets('Card: a tile in it takes a tap, the card none', (
      tester,
    ) async {
      await pumpPage(tester, 'Card');
      expect(find.byType(Card), findsNWidgets(5));
      expect(tester.getSize(find.byType(Card).at(1)).width, 368);
      await tester.tap(find.text('Artist'));
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1'), findsOneWidget);
      await tester.tap(find.text('Elevation 6'));
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1'), findsOneWidget);
    });

    testWidgets('Expansion Panel: one of the sizes is open, a panel goes', (
      tester,
    ) async {
      await pumpPage(tester, 'Expansion Panel');
      expect(find.byType(ExpansionPanelList), findsNWidgets(3));
      final Finder radio = find.byType(ExpansionPanelList).at(1);
      final double height = tester.getSize(radio).height;
      await tester.tap(
        find.descendant(of: radio, matching: find.byType(ExpandIcon)).at(1),
      );
      await tester.pumpAndSettle();
      // the one in the middle has a gap on both sides
      expect(tester.getSize(radio).height, greaterThan(height));

      expect(find.text('Remove this panel'), findsNWidgets(4));
      await tester.tap(find.byType(ExpandIcon).first);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Remove this panel').first);
      await tester.pumpAndSettle();
      expect(find.text('Panel 1'), findsNothing);
      expect(find.text('Panel 2'), findsOneWidget);
    });

    testWidgets('Expansion Tile: one of the group is open, the card grows', (
      tester,
    ) async {
      await pumpPage(tester, 'Expansion Tile');
      expect(find.text('A text in the content'), findsOneWidget);
      await tester.tap(find.text('Small'));
      await tester.pumpAndSettle();
      expect(find.text('Inside'), findsOneWidget);
      await tester.tap(find.text('Large'));
      await tester.pumpAndSettle();
      expect(find.text('Inside'), findsOneWidget);

      final double closed = tester.getSize(find.byType(Card)).height;
      expect(closed, 8 + 72 + 2 * 56 + 58);
      await tester.tap(find.text('Tracks').last);
      await tester.pumpAndSettle();
      expect(tester.getSize(find.byType(Card)).height, closed + 8 * 48);
    });

    testWidgets('Dropdown Menu: a choice comes into the field', (tester) async {
      await pumpPage(tester, 'Dropdown Menu');
      await tester.tap(find.byType(EditableText).first);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Pink').hitTestable());
      await tester.pumpAndSettle();
      expect(find.text('Selected: pink'), findsOneWidget);
    });

    testWidgets('Autocomplete: an option comes into the field', (tester) async {
      await pumpPage(tester, 'Autocomplete');
      final Finder fields = find.byType(EditableText);
      await tester.enterText(fields.at(0), 'ap');
      await tester.pumpAndSettle();
      await tester.tap(find.text('Apricot'));
      await tester.pumpAndSettle();
      expect(find.text('Selected: Apricot'), findsOneWidget);
      await tester.enterText(fields.at(1), 'example.org');
      await tester.pumpAndSettle();
      await tester.tap(find.text('Charlie'));
      await tester.pumpAndSettle();
      expect(
        tester.widget<EditableText>(fields.at(1)).controller.text,
        'Charlie',
      );
      // a second until the options are there
      await tester.enterText(fields.at(2), 'ki');
      await tester.pump(const Duration(milliseconds: 900));
      expect(find.text('Kiwi'), findsNothing);
      await tester.pump(const Duration(milliseconds: 200));
      await tester.pump();
      expect(find.text('Kiwi'), findsOneWidget);
    });

    testWidgets('Stepper: the buttons and the steps go through it', (
      tester,
    ) async {
      await pumpPage(tester, 'Stepper');
      await tester.tap(find.text('Continue').hitTestable().first);
      await tester.pumpAndSettle();
      expect(
        find.text('It is brought to the door.').hitTestable(),
        findsOneWidget,
      );
      await tester.tap(find.text('Address'));
      await tester.pumpAndSettle();
      expect(
        find.text('It is brought to the door.').hitTestable(),
        findsNothing,
      );
    });

    for (final double width in <double>[400, 320]) {
      testWidgets(
        'Reorderable List View: rows and cards change places at $width',
        (tester) async {
          await pumpPage(tester, 'Reorderable List View');
          await tester.binding.setSurfaceSize(Size(width, 800));
          await tester.pumpAndSettle();
          double top(String text) => tester.getTopLeft(find.text(text)).dy;
          double left(String text) => tester.getTopLeft(find.text(text)).dx;

          // The platform of the tests is Android: a long press picks a row up
          final TestGesture row = await tester.startGesture(
            tester.getCenter(find.text('Item 1')),
          );
          await tester.pump(kLongPressTimeout);
          await row.moveBy(const Offset(0, 40));
          await tester.pumpAndSettle();
          await row.up();
          await tester.pumpAndSettle();
          expect(top('Item 2'), lessThan(top('Item 1')));
          expect(top('Item 1'), lessThan(top('Item 3')));

          final TestGesture card = await tester.startGesture(
            tester.getCenter(find.byIcon(Icons.drag_indicator).first),
          );
          await card.moveBy(const Offset(kTouchSlop + 1, 0));
          await tester.pump();
          await card.moveBy(const Offset(60, 0));
          await tester.pumpAndSettle();
          await card.up();
          await tester.pumpAndSettle();
          expect(left('B'), lessThan(left('A')));
        },
      );
    }

    testWidgets(
      'Chips: a tap counts, one is chosen, a deleted chip comes back',
      (tester) async {
        await pumpPage(tester, 'Chips');
        expect(find.byType(Chip), findsNWidgets(5));
        expect(find.byType(ActionChip), findsNWidgets(5));
        expect(find.byType(ChoiceChip), findsNWidgets(7));
        expect(find.byType(InputChip), findsNWidgets(4));

        await tester.tap(find.text('Play all'));
        await tester.tap(find.text('Shuffle'));
        await tester.pumpAndSettle();
        expect(find.text('Taps: 1'), findsOneWidget);

        await tester.tap(find.text('Month').first);
        await tester.pumpAndSettle();
        expect(find.text('Chosen: Month'), findsOneWidget);

        // a Chip does nothing when it is tapped; its delete icon is Icons.cancel
        await tester.tap(find.text('Rock'));
        await tester.pumpAndSettle();
        expect(find.text('Rock'), findsOneWidget);
        await tester.tap(find.byIcon(Icons.cancel).at(1));
        await tester.pumpAndSettle();
        expect(find.text('Rock'), findsNothing);
        await tester.tap(find.text('Bring back the genres'));
        await tester.pumpAndSettle();
        expect(find.text('Rock'), findsOneWidget);

        await tester.tap(find.text('Grace'));
        await tester.tap(find.byIcon(Icons.clear).first);
        await tester.pumpAndSettle();
        expect(find.text('Ada'), findsNothing);
        expect(
          tester
              .widget<InputChip>(find.widgetWithText(InputChip, 'Grace'))
              .selected,
          isTrue,
        );
      },
    );

    testWidgets(
      'Filter Chip: a tap selects a chip, a disabled one takes none',
      (tester) async {
        await pumpPage(tester, 'Filter Chip');
        expect(find.text('Filter chips'), findsOneWidget);
        expect(find.byType(FilterChip), findsNWidgets(18));
        expect(find.text('Selected: Albums'), findsOneWidget);
        expect(find.text('Selected: Artists'), findsOneWidget);

        await tester.tap(find.text('Playlists'));
        await tester.pumpAndSettle();
        expect(find.text('Selected: Albums, Playlists'), findsOneWidget);
        await tester.tap(find.text('Albums').first);
        await tester.pumpAndSettle();
        expect(find.text('Selected: Playlists'), findsOneWidget);

        // the chips of "Disabled"
        await tester.tap(find.text('Albums').last);
        await tester.pumpAndSettle();
        expect(find.text('Selected: Artists, Songs'), findsOneWidget);
        expect(find.byTooltip('Only what is on this device'), findsOneWidget);
      },
    );

    testWidgets('Filter Chip: a deleted chip goes and comes back', (
      tester,
    ) async {
      await pumpPage(tester, 'Filter Chip');
      expect(find.text('Selected: Rock'), findsOneWidget);
      expect(find.byTooltip('Delete'), findsNWidgets(3));

      // the delete icon of "Rock", the second of the three
      await tester.tap(find.byIcon(Icons.clear).at(1));
      await tester.pumpAndSettle();
      expect(find.text('Rock'), findsNothing);
      expect(find.byTooltip('Delete'), findsNWidgets(2));
      // the last of the lines "Selected: none"; "With a tooltip" has one too
      expect(find.text('Selected: Rock'), findsNothing);

      // the label of a chip that can be deleted still selects it
      await tester.tap(find.text('Jazz'));
      await tester.pumpAndSettle();
      expect(find.text('Selected: Jazz'), findsOneWidget);

      await tester.tap(find.text('Bring back'));
      await tester.pumpAndSettle();
      expect(find.text('Rock'), findsOneWidget);
      expect(find.byType(FilterChip), findsNWidgets(18));
      expect(find.text('Selected: Jazz'), findsOneWidget);
    });

    testWidgets('Floating Action Button: a fixed bar moves the button up', (
      tester,
    ) async {
      await pumpPage(tester, 'Floating Action Button');
      final Finder button = find.widgetWithText(FloatingActionButton, 'Create');
      expect(tester.getSize(button).height, 56);
      expect(tester.getRect(button).bottomRight, const Offset(384, 1584));

      await tester.tap(button);
      await tester.pumpAndSettle();
      expect(find.text('Taps: 1'), findsOneWidget);
      final double bar = tester.getSize(find.byType(SnackBar)).height;
      expect(tester.getRect(button).bottom, 1584 - bar);
      await tester.tap(
        find.widgetWithText(FloatingActionButton, 'Label').first,
      );
      await tester.pumpAndSettle();
      expect(find.text('Taps: 2'), findsOneWidget);

      await tester.pump(const Duration(seconds: 4));
      await tester.pumpAndSettle();
      expect(tester.getRect(button).bottom, 1584);
    });

    testWidgets('Bottom Sheet: a sheet opens and a row closes it', (
      tester,
    ) async {
      await pumpPage(tester, 'Bottom Sheet');
      expect(find.text('Short sheet'), findsNWidgets(2));

      await tester.tap(find.widgetWithText(TextButton, 'Short sheet'));
      await tester.pumpAndSettle();
      expect(find.byType(BottomSheet), findsOneWidget);
      await tester.tap(find.text('Add to queue'));
      await tester.pumpAndSettle();
      expect(find.byType(BottomSheet), findsNothing);

      // a tap beside does not close the sheet that is not dismissible
      await tester.tap(find.widgetWithText(TextButton, 'Not dismissible'));
      await tester.pumpAndSettle();
      expect(find.text('Only the button closes it.'), findsOneWidget);
      await tester.tapAt(const Offset(200, 20));
      await tester.pumpAndSettle();
      expect(find.byType(BottomSheet), findsOneWidget);
      await tester.tap(find.text('Close'));
      await tester.pumpAndSettle();
      expect(find.byType(BottomSheet), findsNothing);
    });

    testWidgets('Slider: a tap moves it and tells the last value', (
      tester,
    ) async {
      await pumpPage(tester, 'Slider');
      expect(find.byType(Slider), findsNWidgets(7));
      expect(find.text('Last value: 40'), findsOneWidget);

      await tester.tap(find.byType(Slider).first);
      await tester.pumpAndSettle();
      expect(find.text('Every value: 50'), findsOneWidget);
      expect(find.text('Last value: 50'), findsOneWidget);
    });

    testWidgets('Slider: a tap moves the nearer thumb of a range', (
      tester,
    ) async {
      await pumpPage(tester, 'Slider');
      final Finder range = find.byType(RangeSlider, skipOffstage: false);
      expect(range, findsNWidgets(4));
      await tester.ensureVisible(range.first);
      await tester.pumpAndSettle();
      expect(find.text('Last range: 20 to 70'), findsOneWidget);

      await tester.tap(range.first);
      await tester.pumpAndSettle();
      expect(find.text('Every range: 20 to 50'), findsOneWidget);
      expect(find.text('Last range: 20 to 50'), findsOneWidget);
    });

    testWidgets('Radio: a group chooses one, a model answers later', (
      tester,
    ) async {
      await pumpPage(tester, 'Radio');
      expect(find.text('Chosen: none'), findsOneWidget);
      // after the four of "States"
      await tester.tap(find.byType(Radio<String>).at(1));
      await tester.pumpAndSettle();
      expect(find.text('Chosen: Medium'), findsOneWidget);

      String? quality() => tester
          .widgetList<RadioGroup<String>>(find.byType(RadioGroup<String>))
          .last
          .groupValue;
      await tester.ensureVisible(find.text('High'));
      await tester.tap(find.text('High'));
      await tester.pump();
      expect(quality(), 'Low');
      await tester.pump(const Duration(seconds: 1));
      expect(quality(), 'High');
    });

    testWidgets('Checkbox: a box toggles, a tristate one cycles', (
      tester,
    ) async {
      await pumpPage(tester, 'Checkbox');
      expect(find.text('States'), findsOneWidget);
      // the toggling box is the eighth: after the seven of "States"
      Checkbox box(int index) =>
          tester.widget<Checkbox>(find.byType(Checkbox).at(index));
      // the boxes of "States" take taps, the disabled ones do not
      await tester.tap(find.byType(Checkbox).at(0));
      await tester.pump();
      expect(box(0).value, isTrue);
      expect(box(3).onChanged, isNull);
      expect(box(7).value, isFalse);
      await tester.tap(find.byType(Checkbox).at(7));
      await tester.pump();
      expect(box(7).value, isTrue);

      final List<bool?> cycle = <bool?>[];
      for (int i = 0; i < 3; ++i) {
        await tester.tap(find.byType(Checkbox).at(8));
        await tester.pump();
        cycle.add(box(8).value);
      }
      expect(cycle, <bool?>[true, null, false]);

      // "Saving" disables the three tiles
      await tester.tap(find.byType(Switch));
      await tester.pump();
      expect(
        tester
            .widgetList<CheckboxListTile>(find.byType(CheckboxListTile))
            .take(3)
            .map((tile) => tile.onChanged),
        everyElement(isNull),
      );
    });

    testWidgets('Search Anchor: typing suggests, a choice closes the view', (
      tester,
    ) async {
      await pumpPage(tester, 'Search Anchor');
      await tester.tap(find.byType(SearchBar));
      await tester.pumpAndSettle();
      await tester.enterText(find.byType(EditableText).last, 'ap');
      await tester.pumpAndSettle();
      expect(find.widgetWithText(ListTile, 'Banana'), findsNothing);
      await tester.tap(find.widgetWithText(ListTile, 'Apricot'));
      await tester.pumpAndSettle();
      expect(find.text('Search: Apricot'), findsOneWidget);
    });

    testWidgets('Segmented Button: a tap selects a segment', (tester) async {
      await pumpPage(tester, 'Segmented Button');
      expect(find.text('Three segments'), findsOneWidget);
      // "Three segments", "With icons", "Icons only" and "No check"
      expect(find.text('Selected: Week'), findsNWidgets(4));

      await tester.tap(find.text('Month').first);
      await tester.pumpAndSettle();
      expect(find.text('Selected: Month'), findsOneWidget);
      expect(find.text('Selected: Week'), findsNWidgets(3));
      expect(find.text('Selected: M, L'), findsOneWidget);

      await tester.tap(find.text('M'));
      await tester.pumpAndSettle();
      expect(find.text('Selected: L'), findsOneWidget);
    });
  });

  testWidgets('Tooltip: a long press and a tap show tooltips', (tester) async {
    await pumpPage(tester, 'Tooltip');
    expect(find.text('Icon buttons'), findsOneWidget);
    // the default of the original's menu button
    expect(find.byTooltip('Show menu'), findsOneWidget);

    await tester.longPress(find.byTooltip('Play'));
    await tester.pump();
    expect(find.text('Play'), findsOneWidget);
    // a press elsewhere hides it
    await tester.tapAt(const Offset(390, 1590));
    await tester.pumpAndSettle();
    expect(find.text('Play'), findsNothing);

    await tester.tap(find.byIcon(Icons.help_outline));
    await tester.pump();
    expect(find.text('Shown by a tap'), findsOneWidget);
  });

  // In Roboto, the font of a phone with Android: every letter of the tests' own
  // font is as wide as the font is high, so that a row overflows in it which
  // fits on a phone
  testWidgets('no row overflows on a narrow phone', (tester) async {
    await _loadRoboto();
    final ThemeData theme = ThemeData(fontFamily: _robotoFamily);
    // every error of every page, not the first alone
    final List<String> errors = <String>[];
    final FlutterExceptionHandler? onError = FlutterError.onError;
    try {
      // a page that the original lacks, or that is pending, has only a placeholder
      for (final GalleryPage page in galleryPages.where(
        (page) => page.builder != null,
      )) {
        FlutterError.onError = (FlutterErrorDetails details) =>
            errors.add('${page.title}: ${details.exceptionAsString()}');
        await pumpPage(tester, page.title, theme: theme);
        await tester.binding.setSurfaceSize(const Size(320, 1600));
        await tester.pump();
      }
    } finally {
      // the framework's own, which the test's expectations need
      FlutterError.onError = onError;
    }
    expect(errors, isEmpty);
  });

  group('pages Motion to Typography', () {
    // The dots of the Motion page, in the order of its curves
    Finder motionDots() => find.byWidgetPredicate(
      (widget) =>
          widget is DecoratedBox &&
          widget.decoration is ShapeDecoration &&
          (widget.decoration as ShapeDecoration).shape is CircleBorder,
    );

    testWidgets('Motion: Replay moves the dots in the chosen duration', (
      tester,
    ) async {
      await pumpPage(tester, 'Motion');
      expect(find.text('emphasizedAccelerate'), findsOneWidget);
      expect(find.text('long4\n600'), findsOneWidget);
      // two columns where four of the widest cell do not fit, else four
      double rowOf(String cell) => tester.getTopLeft(find.text(cell)).dy;
      expect(rowOf('short3\n150'), greaterThan(rowOf('short1\n50')));
      await tester.binding.setSurfaceSize(const Size(800, 1600));
      await tester.pump();
      expect(rowOf('short4\n200'), rowOf('short1\n50'));
      await tester.binding.setSurfaceSize(const Size(400, 1600));
      await tester.pump();
      expect(tester.getTopLeft(motionDots().at(2)).dx, 16);

      await tester.tap(find.text('long4'));
      await tester.pumpAndSettle();
      await tester.tap(find.text('short1').last);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Replay'));
      await tester.pump();
      await tester.pump(const Duration(milliseconds: 25));
      // linear: half of the way after half of short1
      expect(tester.getTopLeft(motionDots().at(2)).dx, closeTo(16 + 178, 1));
      await tester.pump(const Duration(milliseconds: 25));
      // every dot at the end of its track
      for (int i = 0; i < 9; ++i) {
        expect(tester.getTopLeft(motionDots().at(i)).dx, 400 - 16 - 12);
      }
    });

    testWidgets('Progress Indicators: the values and indeterminate', (
      tester,
    ) async {
      await pumpPage(tester, 'Progress Indicators');
      expect(find.text('linear: 0, 0.25, 0.5, 1'), findsOneWidget);
      expect(find.byType(LinearProgressIndicator), findsNWidgets(6));
      expect(find.byType(CircularProgressIndicator), findsNWidgets(6));
      final List<double?> values = tester
          .widgetList<CircularProgressIndicator>(
            find.byType(CircularProgressIndicator),
          )
          .map((indicator) => indicator.value)
          .toList();
      expect(values, <double?>[0, 0.25, 0.5, 1, null, 0.6]);
    });

    testWidgets('Refresh Indicator: the button loads anew', (tester) async {
      await pumpPage(tester, 'Refresh Indicator');
      expect(find.text('Refreshed: 0'), findsOneWidget);
      await tester.tap(find.text('Refresh'));
      await tester.pump();
      await tester.pump(const Duration(milliseconds: 200));
      expect(find.byType(RefreshProgressIndicator), findsOneWidget);
      await tester.pump(const Duration(seconds: 2));
      await tester.pumpAndSettle();
      expect(find.text('Refreshed: 1'), findsOneWidget);
      expect(find.byType(RefreshProgressIndicator), findsNothing);
    });

    testWidgets('Tab Bar View: a tab and a swipe show a page', (tester) async {
      await pumpPage(tester, 'Tab Bar View');
      expect(find.text('Artist 1'), findsOneWidget);
      await tester.tap(find.text('Tracks'));
      await tester.pumpAndSettle();
      expect(find.text('Track 1'), findsOneWidget);
      await tester.fling(find.text('Track 1'), const Offset(-200, 0), 1000);
      await tester.pumpAndSettle();
      expect(find.text('Playlist 1'), findsOneWidget);
    });

    testWidgets('Shapes: one shape per value', (tester) async {
      await pumpPage(tester, 'Shapes');
      expect(find.text('none\n0'), findsOneWidget);
      expect(find.text('extraLarge\n28'), findsOneWidget);
      expect(find.text('full\nhalf of the shorter side'), findsOneWidget);
      expect(find.text('largeEnd\n16'), findsOneWidget);
    });

    testWidgets('Snack Bar: a bar in the frame, its action counts', (
      tester,
    ) async {
      await pumpPage(tester, 'Snack Bar');
      expect(
        find.text('Each button shows its bar; the others close first.'),
        findsOneWidget,
      );
      expect(find.text('Last event: nothing yet'), findsOneWidget);

      await tester.tap(find.text('Action'));
      await tester.pumpAndSettle();
      expect(find.text('Track removed'), findsOneWidget);
      // at the bottom edge of the frame, not of the page
      final Rect frame = tester.getRect(find.byType(Scaffold).last);
      expect(tester.getRect(find.byType(SnackBar)).bottom, frame.bottom);
      expect(frame.bottom, lessThan(1600));

      // the next bar comes when this one has left
      await tester.tap(find.text('Long action'));
      await tester.pumpAndSettle();
      expect(find.text('Track removed'), findsNothing);
      expect(find.text('Connection to the server lost'), findsOneWidget);
      await tester.tap(find.text('Try again now'));
      await tester.pumpAndSettle();
      expect(find.text('Last event: Try again pressed'), findsOneWidget);
      expect(find.byType(SnackBar), findsNothing);
    });

    testWidgets('Snack Bar Messenger: a message waits, and is told', (
      tester,
    ) async {
      await pumpPage(tester, 'Snack Bar Messenger');
      await tester.tap(find.text('Message'));
      await tester.tap(find.text('Message'));
      await tester.pumpAndSettle();
      expect(find.text('Message 1'), findsOneWidget);
      await tester.tap(find.text('Remove'));
      await tester.pumpAndSettle();
      expect(find.text('Message 2'), findsOneWidget);
      expect(find.text('Last closed: 1, remove'), findsOneWidget);
      await tester.tap(find.text('Clear'));
      await tester.pumpAndSettle();
      expect(find.byType(SnackBar), findsNothing);
    });

    testWidgets('Standard Bottom Sheet: one row high, pulled up and down', (
      tester,
    ) async {
      await pumpPage(tester, 'Standard Bottom Sheet');
      // the test's platform is Android: a row is 56 high
      final Finder sheet = find.byType(BottomSheet);
      expect(tester.getRect(sheet), const Rect.fromLTWH(0, 1544, 400, 56));

      // the page behind the sheet takes its taps
      await tester.tap(find.text('Tap the page'));
      await tester.pump();
      expect(find.text('Taps: 1'), findsOneWidget);

      await tester.tap(find.byTooltip('Pull up'));
      await tester.pumpAndSettle();
      expect(tester.getRect(sheet), const Rect.fromLTWH(0, 0, 400, 1600));
      expect(find.text('Item 5'), findsOneWidget);

      await tester.tap(find.byTooltip('Pull down'));
      await tester.pumpAndSettle();
      expect(tester.getRect(sheet).top, moreOrLessEquals(1544));

      // the sheet at rest stays one row high when the page grows or shrinks
      await tester.binding.setSurfaceSize(const Size(400, 2000));
      await tester.pumpAndSettle();
      expect(tester.getRect(sheet).top, moreOrLessEquals(1944));
      expect(tester.getRect(sheet).height, moreOrLessEquals(56));
      await tester.binding.setSurfaceSize(const Size(400, 1200));
      await tester.pumpAndSettle();
      expect(tester.getRect(sheet).top, moreOrLessEquals(1144));
      expect(tester.getRect(sheet).height, moreOrLessEquals(56));
    });

    testWidgets('State Layer: surfaces of the original\'s ink', (tester) async {
      await pumpPage(tester, 'State Layer');
      expect(find.text('small radius'), findsOneWidget);
      final List<InkWell> wells = tester
          .widgetList<InkWell>(find.byType(InkWell))
          .toList();
      expect(wells.map((well) => well.onTap != null), <bool>[
        true,
        true,
        true,
        true,
        false,
      ]);
      await tester.tap(find.byType(InkWell).first);
      await tester.pumpAndSettle();
    });

    testWidgets('Text Field: the switch shows the error texts', (tester) async {
      await pumpPage(tester, 'Text Field');
      expect(find.text('Underline (the default)'), findsOneWidget);
      expect(find.text('Supporting text'), findsNWidgets(6));
      expect(find.text('Error text'), findsNothing);

      // the first switch: the second gives the style's selection controls
      await tester.tap(find.byType(Switch).first);
      // the helper text fades out while the error text fades in
      await tester.pumpAndSettle();
      expect(find.text('Error text'), findsNWidgets(3));
      expect(find.text('Supporting text'), findsNWidgets(3));
    });

    testWidgets('Multiline Text Field: the switch shows the error texts', (
      tester,
    ) async {
      await pumpPage(tester, 'Multiline Text Field');
      expect(find.byType(TextField), findsNWidgets(3));
      expect(find.text('Supporting text'), findsOneWidget);
      expect(find.text('Error text'), findsNothing);

      await tester.tap(find.byType(Switch).first);
      await tester.pumpAndSettle();
      expect(find.text('Error text'), findsNWidgets(2));
      expect(find.text('Supporting text'), findsNothing);
    });

    // The second switch of both text field pages: the Material handles, except on iOS and
    // macOS, where the style's parts are the original's own (decision 0024); off, the
    // platform's
    testWidgets(
      "Text fields: the second switch gives the style's selection controls",
      (tester) async {
        for (final String title in <String>[
          'Text Field',
          'Multiline Text Field',
        ]) {
          await pumpPage(tester, title);
          final TargetPlatform platform = Theme.of(
            tester.element(find.byType(TextField).first),
          ).platform;
          final bool cupertino =
              platform == TargetPlatform.iOS ||
              platform == TargetPlatform.macOS;
          Iterable<TextSelectionControls?> controls() => tester
              .widgetList<TextField>(find.byType(TextField))
              .map((TextField field) => field.selectionControls);
          expect(controls(), everyElement(isNull), reason: title);
          // not the last one: the Text Field page has a third, for the look
          final Finder second = find.byType(Switch).at(1);
          await tester.tap(second);
          await tester.pumpAndSettle();
          expect(tester.widget<Switch>(second).value, isTrue, reason: title);
          expect(
            controls(),
            everyElement(
              cupertino ? isNull : same(materialTextSelectionHandleControls),
            ),
            reason: title,
          );
        }
      },
      variant: const TargetPlatformVariant(<TargetPlatform>{
        TargetPlatform.android,
        TargetPlatform.iOS,
        TargetPlatform.macOS,
      }),
    );

    testWidgets('Theme: the values the app gives the page', (tester) async {
      await pumpPage(tester, 'Theme');
      expect(find.text('brightness'), findsOneWidget);
      // a MaterialApp without a theme mode, a test on Android
      expect(find.text('System'), findsOneWidget);
      expect(find.text('false'), findsOneWidget);
      expect(find.text('Android'), findsOneWidget);
    });

    testWidgets('Time Picker: an hour and a minute are chosen', (tester) async {
      await pumpPage(tester, 'Time Picker');
      expect(find.byType(TimePickerDialog), findsNWidgets(3));
      final Finder first = find.byType(TimePickerDialog).first;
      final Finder dial = find.descendant(
        of: first,
        matching: find.byWidgetPredicate(
          (Widget widget) =>
              widget is CustomPaint &&
              widget.painter.runtimeType.toString() == '_DialPainter',
        ),
      );
      Finder shown(String text) =>
          find.descendant(of: first, matching: find.text(text));
      expect(shown('7'), findsOneWidget);
      // a finger on 3, which goes on to the minutes, and then on 30
      await tester.tapAt(tester.getCenter(dial) + const Offset(100, 0));
      await tester.pumpAndSettle();
      expect(shown('3'), findsOneWidget);
      await tester.tapAt(tester.getCenter(dial) + const Offset(0, 100));
      await tester.pumpAndSettle();
      expect(shown('30'), findsOneWidget);
      expect(
        find.descendant(
          of: find.byType(TimePickerDialog).at(1),
          matching: find.text('19'),
        ),
        findsOneWidget,
      );
    });

    testWidgets('Tokens: the levels and the opacities', (tester) async {
      await pumpPage(tester, 'Tokens');
      expect(find.text('Elevations'), findsOneWidget);
      expect(find.text('level5'), findsOneWidget);
      expect(find.text('12'), findsOneWidget);
      expect(find.text('hoverOpacity'), findsOneWidget);
      expect(find.text('0.38'), findsOneWidget);
    });

    testWidgets('Typography: the family typed applies to the styles', (
      tester,
    ) async {
      await pumpPage(tester, 'Typography');
      expect(find.text('displayLarge'), findsOneWidget);
      expect(
        find.text('57 / 400 / 64 (1.12) / -0.25   Roboto'),
        findsOneWidget,
      );

      await tester.enterText(find.byType(TextField), 'Courier');
      await tester.testTextInput.receiveAction(TextInputAction.done);
      await tester.pump();
      expect(find.text('57 / 400 / 64 (1.12) / -0.25   Courier'), findsOne);

      await tester.tap(find.text('Clear'));
      await tester.pump();
      expect(
        find.text('57 / 400 / 64 (1.12) / -0.25   Roboto'),
        findsOneWidget,
      );
    });
  });
}
