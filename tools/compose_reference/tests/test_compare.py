# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the comparison of two tracks: absolute, normalized course, jumps, alignment."""

import dataclasses
import math
import os
import tempfile
import unittest

from m3series.compare import (
    Tolerances, compare_tracks, load_expectations, parse_expectations)
from m3series.measure import measure_series
from m3series.series import Track, load_series

from .synthetic import course, ease, overshoot, smooth, thumb_boxes, write_series

FRAMES = 40


def track(xs, widths=None, source="qt", dpr=3, step_ms=8, size=(40, 20), name="thumb",
          color=(255, 0, 255), scene="switch/on", scheme="expressive"):
    """A track of one part that moves along `xs` (None: absent in that frame)."""
    widths = widths or [8.0] * len(xs)
    present = [x is not None for x in xs]
    return Track(
        scene=scene, motion_scheme=scheme, source=source, step_ms=step_ms,
        frames=len(xs), dpr=dpr, size=size, colors={name: color},
        parts={name: {"x": list(xs),
                      "y": [10.0 if there else None for there in present],
                      "width": [width if there else None
                                for width, there in zip(widths, present)],
                      "height": [8.0 if there else None for there in present]}})


def expectations(data, parts=("thumb",)):
    return parse_expectations(data, parts, "expectations.json")


def reference_course(**arguments):
    return course(ease, FRAMES, 8.0, 20.0, **arguments)


def reference_shorter():
    return track(reference_course(lead_in=3)[:-6])


class SameSeriesTest(unittest.TestCase):
    def test_a_track_against_itself_passes_in_every_mode(self):
        xs = reference_course()
        for mode in ("all", "normalized", "skip"):
            with self.subTest(mode=mode):
                entry = {"mode": mode}
                if mode != "all":
                    entry["reason"] = "the test wants it"
                result = compare_tracks(track(xs, source="compose"), track(xs),
                                        expectations({"thumb.x": entry}))
                self.assertTrue(result.passed)
                self.assertEqual(result.jumps, [])
                x = result.result("thumb", "x")
                self.assertEqual(x.verdict, "skipped" if mode == "skip" else "passed")
                self.assertEqual(x.mode, mode)
                self.assertEqual(result.result("thumb", "y").verdict, "passed")

    def test_the_numbers_of_a_moving_quantity_are_all_there(self):
        xs = reference_course()
        x = compare_tracks(track(xs), track(xs)).result("thumb", "x")
        self.assertEqual((x.absolute.value, x.normalized.value), (0.0, 0.0))
        self.assertAlmostEqual(x.absolute.limit, 0.5 + 1 / 3)
        self.assertAlmostEqual(x.normalized.limit, 0.02 + (1 / 3) / 20)
        self.assertAlmostEqual(x.jump_limit, 0.05 + (1 / 3) / 20)
        self.assertAlmostEqual(x.reference_range, 20.0)
        self.assertAlmostEqual(x.candidate_range, 20.0)

    def test_a_quantity_that_does_not_move_has_no_course(self):
        xs = reference_course()
        y = compare_tracks(track(xs), track(xs)).result("thumb", "y")
        self.assertIsNone(y.normalized)
        self.assertIsNone(y.jump_limit)
        self.assertEqual(y.absolute.value, 0.0)
        self.assertIn("no course", y.message)


class DeviationTest(unittest.TestCase):
    def test_one_displaced_frame_is_a_jump_with_exactly_that_frame_number(self):
        xs = reference_course()
        displaced = list(xs)
        displaced[12] -= 3.0
        result = compare_tracks(track(xs), track(displaced))
        self.assertFalse(result.passed)
        self.assertEqual([(jump.part, jump.quantity, jump.candidate_frame, jump.reference_frame)
                          for jump in result.jumps], [("thumb", "x", 12, 12)])
        jump = result.jumps[0]
        self.assertAlmostEqual(jump.value, 3.0 / 20)
        self.assertAlmostEqual(jump.limit, 0.05 + (1 / 3) / 20)
        self.assertEqual(jump.time_ms, (12 - result.alignment.candidate_zero) * 8)
        self.assertEqual(result.result("thumb", "x").verdict, "deviation")

    def test_a_jump_says_both_steps_and_which_side_makes_the_larger_one(self):
        xs = reference_course()
        displaced = list(xs)
        displaced[12] -= 3.0
        # the candidate steps: the reference goes on smoothly
        jump = compare_tracks(track(xs), track(displaced)).jumps[0]
        self.assertEqual(jump.larger, "candidate")
        self.assertAlmostEqual(jump.reference_step_lp, xs[12] - xs[11])
        self.assertAlmostEqual(jump.candidate_step_lp, xs[12] - 3.0 - xs[11])
        self.assertAlmostEqual(jump.reference_step, (xs[12] - xs[11]) / 20)
        self.assertAlmostEqual(jump.candidate_step, (xs[12] - 3.0 - xs[11]) / 23,
                               delta=0.02)
        self.assertAlmostEqual(abs(jump.candidate_step - jump.reference_step), jump.value)
        # the reference steps, the candidate goes on smoothly: the same finding, the other
        # side's
        jump = compare_tracks(track(displaced), track(xs)).jumps[0]
        self.assertEqual(jump.larger, "reference")
        self.assertAlmostEqual(jump.candidate_step_lp, xs[12] - xs[11])
        self.assertAlmostEqual(jump.reference_step_lp, xs[12] - 3.0 - xs[11])
        self.assertGreater(abs(jump.reference_step), abs(jump.candidate_step))

    def test_the_steps_of_a_jump_are_those_of_its_largest_frame(self):
        xs = reference_course()
        shifted = xs[:15] + [x + 2.0 for x in xs[15:]]
        jump = compare_tracks(track(xs), track(shifted)).jumps[0]
        self.assertAlmostEqual(jump.candidate_step_lp, xs[15] + 2.0 - xs[14])
        self.assertAlmostEqual(jump.reference_step_lp, xs[15] - xs[14])
        self.assertEqual(jump.larger, "candidate")

    def test_a_step_to_another_path_is_one_jump(self):
        xs = reference_course()
        shifted = xs[:15] + [x + 2.0 for x in xs[15:]]
        # the end is 2 further, so the normalized course differs as well; the jump is at 15
        result = compare_tracks(track(xs), track(shifted))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [15])

    def test_a_constant_offset_fails_absolute_and_passes_normalized(self):
        xs = reference_course()
        offset = [x + 2.0 for x in xs]
        result = compare_tracks(track(xs), track(offset))
        x = result.result("thumb", "x")
        self.assertFalse(result.passed)
        self.assertEqual(x.verdict, "deviation")
        self.assertFalse(x.absolute.passed)
        self.assertAlmostEqual(x.absolute.value, 2.0)
        self.assertTrue(x.normalized.passed)
        self.assertEqual(x.jumps, ())
        self.assertIn("absolute", x.worst)

        expected = expectations({"thumb.x": {"mode": "normalized", "reason": "inset differs"}})
        result = compare_tracks(track(xs), track(offset), expected)
        self.assertTrue(result.passed)
        x = result.result("thumb", "x")
        self.assertEqual((x.verdict, x.mode, x.reason), ("passed", "normalized", "inset differs"))
        self.assertIsNone(x.absolute)

    def test_another_course_fails_normalized(self):
        result = compare_tracks(track(course(overshoot, FRAMES, 8.0, 20.0)),
                                track(course(lambda t: t, FRAMES, 8.0, 20.0)),
                                expectations({"thumb.x": {"mode": "normalized", "reason": "r"}}))
        x = result.result("thumb", "x")
        self.assertFalse(result.passed)
        self.assertFalse(x.normalized.passed)
        self.assertGreater(x.normalized.value, 0.2)
        self.assertIn("normalized", x.worst)

    def test_other_end_values_with_the_same_course_pass_in_mode_normalized(self):
        reference = track(course(ease, FRAMES, 8.0, 20.0))
        candidate = track(course(ease, FRAMES, 5.0, 30.0))
        self.assertFalse(compare_tracks(reference, candidate).passed)
        result = compare_tracks(
            reference, candidate,
            expectations({"thumb.x": {"mode": "normalized", "reason": "longer track"}}))
        self.assertTrue(result.passed)
        x = result.result("thumb", "x")
        self.assertAlmostEqual(x.normalized.value, 0.0)
        self.assertAlmostEqual(x.candidate_range, 30.0)

    def test_a_candidate_that_travels_the_other_way_fails_normalized(self):
        result = compare_tracks(
            track(course(ease, FRAMES, 8.0, 20.0)), track(course(ease, FRAMES, 28.0, -20.0)),
            expectations({"thumb.x": {"mode": "normalized", "reason": "r"}}))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertIsNone(x.normalized)
        self.assertRegex(x.worst, "runs the other way")

    def test_a_quantity_that_goes_out_and_back_has_a_course_and_shows_a_displaced_frame(self):
        xs = reference_course()
        widths = [8.0 + 6.0 * math.sin(math.pi * min(1.0, index / 20)) for index in range(FRAMES)]
        self.assertAlmostEqual(widths[0], widths[-1])
        same = compare_tracks(track(xs, widths=widths), track(xs, widths=widths))
        width = same.result("thumb", "width")
        self.assertTrue(same.passed)
        self.assertAlmostEqual(width.reference_range, 6.0)
        self.assertEqual(width.normalized.value, 0.0)
        self.assertAlmostEqual(width.jump_limit, 0.05 + (1 / 3) / 6)

        displaced = list(widths)
        displaced[7] -= 2.0
        result = compare_tracks(track(xs, widths=widths), track(xs, widths=displaced))
        self.assertEqual([(jump.quantity, jump.candidate_frame) for jump in result.jumps],
                         [("width", 7)])
        self.assertAlmostEqual(result.jumps[0].value, 2.0 / 6)
        # other heights of the same swing are the same course
        taller = [8.0 + 2.0 * (value - 8.0) for value in widths]
        result = compare_tracks(
            track(xs, widths=widths), track(xs, widths=taller),
            expectations({"thumb.width": {"mode": "normalized", "reason": "r"}}))
        self.assertTrue(result.passed)

    def test_a_candidate_that_moves_where_the_reference_rests_is_a_deviation(self):
        xs = reference_course()
        widths = course(ease, FRAMES, 8.0, 4.0)
        result = compare_tracks(
            track(xs), track(xs, widths=widths),
            expectations({"thumb.width": {"mode": "normalized", "reason": "r"}}))
        self.assertFalse(result.passed)
        self.assertIn("reference does not", result.result("thumb", "width").message)

    def test_a_skipped_quantity_is_not_compared_and_keeps_its_reason(self):
        xs = reference_course()
        result = compare_tracks(
            track(xs), track([x * 2 for x in xs]),
            expectations({"thumb.x": {"mode": "skip", "reason": "not ported yet"}}))
        self.assertTrue(result.passed)
        x = result.result("thumb", "x")
        self.assertEqual((x.verdict, x.reason), ("skipped", "not ported yet"))

    def test_a_part_absent_on_one_side_is_reported_with_its_frames(self):
        xs = reference_course()
        gone = list(xs)
        gone[20] = gone[21] = None
        result = compare_tracks(track(xs), track(gone))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame, a.reference_frame)
             for a in result.absences], [("thumb", "candidate", 20, 21, 20)])
        # absent on both sides in the same frames is no finding
        self.assertTrue(compare_tracks(track(gone), track(gone)).passed)

    def test_the_tolerances_of_the_expectations_are_used(self):
        xs = reference_course()
        offset = [x + 2.0 for x in xs]
        wide = expectations({"tolerances": {"absolute": 2.5, "reason": "known inset"}})
        result = compare_tracks(track(xs), track(offset), wide)
        self.assertTrue(result.passed)
        self.assertAlmostEqual(result.result("thumb", "x").absolute.limit, 2.5 + 1 / 3)
        self.assertEqual(result.tolerances, Tolerances(absolute=2.5))
        parsed = expectations({"tolerances": {"absolute": 2.5, "reason": " known inset "}})
        self.assertEqual((parsed.overrides, parsed.tolerance_reason),
                         ({"absolute": 2.5}, "known inset"))


