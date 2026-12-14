// The counterpart of examples/gallery/pages/MaterialBannerPage.qml.
//
// MaterialBanner: with one action beside the text, with an icon and two actions below it, and
// with an elevation. The banners reach from edge to edge of the page, as under an app bar. The
// second one goes when it is answered, and comes back with a button.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class MaterialBannerPage extends StatefulWidget {
  const MaterialBannerPage({super.key});

  @override
  State<MaterialBannerPage> createState() => _MaterialBannerPageState();
}

class _MaterialBannerPageState extends State<MaterialBannerPage> {
  String _answer = 'none';
  bool _offline = true;

  Widget _action(String label, {VoidCallback? also}) => TextButton(
    onPressed: () => setState(() {
      _answer = label;
      also?.call();
    }),
    child: Text(label),
  );

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'One action',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        MaterialBanner(
          content: const Text('The library was updated.'),
          actions: <Widget>[_action('Show')],
        ),
        const SectionTitle(
          'An icon and two actions',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        if (_offline)
          MaterialBanner(
            leading: const Icon(Icons.cloud_off),
            content: const Text(
              'The server cannot be reached. Tracks that are not on this device cannot be played.',
            ),
            actions: <Widget>[
              _action('Dismiss', also: () => _offline = false),
              _action('Try again'),
            ],
          )
        else
          Padding(
            padding: const EdgeInsets.only(left: 4),
            child: TextButton(
              onPressed: () => setState(() => _offline = true),
              child: const Text('Show the banner again'),
            ),
          ),
        const SectionTitle(
          'With an elevation',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        MaterialBanner(
          elevation: 1,
          content: const Text('The library was updated.'),
          actions: <Widget>[_action('Show')],
        ),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 16),
          child: PageText('Last answer: $_answer'),
        ),
      ],
    );
  }
}
