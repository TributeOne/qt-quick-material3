# SPDX-License-Identifier: BSD-3-Clause
"""Tests of what is checked in below reference/: the original's tracks and the expectations."""

import os
import unittest

from m3series.compare import compare_tracks, load_expectations, parse_expectations, time_zero
from m3series.series import QUANTITIES, load_track

REFERENCE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "reference")


def places():
    """[(place, directory)] of every <component>/<scene>.<scheme> below reference/."""
    found = []
    for component in sorted(os.listdir(REFERENCE)):
        for name in sorted(os.listdir(os.path.join(REFERENCE, component))):
            found.append((f"{component}/{name}", os.path.join(REFERENCE, component, name)))
    return found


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
                result = compare_tracks(track, track, expectations)
                # A quantity whose reference is kept between its ends (normalized-clamped)
                # is the one thing a track may fail against itself: where the original
                # goes beyond its end, a candidate that did the same would deviate
                beyond = [r for r in result.results
                          if r.verdict == "deviation" and r.mode == "normalized-clamped"]
                others = [r.worst for r in result.results
                          if r.verdict == "deviation" and r not in beyond]
                self.assertEqual(others, [])
                self.assertEqual((result.absences, result.problems), ([], []))
                self.assertEqual(result.passed, not beyond)
                self.assertEqual((result.alignment.shift, result.alignment.tail), (0, 0))

    def test_nothing_else_lies_below_reference(self):
        for _, directory in places():
            self.assertLessEqual(set(os.listdir(directory)), {"track.json", "expectations.json"})


if __name__ == "__main__":
    unittest.main()
