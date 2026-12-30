# SPDX-License-Identifier: BSD-3-Clause
"""Tests of rules that keep a deliberate difference from hiding a fault: the presence of a
part whose quantities are skipped, a part one side has alone, the direction of a kept
course, the travel of a time-framed quantity, and the stagger of a part with its own time
zero."""

import math
import unittest

from m3series.compare import compare_tracks, parse_expectations

from .synthetic import course, ease, overshoot
from .test_compare import FRAMES, expectations, reference_course, track, two_parts

SKIP = {"mode": "skip", "reason": "another drawing"}
TIMED = {"mode": "skip", "timeFrame": True, "reason": "another drawing"}
NORMALIZED = {"mode": "normalized", "reason": "another end"}


def widths(lead_in=0, start=8.0, travel=12.0):
    return [start + travel * ease(min(1.0, max(0, index - lead_in) / 20))
            for index in range(FRAMES)]


def cut(a_track, frames):
    """The track without its part in `frames`."""
    part, = a_track.parts
    for values in a_track.parts[part].values():
        for index in frames:
            values[index] = None
    return a_track


class SkippedPartPresenceTest(unittest.TestCase):
    """A part is in the picture or not, whatever of its box is skipped."""

    def entries(self, **more):
        every = {f"thumb.{quantity}": SKIP for quantity in ("x", "y", "height")}
        return expectations(dict(every, **{"thumb.width": TIMED}, **more))

    def pair(self):
        return (track([20.0] * FRAMES, widths=widths(3), source="compose"),
                track([20.0] * FRAMES, widths=widths(0, travel=30.0)))

    def test_a_hole_of_a_part_whose_quantities_are_time_framed_is_an_absence(self):
        reference, candidate = self.pair()
        self.assertTrue(compare_tracks(reference, candidate, self.entries()).passed)
        result = compare_tracks(reference, cut(candidate, range(8, 12)), self.entries())
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.part, a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("thumb", "candidate", 8, 11)])

    def test_a_part_that_never_leaves_where_the_reference_s_does_is_an_absence(self):
        reference, candidate = self.pair()
        result = compare_tracks(cut(reference, range(24, FRAMES)), candidate, self.entries())
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("reference", 21, FRAMES - 1)])

    def test_a_presence_entry_of_such_a_part_holds(self):
        reference, candidate = self.pair()
        reference = cut(reference, range(24, FRAMES))
        candidate = cut(candidate, range(18, FRAMES))
        shorter = {"mode": "shorter", "untilMs": 160, "reason": "gone when nothing is seen"}
        result = compare_tracks(reference, candidate,
                                self.entries(**{"thumb.presence": shorter}))
        self.assertEqual(result.absences, [])
        self.assertEqual([(o.mode, o.candidate_frame, o.last_candidate_frame)
                          for o in result.outlasts], [("shorter", 18, 20)])
        # and beyond its bound the absence is there
        shorter = dict(shorter, untilMs=152)
        result = compare_tracks(reference, candidate,
                                self.entries(**{"thumb.presence": shorter}))
        self.assertEqual([(a.missing_on, a.candidate_frame) for a in result.absences],
                         [("candidate", 20)])

    def test_a_part_of_which_everything_is_plainly_skipped_is_still_there_or_not(self):
        every = expectations({f"thumb.{quantity}": SKIP
                              for quantity in ("x", "y", "width", "height")})
        reference, candidate = self.pair()
        self.assertTrue(compare_tracks(reference, candidate, every).passed)
        # nothing of the part sets time zero: the frames are compared one by one
        result = compare_tracks(reference, cut(candidate, range(8, 12)), every)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("candidate", 8, 11)])


