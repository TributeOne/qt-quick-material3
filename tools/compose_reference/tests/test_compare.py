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
        self.assertAlmostEqual(result.result("thumb", "x").normalized.value, 2.0)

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
        # beyond the end it stretches the candidate's range, and with it all of its progress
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
        xs[FRAMES - 1] -= 15.0
        result = compare_tracks(reference, track(xs))
        self.assertFalse(result.passed)
        x = result.result("thumb", "x")
        self.assertFalse(x.absolute.passed)
        self.assertAlmostEqual(x.absolute.value, 15.0)
        # the reference has no frame 42: it is shown at its last one
        self.assertEqual((x.absolute.candidate_frame, x.absolute.reference_frame),
                         (FRAMES - 1, FRAMES - 1))
        self.assertEqual([jump.candidate_frame for jump in result.jumps], [FRAMES - 1])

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