class AlignmentTest(unittest.TestCase):
    def test_the_same_motion_after_different_lead_ins_passes(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track(reference_course(lead_in=1))
        result = compare_tracks(reference, candidate)
        self.assertTrue(result.passed, [r.worst for r in result.results])
        alignment = result.alignment
        self.assertEqual((alignment.reference_zero, alignment.candidate_zero),
                         (alignment.candidate_zero + 2, alignment.candidate_zero))
        # the reference's 37 frames from its time zero on, and 2 more of the candidate
        self.assertEqual((alignment.length, alignment.tail), (FRAMES - 1, 2))
        self.assertTrue(alignment.aligned)

    def test_without_alignment_it_fails(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track(reference_course(lead_in=1))
        result = compare_tracks(reference, candidate, align=False)
        self.assertFalse(result.passed)
        alignment = result.alignment
        self.assertEqual((alignment.frames(5), alignment.length, alignment.aligned),
                         ((5, 5), FRAMES, False))

    def test_a_candidate_that_crosses_the_threshold_a_frame_early_is_shifted(self):
        # the same slow start, but 30 instead of 20 px: the first step of the candidate is
        # already more than half a device pixel, the reference's is not
        reference = track(course(smooth, FRAMES, 8.0, 20.0), source="compose")
        candidate = track(course(smooth, FRAMES, 5.0, 30.0))
        expected = expectations({"thumb.x": {"mode": "normalized", "reason": "longer track"}})
        result = compare_tracks(reference, candidate, expected)
        alignment = result.alignment
        self.assertEqual((alignment.reference_zero, alignment.candidate_zero, alignment.shift),
                         (1, 0, 1))
        self.assertEqual(alignment.frames(0), (1, 1))
        self.assertTrue(result.passed, result.result("thumb", "x").worst)
        self.assertAlmostEqual(result.result("thumb", "x").normalized.value, 0.0)

    def test_the_shift_is_zero_when_no_other_is_better(self):
        xs = reference_course(lead_in=3)
        self.assertEqual(compare_tracks(track(xs), track(xs)).alignment.shift, 0)
        self.assertEqual(compare_tracks(track(xs), track(xs), align=False).alignment.shift, 0)
        still = [8.0] * FRAMES
        self.assertEqual(compare_tracks(track(still), track(still)).alignment.shift, 0)

    def test_a_shift_before_the_candidate_s_frame_0_moves_the_reference_instead(self):
        # the candidate's pictures begin one step into the motion, so both sides have their
        # time zero in frame 0, and the candidate has no frame -1 to go back to
        reference = track(course(smooth, FRAMES, 5.0, 30.0), source="compose")
        candidate = track(course(smooth, FRAMES + 1, 8.0, 20.0)[1:])
        result = compare_tracks(
            reference, candidate,
            expectations({"thumb.x": {"mode": "normalized", "reason": "r"}}))
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (0, 0))
        self.assertEqual((result.alignment.shift, result.alignment.frames(0)), (-1, (1, 0)))
        self.assertTrue(result.passed)

    def test_one_displaced_frame_does_not_shift_the_candidate(self):
        # compared one frame apart, the displaced frame alone would be closer to the reference
        xs = reference_course()
        displaced = list(xs)
        displaced[12] -= 3.0
        result = compare_tracks(track(xs), track(displaced))
        self.assertEqual(result.alignment.shift, 0)
        # nor does a frame displaced beyond the end
        for lead_in in (0, 1, 3):
            beyond = course(ease, 30, 8.0, 20.0, lead_in=lead_in)
            beyond[12 + lead_in] += 3.0
            result = compare_tracks(track(course(ease, 30, 8.0, 20.0, lead_in=3)), track(beyond))
            self.assertEqual(result.alignment.shift, 0, lead_in)
            self.assertEqual([jump.candidate_frame for jump in result.jumps], [12 + lead_in])

    def test_other_numbers_of_frames_are_compared_over_what_both_have(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track(reference_course(lead_in=1)[:-6])
        result = compare_tracks(reference, candidate)
        self.assertTrue(result.passed)
        # the candidate has 33 frames from its time zero on, the reference 37
        self.assertEqual(result.alignment.length, FRAMES - 6 - 1)
        self.assertEqual((result.alignment.reference_frames, result.alignment.candidate_frames),
                         (FRAMES, FRAMES - 6))
        unaligned = compare_tracks(reference, reference_shorter(), align=False)
        self.assertEqual(unaligned.alignment.length, FRAMES - 6)

    def test_time_zero_is_the_frame_before_the_first_that_differs_from_frame_0(self):
        xs = [8.0] * 4 + [8.0 + step for step in range(1, 11)]
        result = compare_tracks(track(xs), track(xs[2:] + [18.0, 18.0]))
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (3, 1))
        # less than half a device pixel is not yet a motion
        barely = [8.0, 8.1, 8.16] + [8.0 + step for step in range(1, 12)]
        self.assertEqual(compare_tracks(track(barely), track(barely)).alignment.reference_zero, 2)

    def test_frame_numbers_are_given_for_both_sides(self):
        reference = reference_course(lead_in=3)
        candidate = reference_course(lead_in=1)
        candidate[12] += 3.0
        result = compare_tracks(track(reference), track(candidate))
        self.assertEqual([(jump.candidate_frame, jump.reference_frame) for jump in result.jumps],
                         [(12, 14)])
        self.assertEqual(result.jumps[0].time_ms,
                         (12 - result.alignment.candidate_zero) * 8)

    def test_a_side_that_never_moves_while_the_other_does_is_a_deviation(self):
        moving = reference_course()
        result = compare_tracks(track(moving), track([8.0] * FRAMES))
        self.assertFalse(result.passed)
        self.assertEqual(len(result.problems), 1)
        self.assertRegex(result.problems[0], "candidate never moves.*reference.*frame")
        self.assertIsNone(result.alignment.candidate_zero)
        result = compare_tracks(track([8.0] * FRAMES), track(moving))
        self.assertRegex(result.problems[0], "reference never moves")

    def test_two_sides_that_never_move_are_compared_frame_by_frame(self):
        result = compare_tracks(track([8.0] * FRAMES), track([8.0] * FRAMES))
        self.assertTrue(result.passed)
        self.assertEqual(result.problems, [])
        self.assertEqual(result.alignment.length, FRAMES)

    def test_a_skipped_quantity_does_not_set_time_zero(self):
        xs = reference_course(lead_in=3)
        widths = [8.0] + [9.0] * (FRAMES - 1)  # changes at once, but is skipped
        result = compare_tracks(
            track(xs, widths=widths), track(xs),
            expectations({"thumb.width": {"mode": "skip", "reason": "r"}}))
        self.assertEqual(result.alignment.reference_zero, result.alignment.candidate_zero)


class PresenceTest(unittest.TestCase):
    """"<part>.presence": the candidate may show a part for longer than the reference."""

    GONE = 21  # the reference has the part in the frames before this one

    def reference(self):
        xs = reference_course()
        return track(xs[:self.GONE] + [None] * (FRAMES - self.GONE), source="compose")

    def candidate(self, gone, xs=None, widths=None):
        xs = xs or reference_course()
        return track(xs[:gone] + [None] * (FRAMES - gone), widths=widths)

    def longer(self, until_ms, **entries):
        return expectations({"thumb.presence": {"mode": "longer", "untilMs": until_ms,
                                                "reason": "it fades where the original shrinks"},
                             **entries})

    def test_a_candidate_that_outlasts_the_reference_within_the_bound_passes(self):
        # frames 21 to 24 are the candidate's alone; frame 24 is 192 ms after time zero
        result = compare_tracks(self.reference(), self.candidate(25), self.longer(192))
        self.assertTrue(result.passed, result.absences)
        self.assertEqual(result.absences, [])
        self.assertEqual(
            [(o.part, o.candidate_frame, o.last_candidate_frame, o.reference_frame, o.time_ms,
              o.last_time_ms, o.until_ms, o.frames, o.reason) for o in result.outlasts],
            [("thumb", 21, 24, 20, 168, 192, 192, 4, "it fades where the original shrinks")])
        self.assertEqual(result.result("thumb", "x").verdict, "passed")

    def test_a_candidate_that_outlasts_the_bound_is_a_deviation_with_the_frame(self):
        result = compare_tracks(self.reference(), self.candidate(25), self.longer(176))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame, a.time_ms)
             for a in result.absences], [("thumb", "reference", 23, 24, 184)])
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame, o.frames)
                          for o in result.outlasts], [(21, 22, 2)])
        # a part that hangs for good is found as well
        result = compare_tracks(self.reference(), self.candidate(FRAMES), self.longer(192))
        self.assertEqual([(a.candidate_frame, a.last_candidate_frame) for a in result.absences],
                         [(25, FRAMES - 1)])

    def test_without_the_entry_an_absence_on_the_reference_stays_a_deviation(self):
        result = compare_tracks(self.reference(), self.candidate(25))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("thumb", "reference", 21, 24)])
        self.assertEqual(result.outlasts, [])

    def test_a_reference_that_outlasts_the_candidate_stays_a_deviation(self):
        result = compare_tracks(self.reference(), self.candidate(18), self.longer(1000))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("thumb", "candidate", 18, 20)])
        self.assertEqual(result.outlasts, [])

    def test_a_part_the_reference_has_not_had_yet_is_not_one_that_lasts_longer(self):
        xs = reference_course()
        late = track([None, None] + xs[2:], source="compose")
        result = compare_tracks(late, track(xs), self.longer(1000), align=False)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 0, 1)])
        self.assertEqual(result.outlasts, [])

    def test_a_part_that_goes_with_the_reference_and_comes_back_is_an_absence(self):
        # gone in frame 21 as on the reference, back in the frames 23 and 24
        xs = reference_course()
        back = track(xs[:21] + [None, None] + xs[23:25] + [None] * (FRAMES - 25))
        result = compare_tracks(self.reference(), back, self.longer(1000))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 23, 24)])
        self.assertEqual(result.outlasts, [])
        # and one that outlasts, goes and comes back is excused for its first stay only
        twice = track(xs[:23] + [None] + xs[24:26] + [None] * (FRAMES - 26))
        result = compare_tracks(self.reference(), twice, self.longer(1000))
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame) for o in result.outlasts],
                         [(21, 22)])
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 24, 25)])

    def test_a_gap_of_the_reference_in_the_middle_of_its_motion_is_an_absence(self):
        xs = reference_course()
        holed = track(xs[:8] + [None, None] + xs[10:], source="compose")
        result = compare_tracks(holed, track(xs), self.longer(1000))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 8, 9)])
        self.assertEqual(result.outlasts, [])

    def test_the_frames_the_candidate_has_alone_are_compared_with_the_last_values(self):
        xs = reference_course()
        # at rest where the reference left the part: nothing to find
        resting = xs[:21] + [xs[20]] * 4
        result = compare_tracks(self.reference(), self.candidate(25, resting), self.longer(192))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        # elsewhere and of another size in the frames 22 and 23: the values themselves
        jumped = xs[:22] + [30.0, 30.0] + xs[24:25]
        widths = [8.0] * 22 + [200.0, 200.0] + [8.0] * (FRAMES - 24)
        result = compare_tracks(self.reference(), self.candidate(25, jumped, widths),
                                self.longer(192))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertFalse(x.absolute.passed)
        self.assertEqual((x.absolute.candidate_frame, x.absolute.reference_frame), (22, 20))
        self.assertAlmostEqual(x.absolute.value, abs(30.0 - xs[20]))
        # into the frames 22 and 23, a halt there and out of them again: each step is far
        # from the one before it, so the three frames are one jump
        self.assertEqual([(jump.candidate_frame, jump.last_candidate_frame,
                           jump.reference_frame) for jump in x.jumps], [(22, 24, 20)])
        width = result.result("thumb", "width")
        self.assertAlmostEqual(width.absolute.value, 192.0)
        self.assertEqual(width.absolute.candidate_frame, 22)
        # the frames both sides have are compared as before
        self.assertEqual(result.result("thumb", "y").verdict, "passed")

    def test_in_mode_normalized_the_steps_are_compared_there_and_not_the_values(self):
        xs = reference_course()
        normalized = {"thumb.x": {"mode": "normalized", "reason": "another end"}}
        # the candidate goes on a little, smoothly, where the reference is held, by less
        # than a device pixel in all, as it had all but come to rest: no finding
        on = xs[:21] + [xs[20] + 0.05 * step for step in range(1, 5)]
        result = compare_tracks(self.reference(), self.candidate(25, on),
                                self.longer(192, **normalized))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertIsNone(result.result("thumb", "x").absolute)
        # a jump in one of these frames is found, with the frame
        jumped = list(on)
        jumped[23] += 5.0
        result = compare_tracks(self.reference(), self.candidate(25, jumped),
                                self.longer(192, **normalized))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertEqual([(jump.candidate_frame, jump.reference_frame) for jump in x.jumps],
                         [(23, 20)])
        self.assertTrue(x.normalized.passed)
        # a skipped quantity is not looked at there either (frame by frame: nothing else
        # moves here that could set time zero)
        skipped = {"thumb.x": {"mode": "skip", "reason": "r"}}
        result = compare_tracks(self.reference(), self.candidate(25, jumped),
                                self.longer(192, **skipped), align=False)
        self.assertTrue(result.passed, result.absences)

    def ramp(self, gone, source="qt"):
        # 2 a frame, a tenth of the range both sides share: more than the jump limit
        xs = [8.0 + 2 * index for index in range(FRAMES)]
        return xs[:gone] + [None] * (FRAMES - gone)

    def test_a_part_that_goes_on_evenly_in_the_frames_it_has_alone_has_no_jump(self):
        # the reference loses the part on its way; the candidate's goes on as it went
        normalized = {"thumb.x": {"mode": "normalized", "reason": "another end"}}
        reference = track(self.ramp(11), source="compose")
        result = compare_tracks(reference, track(self.ramp(15)),
                                self.longer(1000, **normalized), align=False)
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertEqual(result.jumps, [])
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame) for o in result.outlasts],
                         [(11, 14)])

    def test_a_leap_in_a_frame_the_candidate_has_alone_is_a_jump_with_its_own_steps(self):
        normalized = {"thumb.x": {"mode": "normalized", "reason": "another end"}}
        leaping = self.ramp(15)
        leaping[13] += 6.0
        result = compare_tracks(track(self.ramp(11), source="compose"), track(leaping),
                                self.longer(1000, **normalized), align=False)
        self.assertFalse(result.passed)
        jump = result.jumps[0]
        self.assertEqual((jump.candidate_frame, jump.last_candidate_frame,
                          jump.reference_frame), (13, 14, 10))
        # the step into frame 13 is 8, where the one before it was 2, and the one out of it
        # -4 after that 8: the larger difference, 12 of the range of 20
        self.assertAlmostEqual(jump.value, 12.0 / 20)
        self.assertAlmostEqual(jump.candidate_step_lp, -4.0)
        self.assertEqual((jump.reference_step_lp, jump.larger), (0.0, "candidate"))

    def test_the_first_frame_alone_is_judged_against_the_last_step_both_sides_have(self):
        normalized = {"thumb.x": {"mode": "normalized", "reason": "another end"}}
        halting = self.ramp(11)[:11] + [28.0] * 4 + [None] * (FRAMES - 15)
        result = compare_tracks(track(self.ramp(11), source="compose"), track(halting),
                                self.longer(1000, **normalized), align=False)
        # it stops where the reference left it: a step of none after steps of 2
        self.assertEqual([(jump.candidate_frame, jump.last_candidate_frame)
                          for jump in result.jumps], [(11, 11)])

    def test_the_entry_is_checked(self):
        good = {"mode": "longer", "untilMs": 248, "reason": "r"}
        parsed = expectations({"thumb.presence": good})
        self.assertEqual((parsed.presence["thumb"].until_ms, parsed.presence["thumb"].reason),
                         (248, "r"))
        self.assertEqual(expectations({"thumb.x": {"mode": "skip", "reason": "r"}}).presence, {})
        cases = (
            ({"knob.presence": good}, "no part 'knob'"),
            ({"thumb.presence": {"untilMs": 248, "reason": "r"}}, "mode"),
            ({"thumb.presence": dict(good, mode="later")}, "mode"),
            ({"thumb.presence": dict(good, mode="skip")}, "mode"),
            ({"thumb.presence": {"mode": "longer", "reason": "r"}}, "untilMs"),
            ({"thumb.presence": dict(good, untilMs=-1)}, "untilMs"),
            ({"thumb.presence": dict(good, untilMs="248")}, "untilMs"),
            ({"thumb.presence": dict(good, untilMs=True)}, "untilMs"),
            ({"thumb.presence": {"mode": "longer", "untilMs": 248}}, "reason"),
            ({"thumb.presence": dict(good, reason="  ")}, "reason"),
            ({"thumb.presence": dict(good, frames=3)}, "unknown key 'frames'"),
            ({"thumb.presence": "longer"}, "expected an object"),
        )
        for data, message in cases:
            with self.subTest(message=message, data=data):
                with self.assertRaisesRegex(ValueError, rf"expectations\.json: .*{message}"):
                    expectations(data)