class AloneAfterTest(unittest.TestCase):
    """The frames a candidate has alone under "longer": it goes on at most as it went."""

    def ramp(self, gone):
        # 2 a frame, a tenth of the range both sides share
        return [8.0 + 2 * index for index in range(gone)] + [None] * (FRAMES - gone)

    def compare(self, steps, mode, shared=None):
        # the reference loses the part after frame 10; the candidate goes on by `steps`
        xs = shared or self.ramp(11)
        reference = list(xs)
        for index, step in enumerate(steps):
            xs[11 + index] = xs[10 + index] + step
        data = {"thumb.presence": {"mode": "longer", "untilMs": 1000, "reason": "it fades"}}
        if mode != "all":
            data["thumb.x"] = dict(NORMALIZED, mode=mode)
        return compare_tracks(track(reference, source="compose"), track(xs),
                              expectations(data), align=False)

    def settling(self):
        # 20 lp upwards, ever slower: the last step both sides have is 0.25 lp
        steps = [4.0, 4.0, 3.0, 3.0, 2.0, 2.0, 1.0, 0.5, 0.25, 0.25]
        xs = [8.0]
        for step in steps:
            xs.append(xs[-1] + step)
        return xs + [None] * (FRAMES - 11)

    def test_a_part_that_goes_on_or_slows_down_or_rests_passes(self):
        for steps in ([2.0] * 9, [1.5, 1.0, 0.5, 0.2, 0.0, 0.0], [1.2, 0.5, -0.4, 0.3, -0.3]):
            with self.subTest(steps=steps):
                result = self.compare(steps, "normalized")
                self.assertTrue(result.passed, [r.worst for r in result.results])
        # after a slow end: on at that pace, with one device pixel to spare over the run
        for steps in ([0.25] * 8, [0.5, 0.2, 0.1, 0.0], [-0.3, 0.0, 0.3]):
            with self.subTest(steps=steps):
                result = self.compare(steps, "normalized", self.settling())
                self.assertTrue(result.passed, [r.worst for r in result.results])

    def test_one_device_pixel_is_inside_wherever_it_lies(self):
        # A track has hundredths: with 3 device pixels to a logical one, 77 and 78 are 0.33
        # apart, 79 and 80 are 0.34. The next number, 0.35, is more than a device pixel
        def compare(shared, alone):
            widths = [round(value / 3, 2) for value in shared] + alone
            widths += [widths[-1]] * (FRAMES - len(widths))
            data = {"thumb.presence": {"mode": "longer", "untilMs": 1000, "reason": "r"},
                    "thumb.x": SKIP, "thumb.width": NORMALIZED}
            return compare_tracks(track(self.ramp(11), source="compose", widths=widths),
                                  track(self.ramp(11 + len(alone)), widths=widths),
                                  expectations(data), align=False).result("thumb", "width")

        settling = (60, 46, 34, 24, 16, 10, 6, 3, 1, 0, 0)
        for last in (77, 78, 79):
            there, on = round(last / 3, 2), round((last + 1) / 3, 2)
            courses = {"goes back": [last + more for more in settling],
                       "goes on faster than it went": [last - more for more in settling],
                       "it moves": [last] * 11}
            for text, shared in courses.items():
                with self.subTest(text=text, last=last):
                    self.assertEqual(compare(shared, [on]).verdict, "passed")
                    self.assertIn(text, compare(shared, [there + 0.35]).worst)
        # a way of one device pixel is a rest too, and no pace to go on at
        self.assertIn("it moves", compare([79] * 10 + [80], [27.0, 27.33]).worst)

    def test_a_part_that_goes_back_behind_the_last_frame_both_have_is_a_deviation(self):
        # smoothly: no step differs from the one before it by the jump limit
        for mode in ("normalized", "all"):
            with self.subTest(mode=mode):
                result = self.compare([-0.1, -0.2, -0.3, -0.4, -0.5], mode, self.settling())
                x = result.result("thumb", "x")
                self.assertEqual((x.verdict, len(result.jumps)), ("deviation", 0))
                if mode == "normalized":
                    self.assertEqual(
                        x.worst, "in the frames the candidate has alone it goes back: at "
                        "candidate frame 13 it is 0.60 lp behind where both sides had it "
                        "last, against its way of +20.00 lp over the frames both sides "
                        "have (limit 0.34 lp)")
        # and one that turns round after going on is one as soon as it is behind that frame
        steps = [2.0 - 0.5 * index for index in range(1, 12)]
        x = self.compare(steps, "normalized").result("thumb", "x")
        self.assertRegex(x.worst, "it goes back: at candidate frame 18 it is 2.00 lp behind")

    def test_a_part_that_goes_on_faster_than_it_went_is_a_deviation(self):
        # after a slow end, on down the same way: each step like the one before it
        for mode in ("normalized", "all"):
            with self.subTest(mode=mode):
                result = self.compare([0.4, 0.6, 0.8, 1.0], mode, self.settling())
                x = result.result("thumb", "x")
                self.assertEqual((x.verdict, len(result.jumps)), ("deviation", 0))
                if mode == "normalized":
                    self.assertEqual(
                        x.worst, "in the frames the candidate has alone it goes on faster "
                        "than it went: up to candidate frame 12 its steps are 0.50 lp "
                        "more in all than its last step in the frames both sides have, "
                        "0.25 lp, each (limit 0.34 lp)")
        # a steady speeding up from an even pace
        steps = [2.0 + 0.5 * index for index in range(1, 9)]
        x = self.compare(steps, "normalized").result("thumb", "x")
        self.assertRegex(x.worst, "goes on faster than it went: up to candidate frame 11 "
                         "its steps are 0.50 lp more in all than its last step")

    def test_a_quantity_that_rested_stays_where_it_was(self):
        # the width does not change in the frames both sides have
        def compare(widths):
            xs = self.ramp(15)
            data = {"thumb.presence": {"mode": "longer", "untilMs": 1000, "reason": "r"},
                    "thumb.x": NORMALIZED, "thumb.width": NORMALIZED}
            return compare_tracks(track(self.ramp(11), source="compose"),
                                  track(xs, widths=[8.0] * 11 + widths + [8.0] * (FRAMES - 15)),
                                  expectations(data), align=False).result("thumb", "width")

        self.assertEqual(compare([8.1, 8.2, 8.3, 8.3]).verdict, "passed")
        width = compare([8.1, 8.2, 8.3, 8.4])
        self.assertEqual(
            width.worst, "in the frames the candidate has alone it moves: at candidate "
            "frame 14 it is 0.40 lp from where both sides had it last, and it rests over "
            "the frames both sides have (limit 0.34 lp)")


