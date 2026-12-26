# SPDX-License-Identifier: BSD-3-Clause
"""Tests of what is checked in below reference/: the original's tracks and the expectations."""

import dataclasses
import math
import os
import unittest

from m3series.compare import (
    CLAMPED, compare_tracks, load_expectations, parse_expectations, time_zero)
from m3series.series import QUANTITIES, load_track

from .synthetic import course, overshoot
from .test_compare import FRAMES, expectations, track as one_part

REFERENCE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "reference")


def places():
    """[(place, directory)] of every <component>/<scene>.<scheme> below reference/."""
    found = []
    for component in sorted(os.listdir(REFERENCE)):
        for name in sorted(os.listdir(os.path.join(REFERENCE, component))):
            found.append((f"{component}/{name}", os.path.join(REFERENCE, component, name)))
    return found


def fails_by_going_beyond_its_ends(track, result):
    """Whether the deviation of a track against itself is the one that is allowed: the
    normalized check, and nothing else, of a quantity kept between its ends
    (normalized-clamped) whose reference goes beyond one of them by more than half a device
    pixel. A candidate that did the same would deviate, so the track does. An entry of that
    mode on a quantity without a course, a jump and every other finding are none of it."""
    if (result.mode != CLAMPED or result.verdict != "deviation" or result.message
            or result.jumps or result.normalized is None or result.normalized.passed):
        return False
    values = [value for value in track.parts[result.part][result.quantity]
              if value is not None]
    low, high = sorted((values[0], values[-1]))
    beyond = 0.5 / track.dpr
    return max(values) > high + beyond or min(values) < low - beyond


def fails_by_resting_elsewhere(result):
    """Whether the deviation of a track against itself is that of a time-framed quantity
    whose expectation says where the candidate rests ("restsAtMs"): the original rests at
    another time, which is what the entry is there for. The begin and everything else
    have to hold."""
    frame = result.time_frame
    return (result.verdict == "deviation" and frame is not None
            and frame.rest_stated_ms is not None and frame.first_later == 0
            and frame.rest_later == 0 and abs(frame.rest_off) > frame.limit
            and result.worst.startswith("time frame: begins in the same frame"))


class SelfPassRuleTest(unittest.TestCase):
    """What a checked-in track may fail by against itself."""

    ENTRY = {"thumb.x": {"mode": CLAMPED, "reason": "no overshoot on purpose"}}

    def against_itself(self, xs, data=None):
        track = one_part(xs, source="compose")
        result = compare_tracks(track, track, expectations(data or self.ENTRY))
        return track, result.result("thumb", "x")

    def test_a_reference_that_goes_beyond_its_end_may_fail_by_that(self):
        # slowly, by a tenth of its way: no step beyond the end is a jump
        def gentle(t):
            return 1 - math.exp(-3 * t) * math.cos(4 * t)

        track, x = self.against_itself(course(gentle, FRAMES, 8.0, 20.0))
        self.assertEqual((x.verdict, x.jumps), ("deviation", ()))
        self.assertTrue(fails_by_going_beyond_its_ends(track, x))

    def test_an_entry_on_a_quantity_without_a_course_is_not_excused(self):
        # there and back: "the reference ends where it begins", in every comparison
        back = [8.0 + 20 * math.sin(math.pi * min(1.0, index / 20)) for index in range(FRAMES)]
        track, x = self.against_itself(back)
        self.assertEqual(x.verdict, "deviation")
        self.assertFalse(fails_by_going_beyond_its_ends(track, x))
        # nor is one on a quantity that does not move at all
        track, x = self.against_itself([8.0] * FRAMES)
        self.assertFalse(fails_by_going_beyond_its_ends(track, x))

    def test_a_jump_and_another_mode_are_not_excused(self):
        # so far beyond its end within a frame that the kept progress steps otherwise
        leaping = [8.0, 8.0, 12.0, 20.0, 60.0, 28.0] + [28.0] * (FRAMES - 6)
        track, x = self.against_itself(leaping)
        self.assertTrue(x.jumps)
        self.assertFalse(fails_by_going_beyond_its_ends(track, x))
        plain = {"thumb.x": {"mode": "normalized", "reason": "r"}}
        track, x = self.against_itself(course(overshoot, FRAMES, 8.0, 20.0), plain)
        self.assertFalse(fails_by_going_beyond_its_ends(track, x))


    def test_a_stated_rest_may_fail_by_the_rest_alone(self):
        widths = [8.0 + min(12.0, 0.75 * max(0, index - 3)) for index in range(FRAMES)]
        track = one_part([20.0] * FRAMES, widths=widths, source="compose")
        entry = {"mode": "skip", "timeFrame": True, "restsAtMs": 64, "reason": "r"}
        result = compare_tracks(track, track, expectations({"thumb.width": entry}))
        width = result.result("thumb", "width")
        self.assertEqual(width.verdict, "deviation")
        self.assertTrue(fails_by_resting_elsewhere(width))
        # a rest that is as stated passes, and a deviation of another kind is not excused
        entry = dict(entry, restsAtMs=128)
        result = compare_tracks(track, track, expectations({"thumb.width": entry}))
        self.assertTrue(result.passed)
        self.assertFalse(fails_by_resting_elsewhere(result.result("thumb", "width")))
        other = one_part([20.0] * FRAMES, widths=[8.0] + widths[:-1])
        entry = {"mode": "skip", "timeFrame": True, "reason": "r"}
        late = compare_tracks(track, dataclasses.replace(other, source="compose"),
                              expectations({"thumb.width": entry}), align=False)
        self.assertFalse(fails_by_resting_elsewhere(late.result("thumb", "width")))