class EarlierTest(unittest.TestCase):
    """"<part>.presence" with mode "earlier": the candidate may show a part before the
    reference does, at the start."""

    LATE = 3  # frames of its motion in which the reference does not show the part yet

    def reference(self, late=None, lead_in=3):
        late = self.LATE if late is None else late
        xs = reference_course()
        return track([None] * (lead_in + 1 + late) + xs[1 + late:FRAMES - lead_in],
                     source="compose")

    def candidate(self):
        return track([None] + reference_course()[1:])

    def earlier(self, until_ms, **entries):
        return expectations({"thumb.presence": {"mode": "earlier", "untilMs": until_ms,
                                                "reason": "the original draws it later"},
                             **entries})

    def test_a_candidate_that_shows_the_part_earlier_within_the_bound_passes(self):
        # the reference's motion begins 3 frames before its part is seen: the frames 1 to 3
        # are the candidate's alone, the last of them 24 ms after time zero
        result = compare_tracks(self.reference(), self.candidate(), self.earlier(24))
        self.assertTrue(result.passed, (result.absences, [r.worst for r in result.results]))
        self.assertEqual(result.absences, [])
        self.assertEqual(
            [(o.part, o.mode, o.candidate_frame, o.last_candidate_frame, o.reference_frame,
              o.time_ms, o.last_time_ms, o.until_ms, o.frames) for o in result.outlasts],
            [("thumb", "earlier", 1, 3, 7, 8, 24, 24, 3)])
        # time zero of the reference is where its motion begins, not where its part appears
        self.assertEqual((result.alignment.reference_start, result.alignment.candidate_start),
                         (3, 0))
        self.assertEqual(result.result("thumb", "x").verdict, "passed")

    def test_beyond_the_bound_it_is_a_deviation_with_the_frame(self):
        result = compare_tracks(self.reference(), self.candidate(), self.earlier(16))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame, a.time_ms)
             for a in result.absences], [("thumb", "reference", 3, 3, 24)])
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame, o.frames)
                          for o in result.outlasts], [(1, 2, 2)])

    def test_without_the_entry_nothing_changes(self):
        result = compare_tracks(self.reference(), self.candidate())
        # the two sides are set on the frames their parts appear in, as ever
        self.assertEqual((result.alignment.reference_start, result.alignment.candidate_start),
                         (6, 0))
        self.assertEqual(result.outlasts, [])
        self.assertFalse(result.passed)

    def test_two_sides_that_show_the_part_together_need_nothing_of_the_entry(self):
        result = compare_tracks(self.reference(late=0), self.candidate(), self.earlier(24))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertEqual(result.outlasts, [])
        self.assertEqual((result.alignment.reference_start, result.alignment.candidate_start),
                         (3, 0))

    def test_the_wrong_direction_is_still_a_deviation(self):
        # the candidate is the one that shows its part late
        xs = reference_course()
        late = track([None] * 4 + xs[4:])
        result = compare_tracks(track([None] + xs[1:], source="compose"), late,
                                self.earlier(1000), align=False)
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("candidate", 1, 3)])
        self.assertEqual(result.outlasts, [])

    def test_a_part_the_reference_never_shows_is_a_deviation(self):
        never = track([None] * FRAMES, source="compose")
        result = compare_tracks(never, self.candidate(), self.earlier(24))
        self.assertFalse(result.passed)
        self.assertEqual([(a.missing_on, a.candidate_frame, a.last_candidate_frame)
                          for a in result.absences if a.missing_on == "reference"][-1][2],
                         FRAMES - 1)

    def test_a_part_that_was_there_before_is_not_one_that_comes_earlier(self):
        # the reference has the part, loses it and has it again: a gap, not a late start
        xs = reference_course()
        holed = track(xs[:8] + [None, None] + xs[10:], source="compose")
        result = compare_tracks(holed, track(xs), self.earlier(1000))
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 8, 9)])
        self.assertEqual(result.outlasts, [])


