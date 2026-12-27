// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp

// How wide the slit is, in dp.
internal const val CORNER_SLIT_DP = 1

// Shows a corner radius as a height. The measuring knows only the box of a marker color
// (m3series/measure.py), and the box of a container says nothing of its corners. So the
// container is painted in the marker color and everything of it is covered with white but a
// vertical slit of CORNER_SLIT_DP at one of its ends, over its full height. What is left of
// the marker is the container between its two corners at that end, and its box is as high
// as the highest column of the slit, the one farthest from the end, at the distance d of
// the slit's width:
//
//   inset(r) = r - sqrt(2 * r * d - d * d)      for a radius r of at least d, else 0
//   height   = h - inset(top) - inset(bottom)
//   y        = the container's center + (inset(top) - inset(bottom)) / 2
//
// The slit is three device pixels wide at the pixel ratio 3, and its last column lies from
// d = 2/3 to d = 1: what the measuring finds is the height at about that column's middle,
// d = 5/6. For a container 40 high whose two corners have the same radius that is 36.89
// for a radius of 4, 31.11 for 8 and 11.43 for 20, which is the full corner. The height
// falls as the radius grows. Near its end the arc is steep, and a tenth of a dp across it
// is two tenths of height at each corner: the two sides' renderers do not draw an arc
// alike to that. The original's heights stay within -0.21 and +0.06 of these; the port's
// are lower by an amount that depends on the radius and has a step in it, up to 0.51, since
// its container is a Rectangle of Qt Quick, whose arc is drawn in segments with a smoothed
// edge. The two sides' heights for one radius differ by up to 0.38 logical pixels, 1.14
// device pixels, and a radius that is wrong by less than about 0.25 is not seen through
// the slit (README.md, "Limits").
//
// The modifier comes first in the chain of the component it is given to, so it draws over
// everything the component draws, in the component's own coordinates: where the component
// stands and how wide it is does not matter. The component's box may be higher than its
// container (a button's smallest touch target): the slit is as high as the box. The box
// must not be wider than the container, or the slit would lie beside it: give the
// component a width of its own that is at least its touch target's.
//
// atEnd: the slit is at the right end, else at the left one. The scenes are laid out from
// left to right.
internal fun Modifier.cornerSlit(atEnd: Boolean): Modifier = drawWithContent {
    drawContent()
    val slit = CORNER_SLIT_DP.dp.toPx()
    drawRect(
        color = Color.White,
        topLeft = Offset(if (atEnd) 0f else slit, 0f),
        size = Size(size.width - slit, size.height),
    )
}