class EarlierRunTest(unittest.TestCase):
    """The frames a candidate has alone under "earlier": one run up to the reference's
    first frame with the part, after the candidate's frame 0, without a turn or a leap."""

    def reference(self):
        xs = reference_course()
        return track([None] * 7 + xs[4:FRAMES - 3], source="compose")

    def compare(self, candidate_xs):
        entry = {"thumb.presence": {"mode": "earlier", "untilMs": 24,
                                    "reason": "the original draws it later"}}
        return compare_tracks(self.reference(), track(candidate_xs), expectations(entry))

    def test_a_part_that_comes_as_it_goes_on_passes(self):
        result = self.compare([None] + reference_course()[1:])
        self.assertTrue(result.passed, (result.absences, [r.worst for r in result.results]))
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame)
                          for o in result.outlasts], [(1, 3)])

    def test_a_part_that_flickers_in_is_an_absence(self):
        xs = [None] + reference_course()[1:]
        xs[2] = None
        result = self.compare(xs)
        self.assertFalse(result.passed)
        self.assertEqual(
            [(a.missing_on, a.candidate_frame, a.last_candidate_frame)
             for a in result.absences], [("reference", 1, 1)])
        self.assertEqual([(o.candidate_frame, o.last_candidate_frame)
                          for o in result.outlasts], [(3, 3)])

    def test_a_part_that_is_there_before_the_trigger_is_not_earlier(self):
        result = self.compare(reference_course())
        self.assertFalse(result.passed)
        self.assertEqual(result.outlasts, [])
        self.assertEqual(
            [(a.missing_on, a.candidate_frame) for a in result.absences], [("reference", 0)])

    def test_a_part_that_leaps_or_turns_in_these_frames_is_a_deviation(self):
        xs = [None] + reference_course()[1:]
        leaping = list(xs)
        leaping[2] += 4.0
        result = self.compare(leaping)
        self.assertEqual(result.absences, [])
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertRegex(x.worst, "in the frames the candidate has alone it turns back")
        # a gap beside these frames is an absence, whichever frame it is, never an error
        for hole in range(2, 10):
            with self.subTest(hole=hole):
                holed = list(xs)
                holed[hole] = None
                result = self.compare(holed)
                self.assertTrue(result.absences)
        # a leap in its direction: frame 1 far before where the course goes on from
        far = list(xs)
        far[1] -= 3.0
        x = self.compare(far).result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertRegex(x.worst, "in the frames the candidate has alone its step into "
                         "candidate frame 2, .* differs from its next one")


