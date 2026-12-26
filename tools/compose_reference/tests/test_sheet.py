# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the sheets: a few frames of both sides and their difference in one picture."""

import unittest

from m3series.sheet import BACKGROUND, GAP, MARK, MARK_COLOR, cell_origin, make_sheet

from m3compare.pixels import DIFF_COLOR
from m3compare.png import Image

WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)


def frame(dot=None, width=12, height=6):
    image = Image.filled(width, height, WHITE)
    if dot is not None:
        image.put(dot, 2, BLACK)
    return image


class MakeSheetTest(unittest.TestCase):
    def test_three_rows_candidate_reference_and_difference(self):
        candidates = [frame(dot) for dot in (1, 2, 3, 8, 5)]
        references = [frame(dot) for dot in (1, 2, 3, 4, 5)]
        sheet = make_sheet(candidates, references, marked=3)
        self.assertEqual((sheet.width, sheet.height),
                         (GAP + 5 * (12 + GAP), MARK + GAP + 3 * (6 + GAP)))
        self.assertEqual(sheet.pixel(0, sheet.height - 1), BACKGROUND)
        for column in range(5):
            x, y = cell_origin(column, 0, 12, 6)
            self.assertEqual(sheet.pixel(x + (1, 2, 3, 8, 5)[column], y + 2), BLACK)
            x, y = cell_origin(column, 1, 12, 6)
            self.assertEqual(sheet.pixel(x + (1, 2, 3, 4, 5)[column], y + 2), BLACK)
            self.assertEqual(sheet.pixel(x, y), WHITE)
        # the difference: the reference in grey, different pixels red
        x, y = cell_origin(3, 2, 12, 6)
        self.assertEqual(sheet.pixel(x + 8, y + 2), DIFF_COLOR)
        self.assertEqual(sheet.pixel(x + 4, y + 2), DIFF_COLOR)
        self.assertEqual(sheet.pixel(x, y), (255, 255, 255, 255))
        x, y = cell_origin(2, 2, 12, 6)
        self.assertEqual(sheet.pixel(x + 3, y + 2), (128, 128, 128, 255))
        self.assertNotIn(bytes(DIFF_COLOR), [bytes(sheet.pixel(x + dx, y + dy))
                                             for dx in range(12) for dy in range(6)])

    def test_the_reported_frame_s_column_is_marked(self):
        sheet = make_sheet([frame(1)] * 5, [frame(1)] * 5, marked=3)
        x, _ = cell_origin(3, 0, 12, 6)
        self.assertEqual(sheet.pixel(x, 0), MARK_COLOR)
        self.assertEqual(sheet.pixel(x + 11, MARK - 1), MARK_COLOR)
        self.assertEqual(sheet.pixel(x - 1, 0), BACKGROUND)
        self.assertEqual(sheet.pixel(cell_origin(2, 0, 12, 6)[0], 0), BACKGROUND)

    def test_without_reference_pictures_there_is_the_candidate_s_row_only(self):
        sheet = make_sheet([frame(1), frame(2), frame(3)], None, marked=1)
        self.assertEqual((sheet.width, sheet.height),
                         (GAP + 3 * (12 + GAP), MARK + GAP + 6 + GAP))

    def test_a_frame_that_one_side_does_not_have_leaves_its_cells_empty(self):
        sheet = make_sheet([frame(1), frame(2), None], [None, frame(2), frame(3)], marked=1)
        for column, row in ((2, 0), (0, 1), (0, 2), (2, 2)):
            x, y = cell_origin(column, row, 12, 6)
            self.assertEqual(sheet.pixel(x + 3, y + 3), BACKGROUND, (column, row))
        x, y = cell_origin(1, 2, 12, 6)
        self.assertEqual(sheet.pixel(x + 2, y + 2), (128, 128, 128, 255))

    def test_pictures_of_other_sizes_get_no_difference(self):
        sheet = make_sheet([frame(1)], [frame(1, width=8, height=4)], marked=0)
        self.assertEqual((sheet.width, sheet.height),
                         (GAP + 12 + GAP, MARK + GAP + 3 * (6 + GAP)))
        x, y = cell_origin(0, 1, 12, 6)
        self.assertEqual(sheet.pixel(x + 1, y + 2), BLACK)
        self.assertEqual(sheet.pixel(x + 9, y + 2), BACKGROUND)
        x, y = cell_origin(0, 2, 12, 6)
        self.assertEqual(sheet.pixel(x + 1, y + 2), BACKGROUND)


if __name__ == "__main__":
    unittest.main()