class ShorterTest(unittest.TestCase):
    """"<part>.presence" with mode "shorter": the candidate may be without a part before
    the reference is, at the end."""

    GONE = 21  # the reference has the part in the frames before this one

    def reference(self, gone=None):
        xs = reference_course()
        gone = self.GONE if gone is None else gone
        return track(xs[:gone] + [None] * (FRAMES - gone), source="compose")

    def candidate(self, gone):
        xs = reference_course()
        return track(xs[:gone] + [None] * (FRAMES - gone))

    def shorter(self, until_ms):
        return expectations({"thumb.presence": {"mode": "shorter", "untilMs": until_ms,
                                                "reason": "it is gone when nothing is seen"}})

    def test_a_candidate_that_is_gone_earlier_within_the_bound_passes(self):
        # the frames 17 to 20 are the reference's alone; frame 20 is 160 ms after time zero
        result = compare_tracks(self.reference(), self.candidate(17), self.shorter(160))
        self.assertTrue(result.passed, result.absences)
        self.assertEqual(
            [(o.part, o.mode, o.candidate_frame, o.last_candidate_frame, o.reference_frame,
              o.time_ms, o.last_time_ms, o.frames) for o in result.outlasts],
            [("thumb", "shorter", 17, 20, 17, 136, 160, 4)])

    def test_a_reference_that_has_the_part_beyond_the_bound_is_a_deviation_with_the_frame(self):
        result = compare_tracks(self.reference(), self.candidate(17), self.shorter(144))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame, a.time_ms)
             for a in result.absences], [("thumb", "candidate", 19, 20, 152)])
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame) for o in result.outlasts],
                         [(17, 18)])
        # a part that the reference never loses is found as well
        result = compare_tracks(self.reference(FRAMES), self.candidate(17), self.shorter(160))
        self.assertEqual([(a.candidate_frame, a.last_candidate_frame) for a in result.absences],
                         [(21, FRAMES - 1)])

    def test_a_candidate_that_is_gone_before_fromMs_is_an_absence(self):
        # Without a lower bound nothing says how early the candidate may lose the part: one
        # that drops it at frame 5 would pass as long as the reference is gone in time.
        def entry(from_ms):
            return expectations({"thumb.presence": {
                "mode": "shorter", "fromMs": from_ms, "untilMs": 160,
                "reason": "it is gone when nothing is seen"}})

        # the candidate's first frame without the part, 17, is 136 ms after time zero
        self.assertTrue(compare_tracks(self.reference(), self.candidate(17), entry(136)).passed)
        early = compare_tracks(self.reference(), self.candidate(17), entry(144))
        self.assertFalse(early.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in early.absences],
            [("candidate", 17, 20)])
        self.assertEqual(early.outlasts, [])

    def test_fromMs_is_for_the_mode_shorter_and_not_after_untilMs(self):
        for value in ({"mode": "longer", "fromMs": 8, "untilMs": 160, "reason": "r"},
                      {"mode": "shorter", "fromMs": 200, "untilMs": 160, "reason": "r"},
                      {"mode": "shorter", "fromMs": -8, "untilMs": 160, "reason": "r"},
                      {"mode": "shorter", "fromMs": True, "untilMs": 160, "reason": "r"}):
            with self.assertRaises(ValueError, msg=value):
                expectations({"thumb.presence": value})

    def test_without_the_entry_the_absence_stays_a_deviation(self):
        result = compare_tracks(self.reference(), self.candidate(17))
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("candidate", 17, 20)])
        self.assertEqual(result.outlasts, [])

    def test_the_wrong_direction_is_still_a_deviation(self):
        result = compare_tracks(self.reference(), self.candidate(25), self.shorter(1000))
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("reference", 21, 24)])
        self.assertEqual(result.outlasts, [])

    def test_a_candidate_that_goes_and_comes_back_is_an_absence(self):
        xs = reference_course()
        back = track(xs[:17] + [None, None] + xs[19:21] + [None] * (FRAMES - 21))
        result = compare_tracks(self.reference(), back, self.shorter(1000))
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame) for a in result.absences],
            [("candidate", 17, 18)])
        self.assertEqual(result.outlasts, [])


class TimeFrameTest(unittest.TestCase):
    """A skipped quantity with "timeFrame": when it begins to change and from when on it
    rests is still compared."""

    ENTRY = {"mode": "skip", "timeFrame": True, "reason": "another drawing"}

    def widths(self, curve=ease, lead_in=0, start=8.0, travel=12.0, pace=1.0):
        return [start + travel * curve(min(1.0, max(0, index - lead_in) * pace / 20))
                for index in range(FRAMES)]

    def compare(self, reference_widths, candidate_widths, lead_ins=(3, 0), entry=None):
        reference = track(reference_course(lead_in=lead_ins[0]), widths=reference_widths,
                          source="compose")
        candidate = track(reference_course(lead_in=lead_ins[1]), widths=candidate_widths)
        return compare_tracks(reference, candidate,
                              expectations({"thumb.width": entry or self.ENTRY}))

    def test_another_course_in_the_same_time_passes(self):
        # the reference's width swings past its end, the candidate's goes another way to
        # another end, both from the first frame of the motion to about its 20th
        result = self.compare(self.widths(overshoot, lead_in=3), self.widths(ease, travel=8.0))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        width = result.result("thumb", "width")
        self.assertEqual((width.mode, width.verdict), ("skip", "passed"))
        self.assertIsNone(width.absolute)
        frame = width.time_frame
        self.assertEqual((frame.reference_first, frame.candidate_first), (4, 1))
        self.assertEqual(frame.first_later, 0)
        self.assertLessEqual(abs(frame.rest_later), 2)
        self.assertEqual(frame.limit, 2)
        self.assertIn("begins", width.worst)

    def test_a_candidate_that_begins_later_than_the_limit_is_a_deviation(self):
        result = self.compare(self.widths(lead_in=3), self.widths(lead_in=5))
        self.assertFalse(result.passed)
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        frame = width.time_frame
        self.assertEqual((frame.reference_first, frame.candidate_first, frame.first_later),
                         (4, 6, 5))
        self.assertRegex(width.worst, "begins 5 frames later")

    def test_a_candidate_that_begins_earlier_than_the_limit_is_one_too(self):
        result = self.compare(self.widths(lead_in=8), self.widths(lead_in=0))
        self.assertEqual(result.result("thumb", "width").time_frame.first_later, -5)
        self.assertEqual(result.result("thumb", "width").verdict, "deviation")

    def test_a_candidate_that_rests_later_than_the_limit_is_a_deviation(self):
        # at half the pace the candidate's width needs 20 frames more
        result = self.compare(self.widths(lead_in=3), self.widths(pace=0.5))
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        self.assertEqual(width.time_frame.first_later, 0)
        self.assertGreater(width.time_frame.rest_later, 2)
        self.assertRegex(width.worst, "rests .* frames later")

    def test_within_the_limit_passes_and_the_limit_is_the_lead_in_tolerance(self):
        result = self.compare(self.widths(lead_in=3), self.widths(lead_in=2))
        self.assertEqual(result.result("thumb", "width").verdict, "passed")
        self.assertEqual(result.result("thumb", "width").time_frame.first_later, 2)
        tight = dict({"thumb.width": self.ENTRY},
                     tolerances={"leadIn": 1, "reason": "the test wants it"})
        reference = track(reference_course(lead_in=3), widths=self.widths(lead_in=3),
                          source="compose")
        candidate = track(reference_course(), widths=self.widths(lead_in=2))
        result = compare_tracks(reference, candidate, expectations(tight))
        self.assertEqual(result.result("thumb", "width").verdict, "deviation")

    def test_a_quantity_that_changes_on_one_side_only_is_a_deviation(self):
        result = self.compare(self.widths(lead_in=3), [8.0] * FRAMES)
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        self.assertRegex(width.worst, "candidate never changes")
        result = self.compare([8.0] * FRAMES, self.widths())
        self.assertRegex(result.result("thumb", "width").worst, "reference never changes")
        # and one that changes on neither has nothing to compare
        result = self.compare([8.0] * FRAMES, [9.0] * FRAMES)
        self.assertEqual(result.result("thumb", "width").verdict, "passed")

    def test_without_the_word_a_skipped_quantity_is_not_looked_at(self):
        result = self.compare(self.widths(lead_in=3), self.widths(lead_in=5),
                              entry={"mode": "skip", "reason": "r"})
        self.assertTrue(result.passed)
        self.assertEqual(result.result("thumb", "width").verdict, "skipped")
        self.assertIsNone(result.result("thumb", "width").time_frame)

    def test_it_sets_time_zero_as_a_compared_quantity_does(self):
        # the width changes long before the place does: the sides are set on the width,
        # whose time is looked at, where a quantity that is only skipped sets nothing
        result = self.compare(self.widths(lead_in=0), self.widths(lead_in=0), lead_ins=(6, 6))
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (0, 0))
        result = self.compare(self.widths(lead_in=0), self.widths(lead_in=0), lead_ins=(6, 6),
                              entry={"mode": "skip", "reason": "r"})
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (6, 6))

    def test_a_part_of_which_nothing_else_is_compared_is_set_on_these_quantities(self):
        # every quantity of the part is skipped and asked for its time: the lead-ins of
        # the two sides are found all the same, and the times count from them
        every = {f"thumb.{quantity}": self.ENTRY for quantity in ("x", "y", "width", "height")}
        reference = track(reference_course(lead_in=3), widths=self.widths(lead_in=3),
                          source="compose")
        candidate = track(reference_course(), widths=self.widths(travel=8.0))
        result = compare_tracks(reference, candidate, expectations(every))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (3, 0))
        self.assertEqual(result.result("thumb", "width").time_frame.first_later, 0)
        # and a candidate that starts later after its trigger than the limit is found
        late = track(reference_course(lead_in=6), widths=self.widths(lead_in=6))
        result = compare_tracks(reference, late, expectations(every))
        self.assertRegex(result.problems[0], "starts 3 frames .* later")

    def test_the_entry_is_checked(self):
        cases = (
            ({"thumb.width": {"mode": "all", "timeFrame": True}}, "timeFrame"),
            ({"thumb.width": {"mode": "normalized", "timeFrame": True, "reason": "r"}},
             "timeFrame"),
            ({"thumb.width": dict(self.ENTRY, timeFrame="yes")}, "timeFrame"),
        )
        for data, message in cases:
            with self.subTest(data=data):
                with self.assertRaisesRegex(ValueError, rf"expectations\.json: .*{message}"):
                    expectations(data)
        self.assertFalse(expectations(
            {"thumb.width": dict(self.ENTRY, timeFrame=False)}).entry("thumb", "width").time_frame)


