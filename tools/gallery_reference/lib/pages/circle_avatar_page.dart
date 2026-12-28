// The counterpart of examples/gallery/pages/CircleAvatarPage.qml.
//
// CircleAvatar: with initials and an icon, with colors of its own, with images, with a size, a
// color and an image that a button changes over 200 ms, and in a list tile and a filter chip.

import 'dart:convert';
import 'dart:typed_data';

import 'package:material_ui/material_ui.dart';

import '../section.dart';

/// Two small pictures of nothing: four fields, and a diamond.
final Uint8List _fields = base64Decode(
  'iVBORw0KGgoAAAANSUhEUgAAADAAAAAgCAIAAADbtmxLAAAAR0lEQVR42u3OMREAIAwEwUiL'
  'DpRQIgphSMAAKdJR7MxV3/zGivWsmMvOjlb1LxAQEBAQEBDQJ6DMVnNEKyAgICAgICCgT0AX'
  'HRL2TOG/SmQAAAAASUVORK5CYII=',
);
final Uint8List _diamond = base64Decode(
  'iVBORw0KGgoAAAANSUhEUgAAACAAAAAwCAIAAAD/zu84AAAAhUlEQVR42u3XywmAMBCE4SnM'
  's0V4tpAUYGEpS8GbkLjZzY4IA3v+P/CxURSU1IEAAT8A1v1IHQECHlO35Zos4K6PGnDUhwz4'
  '6nYD7rrRQKRuMRCsvxqI1/sGptQ7BmbVW8YXQPolYtxkxmPKeNEYq4Kx7BjrmnHgMI5MfbYI'
  'aAH6hRIgoJw/sPq76YVwQwAAAABJRU5ErkJggg==',
);

class CircleAvatarPage extends StatefulWidget {
  const CircleAvatarPage({super.key});

  @override
  State<CircleAvatarPage> createState() => _CircleAvatarPageState();
}

class _CircleAvatarPageState extends State<CircleAvatarPage> {
  bool _changed = false;
  int _taps = 0;
  bool _initialSelected = false;
  bool _imageSelected = false;

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      spacing: 16,
      children: <Widget>[
        const SectionTitle(
          'With initials and an icon',
          topMargin: 0,
          titleSmall: true,
        ),
        const Row(
          spacing: 16,
          children: <Widget>[
            CircleAvatar(child: Text('AH')),
            CircleAvatar(child: Icon(Icons.person)),
            CircleAvatar(radius: 32, child: Text('BC')),
            CircleAvatar(radius: 14, child: Text('D')),
          ],
        ),
        const SectionTitle('Own colors', topMargin: 16, titleSmall: true),
        Row(
          spacing: 16,
          children: <Widget>[
            CircleAvatar(
              backgroundColor: colors.tertiaryContainer,
              child: const Text('AH'),
            ),
            CircleAvatar(
              foregroundColor: colors.error,
              child: const Text('AH'),
            ),
            CircleAvatar(
              backgroundColor: colors.primary,
              foregroundColor: colors.onPrimary,
              child: const Icon(Icons.person),
            ),
          ],
        ),
        const SectionTitle(
          'Images: below the text and over it',
          topMargin: 16,
          titleSmall: true,
        ),
        Row(
          spacing: 16,
          children: <Widget>[
            CircleAvatar(
              backgroundImage: MemoryImage(_fields),
              foregroundColor: const Color(0xFFFFFFFF),
              child: const Text('AH'),
            ),
            CircleAvatar(
              foregroundImage: MemoryImage(_diamond),
              child: const Text('AH'),
            ),
          ],
        ),
        const SectionTitle(
          'A change takes 200 ms',
          topMargin: 16,
          titleSmall: true,
        ),
        SizedBox.square(
          dimension: 80,
          child: Center(
            child: CircleAvatar(
              radius: _changed ? 40 : 20,
              backgroundColor: _changed
                  ? colors.tertiaryContainer
                  : colors.primaryContainer,
              child: const Text('AH'),
            ),
          ),
        ),
        CircleAvatar(
          radius: 40,
          backgroundImage: MemoryImage(_changed ? _diamond : _fields),
        ),
        OutlinedButton(
          onPressed: () => setState(() => _changed = !_changed),
          child: const Text('Change'),
        ),
        const SectionTitle(
          'In a list tile and a chip',
          topMargin: 16,
          titleSmall: true,
        ),
        ListTile(
          leading: const CircleAvatar(child: Text('A')),
          title: const Text('Ada'),
          subtitle: Text('Taps: $_taps'),
          onTap: () => setState(() => ++_taps),
        ),
        Row(
          spacing: 8,
          children: <Widget>[
            FilterChip(
              avatar: const CircleAvatar(child: Text('A')),
              label: const Text('Ada'),
              selected: _initialSelected,
              onSelected: (bool value) =>
                  setState(() => _initialSelected = value),
            ),
            FilterChip(
              avatar: CircleAvatar(foregroundImage: MemoryImage(_diamond)),
              label: const Text('Diamond'),
              selected: _imageSelected,
              onSelected: (bool value) =>
                  setState(() => _imageSelected = value),
            ),
          ],
        ),
      ],
    );
  }
}
