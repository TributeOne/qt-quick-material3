// The counterpart of examples/gallery/pages/BottomSheetPage.qml.
//
// The modal bottom sheet, and barrierColor of a dialog: a short sheet with a drag handle,
// a long one with a list that scrolls inside, a form, a sheet without a handle, one that
// is not draggable, one that a tap beside does not close, one with a dark scrim, and a
// dialog with the default scrim and with a dark one. Each section's button opens what its
// title says.
//
// The sheets are showModalBottomSheet. The long sheet is isScrollControlled with a
// ListView (no DraggableScrollableSheet): at most the window's height, a drag on the list
// scrolls the list, a drag on the handle moves the sheet. With enableDrag false only the
// handle drags (bottom_sheet.dart:404-414). isDismissible false keeps a tap on the scrim
// from closing the sheet; a drag down still closes it, as enableDrag is left true, on the
// Qt page too. The default scrim of a sheet and of a dialog is colorScheme.scrim at 32 %
// (generated/bottom_sheet_defaults_m3.g.dart:34, generated/dialog_defaults_m3.g.dart:36);
// the dark one is black at 54 %, the value the app sets with barrierColor. The Qt page's
// Dialog with a title, content and a DialogButtonBox is an AlertDialog here. The rows of
// the long sheet take no taps, as on the Qt page (no onTap: no press feedback).

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class BottomSheetPage extends StatelessWidget {
  const BottomSheetPage({super.key});

  // The scrim an app may choose in place of the default: black at 54 %
  static const Color _darkScrim = Colors.black54;

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('Short sheet', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            showDragHandle: true,
            isScrollControlled: true,
            useSafeArea: true,
            builder: (_) => const _ActionRows(),
          ),
          child: const Text('Short sheet'),
        ),
        const SectionTitle('Long sheet', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            showDragHandle: true,
            isScrollControlled: true,
            useSafeArea: true,
            // A drag on the list scrolls it; a drag on the handle moves the sheet
            builder: (_) => ListView(
              shrinkWrap: true,
              children: <Widget>[
                for (int i = 1; i <= 40; ++i)
                  ListTile(title: Text('Playlist $i')),
              ],
            ),
          ),
          child: const Text('Long sheet'),
        ),
        const SectionTitle('Form sheet', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            showDragHandle: true,
            isScrollControlled: true,
            builder: (_) => const _FormContent(),
          ),
          child: const Text('Form sheet'),
        ),
        const SectionTitle('Without handle', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            builder: (_) => const _ActionRows(),
          ),
          child: const Text('Without handle'),
        ),
        const SectionTitle('Not draggable', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            showDragHandle: true,
            enableDrag: false,
            builder: (_) => const _ActionRows(),
          ),
          child: const Text('Not draggable'),
        ),
        const SectionTitle('Not dismissible', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            isDismissible: false,
            builder: (_) => const _NotDismissibleContent(),
          ),
          child: const Text('Not dismissible'),
        ),
        const SectionTitle('Dark scrim', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showModalBottomSheet<void>(
            context: context,
            showDragHandle: true,
            isScrollControlled: true,
            useSafeArea: true,
            barrierColor: _darkScrim,
            builder: (_) => const _ActionRows(),
          ),
          child: const Text('Dark scrim'),
        ),
        const PageText(
          "The default scrim is colorScheme.scrim at 32 %; black at 54 % is the app's value.",
        ),
        const SectionTitle('Dialog scrim', topMargin: 16, titleSmall: true),
        TextButton(
          onPressed: () => showDialog<void>(
            context: context,
            builder: (_) => const _ReplaceDialog(),
          ),
          child: const Text('Default scrim'),
        ),
        TextButton(
          onPressed: () => showDialog<void>(
            context: context,
            barrierColor: _darkScrim,
            builder: (_) => const _ReplaceDialog(),
          ),
          child: const Text('Black 54 % scrim'),
        ),
        const PageText(
          "The default scrim is colorScheme.scrim at 32 %; black at 54 % is the app's value.",
        ),
      ],
    );
  }
}

/// The three rows of the short sheets; a tap closes the sheet.
class _ActionRows extends StatelessWidget {
  const _ActionRows();

  @override
  Widget build(BuildContext context) {
    void close() => Navigator.of(context).pop();
    return Column(
      mainAxisSize: MainAxisSize.min,
      children: <Widget>[
        ListTile(
          leading: const Icon(Icons.queue_music),
          title: const Text('Add to queue'),
          onTap: close,
        ),
        ListTile(
          leading: const Icon(Icons.playlist_add),
          title: const Text('Add to playlist'),
          onTap: close,
        ),
        ListTile(
          leading: const Icon(Icons.share),
          title: const Text('Share'),
          onTap: close,
        ),
      ],
    );
  }
}

/// The form sheet: a title, two fields and a button that closes it, 16 apart
/// and 24 from the sheet's edges. It stays above the keyboard.
class _FormContent extends StatelessWidget {
  const _FormContent();

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: EdgeInsets.fromLTRB(
        24,
        0,
        24,
        24 + MediaQuery.viewInsetsOf(context).bottom,
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 16,
        children: <Widget>[
          Text('Edit info', style: Theme.of(context).textTheme.titleLarge),
          const TextField(decoration: InputDecoration(labelText: 'Title')),
          const TextField(decoration: InputDecoration(labelText: 'Artist')),
          Align(
            alignment: AlignmentDirectional.centerEnd,
            child: FilledButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Save'),
            ),
          ),
        ],
      ),
    );
  }
}

/// The sheet that a tap beside does not close: a text, 24 from the edges, and
/// the button that closes it, 16 from the end and the bottom; 5 apart, the
/// spacing of the Qt page's ColumnLayout.
class _NotDismissibleContent extends StatelessWidget {
  const _NotDismissibleContent();

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisSize: MainAxisSize.min,
      crossAxisAlignment: CrossAxisAlignment.start,
      spacing: 5,
      children: <Widget>[
        const Padding(
          padding: EdgeInsets.all(24),
          child: PageText('Only the button closes it.'),
        ),
        Align(
          alignment: AlignmentDirectional.centerEnd,
          child: Padding(
            padding: const EdgeInsetsDirectional.only(end: 16, bottom: 16),
            child: TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Close'),
            ),
          ),
        ),
      ],
    );
  }
}

/// The dialog of "Dialog scrim": a text and the app's row with a leading box
/// and no padding (as on the Checkbox page), Cancel and Replace.
class _ReplaceDialog extends StatefulWidget {
  const _ReplaceDialog();

  @override
  State<_ReplaceDialog> createState() => _ReplaceDialogState();
}

class _ReplaceDialogState extends State<_ReplaceDialog> {
  bool _dontAskAgain = false;

  @override
  Widget build(BuildContext context) {
    void close() => Navigator.of(context).pop();
    return AlertDialog(
      title: const Text('Replace the queue?'),
      content: Column(
        mainAxisSize: MainAxisSize.min,
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 8,
        children: <Widget>[
          const Text('The songs in the queue are removed.'),
          CheckboxListTile(
            title: const Text("Don't ask again"),
            controlAffinity: ListTileControlAffinity.leading,
            contentPadding: EdgeInsets.zero,
            value: _dontAskAgain,
            onChanged: (bool? value) => setState(() => _dontAskAgain = value!),
          ),
        ],
      ),
      actions: <Widget>[
        TextButton(onPressed: close, child: const Text('Cancel')),
        TextButton(onPressed: close, child: const Text('Replace')),
      ],
    );
  }
}
