// The counterpart of examples/gallery/pages/StateLayerPage.qml.
//
// The state layer on surfaces of several shapes. Each surface is a button, which has the
// states the layer shows: move the pointer over it, reach it with the Tab key, press it.
// The ripple begins where the press is.
//
// The Qt side's StateLayer ports what the original's InkResponse paints on a Material for
// the states of a control (ink_well.dart). Each surface here is a Material in
// surfaceContainerHighest with an InkWell of the same shape, whose overlay color is
// onSurface at the opacities of the Tokens page for hovered, focused and pressed: one
// color for all states, as a component of the original has it (ink_well.dart:1072-1079,
// 1132-1135); the splash takes the pressed one. The splash is the theme's own, which is
// InkSparkle on Android (theme_data.dart:511-515), where the Qt side draws its ripple on
// every platform.

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import 'tokens_page.dart';

class StateLayerPage extends StatelessWidget {
  const StateLayerPage({super.key});

  @override
  Widget build(BuildContext context) {
    // Shapes.small, Shapes.large, Shapes.extraLarge (the Shapes page)
    const Radius small = Radius.circular(8);
    const Radius large = Radius.circular(16);
    const Radius extraLarge = Radius.circular(28);
    return const PageColumn(
      children: <Widget>[
        PageText('small radius'),
        _Surface(
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.all(small)),
        ),
        SectionTitle('stadium'),
        _Surface(shape: StadiumBorder()),
        SectionTitle('circle'),
        // a stadium of 64 by 64, as Shapes.full on the Qt page
        _Surface(width: 64, shape: StadiumBorder()),
        SectionTitle('four different corners'),
        _Surface(
          height: 96,
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.only(
              topRight: small,
              bottomLeft: large,
              bottomRight: extraLarge,
            ),
          ),
        ),
        SectionTitle('disabled'),
        _Surface(
          enabled: false,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.all(small)),
        ),
      ],
    );
  }
}

/// A surface with its state layer, 200 by 64 unless given another size.
class _Surface extends StatelessWidget {
  const _Surface({
    required this.shape,
    this.width = 200,
    this.height = 64,
    this.enabled = true,
  });

  final ShapeBorder shape;
  final double width;
  final double height;
  final bool enabled;

  static double _opacity(String name) =>
      TokensPage.opacities.firstWhere((entry) => entry.$1 == name).$2;

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    final Color layer = scheme.onSurface;
    return SizedBox(
      width: width,
      height: height,
      child: Material(
        color: scheme.surfaceContainerHighest,
        shape: shape,
        clipBehavior: Clip.antiAlias,
        child: InkWell(
          customBorder: shape,
          onTap: enabled ? () {} : null,
          overlayColor: WidgetStateProperty.resolveWith((
            Set<WidgetState> states,
          ) {
            if (states.contains(WidgetState.pressed)) {
              return layer.withValues(alpha: _opacity('pressedOpacity'));
            }
            if (states.contains(WidgetState.hovered)) {
              return layer.withValues(alpha: _opacity('hoverOpacity'));
            }
            if (states.contains(WidgetState.focused)) {
              return layer.withValues(alpha: _opacity('focusOpacity'));
            }
            return null;
          }),
        ),
      ),
    );
  }
}
