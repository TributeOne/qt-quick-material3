# SPDX-License-Identifier: BSD-3-Clause
# What the controls that are dragged sideways share: DragFilter (dragfilter.h), a press as
# the source's recognizers see it. The inside of Switch and Slider, not for apps.
material3_add_part(
    SOURCES dragfilter.h dragfilter.cpp
)
