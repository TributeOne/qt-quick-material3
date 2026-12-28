# SPDX-License-Identifier: BSD-3-Clause
# The carousel: the extra type CarouselView. Not for apps: CarouselGeometry (carouselgeometry.h),
# where the items lie for a scroll position; CarouselFlow (carouselflow.h), which shows them in a
# Flickable; CarouselItemMask (carouselitemmask.h), for which the corners of an item take no press;
# CarouselItemPicture and CarouselItemButton, what is painted for an item that is seen and what
# takes its taps; carouselitem.frag, which cuts the items to their shape.
material3_add_part(
    SOURCES carouselgeometry.h carouselgeometry.cpp carouselflow.h carouselflow.cpp
        carouselitemmask.h
    QML_FILES CarouselView.qml CarouselItemPicture.qml CarouselItemButton.qml
    SHADERS carouselitem.frag
)
