# SPDX-License-Identifier: BSD-3-Clause
# The slider: the style's control Slider. Helpers, not for apps: SliderTrack and
# SliderThumb, its picture; SliderValueIndicator, the drop with the value's text;
# SliderMotion (slidermotion.h), what the picture shows at a moment; sliderinput.h, the tap
# and the drag as the source's recognizers see them.
material3_add_part(
    SOURCES
        sliderinput.h sliderinput.cpp
        slidermotion.h slidermotion.cpp
    QML_FILES
        Slider.qml
        SliderThumb.qml
        SliderTrack.qml
        SliderValueIndicator.qml
)