class ClampedTest(unittest.TestCase):
    """Mode "normalized-clamped": the reference's progress is kept between 0 and 1."""

    ENTRY = {"thumb.x": {"mode": "normalized-clamped", "reason": "no overshoot on purpose"}}

    def swinging(self):
        return course(overshoot, FRAMES, 8.0, 20.0)

    def kept(self, xs):
        low, high = min(xs[0], xs[-1]), max(xs[0], xs[-1])
        return [min(high, max(low, x)) for x in xs]

    def test_a_candidate_that_stops_at_the_end_passes_where_the_reference_overshoots(self):
        reference, candidate = self.swinging(), self.kept(self.swinging())
        self.assertGreater(max(reference), reference[-1] + 1)
        result = compare_tracks(track(reference, source="compose"), track(candidate),
                                expectations(self.ENTRY))
        self.assertTrue(result.passed, [r.worst for r in result.results])
        x = result.result("thumb", "x")
        self.assertEqual((x.mode, x.verdict), ("normalized-clamped", "passed"))
        self.assertIsNone(x.absolute)
        self.assertAlmostEqual(x.normalized.value, 0.0)
        # in mode normalized the same pair fails: the reference goes beyond its end, by a
        # share of its way that the candidate does not go
        plain = {"thumb.x": {"mode": "normalized", "reason": "r"}}
        self.assertFalse(compare_tracks(track(reference, source="compose"), track(candidate),
                                        expectations(plain)).passed)

    def test_other_end_values_with_the_same_kept_course_pass(self):
        reference = self.swinging()
        candidate = [100.0 + 3 * (x - 8.0) for x in self.kept(reference)]
        result = compare_tracks(track(reference, source="compose"), track(candidate),
                                expectations(self.ENTRY))
        self.assertTrue(result.passed, [r.worst for r in result.results])

    def test_a_candidate_that_overshoots_is_a_deviation(self):
        reference = self.swinging()
        result = compare_tracks(track(reference, source="compose"), track(list(reference)),
                                expectations(self.ENTRY))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertFalse(x.normalized.passed)
        self.assertGreater(x.normalized.value, 0.05)

    def test_another_course_below_the_end_still_fails(self):
        reference = self.swinging()
        slow = self.kept(course(smooth, FRAMES, 8.0, 20.0))
        result = compare_tracks(track(reference, source="compose"), track(slow),
                                expectations(self.ENTRY))
        self.assertFalse(result.result("thumb", "x").normalized.passed)

    def test_a_displaced_frame_is_a_jump(self):
        reference = self.swinging()
        candidate = self.kept(reference)
        candidate[5] += 4.0
        result = compare_tracks(track(reference, source="compose"), track(candidate),
                                expectations(self.ENTRY))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [5])

    def test_a_way_back_to_the_start_has_no_course_in_this_mode(self):
        out_and_back = [8.0 + 20 * math.sin(math.pi * min(1.0, index / 20))
                        for index in range(FRAMES)]
        result = compare_tracks(track(out_and_back, source="compose"), track(out_and_back),
                                expectations(self.ENTRY))
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertRegex(x.worst, "ends where it begins")

    def test_the_mode_needs_a_reason(self):
        with self.assertRaisesRegex(ValueError, "needs a non-empty reason"):
            expectations({"thumb.x": {"mode": "normalized-clamped"}})


def two_parts(first, second):
    """One track of the parts of two tracks that are alike in everything else."""
    return dataclasses.replace(first, parts={**first.parts, **second.parts},
                               colors={**first.colors, **second.colors})


class PartAlignmentTest(unittest.TestCase):
    """A part whose motion begins clearly later than the scene's on the reference has a
    time zero of its own on both sides."""

    def scene(self, label_lead_in, lead_in=0, label=None, source="qt"):
        # the check is gone with the scene's first motion; the label moves from then on,
        # or `label_lead_in` frames later
        check = track([20.0] * (lead_in + 1) + [None] * (FRAMES - lead_in - 1), name="check",
                      source=source)
        label = label or reference_course(lead_in=lead_in + label_lead_in)
        return two_parts(check, track(label, name="label", source=source, color=(0, 255, 255)))

    def compare(self, reference, candidate, data=None):
        return compare_tracks(reference, candidate,
                              parse_expectations(data, ("check", "label"), "expectations.json"))

    def test_a_part_that_starts_later_on_the_reference_alone_is_set_on_its_own_motion(self):
        result = self.compare(self.scene(3, lead_in=2, source="compose"), self.scene(0))
        self.assertTrue(result.passed, [r.worst for r in result.results] + result.problems)
        self.assertEqual((result.alignment.reference_start, result.alignment.candidate_start),
                         (2, 0))
        label = result.alignment.parts["label"]
        self.assertTrue(label.own)
        self.assertEqual((label.reference_zero, label.candidate_zero), (5, 0))
        self.assertEqual((label.reference_start, label.candidate_start), (5, 0))
        check = result.alignment.parts["check"]
        self.assertFalse(check.own)
        self.assertEqual((check.reference_start, check.candidate_start), (2, 0))
        x = result.result("label", "x")
        self.assertEqual((x.absolute.reference_frame - x.absolute.candidate_frame), 5)

    def test_a_start_that_is_later_by_less_than_the_lead_in_limit_keeps_the_scene_s(self):
        result = self.compare(self.scene(1, lead_in=2, source="compose"), self.scene(0))
        label = result.alignment.parts["label"]
        self.assertFalse(label.own)
        self.assertEqual((label.reference_start, label.candidate_start),
                         (result.alignment.reference_start, result.alignment.candidate_start))
        self.assertFalse(result.passed)  # the two parts are a frame apart, which shows
        # and the limit is the tolerance leadIn
        loose = {"tolerances": {"leadIn": 4, "reason": "the test wants it"}}
        result = self.compare(self.scene(3, lead_in=2, source="compose"), self.scene(0), loose)
        self.assertFalse(result.alignment.parts["label"].own)

    def test_a_part_of_the_candidate_that_starts_later_than_the_limit_is_a_deviation(self):
        # after their triggers the reference's label starts in frame 6, the candidate's in 9
        result = self.compare(self.scene(3, lead_in=2, source="compose"), self.scene(8))
        self.assertFalse(result.passed)
        self.assertEqual(len(result.problems), 2)
        self.assertRegex(result.problems[0],
                         "the candidate's part label starts 3 frames .* later")
        # and after the scene's first motion: 8 frames where the reference's starts 3
        self.assertRegex(result.problems[1], "label starts 8 frames after the scene's first "
                         r"motion, the reference's 3 frames: 5 frames later \(limit 2")
        # within the limit it is none
        result = self.compare(self.scene(3, lead_in=2, source="compose"), self.scene(5))
        self.assertEqual(result.problems, [])

    def test_a_displaced_frame_of_such_a_part_is_a_jump_with_its_frames(self):
        label = reference_course(lead_in=0)
        label[12] += 3.0
        result = self.compare(self.scene(3, lead_in=2, source="compose"),
                              self.scene(0, label=label))
        self.assertEqual([(jump.part, jump.candidate_frame, jump.reference_frame)
                          for jump in result.jumps], [("label", 12, 17)])
        self.assertEqual(result.jumps[0].time_ms, 12 * 8)

    def test_a_part_that_never_moves_has_the_scene_s_time_zero(self):
        resting = track([8.0] * FRAMES, name="rail", color=(0, 255, 255))
        moving = reference_course(lead_in=3)
        result = compare_tracks(two_parts(track(moving, source="compose"), resting),
                                two_parts(track(reference_course()), resting))
        self.assertTrue(result.passed)
        self.assertFalse(result.alignment.parts["rail"].own)
        self.assertEqual(result.result("rail", "x").absolute.reference_frame, 3)

    def test_one_part_alone_is_the_scene(self):
        result = compare_tracks(track(reference_course(lead_in=3)), track(reference_course()))
        self.assertEqual(list(result.alignment.parts), ["thumb"])
        self.assertFalse(result.alignment.parts["thumb"].own)

    def test_without_alignment_no_part_has_a_time_zero(self):
        result = compare_tracks(self.scene(3, lead_in=2, source="compose"), self.scene(0),
                                align=False)
        self.assertFalse(result.alignment.parts["label"].own)


