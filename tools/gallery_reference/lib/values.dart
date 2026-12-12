// Values written as the QML pages write them, so that the two galleries can be
// compared number by number.

import 'package:material_ui/material_ui.dart';

/// A number as QML turns it into text (JavaScript's Number to string): a
/// whole number without a decimal point, 4 and not 4.0.
String qmlNumber(num value) {
  if (value.isFinite && value == value.roundToDouble()) {
    // -0 is written 0 in JavaScript
    return value.toInt().toString();
  }
  return value.toString();
}

/// A color as QML turns it into text: #rrggbb, or #aarrggbb when it is not
/// opaque, in lowercase.
String qmlColor(Color color) {
  final int argb = color.toARGB32();
  final int alpha = argb >> 24;
  final String hex = argb.toRadixString(16).padLeft(8, '0');
  return alpha == 0xff ? '#${hex.substring(2)}' : '#$hex';
}
