# SPDX-License-Identifier: BSD-3-Clause
"""Sheets: a few frames of the candidate and of the reference, and their difference, in one
picture, to look at what a reported frame number means.

Usage:
  from m3series.sheet import make_sheet
  sheet = make_sheet(candidate_pictures, reference_pictures, marked=2)    # m3compare.png.Image
  write_png("sheet_0012.png", sheet)

One column per frame, in the order given, and three rows: the candidate, the reference, and
the difference as tools/compare draws it (m3compare.pixels.compare_pixels: the reference dimmed
to grey, different pixels in red). Without reference pictures (the reference is a track file)
there is the candidate's row only. A bar above a column marks the reported frame. A frame that
a side does not have (None) leaves its cells empty, and so does the difference of two pictures
of different sizes.
"""

from m3compare.pixels import compare_pixels
from m3compare.png import Image

GAP = 4  # device pixels between the cells and around them
MARK = 4  # height of the bar above the marked column
BACKGROUND = (64, 64, 64, 255)
MARK_COLOR = (255, 196, 0, 255)


def cell_origin(column, row, cell_width, cell_height):
    """(x, y) of the top left pixel of a cell in the sheet."""
    return GAP + column * (cell_width + GAP), MARK + GAP + row * (cell_height + GAP)


def _paste(sheet, image, x, y):
    for row in range(image.height):
        start = ((y + row) * sheet.width + x) * 4
        sheet.pixels[start:start + image.width * 4] = image.row(row)


def make_sheet(candidate, reference=None, marked=None):
    """The sheet for a list of candidate pictures and the reference pictures of the same frames.

    Both lists hold m3compare.png.Image or None; `reference` is None when there are no
    reference pictures at all. `marked` is the column of the reported frame. A picture smaller
    than the largest one sits in the top left corner of its cell.
    """
    rows = [candidate]
    if reference is not None:
        differences = []
        for ours, theirs in zip(reference, candidate):
            differences.append(None if ours is None or theirs is None
                               else compare_pixels(ours, theirs).diff)
        rows += [reference, differences]
    pictures = [image for row in rows for image in row if image is not None]
    cell_width = max((image.width for image in pictures), default=1)
    cell_height = max((image.height for image in pictures), default=1)
    columns = len(candidate)
    sheet = Image.filled(GAP + columns * (cell_width + GAP),
                         MARK + GAP + len(rows) * (cell_height + GAP), BACKGROUND)
    if marked is not None:
        x, _ = cell_origin(marked, 0, cell_width, cell_height)
        _paste(sheet, Image.filled(cell_width, MARK, MARK_COLOR), x, 0)
    for row_index, row in enumerate(rows):
        for column, image in enumerate(row):
            if image is not None:
                _paste(sheet, image, *cell_origin(column, row_index, cell_width, cell_height))
    return sheet