class ClampedDirectionTest(unittest.TestCase):
    ENTRY = {"thumb.x": {"mode": "normalized-clamped", "reason": "no overshoot on purpose"}}

    def test_a_candidate_that_runs_the_other_way_is_a_deviation(self):
        reference = course(overshoot, FRAMES, 8.0, 20.0)
        kept = [min(28.0, max(8.0, x)) for x in reference]
        mirrored = [36.0 - x for x in kept]
        self.assertTrue(compare_tracks(track(reference, source="compose"), track(kept),
                                       expectations(self.ENTRY)).passed)
        result = compare_tracks(track(reference, source="compose"), track(mirrored),
                                expectations(self.ENTRY))
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertRegex(x.worst, r"the candidate runs the other way: -19\.9\d lp from its "
                         r"first value to its last, the reference \+19\.9\d lp")

    def test_the_plain_normalized_mode_says_the_same(self):
        reference = reference_course()
        mirrored = [36.0 - x for x in reference]
        result = compare_tracks(track(reference, source="compose"), track(mirrored),
                                expectations({"thumb.x": NORMALIZED}))
        x = result.result("thumb", "x")
        self.assertEqual(x.verdict, "deviation")
        self.assertIsNone(x.normalized)
        self.assertRegex(x.worst, r"the candidate runs the other way: -20\.00 lp from its "
                         r"first value to its last, the reference \+20\.00 lp")


class TimeFrameTravelTest(unittest.TestCase):
    """A time-framed quantity has to go somewhere as the reference's does."""

    def compare(self, candidate_widths):
        reference = track(reference_course(lead_in=3), widths=widths(3), source="compose")
        candidate = track(reference_course(), widths=candidate_widths)
        return compare_tracks(reference, candidate,
                              expectations({"thumb.width": TIMED})).result("thumb", "width")

    def test_a_candidate_that_hardly_changes_is_a_deviation(self):
        # two steps of 0.2 lp, in the frames the reference begins and rests in
        width = self.compare([8.0] + [8.2] * 19 + [8.4] * (FRAMES - 20))
        self.assertEqual(width.verdict, "deviation")
        self.assertEqual(
            width.worst, "time frame: the candidate's quantity has a range of 0.40 lp, "
            "less than half of the reference's 12.00 lp")
        self.assertEqual((width.time_frame.candidate_range, width.time_frame.reference_range,
                          width.time_frame.passed), (0.4, 12.0, False))

    def test_half_of_the_reference_s_range_is_enough(self):
        self.assertEqual(self.compare(widths(travel=6.0)).verdict, "passed")
        self.assertEqual(self.compare(widths(travel=5.9)).verdict, "deviation")
        self.assertEqual(self.compare(widths(travel=60.0)).verdict, "passed")

    def test_a_candidate_that_ends_where_it_began_or_the_other_way_is_a_deviation(self):
        back = [8.0] + [20.0 if index % 2 else 2.0 for index in range(19)] + [8.0] * 20
        width = self.compare(back)
        self.assertEqual(width.verdict, "deviation")
        self.assertEqual(
            width.worst, "time frame: the candidate's quantity ends +0.00 lp from where "
            "it began, the reference's +12.00 lp: not the same way")
        width = self.compare(widths(start=20.0, travel=-12.0))
        self.assertRegex(width.worst, r"ends -12\.00 lp from where it began, the "
                         r"reference's \+12\.00 lp")

    def test_what_happens_between_the_begin_and_the_rest_is_not_judged(self):
        wild = [8.0] + [20.0 if index % 2 else 2.0 for index in range(16)] + [20.0] * 23
        self.assertEqual(self.compare(wild).verdict, "passed")


