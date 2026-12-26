# SPDX-License-Identifier: BSD-3-Clause
"""Tests of what an expectation states about time: where a time-framed quantity of the
candidate rests ("restsAtMs") and by how many frames a part's candidate is moved ("shift")."""

import unittest

import compare_series
from m3series.compare import Alignment, PartAlignment, compare_tracks, parse_expectations

from .synthetic import smooth
from .test_compare import FRAMES, expectations, reference_course, track, two_parts


class RestsAtTest(unittest.TestCase):
    """"restsAtMs": the candidate's rest is judged against a stated time after time zero."""

    def widths(self, lead_in, frames, start=8.0, travel=12.0):
        # a width that grows evenly over `frames` frames after `lead_in` frames
        return [start + travel * min(1.0, max(0, index - lead_in) / frames)
                for index in range(FRAMES)]

    def entry(self, rests_at=None):
        entry = {"mode": "skip", "timeFrame": True, "reason": "another drawing"}
        if rests_at is not None:
            entry["restsAtMs"] = rests_at
        return entry

    def compare(self, candidate_frames, rests_at=None, reference_frames=16, data=None):
        # the reference begins in frame 4 and rests from frame 3 + 16 on; the candidate
        # begins in frame 1 and rests from frame `candidate_frames` on
        reference = track(reference_course(lead_in=3),
                          widths=self.widths(3, reference_frames), source="compose")
        candidate = track(reference_course(), widths=self.widths(0, candidate_frames))
        return compare_tracks(reference, candidate, expectations(
            dict({"thumb.width": self.entry(rests_at)}, **(data or {}))))

    def test_a_candidate_that_rests_at_the_stated_time_passes(self):
        # 8 frames of 8 ms: the candidate rests 64 ms after its time zero, the reference
        # 128 ms after its own, which is beyond the limit and no longer the measure
        result = self.compare(8, rests_at=64)
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "passed", width.worst)
        self.assertTrue(result.passed)
        frame = width.time_frame
        self.assertEqual((frame.candidate_rest, frame.reference_rest), (8, 19))
        self.assertEqual((frame.rest_stated_ms, frame.rest_off, frame.rest_later),
                         (64, 0, -8))
        self.assertEqual(
            width.worst,
            "time frame: begins in the same frame (candidate frame 1, reference frame 4), "
            "rests in the same frame as stated (from candidate frame 8 on, 64 ms after "
            "time zero; stated: 64 ms, restsAtMs; the reference rests from its frame 19 "
            "on, 128 ms after its time zero); limit 2 frames")

    def test_the_limit_holds_on_both_sides_of_the_stated_time(self):
        for frames, verdict, off in ((6, "passed", -2), (10, "passed", 2),
                                     (11, "deviation", 3), (5, "deviation", -3)):
            with self.subTest(frames=frames):
                width = self.compare(frames, rests_at=64).result("thumb", "width")
                self.assertEqual((width.verdict, width.time_frame.rest_off), (verdict, off))
        late = self.compare(11, rests_at=64).result("thumb", "width")
        self.assertRegex(late.worst, "rests 3 frames later than stated")
        early = self.compare(5, rests_at=64).result("thumb", "width")
        self.assertRegex(early.worst, "rests 3 frames earlier than stated")

    def test_a_stated_time_between_two_frames_counts_in_parts_of_a_frame(self):
        # 68 ms are 8.5 frames: 2.5 frames from the 6th and from the 11th
        self.assertEqual(self.compare(6, rests_at=68).result("thumb", "width").verdict,
                         "deviation")
        width = self.compare(7, rests_at=68).result("thumb", "width")
        self.assertEqual((width.verdict, width.time_frame.rest_off), ("passed", -1.5))
        self.assertRegex(width.worst, "rests 1.5 frames earlier than stated")

    def test_where_the_reference_rests_is_no_longer_judged_and_the_begin_still_is(self):
        # the candidate rests with the reference, 16 frames after time zero, and the
        # expectation says 64 ms: a deviation
        self.assertEqual(self.compare(16).result("thumb", "width").verdict, "passed")
        self.assertEqual(self.compare(16, rests_at=64).result("thumb", "width").verdict,
                         "deviation")
        # a late begin is found as without the field
        reference = track(reference_course(lead_in=3), widths=self.widths(3, 16),
                          source="compose")
        candidate = track(reference_course(), widths=self.widths(5, 3))
        result = compare_tracks(reference, candidate,
                                expectations({"thumb.width": self.entry(64)}))
        width = result.result("thumb", "width")
        self.assertEqual((width.verdict, width.time_frame.first_later,
                          width.time_frame.rest_off), ("deviation", 5, 0))

    def test_the_limit_is_the_lead_in_tolerance(self):
        tight = {"tolerances": {"leadIn": 1, "reason": "the test wants it"}}
        self.assertEqual(self.compare(10, rests_at=64, data=tight)
                         .result("thumb", "width").verdict, "deviation")
        self.assertEqual(self.compare(9, rests_at=64, data=tight)
                         .result("thumb", "width").verdict, "passed")

    def test_without_the_field_the_reference_s_rest_is_the_measure(self):
        result = self.compare(8)
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        self.assertEqual((width.time_frame.rest_later, width.time_frame.rest_stated_ms,
                          width.time_frame.rest_off), (-8, None, None))
        self.assertEqual(
            width.worst,
            "time frame: begins in the same frame (candidate frame 1, reference frame 4), "
            "rests 8 frames earlier (from candidate frame 8, reference frame 19 on); "
            "limit 2 frames")

    def test_a_quantity_that_changes_on_neither_side_deviates_from_a_stated_rest(self):
        reference = track(reference_course(lead_in=3), source="compose")
        candidate = track(reference_course())
        result = compare_tracks(reference, candidate,
                                expectations({"thumb.width": self.entry(64)}))
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        self.assertRegex(width.worst, "changes on neither side, .*restsAtMs")
        # without the field that passes, as before
        result = compare_tracks(reference, candidate,
                                expectations({"thumb.width": self.entry()}))
        self.assertEqual(result.result("thumb", "width").verdict, "passed")

    def test_the_report_has_the_numbers(self):
        result = self.compare(9, rests_at=64)
        data = compare_series._time_frame_json(result.result("thumb", "width").time_frame)
        self.assertEqual((data["restsAtMs"], data["restOff"], data["restLater"]), (64, 1, -7))
        data = compare_series._time_frame_json(self.compare(8).result("thumb", "width")
                                               .time_frame)
        self.assertEqual((data["restsAtMs"], data["restOff"]), (None, None))

    def test_the_field_is_checked(self):
        good = self.entry(64)
        self.assertEqual(expectations({"thumb.width": good}).entry("thumb", "width")
                         .rests_at_ms, 64)
        self.assertEqual(expectations({"thumb.width": self.entry(0)})
                         .entry("thumb", "width").rests_at_ms, 0)
        self.assertIsNone(expectations({"thumb.width": self.entry()})
                          .entry("thumb", "width").rests_at_ms)
        cases = (
            (dict(good, restsAtMs=-8), "restsAtMs: expected a number of at least 0"),
            (dict(good, restsAtMs="64"), "restsAtMs: expected a number"),
            (dict(good, restsAtMs=True), "restsAtMs: expected a number"),
            (dict(good, restsAtMs=None), "restsAtMs: expected a number"),
            (dict(good, restsAtMs=float("inf")), "restsAtMs: expected a number"),
            (dict(good, timeFrame=False), "restsAtMs is for a skipped quantity with timeFrame"),
            ({"mode": "skip", "restsAtMs": 64, "reason": "r"}, "restsAtMs is for"),
            ({"mode": "normalized", "restsAtMs": 64, "reason": "r"}, "restsAtMs is for"),
            ({"restsAtMs": 64}, "restsAtMs is for"),
        )
        for value, message in cases:
            with self.subTest(value=value):
                with self.assertRaisesRegex(ValueError, rf"expectations\.json: .*{message}"):
                    expectations({"thumb.width": value})


