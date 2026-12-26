# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the measuring: where a part is in a picture, found by its marker color."""

import json
import os
import tempfile
import unittest

from m3series.measure import closeness, measure_part, measure_series
from m3series.series import load_series

from .synthetic import CYAN, DPR, MAGENTA, box_shape, picture, thumb_boxes, write_series

GREY = (128, 128, 128)
PURPLE = (103, 80, 164)


def measured(box, background=(255, 255, 255), color=MAGENTA, below=()):
    image = picture(120, 60, list(below) + [box_shape(color, box)], background)
    return measure_part(image, color, DPR)


class ClosenessTest(unittest.TestCase):
    def test_is_one_for_the_marker_and_zero_for_white_black_and_other_markers(self):
        self.assertEqual(closeness((255, 0, 255), MAGENTA), 1.0)
        for other in ((255, 255, 255), (0, 0, 0), CYAN, (255, 255, 0), (255, 0, 0)):
            self.assertEqual(closeness(other, MAGENTA), 0.0, other)

    def test_is_the_coverage_of_an_edge_over_white_and_over_black(self):
        # 40 % magenta over white, and over black
        self.assertAlmostEqual(closeness((255, 153, 255), MAGENTA), 0.4)
        self.assertAlmostEqual(closeness((102, 0, 102), MAGENTA), 0.4)


class MeasurePartTest(unittest.TestCase):
    def assert_box(self, found, expected, delta=0.05):
        self.assertIsNotNone(found)
        for name, value in zip(("x", "y", "width", "height"), expected):
            self.assertAlmostEqual(getattr(found, name), value, delta=delta, msg=name)

    def test_a_shape_on_whole_pixels_is_measured_exactly(self):
        self.assert_box(measured((20.0, 10.0, 8.0, 6.0)), (20.0, 10.0, 8.0, 6.0), delta=1e-9)

    def test_a_shape_between_pixels_is_measured_within_a_twentieth_of_a_logical_pixel(self):
        for box in ((20.1, 10.25, 8.2, 6.1), (13.37, 9.9, 7.77, 5.05), (30.48, 10.52, 3.3, 3.4)):
            self.assert_box(measured(box), box)

    def test_the_background_does_not_matter(self):
        box = (20.1, 10.25, 8.2, 6.1)
        for background in ((0, 0, 0), GREY, PURPLE, (254, 247, 255), (20, 18, 24)):
            with self.subTest(background=background):
                self.assert_box(measured(box, background), box)

    def test_a_part_on_another_part_is_measured(self):
        track = box_shape(CYAN, (20.0, 10.0, 26.0, 12.0))
        box = (14.2, 10.1, 8.2, 8.2)
        self.assert_box(measured(box, below=[track]), box)
        image = picture(120, 60, [track, box_shape(MAGENTA, box)])
        self.assert_box(measure_part(image, CYAN, DPR), (20.0, 10.0, 26.0, 12.0))

    def test_a_thumb_that_crosses_a_track_does_not_move_the_track_s_centre(self):
        track = (20.3, 10.1, 26.0, 12.0)
        for x in (12.0, 14.7, 20.3, 25.25, 28.6):
            with self.subTest(x=x):
                image = picture(120, 60, [box_shape(CYAN, track),
                                          box_shape(MAGENTA, (x, 10.1, 8.0, 8.0))])
                self.assert_box(measure_part(image, CYAN, DPR), track, delta=0.01)
                self.assert_box(measure_part(image, MAGENTA, DPR), (x, 10.1, 8.0, 8.0))

    def test_the_centre_is_that_of_the_outline_not_of_the_area(self):
        # an L: a bar of 12 x 2 with a foot of 2 x 6 at its left end
        image = picture(120, 60, [box_shape(MAGENTA, (20.0, 6.0, 12.0, 2.0)),
                                  box_shape(MAGENTA, (15.0, 9.0, 2.0, 6.0))])
        self.assert_box(measure_part(image, MAGENTA, DPR), (20.0, 8.5, 12.0, 7.0), delta=1e-9)

    def test_a_part_that_is_not_in_the_picture_is_absent(self):
        image = picture(120, 60, [box_shape(CYAN, (20, 10, 8, 8))])
        self.assertIsNone(measure_part(image, MAGENTA, DPR))

    def test_a_part_that_fades_keeps_its_size_and_is_absent_below_one_half(self):
        box = (20.0, 10.0, 8.0, 6.0)
        mostly = tuple(round(0.6 * m + 0.4 * 255) for m in MAGENTA)
        image = picture(120, 60, [box_shape(mostly, box)])
        self.assert_box(measure_part(image, MAGENTA, DPR), box)
        barely = tuple(round(0.4 * m + 0.6 * 255) for m in MAGENTA)
        image = picture(120, 60, [box_shape(barely, box)])
        self.assertIsNone(measure_part(image, MAGENTA, DPR))

    def test_a_part_at_the_border_of_the_picture_is_measured(self):
        self.assert_box(measured((2.0, 2.0, 4.0, 4.0)), (2.0, 2.0, 4.0, 4.0))
        self.assert_box(measured((38.0, 18.0, 4.0, 4.0)), (38.0, 18.0, 4.0, 4.0))

    def test_a_line_of_one_device_pixel_has_its_width(self):
        found = measured((20.5, 10.0, 1 / 3, 6.0))
        self.assertAlmostEqual(found.width, 1 / 3, delta=0.01)
        self.assertAlmostEqual(found.x, 20.5, delta=0.01)