class StaggerTest(unittest.TestCase):
    """A part with its own time zero: how long after the scene it starts is compared."""

    def scene(self, first, second, source="qt"):
        return two_parts(
            track(reference_course(lead_in=first), source=source),
            track(reference_course(lead_in=second), name="label", source=source,
                  color=(0, 255, 255)))

    def compare(self, stagger, reference_stagger=15):
        return compare_tracks(self.scene(3, 3 + reference_stagger, "compose"),
                              self.scene(0, stagger),
                              parse_expectations(None, ("thumb", "label")))

    def test_a_lost_stagger_is_a_deviation(self):
        result = self.compare(0)
        self.assertFalse(result.passed)
        label = result.alignment.parts["label"]
        self.assertEqual((label.own, label.reference_stagger, label.candidate_stagger),
                         (True, 15, 0))
        self.assertEqual(
            result.problems,
            ["the candidate's part label starts 0 frames after the scene's first motion, "
             "the reference's 15 frames: 15 frames earlier (limit 5 frames: the "
             "reference's lead-in of 3 frames, which a candidate need not have, and 2 "
             "frames)"])

    def test_it_may_be_shorter_by_the_reference_s_lead_in_and_the_limit(self):
        self.assertFalse(self.compare(9).passed)
        for stagger in (10, 12, 15, 17):
            with self.subTest(stagger=stagger):
                result = self.compare(stagger)
                self.assertTrue(result.passed, result.problems)

    def test_such_a_part_does_not_move_the_scene(self):
        # the label is a frame nearer to the thumb than on the reference: the search of the
        # scene's shift goes by the thumb alone, which fits as it is
        for stagger in (1, 2, 3, 4):
            with self.subTest(stagger=stagger):
                result = self.compare(stagger, reference_stagger=2)
                self.assertEqual(result.alignment.shift, 0)
                self.assertTrue(result.passed, [r.worst for r in result.results])

    def test_it_may_be_longer_by_the_limit_only(self):
        result = self.compare(18)
        self.assertFalse(result.passed)
        self.assertIn(
            "the candidate's part label starts 18 frames after the scene's first motion, "
            "the reference's 15 frames: 3 frames later (limit 2 frames)", result.problems)

    def test_a_part_with_a_stated_shift_and_the_scene_s_time_zero_is_judged_for_a_late_start(self):
        # both parts of the candidate start 2 frames later after the trigger than the
        # reference's, which is the limit; the label's stated shift makes it 3
        said = {"label.x": {"shift": 1, "reason": "the test wants it"}}
        reference, candidate = self.scene(1, 1, "compose"), self.scene(3, 3)
        plain = compare_tracks(reference, candidate,
                               parse_expectations(None, ("thumb", "label")))
        self.assertEqual(plain.problems, [])
        result = compare_tracks(reference, candidate,
                                parse_expectations(said, ("thumb", "label")))
        label = result.alignment.parts["label"]
        self.assertEqual((label.own, label.reference_start, label.candidate_start),
                         (False, 1, 4))
        self.assertEqual(
            result.problems,
            ["the candidate's part label starts 3 frames (24 ms) later after the trigger "
             "than the reference's (limit 2 frames)"])

    def test_a_part_that_only_goes_has_the_scene_s_time_zero(self):
        # The reference takes a part that does not move away 17 frames after the scene's
        # first motion. Its going is no motion of its own to be set on: a candidate that
        # takes it away at another time has an absence
        def scene(lead_in, gone, source="qt"):
            static = track([20.0] * gone + [None] * (FRAMES - gone), name="label",
                           source=source, color=(0, 255, 255))
            return two_parts(track(reference_course(lead_in=lead_in), source=source), static)

        reference = scene(3, 20, "compose")
        for gone, absent in ((17, None), (5, ("candidate", 5, 16)),
                             (22, ("reference", 17, 21))):
            with self.subTest(gone=gone):
                result = compare_tracks(reference, scene(0, gone),
                                        parse_expectations(None, ("thumb", "label")))
                self.assertFalse(result.alignment.parts["label"].own)
                self.assertEqual(
                    [(a.missing_on, a.candidate_frame, a.last_candidate_frame)
                     for a in result.absences], [absent] if absent else [])


if __name__ == "__main__":
    unittest.main()