def still(a_track, value=True):
    """The track as that of a scene that is expected to stand still."""
    return dataclasses.replace(a_track, extra={"still": value})


GESTURE = {"points": [[0, 20, 10], [16, 20, 6], [32, 20, 2]]}


def dragged(a_track, gesture=None):
    """The track as that of a scene with a gesture."""
    return dataclasses.replace(a_track, extra={"gesture": gesture or GESTURE})


class StillTest(unittest.TestCase):
    """A reference that says "still": true: its scene is expected to stand still."""

    MESSAGE = ("the scene is expected to stand still (\"still\" in the reference's header), "
               "the candidate moves from frame 5 on")

    def test_two_sides_that_rest_pass(self):
        result = compare_tracks(still(track([8.0] * FRAMES, source="compose")),
                                still(track([8.0] * FRAMES)))
        self.assertTrue(result.passed)
        self.assertTrue(result.still)
        self.assertEqual(result.problems, [])
        self.assertEqual((result.alignment.reference_zero, result.alignment.candidate_zero),
                         (None, None))
        self.assertEqual(result.result("thumb", "x").verdict, "passed")

    def test_a_candidate_that_moves_is_a_deviation_with_the_frame_it_first_moves_in(self):
        moving = [8.0] * 5 + [8.0 + step for step in range(1, FRAMES - 4)]
        result = compare_tracks(still(track([8.0] * FRAMES, source="compose")),
                                still(track(moving)))
        self.assertFalse(result.passed)
        self.assertEqual(result.problems, [self.MESSAGE])
        self.assertEqual(result.alignment.candidate_zero, 4)
        # and the numbers say by how much
        self.assertFalse(result.result("thumb", "x").absolute.passed)

    def test_it_is_one_without_alignment_too_also_below_the_limit_of_the_values(self):
        # 0.4 lp from frame 5 on: inside the absolute limit of 0.5 + 1 / 3, but a motion
        twitching = [8.0] * 5 + [8.4] * (FRAMES - 5)
        for align in (True, False):
            with self.subTest(align=align):
                result = compare_tracks(still(track([8.0] * FRAMES, source="compose")),
                                        still(track(twitching)), align=align)
                self.assertTrue(result.result("thumb", "x").absolute.passed)
                self.assertFalse(result.passed)
                self.assertEqual(result.problems, [self.MESSAGE])

    def test_a_candidate_that_rests_elsewhere_is_a_deviation_of_its_quantity(self):
        result = compare_tracks(still(track([8.0] * FRAMES, source="compose")),
                                still(track([10.0] * FRAMES)))
        self.assertFalse(result.passed)
        self.assertEqual(result.problems, [])
        self.assertAlmostEqual(result.result("thumb", "x").absolute.value, 2.0)

    def test_a_reference_that_moves_all_the_same_is_compared_as_every_other(self):
        xs = reference_course(lead_in=3)
        result = compare_tracks(still(track(xs, source="compose")), still(track(xs)))
        self.assertTrue(result.passed)
        self.assertEqual(result.alignment.reference_zero, result.alignment.candidate_zero)
        result = compare_tracks(still(track(xs, source="compose")),
                                still(track([8.0] * FRAMES)))
        self.assertRegex(result.problems[0], "candidate never moves")

    def test_without_the_word_nothing_changes(self):
        moving = reference_course()
        for value in (None, False):
            reference, candidate = track([8.0] * FRAMES), track(moving)
            if value is not None:
                reference, candidate = still(reference, value), still(candidate, value)
            result = compare_tracks(reference, candidate)
            self.assertFalse(result.still)
            self.assertRegex(result.problems[0], "reference never moves, the candidate moves")


class PlayedAlikeTest(unittest.TestCase):
    """Both sides say how their scene was played: the gesture, and that it stands still."""

    def test_two_sides_that_do_not_say_the_same_do_not_fit(self):
        xs = [8.0] * FRAMES
        other = {"points": [[0, 20, 10], [16, 20, 7], [32, 20, 2]]}
        cases = (
            (still(track(xs)), track(xs), "still: reference true, candidate false"),
            (track(xs), still(track(xs)), "still: reference false, candidate true"),
            (dragged(track(xs)), track(xs), "gesture: the reference has one, the candidate "
                                            "has none"),
            (track(xs), dragged(track(xs)), "gesture: the candidate has one, the reference "
                                            "has none"),
            (dragged(track(xs)), dragged(track(xs), other),
             r"gesture: the points differ: reference \[\[0, 20, 10\], \[16, 20, 6\], "
             r"\[32, 20, 2\]\], candidate \[\[0, 20, 10\], \[16, 20, 7\], \[32, 20, 2\]\]"),
        )
        for reference, candidate, message in cases:
            with self.subTest(message=message):
                with self.assertRaisesRegex(ValueError, message):
                    compare_tracks(reference, candidate)

    def test_the_same_gesture_written_with_other_numbers_fits(self):
        xs = reference_course()
        floats = {"points": [[0.0, 20.0, 10.0], [16, 20, 6.0], [32, 20, 2]]}
        result = compare_tracks(dragged(track(xs)), dragged(track(xs), floats))
        self.assertTrue(result.passed)
        self.assertTrue(compare_tracks(still(track(xs), False), track(xs)).passed)

    def test_with_a_gesture_the_candidate_is_not_shifted(self):
        # as in AlignmentTest: without a gesture this pair is shifted by one frame
        reference = track(course(smooth, FRAMES, 8.0, 20.0), source="compose")
        candidate = track(course(smooth, FRAMES, 5.0, 30.0))
        expected = expectations({"thumb.x": {"mode": "normalized", "reason": "longer track"}})
        self.assertEqual(compare_tracks(reference, candidate, expected).alignment.shift, 1)
        result = compare_tracks(dragged(reference), dragged(candidate), expected)
        alignment = result.alignment
        # the lead-ins are still found, and the pair is compared from them on
        self.assertEqual((alignment.reference_zero, alignment.candidate_zero, alignment.shift),
                         (1, 0, 0))
        self.assertEqual(alignment.frames(0), (1, 0))

    def test_with_a_gesture_a_late_start_is_still_a_deviation(self):
        reference = dragged(track(reference_course(lead_in=1), source="compose"))
        candidate = dragged(track(reference_course(lead_in=4)))
        result = compare_tracks(reference, candidate)
        self.assertRegex(result.problems[0], "the candidate starts 3 frames")


