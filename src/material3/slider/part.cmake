# SPDX-License-Identifier: BSD-3-Clause
# The slider: the style's controls Slider and RangeSlider. Helpers, not for apps: SliderTrack
# and SliderThumb, the picture of the Slider; SliderValueIndicator, the drop with the value's
# text; SliderMotion (slidermotion.h), what the picture shows at a moment; sliderinput.h, the
# tap and the drag as the source's recognizers see them. The files with range have the same
# for the RangeSlider, those with Base and SliderOverlay are what the two share.
material3_add_part(
    SOURCES
        rangesliderinput.h rangesliderinput.cpp
        rangeslidermotion.h rangeslidermotion.cpp
        sliderinput.h sliderinput.cpp
        slidermotion.h slidermotion.cpp
        slidermotionbase.h slidermotionbase.cpp
    QML_FILES
        RangeSlider.qml
        RangeSliderThumb.qml
        RangeSliderTrack.qml
        RangeSliderValueIndicator.qml
        RangeSliderValueIndicators.qml
        Slider.qml
        SliderOverlay.qml
        SliderThumb.qml
        SliderTrack.qml
        SliderTrackBase.qml
        SliderValueIndicator.qml
        SliderValueIndicatorBase.qml
)