class MeasureSeriesTest(unittest.TestCase):
    def test_gives_one_value_per_frame_rounded_to_a_hundredth_and_none_where_absent(self):
        with tempfile.TemporaryDirectory() as folder:
            directory = write_series(os.path.join(folder, "s"),
                                     thumb_boxes([10.0, 12.123, None, 20.0]))
            path = os.path.join(directory, "series.json")
            with open(path, encoding="utf-8") as handle:
                header = json.load(handle)
            header["versions"] = {"composeMaterial3": "1.5.0"}
            with open(path, "w", encoding="utf-8") as handle:
                json.dump(header, handle)
            track = measure_series(load_series(directory))
        self.assertEqual((track.frames, track.step_ms, track.dpr, track.size),
                         (4, 8, 3, (40, 20)))
        self.assertEqual((track.scene, track.motion_scheme, track.source),
                         ("switch/on", "expressive", "qt"))
        self.assertEqual(track.colors, {"thumb": MAGENTA})
        self.assertEqual(track.extra, {"versions": {"composeMaterial3": "1.5.0"}})
        thumb = track.parts["thumb"]
        self.assertEqual(sorted(thumb), ["height", "width", "x", "y"])
        self.assertEqual(thumb["x"][0], 10.0)
        self.assertAlmostEqual(thumb["x"][1], 12.12, delta=0.05)
        self.assertEqual(thumb["x"][1], round(thumb["x"][1], 2))
        self.assertEqual([thumb[name][2] for name in sorted(thumb)], [None] * 4)
        self.assertEqual((thumb["y"][3], thumb["width"][3], thumb["height"][3]),
                         (10.0, 8.0, 8.0))

    def test_a_picture_of_the_wrong_size_is_an_error_that_names_the_file(self):
        with tempfile.TemporaryDirectory() as folder:
            directory = write_series(os.path.join(folder, "s"), thumb_boxes([10.0, 12.0]))
            from m3compare.png import Image, write_png
            write_png(os.path.join(directory, "frame_0001.png"),
                      Image.filled(60, 60, (255, 255, 255, 255)))
            with self.assertRaisesRegex(ValueError, r"frame_0001\.png.*60 x 60.*120 x 60"):
                measure_series(load_series(directory))


if __name__ == "__main__":
    unittest.main()