class CoverageTest(unittest.TestCase):
    """The compared frames have to reach the end of the reference's motion."""

    def delayed(self, frames):
        xs = reference_course(lead_in=3)
        return track(xs, source="compose"), track([xs[0]] * frames + xs[:FRAMES - frames])

    def test_a_candidate_that_starts_too_late_to_show_the_motion_is_a_deviation(self):
        # the reference moves from frame 4 to frame 18: 15 frames
        for delay, compared in ((30, 6), (33, 3), (35, 1)):
            with self.subTest(delay=delay):
                result = compare_tracks(*self.delayed(delay))
                self.assertFalse(result.passed)
                self.assertEqual(result.problems[0],
                                 "the candidate's series ends before the reference's motion "
                                 f"does: {compared} of 15 moving frames compared")

    def test_a_candidate_that_shows_all_of_the_motion_has_no_such_finding(self):
        result = compare_tracks(*self.delayed(15))
        self.assertEqual(result.alignment.candidate_zero, 18)
        self.assertNotIn("ends before", " ".join(result.problems))

    def test_a_candidate_that_rests_and_twitches_in_its_last_frame_is_a_deviation(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track([8.0] * (FRAMES - 1) + [8.4])
        result = compare_tracks(reference, candidate)
        self.assertFalse(result.passed)
        self.assertRegex(result.problems[0], "ends before the reference's motion does: "
                         "1 of 15 moving frames compared")

    def test_it_holds_without_alignment_too(self):
        reference = track(reference_course(lead_in=3), source="compose")
        result = compare_tracks(reference, track(reference_course(lead_in=3)[:10]), align=False)
        self.assertRegex(result.problems[0], "6 of 15 moving frames compared")

    def test_a_reference_that_never_moves_needs_no_coverage(self):
        result = compare_tracks(track([8.0] * FRAMES), track([8.0] * 5))
        self.assertTrue(result.passed)


class LeadInTest(unittest.TestCase):
    """A candidate that starts long after the trigger is a deviation; an early one is not."""

    def pair(self, reference_lead_in, candidate_lead_in):
        return (track(reference_course(lead_in=reference_lead_in), source="compose"),
                track(reference_course(lead_in=candidate_lead_in)))

    def test_a_candidate_within_the_limit_passes(self):
        for later in (0, 1, 2):
            with self.subTest(later=later):
                result = compare_tracks(*self.pair(3, 3 + later))
                self.assertTrue(result.passed, result.problems)

    def test_a_candidate_that_starts_later_than_the_limit_is_a_deviation(self):
        for later in (3, 12):
            with self.subTest(later=later):
                result = compare_tracks(*self.pair(3, 3 + later))
                self.assertFalse(result.passed)
                self.assertEqual(result.problems, [
                    f"the candidate starts {later} frames ({later * 8} ms) later after the "
                    "trigger than the reference (limit 2 frames)"])
                # the motion itself is compared all the same, and fits
                self.assertEqual(result.result("thumb", "x").verdict, "passed")

    def test_a_candidate_that_starts_earlier_is_never_a_deviation(self):
        result = compare_tracks(*self.pair(12, 0))
        self.assertTrue(result.passed, result.problems)

    def test_the_limit_is_a_tolerance(self):
        self.assertEqual(Tolerances().lead_in, 2)
        wide = expectations({"tolerances": {"leadIn": 12, "reason": "opens a window first"}})
        self.assertEqual(wide.tolerances, Tolerances(lead_in=12))
        self.assertTrue(compare_tracks(*self.pair(3, 15), wide).passed)
        none = expectations({"tolerances": {"leadIn": 0, "reason": "has to start at once"}})
        result = compare_tracks(*self.pair(3, 4), none)
        self.assertEqual(result.problems, [
            "the candidate starts 1 frame (8 ms) later after the trigger than the reference "
            "(limit 0 frames)"])

    def test_the_shift_of_the_alignment_counts(self):
        # the candidate crosses the threshold a frame early and is moved back by the shift
        reference = track(course(smooth, FRAMES, 8.0, 20.0, lead_in=0), source="compose")
        candidate = track(course(smooth, FRAMES, 5.0, 30.0, lead_in=2))
        normalized = {"thumb.x": {"mode": "normalized", "reason": "longer track"}}
        self.assertTrue(compare_tracks(reference, candidate, expectations(normalized)).passed)
        candidate = track(course(smooth, FRAMES, 5.0, 30.0, lead_in=3))
        result = compare_tracks(reference, candidate, expectations(normalized))
        self.assertRegex(result.problems[0], "the candidate starts 3 frames")

    def test_without_alignment_there_is_no_lead_in_to_judge(self):
        result = compare_tracks(*self.pair(3, 15), align=False)
        self.assertEqual(result.problems, [])


class TailTest(unittest.TestCase):
    """The candidate's frames after the reference's last one are compared with it at rest."""

    def test_the_frames_after_the_reference_s_last_are_compared_with_its_last_value(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track(reference_course(lead_in=0))
        result = compare_tracks(reference, candidate)
        self.assertTrue(result.passed)
        self.assertEqual((result.alignment.tail, result.alignment.length), (3, FRAMES))

    def test_a_displacement_in_the_tail_is_found(self):
        reference = track(reference_course(lead_in=3), source="compose")
        xs = reference_course(lead_in=0)
        xs[FRAMES - 2] -= 15.0
        result = compare_tracks(reference, track(xs))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertFalse(x.absolute.passed)
        self.assertAlmostEqual(x.absolute.value, 15.0)
        # the reference has no frame 41: it is shown at its last one
        self.assertEqual((x.absolute.candidate_frame, x.absolute.reference_frame),
                         (FRAMES - 2, FRAMES - 1))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [FRAMES - 2])

    def test_a_displacement_in_the_last_frame_of_all_is_found_and_bends_the_progress(self):
        # the candidate's last compared value sets its way, 5 where the reference's is 20,
        # so every step of its progress is four times the reference's
        reference = track(reference_course(lead_in=3), source="compose")
        xs = reference_course(lead_in=0)
        xs[FRAMES - 1] -= 15.0
        result = compare_tracks(reference, track(xs))
        x = result.result("thumb", "x")
        self.assertAlmostEqual(x.absolute.value, 15.0)
        self.assertEqual((x.absolute.candidate_frame, x.absolute.reference_frame),
                         (FRAMES - 1, FRAMES - 1))
        self.assertAlmostEqual(x.candidate_way, 5.0)
        self.assertIn(FRAMES - 1, [jump.last_candidate_frame for jump in result.jumps])
        self.assertGreater(len(result.jumps), 1)

    def test_a_jump_long_after_the_reference_s_last_frame_is_found(self):
        reference = track(reference_course(lead_in=3), source="compose")
        xs = reference_course(lead_in=1) + [28.0] * 60
        xs[90] -= 3.0
        result = compare_tracks(reference, track(xs))
        self.assertEqual(result.alignment.tail, 62)
        self.assertEqual([(jump.candidate_frame, jump.reference_frame) for jump in result.jumps],
                         [(90, FRAMES - 1)])
        self.assertTrue(compare_tracks(reference, track(reference_course(lead_in=1)
                                                        + [28.0] * 60)).passed)

    def test_a_reference_that_does_not_rest_at_its_end_cannot_judge_a_tail(self):
        moving = reference_course()[:12]
        result = compare_tracks(track(moving, source="compose"), track(reference_course()[:20]))
        self.assertFalse(result.passed)
        self.assertEqual(result.problems, [
            "the reference does not rest at its end; record a longer duration "
            "(8 frames of the candidate after it are not compared)"])
        self.assertEqual((result.alignment.tail, result.alignment.length), (0, 12))
        # without a tail there is nothing to judge
        self.assertTrue(compare_tracks(track(moving), track(moving)).passed)

    def test_rest_means_the_last_three_frames_do_not_change(self):
        xs = reference_course()  # at its end from frame 20 on, within the epsilon from 16
        for frames, rests in ((20, True), (19, True), (18, False)):
            with self.subTest(frames=frames):
                result = compare_tracks(track(xs[:frames]), track(xs))
                self.assertEqual(result.alignment.tail, FRAMES - frames if rests else 0)
                self.assertEqual(result.passed, rests)


def swing(t):
    """A spring-like course from 0 to 1 that goes beyond 1 once, slowly enough to be sampled."""
    return 1 - math.exp(-5 * t) * math.cos(8 * t)


def beyond(values, factor):
    """`values` with what lies beyond their last value, seen from the first, times `factor`."""
    first, last = values[0], values[-1]
    sign = 1 if last > first else -1
    return [last + factor * (value - last) if sign * (value - last) > 0 else value
            for value in values]


class WayTest(unittest.TestCase):
    """The progress of a quantity that travels is a share of its way, from its first compared
    value to its last, and not of its range: what a side goes beyond its end stands at the
    peak alone."""

    NORMALIZED = {"thumb.x": {"mode": "normalized", "reason": "other ends on purpose"}}

    def test_the_limits_and_the_steps_are_shares_of_the_reference_s_way(self):
        xs = course(overshoot, FRAMES, 8.0, 20.0)
        self.assertGreater(max(xs) - min(xs), 22.0)
        x = compare_tracks(track(xs), track(xs)).result("thumb", "x")
        self.assertEqual(x.course_by, "way")
        self.assertAlmostEqual(x.reference_way, xs[-1] - xs[0])
        self.assertAlmostEqual(x.candidate_way, xs[-1] - xs[0])
        self.assertLess(x.reference_way, x.reference_range - 2.0)
        self.assertAlmostEqual(x.normalized.limit, 0.02 + (1 / 3) / x.reference_way)
        self.assertAlmostEqual(x.jump_limit, 0.05 + (1 / 3) / x.reference_way)
        displaced = list(xs)
        displaced[12] -= 3.0
        result = compare_tracks(track(xs), track(displaced))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [12])
        self.assertAlmostEqual(result.jumps[0].value, 3.0 / x.reference_way)
        self.assertAlmostEqual(result.result("thumb", "x").normalized.value,
                               3.0 / x.reference_way)

    def test_a_way_down_is_one_too(self):
        down = course(overshoot, FRAMES, 28.0, -20.0)
        result = compare_tracks(track(down), track([x + 3.0 for x in down]),
                                expectations(self.NORMALIZED))
        self.assertTrue(result.passed)
        x = result.result("thumb", "x")
        self.assertAlmostEqual(x.reference_way, down[-1] - down[0])
        self.assertLess(x.reference_way, -19.0)
        self.assertAlmostEqual(x.normalized.limit, 0.02 + (1 / 3) / -x.reference_way)

    def test_two_sides_that_go_beyond_their_ends_by_other_shares_differ_at_the_peak_alone(self):
        # The same spring on both sides, the candidate's 10.6 % beyond its end and the
        # reference's 9.4 %, of a way of 39 device pixels (3.67), which the reference
        # shows as whole device pixels cut toward its end: 3, or 7.7 %
        shares = [swing(index / 20) for index in range(FRAMES)]
        top = max(shares) - 1
        peak = shares.index(max(shares))

        def beyond_by(share):
            return [value if value <= 1 else 1 + (value - 1) * share / top for value in shares]

        candidate = [70.0 + 11.0 * value for value in beyond_by(0.106)]
        reference = [(211 + math.trunc(-39 * (1 - value))) / 3 for value in beyond_by(0.094)]
        self.assertAlmostEqual((max(reference) - reference[-1]) * 3, 3.0)
        result = compare_tracks(track(reference, source="compose"), track(candidate),
                                expectations(self.NORMALIZED), align=False)
        x = result.result("thumb", "x")
        self.assertTrue(result.passed, x.worst)
        self.assertEqual(x.jumps, ())
        self.assertAlmostEqual(x.normalized.limit, 0.02 + 1 / 39)
        self.assertAlmostEqual(x.normalized.value, 0.106 - 3 / 39, places=3)  # 0.029
        self.assertEqual(x.normalized.candidate_frame, peak)
        # As shares of the ranges, which hold what each side goes beyond its end, the one
        # course is rescaled against the other and differs before and after the peak
        range_r, range_c = max(reference) - min(reference), max(candidate) - min(candidate)
        by_range = [abs((theirs - candidate[0]) / range_c - (ours - reference[0]) / range_r)
                    for ours, theirs in zip(reference, candidate)]
        self.assertGreater(max(by_range), 0.02 + (1 / 3) / range_r)
        self.assertNotEqual(by_range.index(max(by_range)), peak)

    def test_a_candidate_that_stops_at_its_end_deviates_at_the_reference_s_peak(self):
        reference = course(overshoot, FRAMES, 8.0, 20.0)
        peak = reference.index(max(reference))
        for candidate in (beyond(reference, 0.0),
                          [100.0 + 3 * (x - 8.0) for x in beyond(reference, 0.0)]):
            result = compare_tracks(track(reference, source="compose"), track(candidate),
                                    expectations(self.NORMALIZED))
            x = result.result("thumb", "x")
            self.assertEqual(x.verdict, "deviation")
            self.assertFalse(x.normalized.passed)
            self.assertEqual(x.normalized.candidate_frame, peak)
            self.assertAlmostEqual(x.normalized.value, (max(reference) - reference[-1])
                                   / (reference[-1] - reference[0]))

    def test_a_candidate_that_goes_twice_as_far_beyond_its_end_deviates_at_the_peak(self):
        reference = course(overshoot, FRAMES, 8.0, 20.0)
        peak = reference.index(max(reference))
        for candidate in (beyond(reference, 2.0),
                          [100.0 + 3 * (x - 8.0) for x in beyond(reference, 2.0)]):
            result = compare_tracks(track(reference, source="compose"), track(candidate),
                                    expectations(self.NORMALIZED))
            x = result.result("thumb", "x")
            self.assertEqual(x.verdict, "deviation")
            self.assertFalse(x.normalized.passed)
            self.assertEqual(x.normalized.candidate_frame, peak)
            self.assertAlmostEqual(x.normalized.value, (max(reference) - reference[-1])
                                   / (reference[-1] - reference[0]))

    def test_a_candidate_without_a_way_is_a_deviation_where_the_reference_has_one(self):
        reference = course(ease, FRAMES, 8.0, 20.0)
        back = [8.0 + 20 * math.sin(math.pi * min(1.0, index / 20)) for index in range(FRAMES)]
        result = compare_tracks(track(reference, source="compose"), track(back),
                                expectations(self.NORMALIZED))
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertIsNone(x.normalized)
        self.assertRegex(x.worst, "the candidate ends where it begins")
        # one that does not move at all says so, as before
        result = compare_tracks(track(reference, source="compose"), track([8.0] * FRAMES),
                                expectations(self.NORMALIZED))
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertRegex(x.worst, "the candidate does not move")
        # in mode all the values themselves say it, with a number
        x = compare_tracks(track(reference, source="compose"), track(back)).result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertIsNone(x.normalized)
        self.assertIn("absolute", x.worst)
        self.assertRegex(x.message, "the candidate ends where it begins")

    def test_a_candidate_that_runs_the_other_way_is_a_deviation_in_every_mode(self):
        reference = course(overshoot, FRAMES, 8.0, 20.0)
        other = course(overshoot, FRAMES, 28.0, -20.0)
        for data in (None, self.NORMALIZED):
            result = compare_tracks(track(reference, source="compose"), track(other),
                                    expectations(data))
            x = result.result("thumb", "x")
            self.assertEqual(x.verdict, "deviation")
            self.assertRegex(x.worst, "runs the other way")

    def test_a_quantity_whose_reference_goes_out_and_comes_back_is_a_share_of_its_range(self):
        out = [8.0 + 6.0 * math.sin(math.pi * min(1.0, index / 20)) for index in range(FRAMES)]
        # the candidate ends a part of a pixel from where it began: no way either
        candidate = [x + 0.3 * min(1.0, index / 20) for index, x in enumerate(out)]
        result = compare_tracks(track(out, source="compose"), track(candidate),
                                expectations(self.NORMALIZED))
        x = result.result("thumb", "x")
        self.assertEqual((x.course_by, x.verdict), ("range", "passed"))
        self.assertAlmostEqual(x.normalized.limit, 0.02 + (1 / 3) / 6.0)
        # a candidate that travels where the reference comes back has another course
        gone = [8.0 + 6.0 * math.sin(math.pi / 2 * min(1.0, index / 20))
                for index in range(FRAMES)]
        result = compare_tracks(track(out, source="compose"), track(gone),
                                expectations(self.NORMALIZED))
        self.assertFalse(result.result("thumb", "x").normalized.passed)
        # and one displaced frame is a jump, as a share of the range
        displaced = list(out)
        displaced[7] -= 2.0
        result = compare_tracks(track(out, source="compose"), track(displaced),
                                expectations(self.NORMALIZED))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [7])
        self.assertAlmostEqual(result.jumps[0].value, 2.0 / 6)