def late_by_a_frame(xs, lead_in):
    """The course as a side shows it whose first step is lost: the first frame of the
    motion is still at the start."""
    return xs[:lead_in + 1] + [xs[lead_in]] + xs[lead_in + 2:]


class StatedShiftTest(unittest.TestCase):
    """"shift": the candidate of a part is compared so many frames later than the alignment
    on the first motion sets it."""

    NORMALIZED = {"mode": "normalized", "reason": "another end"}

    def slow(self, lead_in=0):
        # 30 frames, the first step a fraction of a pixel
        return [8.0 + 20.0 * smooth(min(1.0, max(0, index - lead_in) / 30))
                for index in range(FRAMES)]

    def scene(self, label, lead_in=0, source="qt"):
        check = track([20.0] * (lead_in + 1) + [None] * (FRAMES - lead_in - 1), name="check",
                      source=source)
        return two_parts(check, track(label, name="label", source=source, color=(0, 255, 255)))

    def compare(self, reference, candidate, data=None, parts=("check", "label"), **options):
        return compare_tracks(reference, candidate,
                              parse_expectations(data, parts, "expectations.json"), **options)

    def pair(self):
        # The reference's label moves on whole pixels only: its first step, a third of a
        # pixel, is lost, so its first motion is found a frame late. It starts 4 frames
        # after the scene; the candidate's label starts with its scene and loses nothing.
        course = [round(x) for x in self.slow(lead_in=6)]
        reference = self.scene(course, lead_in=2, source="compose")
        return reference, self.scene([1.5 * x for x in self.slow()])

    def test_the_stated_shift_sets_the_pairing_of_the_part(self):
        reference, candidate = self.pair()
        plain = self.compare(reference, candidate, {"label.x": self.NORMALIZED})
        zero = plain.alignment.parts["label"]
        self.assertTrue(zero.own)
        self.assertEqual((zero.stated, zero.reference_zero, zero.candidate_zero), ("", 8, 1))
        said = self.compare(reference, candidate,
                            {"label.x": dict(self.NORMALIZED, shift=1)})
        label = said.alignment.parts["label"]
        self.assertEqual((label.own, label.shift, label.stated), (True, 1, "label.x"))
        self.assertEqual((label.reference_zero, label.candidate_zero), (8, 1))
        # +1: the candidate's frame after its time zero is beside the reference's time zero
        self.assertEqual((label.reference_start, label.candidate_start), (8, 2))
        x = said.result("label", "x")
        self.assertEqual(x.normalized.reference_frame - x.normalized.candidate_frame, 6)
        # -1: the candidate's frame before its time zero is
        said = self.compare(reference, candidate,
                            {"label.x": dict(self.NORMALIZED, shift=-1)})
        label = said.alignment.parts["label"]
        self.assertEqual((label.shift, label.reference_start, label.candidate_start),
                         (-1, 8, 0))
        # the other part keeps the scene's pairing
        check = said.alignment.parts["check"]
        self.assertEqual((check.shift, check.stated, check.reference_start,
                          check.candidate_start), (0, "", 2, 0))
        self.assertEqual(said.alignment.shift, 0)

    def test_the_shift_is_applied_and_not_searched(self):
        # a pair that fits at +0: a stated -1 or +1 is taken all the same and shows
        xs = reference_course()
        reference = track(reference_course(lead_in=3), source="compose")
        for shift, starts in ((1, (3, 1)), (-1, (4, 0)), (0, (3, 0))):
            with self.subTest(shift=shift):
                result = compare_tracks(reference, track(xs), expectations(
                    {"thumb.x": {"shift": shift, "reason": "the test wants it"}}))
                placed = result.alignment.parts["thumb"]
                self.assertEqual((placed.shift, placed.stated, placed.own),
                                 (shift, "thumb.x", False))
                self.assertEqual((placed.reference_start, placed.candidate_start), starts)
                self.assertEqual(result.passed, shift == 0)
        # A reference whose first step is lost is found a frame late. The search does not
        # move the candidate for that: the misfit at +1 is not half of that at +0. The
        # stated shift does: from the reference's frame 5 on the two courses are the same
        late = track(late_by_a_frame(reference_course(lead_in=3), 3), source="compose")
        searched = compare_tracks(late, track(xs))
        self.assertEqual((searched.alignment.parts["thumb"].shift, searched.passed),
                         (0, False))
        said = compare_tracks(late, track(xs), expectations(
            {"thumb.x": {"shift": 1, "reason": "the reference's first step is lost"}}))
        placed = said.alignment.parts["thumb"]
        self.assertEqual((placed.shift, placed.reference_start, placed.candidate_start),
                         (1, 4, 1))
        self.assertEqual(said.result("thumb", "x").absolute.reference_frame, 4)
        self.assertEqual(said.result("thumb", "x").jumps[0].last_candidate_frame, 2)
        # and a stated 0 keeps the search away where it would move the candidate
        slow = [8.0 + 20.0 * smooth(min(1.0, max(0, index - 3) / 30))
                for index in range(FRAMES)]
        fast = [8.0 + 60.0 * smooth(min(1.0, index / 30)) for index in range(FRAMES)]
        normalized = {"mode": "normalized", "reason": "another end"}
        moved = compare_tracks(track(slow, source="compose"), track(fast),
                               expectations({"thumb.x": normalized}))
        self.assertNotEqual(moved.alignment.parts["thumb"].shift, 0)
        kept = compare_tracks(track(slow, source="compose"), track(fast),
                              expectations({"thumb.x": dict(normalized, shift=0)}))
        self.assertEqual((kept.alignment.parts["thumb"].shift,
                          kept.alignment.parts["thumb"].stated), (0, "thumb.x"))

    def test_a_part_with_the_scene_s_time_zero_is_moved_alone(self):
        # two parts that begin together; only the stated one is moved
        xs = reference_course()
        reference = two_parts(
            track(reference_course(lead_in=3), source="compose"),
            track(reference_course(lead_in=3), name="label", source="compose",
                  color=(0, 255, 255)))
        candidate = two_parts(track(xs), track(xs, name="label", color=(0, 255, 255)))
        result = self.compare(reference, candidate,
                              {"label.x": {"shift": 1, "reason": "the test wants it"}},
                              parts=("thumb", "label"))
        thumb, label = result.alignment.parts["thumb"], result.alignment.parts["label"]
        self.assertEqual((thumb.shift, thumb.candidate_start, thumb.stated), (0, 0, ""))
        self.assertEqual((label.own, label.shift, label.candidate_start, label.stated),
                         (False, 1, 1, "label.x"))
        self.assertEqual(result.result("thumb", "x").verdict, "passed")
        self.assertEqual(result.result("label", "x").verdict, "deviation")

    def test_the_stated_part_does_not_move_the_scene(self):
        # the reference's label begins a frame after its thumb, the candidate's with it:
        # the label is stated, so the scene's own search goes by the thumb alone
        xs = reference_course()
        reference = two_parts(
            track(reference_course(lead_in=3), source="compose"),
            track(reference_course(lead_in=4), name="label", source="compose",
                  color=(0, 255, 255)))
        candidate = two_parts(track(xs), track(xs, name="label", color=(0, 255, 255)))
        self.assertFalse(self.compare(reference, candidate, parts=("thumb", "label")).passed)
        result = self.compare(reference, candidate,
                              {"label.x": {"shift": -1, "reason": "the test wants it"}},
                              parts=("thumb", "label"))
        self.assertEqual(result.alignment.shift, 0)
        label = result.alignment.parts["label"]
        self.assertEqual((label.shift, label.reference_start, label.candidate_start),
                         (-1, 4, 0))
        self.assertTrue(result.passed, [r.worst for r in result.results])

    def test_without_alignment_nothing_is_moved(self):
        reference, candidate = self.pair()
        result = self.compare(reference, candidate,
                              {"label.x": dict(self.NORMALIZED, shift=1)}, align=False)
        label = result.alignment.parts["label"]
        self.assertEqual((label.shift, label.stated, label.candidate_start), (0, "", 0))

    def test_the_report_names_the_shift_and_where_it_comes_from(self):
        scene = PartAlignment(False, 2, 0, 0, 2, 0, 80, 3)
        own = PartAlignment(True, 5, 0, 1, 5, 1, 76, 2, "label.x", 3, 1)
        moved = PartAlignment(False, 2, 0, -1, 3, 0, 79, 3, "thumb.y")
        alignment = Alignment(True, 2, 0, 0, 80, 3, 2, 0, 84, 84,
                              {"check": scene, "label": own, "thumb": moved})
        self.assertEqual(
            compare_series.part_alignment_lines(alignment),
            ["Lead-in of the part label, its own: reference 5 frames, candidate 0 frames; "
             "shift of the candidate +1 frame, stated by the expectation label.x and not "
             "searched; 76 frames compared, from reference frame 5 and candidate frame 1 "
             "on, 2 of them after the reference's last frame; after the scene's first "
             "motion the part starts 3 frames later on the reference and 1 frame later on "
             "the candidate",
             "Shift of the part thumb, which has the scene's time zero: the candidate -1 "
             "frame, stated by the expectation thumb.y and not searched; 79 frames "
             "compared, from reference frame 3 and candidate frame 0 on, 3 of them after "
             "the reference's last frame"])
        reference, candidate = self.pair()
        result = self.compare(reference, candidate,
                              {"label.x": dict(self.NORMALIZED, shift=1)})
        placed = compare_series.report_json(
            reference, candidate, result, parse_expectations(None, ("check", "label")),
            {"reference": "", "candidate": "", "kind": "", "expectations": None,
             "sheets": []})["alignment"]["parts"]
        self.assertEqual((placed["label"]["shift"], placed["label"]["shiftStatedBy"]),
                         (1, "label.x"))
        self.assertIsNone(placed["check"]["shiftStatedBy"])

    def test_the_field_is_checked(self):
        good = {"mode": "normalized", "shift": 1, "reason": "r"}
        parsed = expectations({"thumb.x": good})
        self.assertEqual(parsed.entry("thumb", "x").shift, 1)
        self.assertEqual(parsed.shifts, {"thumb": (1, "thumb.x")})
        self.assertEqual(expectations({"thumb.x": {"mode": "normalized", "reason": "r"}})
                         .shifts, {})
        # two entries of a part may say the same
        same = expectations({"thumb.x": good, "thumb.y": {"shift": 1, "reason": "r"}})
        self.assertEqual(same.shifts, {"thumb": (1, "thumb.x")})
        cases = (
            ({"thumb.x": dict(good, shift=2)}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": dict(good, shift=-2)}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": dict(good, shift=1.0)}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": dict(good, shift="1")}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": dict(good, shift=True)}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": dict(good, shift=None)}, "shift: expected -1, 0 or 1"),
            ({"thumb.x": {"shift": 1}}, "a shift needs a non-empty reason"),
            ({"thumb.x": {"shift": 0, "reason": " "}}, "a shift needs a non-empty reason"),
            ({"thumb.x": {"mode": "skip", "shift": 1, "reason": "r"}},
             "shift is for a quantity that is compared"),
            ({"thumb.x": {"mode": "skip", "timeFrame": True, "shift": 1, "reason": "r"}},
             "shift is for a quantity that is compared"),
            ({"thumb.x": good, "thumb.y": {"shift": -1, "reason": "r"}},
             r"thumb\.y: shift: -1, but thumb\.x states \+1"),
            ({"thumb.x": good, "thumb.width": {"shift": 0, "reason": "r"}},
             r"thumb\.width: shift: \+0, but thumb\.x states \+1"),
        )
        for data, message in cases:
            with self.subTest(data=data):
                with self.assertRaisesRegex(ValueError, rf"expectations\.json: .*{message}"):
                    expectations(data)


if __name__ == "__main__":
    unittest.main()
