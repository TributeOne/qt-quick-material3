# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the pixel comparison and the coverage statistics."""

import time
import unittest

from m3compare.pixels import (
    DIFF_COLOR, MASK_TINT, CoverageTolerances, DeviceRect, PixelTolerances, compare_coverage,
    compare_pixels, coverage, device_rect)
from m3compare.png import Image

WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)
BLUE = (30, 60, 200, 255)


def fill(image, x0, y0, x1, y1, rgba):
    for y in range(y0, y1):
        for x in range(x0, x1):
            image.put(x, y, rgba)


def edge_image(position, width=12, height=6):
    """Black left of a vertical edge, white right of it, one antialiased column between."""
    image = Image.filled(width, height, WHITE)
    fill(image, 0, 0, position, height, BLACK)
    fill(image, position, 0, position + 1, height, (128, 128, 128, 255))
    return image


class DeviceRectTest(unittest.TestCase):
    def test_scales_and_expands_outward(self):
        self.assertEqual(device_rect((10, 20, 30, 40), 2), DeviceRect(20, 40, 80, 120))
        self.assertEqual(device_rect((10.25, 20.75, 30.5, 40.1), 2), DeviceRect(20, 41, 82, 122))
        self.assertEqual(device_rect((1.1, 1.1, 1.0, 1.0), 3), DeviceRect(3, 3, 7, 7))

    def test_whole_device_pixels_stay_despite_float_noise(self):
        # 0.1 + 0.2 is a little above 0.3; times 10 that must still be the pixels 3 to 6
        self.assertEqual(device_rect((0.1 + 0.2, 0.0, 0.3, 1.0), 10), DeviceRect(3, 0, 6, 10))

    def test_clipping(self):
        self.assertEqual(DeviceRect(-3, 2, 50, 9).clipped(10, 8), DeviceRect(0, 2, 10, 8))
        self.assertEqual(DeviceRect(20, 2, 50, 9).clipped(10, 8).area, 0)