class QuantisationTest(unittest.TestCase):
    TIGHT = {"tolerances": {"normalized": 0.005, "jump": 0.005, "absolute": 0.0,
                            "reason": "the test wants the floor alone"}}

    def test_a_reference_on_whole_device_pixels_passes_against_an_unrounded_candidate(self):
        xs = reference_course()
        rounded = [round(x * 3) / 3 for x in xs]
        self.assertNotEqual(rounded, xs)
        result = compare_tracks(track(rounded, source="compose"), track(xs),
                                expectations(self.TIGHT))
        x = result.result("thumb", "x")
        self.assertTrue(result.passed, x.worst)
        # the limits without the floor would not have held
        self.assertGreater(x.normalized.value, 0.005)
        self.assertAlmostEqual(x.normalized.limit, 0.005 + (1 / 3) / 20)
        self.assertAlmostEqual(x.jump_limit, 0.005 + (1 / 3) / 20)
        self.assertAlmostEqual(x.absolute.limit, 1 / 3)
        self.assertGreater(x.absolute.value, 0.1)

    def test_the_floor_follows_the_reference_s_device_pixel_ratio(self):
        xs = reference_course()
        x = compare_tracks(track(xs, dpr=2), track(xs, dpr=3)).result("thumb", "x")
        self.assertAlmostEqual(x.normalized.limit, 0.02 + (1 / 2) / 20)

    def test_a_real_difference_of_the_course_still_fails(self):
        rounded = [round(x * 3) / 3 for x in course(overshoot, FRAMES, 8.0, 20.0)]
        result = compare_tracks(track(rounded, source="compose"),
                                track(course(ease, FRAMES, 8.0, 20.0)))
        self.assertFalse(result.passed)
        self.assertFalse(result.result("thumb", "x").normalized.passed)


class MismatchTest(unittest.TestCase):
    def test_tracks_that_do_not_fit_each_other_are_errors(self):
        xs = reference_course()
        cases = ((track(xs, scene="switch/off"),
                  r"scene: reference 'switch/on', candidate 'switch/off'"),
                 (track(xs, scheme="standard"),
                  r"motionScheme: reference 'expressive', candidate 'standard'"),
                 (track(xs, step_ms=16), r"stepMs: reference 8, candidate 16"),
                 (track(xs, size=(48, 20)), r"size: reference 40 x 20, candidate 48 x 20"),
                 (track(xs, name="handle"), r"parts: .*thumb.*handle"))
        for candidate, message in cases:
            with self.subTest(message=message):
                with self.assertRaisesRegex(ValueError, message):
                    compare_tracks(track(xs), candidate)

    def test_the_marker_colors_of_the_two_sides_may_differ(self):
        xs = reference_course()
        self.assertTrue(compare_tracks(track(xs), track(xs, color=(0, 255, 0))).passed)

    def test_a_part_that_is_on_both_sides_in_no_frame_is_a_deviation(self):
        xs = reference_course()
        result = compare_tracks(track(xs), track([None] * FRAMES))
        self.assertFalse(result.passed)
        self.assertIn("in no frame", result.result("thumb", "x").message)


class ExpectationsTest(unittest.TestCase):
    def test_none_means_everything_in_mode_all_with_the_default_tolerances(self):
        parsed = expectations(None)
        self.assertEqual(parsed.tolerances, Tolerances())
        self.assertEqual(parsed.entry("thumb", "x").mode, "all")
        self.assertEqual(dataclasses.asdict(Tolerances()),
                         {"absolute": 0.5, "normalized": 0.02, "jump": 0.05, "travel": 1.0,
                          "lead_in": 2})

    def test_wrong_expectations_are_errors(self):
        cases = (
            ({"knob.x": {"mode": "skip", "reason": "r"}}, r"knob\.x: no part 'knob'"),
            ({"thumb.depth": {"mode": "skip", "reason": "r"}}, r"thumb\.depth: no quantity"),
            ({"thumb": {"mode": "skip", "reason": "r"}}, r"thumb: expected <part>\.<quantity>"),
            ({"thumb.x": {"mode": "skip"}}, r"thumb\.x: mode 'skip' needs a non-empty reason"),
            ({"thumb.x": {"mode": "normalized", "reason": "  "}},
             r"thumb\.x: mode 'normalized' needs a non-empty reason"),
            ({"thumb.x": {"mode": "loose", "reason": "r"}}, r"thumb\.x: mode: expected one of"),
            ({"thumb.x": {"mode": "all", "why": "r"}}, r"thumb\.x: unknown key 'why'"),
            ({"thumb.x": "skip"}, r"thumb\.x: expected an object"),
            ({"tolerances": {"relative": 1, "reason": "r"}}, r"tolerances: unknown key 'relative'"),
            ({"tolerances": {"jump": -1, "reason": "r"}},
             r"tolerances: jump: expected a number of at least 0"),
            ({"tolerances": {"jump": True, "reason": "r"}}, r"tolerances: jump"),
            ({"tolerances": {"jump": 9}}, r"tolerances: an override needs a non-empty reason"),
            ({"tolerances": {"jump": 9, "reason": " "}}, r"tolerances: an override needs"),
            ({"tolerances": {"jump": 9, "reason": 3}}, r"tolerances: an override needs"),
            ({"tolerances": {"reason": "nothing to give a reason for"}},
             r"tolerances: a reason without an override"),
            ([], r"expected an object"),
        )
        for data, message in cases:
            with self.subTest(message=message):
                with self.assertRaisesRegex(ValueError, "expectations.json: " + message):
                    expectations(data)

    def test_a_part_name_with_a_dot_is_split_at_the_last_dot(self):
        parsed = expectations({"thumb.icon.x": {"mode": "skip", "reason": "r"}},
                              parts=("thumb.icon",))
        self.assertEqual(parsed.entry("thumb.icon", "x").mode, "skip")

    def test_a_file_that_is_missing_or_no_json_is_an_error(self):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "expectations.json")
            with self.assertRaisesRegex(ValueError, r"expectations\.json"):
                load_expectations(path, ("thumb",))
            with open(path, "w", encoding="utf-8") as handle:
                handle.write("[")
            with self.assertRaisesRegex(ValueError, "no valid JSON"):
                load_expectations(path, ("thumb",))


class PicturesTest(unittest.TestCase):
    """The same through pictures: measured tracks behave like the ones written down above."""

    def test_measured_series_pass_against_themselves_and_show_a_displaced_frame(self):
        xs = course(ease, 30, 8.0, 20.0, lead_in=2)
        displaced = list(xs)
        displaced[14] += 3.0
        with tempfile.TemporaryDirectory() as folder:
            reference = measure_series(load_series(
                write_series(os.path.join(folder, "r"), thumb_boxes(xs), source="compose")))
            candidate = measure_series(load_series(
                write_series(os.path.join(folder, "c"), thumb_boxes(displaced))))
        self.assertTrue(compare_tracks(reference, reference).passed)
        result = compare_tracks(reference, candidate)
        self.assertEqual([(jump.part, jump.quantity, jump.candidate_frame)
                          for jump in result.jumps], [("thumb", "x", 14)])


if __name__ == "__main__":
    unittest.main()