class ReferenceTest(unittest.TestCase):
    def test_there_are_tracks(self):
        self.assertGreater(len(places()), 0)

    def test_every_track_loads_and_lies_where_its_header_says(self):
        for place, directory in places():
            with self.subTest(place=place):
                track = load_track(os.path.join(directory, "track.json"))
                self.assertEqual(f"{track.scene}.{track.motion_scheme}", place)
                self.assertEqual(track.source, "compose")
                self.assertIn("versions", track.extra)

    def test_all_tracks_are_of_the_same_versions(self):
        versions = {str(load_track(os.path.join(directory, "track.json")).extra.get("versions"))
                    for _, directory in places()}
        self.assertEqual(len(versions), 1, versions)

    def test_every_track_shows_a_motion_unless_its_scene_stands_still(self):
        for place, directory in places():
            with self.subTest(place=place):
                track = load_track(os.path.join(directory, "track.json"))
                pairs = [(part, quantity) for part in track.parts for quantity in QUANTITIES]
                if track.extra.get("still"):
                    self.assertIsNone(time_zero(track, pairs))
                else:
                    self.assertIsNotNone(time_zero(track, pairs))

    def test_every_expectations_file_fits_its_track_and_the_track_passes_against_itself(self):
        for place, directory in places():
            with self.subTest(place=place):
                track = load_track(os.path.join(directory, "track.json"))
                path = os.path.join(directory, "expectations.json")
                if os.path.exists(path):
                    expectations = load_expectations(path, list(track.parts))
                else:
                    expectations = parse_expectations(None, list(track.parts))
                # a stated shift moves the candidate against the reference: against
                # itself the track is compared without it
                result = compare_tracks(track, track,
                                        dataclasses.replace(expectations, shifts={}))
                # Two things a track may fail against itself. A quantity whose reference
                # is kept between its ends (normalized-clamped), and only by its
                # normalized check: where the original goes beyond its end, a candidate
                # that did the same would deviate. And a time-framed quantity whose
                # expectation says where the candidate rests, by that rest alone: the
                # original rests at another time
                beyond = [r for r in result.results
                          if fails_by_going_beyond_its_ends(track, r)
                          or fails_by_resting_elsewhere(r)]
                others = [r.worst for r in result.results
                          if r.verdict == "deviation" and r not in beyond]
                self.assertEqual(others, [])
                self.assertEqual((result.absences, result.problems), ([], []))
                self.assertEqual(result.passed, not beyond)
                self.assertEqual((result.alignment.shift, result.alignment.tail), (0, 0))

    def test_what_the_original_goes_beyond_its_end_is_asked_of_the_candidate(self):
        # the label of a segment that is selected goes 3 device pixels beyond its end
        # (7.7 % of its way of 39); the knob of a switch goes beyond its end as well
        for place, part in (("segmented_button/select.expressive", "label"),
                            ("switch/on.expressive", "thumb")):
            directory = os.path.join(REFERENCE, *place.split("/"))
            track = load_track(os.path.join(directory, "track.json"))
            path = os.path.join(directory, "expectations.json")
            stated = (load_expectations(path, list(track.parts)) if os.path.exists(path)
                      else parse_expectations(None, list(track.parts)))
            stated = dataclasses.replace(stated, shifts={})
            xs = track.parts[part]["x"]
            values = [x for x in xs if x is not None]
            first, last = values[0], values[-1]
            sign = 1 if last > first else -1
            top = max(sign * (x - last) for x in values)
            self.assertGreater(top / abs(last - first), 0.05, place)
            self.assertEqual(compare_tracks(track, track, stated).result(part, "x").verdict,
                             "passed")
            for factor in (0.0, 2.0):
                with self.subTest(place=place, factor=factor):
                    moved = [x if x is None or sign * (x - last) <= 0
                             else last + factor * (x - last) for x in xs]
                    parts = dict(track.parts)
                    parts[part] = dict(parts[part], x=moved)
                    candidate = dataclasses.replace(track, source="qt", parts=parts)
                    x = compare_tracks(track, candidate, stated).result(part, "x")
                    self.assertEqual(x.verdict, "deviation")
                    self.assertFalse(x.normalized.passed)
                    self.assertAlmostEqual(x.normalized.value, top / abs(last - first))
                    # at the peak
                    self.assertAlmostEqual(
                        sign * (xs[x.normalized.reference_frame] - last), top)

    def test_nothing_else_lies_below_reference(self):
        for _, directory in places():
            self.assertLessEqual(set(os.listdir(directory)), {"track.json", "expectations.json"})


if __name__ == "__main__":
    unittest.main()
