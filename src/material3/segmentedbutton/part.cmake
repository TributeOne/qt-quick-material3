# SPDX-License-Identifier: BSD-3-Clause
# The segmented button: the extra type SegmentedButton on the Control of QtQuick.Templates,
# with its segments declared as ButtonSegment. SegmentedButtonSegment, the button of one
# segment, is not for apps; it is made of the pieces of the part buttons (ButtonGeometry,
# ButtonContent, ButtonContainer), as the source makes each segment a TextButton. The clip of a
# label that reaches out of the outline is drawn with cupertinoshape.frag of the part textfield.
material3_add_part(
    QML_FILES
        SegmentedButton.qml
        ButtonSegment.qml
        SegmentedButtonSegment.qml
)