class ComparePixelsTest(unittest.TestCase):
    def test_default_tolerances(self):
        tolerances = PixelTolerances()
        self.assertEqual((tolerances.channel, tolerances.neighborhood, tolerances.max_ratio),
                         (8, 1, 0.005))

    def test_identical_images(self):
        image = edge_image(5)
        result = compare_pixels(image, edge_image(5))
        self.assertTrue(result.passed)
        self.assertEqual(result.counted, 72)
        self.assertEqual(result.different, 0)
        self.assertEqual(result.ratio, 0.0)
        self.assertEqual(result.max_delta, 0)
        self.assertEqual(result.mean_delta, 0.0)
        self.assertEqual((result.diff.width, result.diff.height), (12, 6))

    def test_one_changed_pixel(self):
        reference = Image.filled(20, 10, WHITE)
        candidate = Image.filled(20, 10, WHITE)
        candidate.put(7, 4, (255, 215, 255, 255))
        result = compare_pixels(reference, candidate, tolerances=PixelTolerances(neighborhood=0))
        self.assertEqual(result.counted, 200)
        self.assertEqual(result.different, 1)
        self.assertEqual(result.ratio, 1 / 200)
        self.assertEqual(result.max_delta, 40)
        self.assertEqual(result.mean_delta, 40 / 200)
        self.assertTrue(result.passed)  # 0.005 is exactly the limit
        self.assertEqual(result.diff.pixel(7, 4), DIFF_COLOR)
        self.assertNotEqual(result.diff.pixel(6, 4), DIFF_COLOR)

    def test_isolated_changed_pixel_counts_with_the_default_neighborhood(self):
        # the candidate has the reference's white next to it, but the reference has no pixel
        # like the changed one: only both together would forgive it
        for reference_has_it in (False, True):
            with self.subTest(reference_has_it=reference_has_it):
                plain = Image.filled(20, 10, WHITE)
                changed = Image.filled(20, 10, WHITE)
                changed.put(7, 4, (255, 215, 255, 255))
                pair = (changed, plain) if reference_has_it else (plain, changed)
                result = compare_pixels(*pair)
                self.assertEqual(result.different, 1)
                self.assertEqual(result.ratio, 1 / 200)
                self.assertEqual(result.max_delta, 40)
                self.assertEqual(result.diff.pixel(7, 4), DIFF_COLOR)

    def test_missing_line_of_two_device_pixels_counts_fully(self):
        # an outline of 1 logical pixel at dpr 2 that the candidate does not draw
        reference = Image.filled(40, 20, WHITE)
        fill(reference, 10, 0, 12, 20, (121, 116, 126, 255))
        candidate = Image.filled(40, 20, WHITE)
        for pair in ((reference, candidate), (candidate, reference)):
            with self.subTest(line_in_reference=pair[0] is reference):
                result = compare_pixels(*pair)
                self.assertEqual(result.different, 40)
                self.assertEqual(result.ratio, 40 / 800)
                self.assertFalse(result.passed)

    def test_changed_block_counts_fully(self):
        reference = Image.filled(40, 20, WHITE)
        candidate = Image.filled(40, 20, WHITE)
        fill(reference, 10, 4, 20, 10, BLACK)
        fill(candidate, 10, 4, 20, 10, BLUE)
        self.assertEqual(compare_pixels(reference, candidate).different, 60)
        # also against the plain background, border pixels included
        self.assertEqual(compare_pixels(Image.filled(40, 20, WHITE), candidate).different, 60)

    def test_a_delta_up_to_the_channel_tolerance_is_no_difference(self):
        reference = Image.filled(4, 4, (100, 100, 100, 255))
        inside = Image.filled(4, 4, (108, 92, 100, 255))
        outside = Image.filled(4, 4, (109, 100, 100, 255))
        self.assertEqual(compare_pixels(reference, inside).different, 0)
        self.assertEqual(compare_pixels(reference, inside).max_delta, 8)
        self.assertEqual(compare_pixels(reference, outside).different, 16)
        self.assertEqual(
            compare_pixels(reference, outside, tolerances=PixelTolerances(channel=9)).different, 0)

    def test_alpha_counts_as_a_channel(self):
        reference = Image.filled(4, 4, (100, 100, 100, 255))
        candidate = Image.filled(4, 4, (100, 100, 100, 200))
        self.assertEqual(compare_pixels(reference, candidate).different, 16)

    def test_shifted_antialiased_edge_passes_with_neighborhood_1(self):
        for shift in (1, -1):
            with self.subTest(shift=shift):
                result = compare_pixels(edge_image(5), edge_image(5 + shift))
                self.assertEqual(result.different, 0)
                self.assertTrue(result.passed)
                self.assertEqual(result.max_delta, 128)  # the direct deltas are still reported

    def test_shifted_antialiased_edge_fails_with_neighborhood_0(self):
        result = compare_pixels(edge_image(5), edge_image(6),
                                tolerances=PixelTolerances(neighborhood=0))
        self.assertEqual(result.different, 12)  # two columns of six rows
        self.assertFalse(result.passed)

    def test_edge_shifted_by_two_pixels_fails_with_neighborhood_1(self):
        result = compare_pixels(edge_image(5), edge_image(7))
        self.assertGreater(result.different, 0)
        self.assertFalse(result.passed)
        wide = compare_pixels(edge_image(5), edge_image(7),
                              tolerances=PixelTolerances(neighborhood=2))
        self.assertEqual(wide.different, 0)

    def test_neighborhood_reaches_diagonally_and_stops_at_the_image_border(self):
        def dots(reference_at, candidate_at):
            reference = Image.filled(5, 5, WHITE)
            candidate = Image.filled(5, 5, WHITE)
            reference.put(*reference_at, BLACK)
            candidate.put(*candidate_at, BLACK)
            return reference, candidate

        # a dot moved to its diagonal neighbor: each picture has the other's colors within reach
        self.assertEqual(compare_pixels(*dots((1, 1), (2, 2))).different, 0)
        # moved by two: out of reach
        self.assertEqual(compare_pixels(*dots((1, 1), (3, 3))).different, 2)
        # the last column must not find the first column of the next row, its neighbor in memory
        self.assertEqual(compare_pixels(*dots((4, 1), (0, 2))).different, 2)

    def test_block_inside_a_mask_does_not_count(self):
        reference = Image.filled(40, 20, WHITE)
        candidate = Image.filled(40, 20, WHITE)
        fill(candidate, 10, 4, 20, 10, BLUE)
        masks = [device_rect((5, 2, 5, 3), 2)]  # device pixels 10..20 x 4..10
        result = compare_pixels(reference, candidate, masks)
        self.assertEqual(result.counted, 800 - 60)
        self.assertEqual(result.different, 0)
        self.assertEqual(result.max_delta, 0)
        self.assertTrue(result.passed)

    def test_block_outside_the_mask_counts(self):
        reference = Image.filled(40, 20, WHITE)
        candidate = Image.filled(40, 20, WHITE)
        fill(candidate, 24, 4, 34, 10, BLUE)
        masks = [device_rect((5, 2, 5, 3), 2)]
        result = compare_pixels(reference, candidate, masks)
        self.assertEqual(result.counted, 740)
        self.assertEqual(result.different, 60)  # every pixel of the block
        self.assertEqual(result.ratio, 60 / 740)
        self.assertFalse(result.passed)

    def test_overlapping_and_overhanging_masks(self):
        reference = Image.filled(10, 10, WHITE)
        masks = [DeviceRect(-5, -5, 4, 4), DeviceRect(2, 2, 6, 6), DeviceRect(8, 8, 99, 99)]
        result = compare_pixels(reference, Image.filled(10, 10, WHITE), masks)
        self.assertEqual(result.counted, 100 - (16 + 16 - 4) - 4)

    def test_everything_masked(self):
        result = compare_pixels(Image.filled(4, 4, WHITE), Image.filled(4, 4, BLACK),
                                [DeviceRect(0, 0, 4, 4)])
        self.assertEqual((result.counted, result.different, result.ratio), (0, 0, 0.0))
        self.assertTrue(result.passed)

    def test_ratio_threshold_at_both_sides(self):
        reference = Image.filled(100, 10, WHITE)
        candidate = Image.filled(100, 10, WHITE)
        tolerances = PixelTolerances(neighborhood=0)
        fill(candidate, 0, 0, 5, 1, BLACK)  # 5 of 1000
        at_limit = compare_pixels(reference, candidate, tolerances=tolerances)
        self.assertEqual(at_limit.ratio, 0.005)
        self.assertTrue(at_limit.passed)
        fill(candidate, 0, 0, 6, 1, BLACK)  # 6 of 1000
        above = compare_pixels(reference, candidate, tolerances=tolerances)
        self.assertEqual(above.ratio, 0.006)
        self.assertFalse(above.passed)
        self.assertTrue(compare_pixels(
            reference, candidate,
            tolerances=PixelTolerances(neighborhood=0, max_ratio=0.006)).passed)

    def test_size_mismatch_is_a_failure_with_a_message(self):
        result = compare_pixels(Image.filled(10, 10, WHITE), Image.filled(10, 12, WHITE))
        self.assertFalse(result.passed)
        self.assertIn("10 x 10", result.message)
        self.assertIn("10 x 12", result.message)
        self.assertIsNone(result.diff)
        self.assertEqual(result.counted, 0)

    def test_diff_image(self):
        reference = Image.filled(8, 4, WHITE)
        fill(reference, 0, 0, 2, 4, BLACK)
        candidate = Image.filled(8, 4, WHITE)
        fill(candidate, 0, 0, 2, 4, BLACK)
        candidate.put(6, 2, BLUE)
        diff = compare_pixels(reference, candidate, [DeviceRect(3, 0, 5, 2)],
                              PixelTolerances(neighborhood=0)).diff
        self.assertEqual(diff.pixel(6, 2), DIFF_COLOR)
        self.assertEqual(diff.pixel(7, 3), (255, 255, 255, 255))  # white stays white
        self.assertEqual(diff.pixel(0, 0), (128, 128, 128, 255))  # black is dimmed to mid grey
        tinted = tuple((255 + tint) // 2 for tint in MASK_TINT) + (255,)
        self.assertEqual(diff.pixel(3, 0), tinted)
        self.assertEqual(diff.pixel(4, 1), tinted)
        self.assertEqual(diff.pixel(5, 1), (255, 255, 255, 255))

    def test_diff_image_can_be_left_out(self):
        result = compare_pixels(Image.filled(2, 2, WHITE), Image.filled(2, 2, WHITE), diff=False)
        self.assertIsNone(result.diff)
        self.assertTrue(result.passed)

    def test_accepts_bytes_and_bytearray(self):
        reference = Image(2, 1, bytes(WHITE + BLACK))
        candidate = Image(2, 1, bytearray(WHITE + WHITE))
        result = compare_pixels(reference, candidate, tolerances=PixelTolerances(neighborhood=0))
        self.assertEqual(result.different, 1)

    def test_480_x_240_finishes_well_under_a_second(self):
        reference = Image.filled(480, 240, (250, 248, 255, 255))
        candidate = Image.filled(480, 240, (250, 248, 255, 255))
        # a button of another color and another place: 200 x 80 device pixels each
        fill(reference, 140, 80, 340, 160, (103, 80, 164, 255))
        fill(candidate, 150, 84, 350, 164, (33, 150, 243, 255))
        masks = [DeviceRect(200, 100, 280, 140)]
        best = None
        for _ in range(3):
            started = time.perf_counter()
            result = compare_pixels(reference, candidate, masks)
            elapsed = time.perf_counter() - started
            best = elapsed if best is None else min(best, elapsed)
        print(f"\n480 x 240 comparison, {result.different} different pixels: "
              f"{best * 1000:.1f} ms (best of 3)")
        self.assertFalse(result.passed)
        self.assertGreater(result.different, 10000)
        self.assertLess(best, 0.5)


class CoverageTest(unittest.TestCase):
    def glyph(self, ink=BLACK, background=WHITE, bar=4):
        """A 20 x 10 picture; in the rect 4..16 x 2..8 a vertical bar `bar` pixels wide."""
        image = Image.filled(20, 10, background)
        fill(image, 8, 3, 8 + bar, 7, ink)
        return image

    RECT = DeviceRect(4, 2, 16, 8)

    def test_default_tolerances(self):
        tolerances = CoverageTolerances()
        self.assertEqual((tolerances.channel, tolerances.mean_color, tolerances.ink_ratio),
                         (8, 24, 0.08))

    def test_statistics_of_a_glyph(self):
        stats = coverage(self.glyph(), self.RECT)
        self.assertEqual(stats.pixels, 72)
        self.assertEqual(stats.background, WHITE)
        self.assertEqual(stats.ink_ratio, 16 / 72)
        expected = 255 * (72 - 16) / 72
        for value in stats.mean_color:
            self.assertAlmostEqual(value, expected)
        self.assertEqual(len(stats.mean_color), 3)

    def test_background_is_the_most_frequent_border_color(self):
        image = self.glyph()
        # a surface edge covers the rect's left column and part of the top: still white wins
        fill(image, 4, 2, 5, 8, BLUE)
        fill(image, 4, 2, 9, 3, BLUE)
        stats = coverage(image, self.RECT)
        self.assertEqual(stats.background, WHITE)
        self.assertEqual(stats.ink_ratio, (16 + 6 + 4) / 72)

    def test_near_background_colors_are_no_ink(self):
        image = self.glyph()
        image.put(5, 4, (247, 255, 255, 255))  # delta 8: not ink
        image.put(6, 4, (246, 255, 255, 255))  # delta 9: ink
        self.assertEqual(coverage(image, self.RECT).ink_ratio, 17 / 72)
        self.assertEqual(coverage(image, self.RECT, channel=9).ink_ratio, 16 / 72)

    def test_rect_is_clipped_to_the_image(self):
        stats = coverage(self.glyph(), DeviceRect(-10, -10, 100, 100))
        self.assertEqual(stats.pixels, 200)
        self.assertEqual(stats.ink_ratio, 16 / 200)

    def test_compares_equal_glyphs(self):
        result = compare_coverage("label", self.glyph(), self.glyph(), self.RECT)
        self.assertEqual(result.name, "label")
        self.assertTrue(result.passed)
        self.assertEqual(result.mean_color_delta, 0.0)
        self.assertEqual(result.ink_ratio_delta, 0.0)
        self.assertEqual(result.reference.ink_ratio, 16 / 72)
        self.assertEqual(result.candidate.ink_ratio, 16 / 72)

    def test_glyphs_rasterized_differently_pass(self):
        # one column more and a slightly lighter ink: 20 / 72 against 16 / 72
        candidate = self.glyph(ink=(20, 20, 20, 255), bar=5)
        result = compare_coverage("label", self.glyph(), candidate, self.RECT)
        self.assertAlmostEqual(result.ink_ratio_delta, 4 / 72)
        self.assertTrue(result.passed)

    def test_ink_ratio_outside_the_limit_fails(self):
        candidate = self.glyph(bar=6)  # 24 / 72 against 16 / 72: 0.111
        result = compare_coverage(
            "label", self.glyph(), candidate, self.RECT,
            tolerances=CoverageTolerances(mean_color=255))
        self.assertAlmostEqual(result.ink_ratio_delta, 8 / 72)
        self.assertFalse(result.passed)
        self.assertIn("ink", result.message)
        self.assertTrue(compare_coverage(
            "label", self.glyph(), candidate, self.RECT,
            tolerances=CoverageTolerances(mean_color=255, ink_ratio=0.12)).passed)

    def test_mean_color_outside_the_limit_fails(self):
        # same shape, red instead of black ink: red mean stays, green and blue move by 0
        candidate = self.glyph(ink=(255, 0, 0, 255))
        result = compare_coverage("label", self.glyph(), candidate, self.RECT)
        self.assertAlmostEqual(result.mean_color_delta, 255 * 16 / 72)
        self.assertEqual(result.ink_ratio_delta, 0.0)
        self.assertFalse(result.passed)
        self.assertIn("mean color", result.message)
        self.assertTrue(compare_coverage(
            "label", self.glyph(), candidate, self.RECT,
            tolerances=CoverageTolerances(mean_color=57)).passed)

    def test_mean_color_at_the_limit(self):
        reference = Image.filled(4, 4, (100, 100, 100, 255))
        self.assertTrue(compare_coverage(
            "icon", reference, Image.filled(4, 4, (124, 100, 76, 255)),
            DeviceRect(0, 0, 4, 4)).passed)
        self.assertFalse(compare_coverage(
            "icon", reference, Image.filled(4, 4, (125, 100, 100, 255)),
            DeviceRect(0, 0, 4, 4)).passed)

    def test_candidate_can_have_its_own_rect(self):
        candidate = Image.filled(20, 10, WHITE)
        fill(candidate, 9, 4, 13, 8, BLACK)  # the glyph, one pixel right and down
        same_rect = compare_coverage("label", self.glyph(), candidate, DeviceRect(4, 2, 12, 8))
        self.assertFalse(same_rect.passed)
        own_rect = compare_coverage("label", self.glyph(), candidate, DeviceRect(4, 2, 12, 8),
                                    DeviceRect(5, 3, 13, 9))
        self.assertTrue(own_rect.passed)
        self.assertEqual(own_rect.ink_ratio_delta, 0.0)

    def test_empty_rect_fails_with_a_message(self):
        result = compare_coverage("label", self.glyph(), self.glyph(), DeviceRect(30, 2, 40, 8))
        self.assertFalse(result.passed)
        self.assertIn("outside", result.message)
        self.assertEqual(result.reference.pixels, 0)


if __name__ == "__main__":
    unittest.main()
