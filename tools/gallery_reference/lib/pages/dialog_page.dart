// The counterpart of examples/gallery/pages/DialogPage.qml.
//
// AlertDialog shown with showDialog: an alert with two actions, one with an icon, one
// without actions, a dialog with standard buttons, one that a tap beside does not close,
// a title that wraps, actions that do not fit side by side, a dialog with a text field
// (as an app asks for a name), and a dialog opened from a dialog.
//
// The Qt page's Dialog with standardButtons Cancel | Ok is here an AlertDialog with the
// two TextButtons "Cancel" and "OK" (the texts of Qt's standard buttons) and the content
// of the app's own. A dialog the Qt page accepts or rejects leaves its result in the last
// line; a close by a tap beside the dialog or Escape is a rejection there
// (src/material3/dialog/Dialog.qml), and here the null result of showDialog.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class DialogPage extends StatefulWidget {
  const DialogPage({super.key});

  @override
  State<DialogPage> createState() => _DialogPageState();
}

/// What a dialog closes with: accept() and reject() of the Qt page, the
/// text field dialog's Save, or a plain close() that sets no result.
enum _Close { accepted, rejected, saved, closed }

class _DialogPageState extends State<DialogPage> {
  String _lastResult = 'none';

  /// Opens [dialog]; where the Qt page reads the result (onAccepted and
  /// onRejected), [recordResult] writes it into the last line.
  Future<void> _open(Widget dialog, {bool recordResult = false}) async {
    final _Close? result = await showDialog<_Close>(
      context: context,
      builder: (_) => dialog,
    );
    if (!recordResult || !mounted) {
      return;
    }
    switch (result) {
      case _Close.accepted:
        setState(() => _lastResult = 'accepted');
      case _Close.rejected || null:
        setState(() => _lastResult = 'rejected');
      case _Close.saved:
        setState(() => _lastResult = 'saved');
      case _Close.closed:
        break;
    }
  }

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const PageText('Each button opens a dialog.'),
        TextButton(
          onPressed: () => _open(
            const AlertDialog(
              title: Text('Title'),
              content: Text('Supporting text'),
              actions: <Widget>[
                _Action('Cancel', _Close.rejected),
                _Action('OK', _Close.accepted),
              ],
            ),
            recordResult: true,
          ),
          child: const Text('Alert with actions'),
        ),
        TextButton(
          onPressed: () => _open(const _IconDialog()),
          child: const Text('Alert with an icon'),
        ),
        TextButton(
          onPressed: () => _open(
            const AlertDialog(
              title: Text('Title'),
              content: Text('Supporting text'),
            ),
          ),
          child: const Text('Alert without actions'),
        ),
        TextButton(
          onPressed: () => _open(
            const AlertDialog(
              title: Text('Rename'),
              content: Text("Content of the app's own"),
              actions: <Widget>[
                _Action('Cancel', _Close.rejected),
                _Action('OK', _Close.accepted),
              ],
            ),
            recordResult: true,
          ),
          child: const Text('Dialog with standard buttons'),
        ),
        TextButton(
          onPressed: () => showDialog<void>(
            context: context,
            barrierDismissible: false,
            builder: (_) => const AlertDialog(
              title: Text('Not dismissible'),
              content: Text('Only the button closes it.'),
              actions: <Widget>[_Action('Close', _Close.closed)],
            ),
          ),
          child: const Text('Not dismissible'),
        ),
        TextButton(
          onPressed: () => _open(
            const AlertDialog(
              title: Text(
                'A title that is far too long for one line of a dialog',
              ),
              content: Text(
                'The actions do not fit side by side and stand below each '
                'other.',
              ),
              actions: <Widget>[
                _Action('A first long action', _Close.closed),
                _Action('Another long action', _Close.closed),
                _Action('Third', _Close.closed),
              ],
            ),
          ),
          child: const Text('Long title, stacked actions'),
        ),
        TextButton(
          onPressed: () => _open(
            const AlertDialog(
              title: Text('Rename'),
              content: TextField(
                decoration: InputDecoration(
                  labelText: 'Name',
                  border: OutlineInputBorder(),
                ),
              ),
              actions: <Widget>[
                _Action('Cancel', _Close.rejected),
                _Action('Save', _Close.saved),
              ],
            ),
            recordResult: true,
          ),
          child: const Text('Dialog with a text field'),
        ),
        PageText('Last result: $_lastResult'),
      ],
    );
  }
}

/// An action that closes its dialog with [close].
class _Action extends StatelessWidget {
  const _Action(this.text, this.close);

  final String text;
  final _Close close;

  @override
  Widget build(BuildContext context) {
    return TextButton(
      onPressed: () => Navigator.of(context).pop(close),
      child: Text(text),
    );
  }
}

/// The alert with an icon, whose middle action opens a dialog over it.
class _IconDialog extends StatelessWidget {
  const _IconDialog();

  @override
  Widget build(BuildContext context) {
    return AlertDialog(
      icon: const Icon(Icons.delete_outline),
      title: const Text('Delete the file?'),
      content: const Text('It cannot be restored.'),
      actions: <Widget>[
        const _Action('Cancel', _Close.rejected),
        TextButton(
          onPressed: () => showDialog<void>(
            context: context,
            builder: (_) => const AlertDialog(
              title: Text('A dialog from a dialog'),
              content: Text('Tap beside it or press Escape to go back.'),
            ),
          ),
          child: const Text('Open another'),
        ),
        const _Action('Delete', _Close.accepted),
      ],
    );
  }
}
