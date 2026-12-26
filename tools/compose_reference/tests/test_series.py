# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the loading: series.json with its frames, and track files."""

import json
import os
import tempfile
import unittest

from m3series.series import Track, load_series, load_track, write_track

from .synthetic import CYAN, MAGENTA, thumb_boxes, write_series


def a_track(**changes):
    values = dict(
        scene="switch/on", motion_scheme="expressive", source="compose", step_ms=8, frames=3,
        dpr=3, size=(40, 20), colors={"thumb": MAGENTA},
        parts={"thumb": {"x": [10.0, 12.5, None], "y": [10.0, 10.0, None],
                         "width": [8.0, 8.33, None], "height": [8.0, 8.0, None]}})
    values.update(changes)
    return Track(**values)


class LoadSeriesTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.directory = os.path.join(self.folder.name, "on.expressive")

    def rewrite(self, **changes):
        path = os.path.join(self.directory, "series.json")
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
        for key, value in changes.items():
            if value is None:
                del data[key]
            else:
                data[key] = value
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(data, handle)

    def test_reads_the_header_and_finds_the_frames(self):
        write_series(self.directory, thumb_boxes([10, 11, 12]),
                     colors={"thumb": MAGENTA, "track": CYAN}, source="compose")
        series = load_series(self.directory)
        self.assertEqual(
            (series.scene, series.motion_scheme, series.source, series.step_ms, series.frames,
             series.dpr, series.size),
            ("switch/on", "expressive", "compose", 8, 3, 3, (40, 20)))
        self.assertEqual(series.parts, {"thumb": MAGENTA, "track": CYAN})
        self.assertEqual(os.path.basename(series.frame_path(2)), "frame_0002.png")
        self.assertEqual((series.read_frame(2).width, series.read_frame(2).height), (120, 60))

    def test_a_missing_frame_file_is_an_error(self):
        write_series(self.directory, thumb_boxes([10, 11, 12]))
        os.remove(os.path.join(self.directory, "frame_0001.png"))
        with self.assertRaisesRegex(ValueError, r"frame_0001\.png is missing"):
            load_series(self.directory)

    def test_a_frame_file_beyond_the_count_is_an_error(self):
        write_series(self.directory, thumb_boxes([10, 11, 12]))
        self.rewrite(frames=2)
        with self.assertRaisesRegex(ValueError, r"frame_0002\.png.*frames.*2"):
            load_series(self.directory)

    def test_a_directory_without_series_json_is_an_error(self):
        os.makedirs(self.directory)
        with self.assertRaisesRegex(ValueError, r"series\.json"):
            load_series(self.directory)

    def test_wrong_fields_are_errors_that_name_the_field(self):
        cases = (("stepMs", 0, "stepMs"), ("stepMs", None, "stepMs"), ("frames", 1.5, "frames"),
                 ("frames", 0, "frames"), ("dpr", "3", "dpr"), ("size", [40], "size"),
                 ("parts", {}, "parts"), ("parts", {"thumb": {"color": "magenta"}}, "color"),
                 ("parts", {"thumb": {}}, "color"), ("scene", "", "scene"),
                 ("motionScheme", 3, "motionScheme"), ("source", None, "source"),
                 ("still", "yes", "still"), ("still", 1, "still"),
                 ("gesture", "swipe", "gesture"), ("gesture", {}, "gesture"),
                 ("gesture", {"points": []}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10]]}, "gesture"),
                 ("gesture", {"points": [[16, 20, 10], [32, 20, 6]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, 20, 6], [16, 20, 2]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16.5, 20, 6]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, 20]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, "20", 6]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, True, 6]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, 40, 6]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, 20, 20]]}, "gesture"),
                 ("gesture", {"points": [[0, 20, 10], [16, 20, -1]]}, "gesture"))
        for key, value, named in cases:
            with self.subTest(key=key, value=value):
                write_series(self.directory, thumb_boxes([10, 11]))
                self.rewrite(**{key: value})
                with self.assertRaisesRegex(ValueError, rf"series\.json: .*{named}"):
                    load_series(self.directory)

    def test_no_valid_json_is_an_error(self):
        os.makedirs(self.directory)
        with open(os.path.join(self.directory, "series.json"), "w", encoding="utf-8") as handle:
            handle.write("{")
        with self.assertRaisesRegex(ValueError, "no valid JSON"):
            load_series(self.directory)


class TrackFileTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.path = os.path.join(self.folder.name, "track.json")

    def test_a_written_track_reads_back_the_same(self):
        write_track(self.path, a_track())
        self.assertEqual(load_track(self.path), a_track())

    def test_the_file_has_the_fields_of_the_format_and_rounded_numbers(self):
        track = a_track()
        track.parts["thumb"]["x"][1] = 12.123456
        write_track(self.path, track)
        with open(self.path, encoding="utf-8") as handle:
            text = handle.read()
        data = json.loads(text)
        self.assertEqual((data["stepMs"], data["frames"], data["dpr"], data["size"]),
                         (8, 3, 3, [40, 20]))
        self.assertEqual((data["scene"], data["motionScheme"], data["source"]),
                         ("switch/on", "expressive", "compose"))
        self.assertEqual(data["parts"]["thumb"]["x"], [10.0, 12.12, None])
        self.assertEqual(data["parts"]["thumb"]["color"], "#FF00FF")
        # the header of series.json comes first and unchanged, the lists follow in each part
        self.assertEqual(list(data), ["scene", "motionScheme", "source", "stepMs", "frames",
                                      "dpr", "size", "parts"])
        self.assertEqual(list(data["parts"]["thumb"]), ["color", "x", "y", "width", "height"])
        self.assertTrue(text.endswith("\n"))
        # one list per line, so that a change of the track reads well in a diff
        self.assertIn('      "x": [10.0, 12.12, null],\n', text)

    def test_header_fields_that_are_not_known_are_kept(self):
        versions = {"composeMaterial3": "1.5.0"}
        write_track(self.path, a_track(extra={"versions": versions}))
        with open(self.path, encoding="utf-8") as handle:
            data = json.load(handle)
        self.assertEqual(data["versions"], versions)
        self.assertEqual(load_track(self.path).extra, {"versions": versions})

    def test_a_gesture_and_the_word_still_are_kept_as_they_are(self):
        extra = {"gesture": {"points": [[0, 20, 10], [16, 39.5, 0]]}, "still": True}
        write_track(self.path, a_track(extra=extra))
        self.assertEqual(load_track(self.path).extra, extra)

    def test_wrong_tracks_are_errors(self):
        cases = (
            (lambda d: d.pop("stepMs"), "stepMs"),
            (lambda d: d.update(frames=4), r"parts\.thumb\.x: expected 4 values, got 3"),
            (lambda d: d["parts"]["thumb"].pop("width"), r"parts\.thumb\.width"),
            (lambda d: d["parts"]["thumb"].pop("color"), r"parts\.thumb\.color"),
            (lambda d: d.pop("motionScheme"), "motionScheme"),
            (lambda d: d.pop("dpr"), "dpr"),
            (lambda d: d["parts"]["thumb"].update(x=[1, "a", None]), r"parts\.thumb\.x"),
            (lambda d: d["parts"]["thumb"].update(x=[1, 2, 3]),
             r"parts\.thumb: frame 2: x, y, width and height"),
            (lambda d: d.update(parts={}), "parts"),
            (lambda d: d.update(size=[40, -1]), "size"),
        )
        for change, message in cases:
            with self.subTest(message=message):
                write_track(self.path, a_track())
                with open(self.path, encoding="utf-8") as handle:
                    data = json.load(handle)
                change(data)
                with open(self.path, "w", encoding="utf-8") as handle:
                    json.dump(data, handle)
                with self.assertRaisesRegex(ValueError, message):
                    load_track(self.path)

    def test_a_missing_file_is_an_error_that_names_it(self):
        with self.assertRaisesRegex(ValueError, r"track\.json"):
            load_track(self.path)


if __name__ == "__main__":
    unittest.main()
