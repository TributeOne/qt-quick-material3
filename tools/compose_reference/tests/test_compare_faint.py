# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the pictures whose sizes are not judged: the candidate alone has a part there, and
nothing of it is more than one of the 255 steps of a channel from the ground."""

import json
import os
import subprocess
import sys
import tempfile
import unittest

import compare_series
from m3compare.png import write_png
from m3series.compare import compare_tracks
from m3series.measure import measure_part, measure_series
from m3series.series import load_series, load_track, write_track

from .synthetic import CYAN, DPR, SIZE, STEP_MS, picture, thumb_boxes, write_series
from .test_compare import FRAMES, expectations, track

GROUND = (128, 255, 255)  # the tint of a cyan part: 127 in the first channel is of the part
LONGER = {"mode": "longer", "untilMs": 1000, "reason": "it fades for longer"}
EARLIER = {"mode": "earlier", "untilMs": 1000, "reason": "it comes earlier"}
NORMALIZED = {"mode": "normalized", "reason": "another end"}
TIMED = {"mode": "skip", "timeFrame": True, "reason": "another drawing"}
WHOLE = (12, 48)  # the rows of the part, in device pixels
EDGE = 0.4
WHERE = "in the frames the candidate has alone it "


def write_faded(directory, frames, source="qt"):
    """A series of a cyan part of 24 columns over its tint. A frame is None or (opacity, top,
    bottom[, edge]): the rows are given in device pixels, and the uppermost and the lowest one
    are the antialiased edge, of which the part covers EDGE or `edge`."""
    write_series(directory, thumb_boxes([None] * len(frames)), {"thumb": CYAN}, source,
                 background=GROUND)
    width, height = SIZE[0] * DPR, SIZE[1] * DPR
    for index, frame in enumerate(frames):
        image = picture(width, height, [], GROUND)
        if frame is not None:
            opacity, top, bottom, edge = (*frame, EDGE)[:4]
            for y in range(top, bottom):
                cover = edge if y in (top, bottom - 1) else 1.0
                red = round(128 - 128 * opacity * cover)
                for x in range(48, 72):
                    image.put(x, y, (red, 255, 255, 255))
        write_png(os.path.join(directory, f"frame_{index:04d}.png"), image)
    return directory


def steps(count):
    """The opacity at which a covered pixel is `count` steps from the ground."""
    return count / 128


class FadedTest(unittest.TestCase):
    """From pictures to the comparison."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = folder.name

    def measured(self, name, frames, source="qt"):
        return measure_series(load_series(
            write_faded(os.path.join(self.folder, name), frames, source)))

    def pair(self, alone, shared=(1, 1, 0.6, 0.3, 0.2, 0.1), rows=WHOLE):
        """The two tracks: `shared` are opacities both sides have, `alone` the frames
        (opacity, top, bottom) of the candidate after them."""
        both = [(opacity, *rows) for opacity in shared]
        gone = [None] * 4
        return (self.measured("ours", both + [None] * len(alone) + gone, "compose"),
                self.measured("theirs", both + list(alone) + gone))

    def compare(self, reference, candidate, **more):
        return compare_tracks(reference, candidate,
                              expectations({"thumb.presence": LONGER, **more}), align=False)

    def test_one_step_without_the_two_edges_is_no_finding(self):
        # At 1.3 steps the edge is 0.52 of one: it is as strong as the middle, 36 rows. At 1
        # step it is 0.4 of one, which is none: 34 rows
        reference, candidate = self.pair([(steps(1.3), *WHOLE), (steps(1), *WHOLE)],
                                         rows=(*WHOLE, 1))
        self.assertEqual(candidate.parts["thumb"]["height"][5:8], [12.0, 12.0, 11.33])
        result = self.compare(reference, candidate)
        self.assertTrue(result.passed, [r.worst for r in result.results])

    def test_the_same_shrinking_at_two_steps_is_a_finding(self):
        # the same rows as there, and every one of them at two steps
        reference, candidate = self.pair([(steps(2), *WHOLE, 1), (steps(2), 13, 47, 1)],
                                         rows=(*WHOLE, 1))
        self.assertEqual(candidate.parts["thumb"]["height"][5:8], [12.0, 12.0, 11.33])
        result = self.compare(reference, candidate)
        self.assertIn(WHERE + "moves: at candidate frame 7 it is 0.67 lp",
                      result.result("thumb", "height").worst)

    def test_a_shrinking_in_the_pictures_before_is_a_finding(self):
        reference, candidate = self.pair([(steps(9), 15, 45), (steps(1), 15, 45)])
        result = self.compare(reference, candidate)
        height = result.result("thumb", "height")
        self.assertEqual(height.verdict, "deviation")
        self.assertIn("at candidate frame 6 ", height.worst)

    def test_a_picture_both_sides_have_is_judged_at_one_step(self):
        # the last picture of both at one step, the candidate's 2 lp less high
        shared = [(1, *WHOLE)] * 4
        last = (steps(1), *WHOLE), (steps(1), 15, 45)
        reference = self.measured("ours", shared + [last[0]] + [None] * 5, "compose")
        candidate = self.measured("theirs", shared + [last[1]] + [None] * 5)
        result = compare_tracks(reference, candidate, None, align=False)
        height = result.result("thumb", "height")
        self.assertEqual((height.verdict, height.absolute.candidate_frame), ("deviation", 4))

    def test_the_place_is_judged_at_one_step(self):
        for rows in ((14, 50), (10, 46)):
            with self.subTest(rows=rows):
                reference, candidate = self.pair([(steps(3), *WHOLE), (steps(1), *rows)])
                y = self.compare(reference, candidate).result("thumb", "y")
                self.assertIn(WHERE + "moves", y.worst)
                self.assertIn("at candidate frame 7 ", y.worst)

    def test_the_presence_is_judged_at_one_step(self):
        reference, candidate = self.pair([(steps(3), *WHOLE), (steps(1), *WHOLE)])
        bound = dict(LONGER, untilMs=6 * STEP_MS)
        result = self.compare(reference, candidate, **{"thumb.presence": bound})
        self.assertEqual([a.candidate_frame for a in result.absences], [7])
        self.assertEqual(list(result.unsized), [])

    def test_the_measuring_says_which_pictures_have_one_step_or_less(self):
        candidate = self.measured("theirs", [
            (1, *WHOLE), (steps(3), *WHOLE), (steps(2), *WHOLE), (steps(1), *WHOLE), None])
        self.assertEqual(candidate.faint, {"thumb": (3,)})

    def faint(self, ground, pixels):
        """Whether a part of these pixels, a list of (x, y, red), is faint. The picture is
        white but for `ground`, (x, y, width, height), which is the tint."""
        image = picture(60, 60, [], (255, 255, 255))
        for x in range(ground[0], ground[0] + ground[2]):
            for y in range(ground[1], ground[1] + ground[3]):
                image.put(x, y, (*GROUND, 255))
        for x, y, red in pixels:
            image.put(x, y, (red, 255, 255, 255))
        return measure_part(image, CYAN, DPR).faint

    def test_the_ground_is_the_tint_under_the_part_and_not_the_page_beside_it(self):
        # a slit of 3 columns, as the scenes have it, in a white page
        def slit(red):
            return [(x, y, red) for x in range(30, 33) for y in range(20, 40)]
        self.assertTrue(self.faint((30, 14, 3, 32), slit(127)))
        self.assertFalse(self.faint((30, 14, 3, 32), slit(126)))

    def test_a_part_over_white_is_never_faint(self):
        # at its faintest it is half opaque. An edge one step fainter is no ground: it
        # touches the part
        half = [(x, y, 127) for x in range(20, 40) for y in range(20, 40)]
        edge = [(x, 19, 128) for x in range(20, 40)]
        self.assertFalse(self.faint((0, 0, 0, 0), half))
        self.assertFalse(self.faint((0, 0, 0, 0), half + edge))

    def test_a_strong_part_beside_a_neighbour_of_nearly_its_colour_is_not_faint(self):
        # The neighbour is a line two pixels beside the part. In a color of the body it is
        # measured as of the part; in the closest color that is not, 128, it is the ground
        # by its place, and the part is still as far from it as its strongest pixel is
        line = [(42, y) for y in range(20, 40)]
        for red in (0, 64, 126):
            for beside in (red + 1, 127, 128, 129):
                with self.subTest(red=red, beside=beside):
                    part = [(x, y, red) for x in range(20, 40) for y in range(20, 40)]
                    edge = [(40, y, 127) for y in range(20, 40)]
                    self.assertFalse(self.faint(
                        (0, 0, 0, 0), part + edge + [(x, y, beside) for x, y in line]))

    def test_a_track_that_is_written_does_not_have_it(self):
        candidate = self.measured("theirs", [(1, *WHOLE), (steps(1), *WHOLE)])
        path = os.path.join(self.folder, "track.json")
        write_track(path, candidate)
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
        self.assertEqual(sorted(data), ["dpr", "frames", "motionScheme", "parts", "scene",
                                        "size", "source", "stepMs"])
        self.assertEqual(sorted(data["parts"]["thumb"]),
                         ["color", "height", "width", "x", "y"])
        self.assertEqual(load_track(path).faint, {})

    def test_a_track_without_it_is_compared_as_before(self):
        reference, candidate = self.pair([(steps(1.3), *WHOLE), (steps(1), *WHOLE)])
        candidate.faint = {}
        result = self.compare(reference, candidate)
        self.assertIn(WHERE + "moves", result.result("thumb", "height").worst)
        self.assertEqual(list(result.unsized), [])

    def test_the_reference_s_own_faint_pictures_change_nothing(self):
        reference, candidate = self.pair([(steps(1.3), *WHOLE), (steps(1), *WHOLE)])
        reference.faint, candidate.faint = candidate.faint, {}
        result = self.compare(reference, candidate)
        self.assertIn(WHERE + "moves", result.result("thumb", "height").worst)

    def test_the_reports_name_the_pictures_and_the_reason(self):
        both = [(opacity, *WHOLE) for opacity in (1, 1, 0.6, 0.3, 0.2, 0.1)]
        alone = [(steps(3), *WHOLE), (steps(1.3), *WHOLE), (steps(1), *WHOLE)]
        ours = write_faded(os.path.join(self.folder, "ours"), both + [None] * 6, "compose")
        theirs = write_faded(os.path.join(self.folder, "theirs"), both + alone + [None] * 3)
        with open(os.path.join(ours, "expectations.json"), "w", encoding="utf-8") as handle:
            json.dump({"thumb.presence": LONGER}, handle)
        out = os.path.join(self.folder, "out")
        run = subprocess.run(
            [sys.executable, os.path.abspath(compare_series.__file__), "--reference", ours,
             "--candidate", theirs, "--out", out, "--no-align"],
            capture_output=True, text=True, check=False)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        line = ("thumb: width and height are not judged in the candidate's frames 7 to 8: the "
                "candidate alone has the part there, and no pixel of it is more than 1 of 255 "
                "steps from the ground, so its antialiased edges are rounded away")
        self.assertIn(f"not judged: {line}\n", run.stdout)
        with open(os.path.join(out, "report.md"), encoding="utf-8") as handle:
            self.assertIn(f"\n## Sizes not judged\n\n- {line}.\n", handle.read())
        with open(os.path.join(out, "report.json"), encoding="utf-8") as handle:
            self.assertEqual(json.load(handle)["notJudged"], [
                {"part": "thumb", "quantities": ["width", "height"], "candidateFrames": [7, 8],
                 "reason": compare_series.NOT_JUDGED}])

    def test_a_report_without_such_a_picture_has_no_word_of_it(self):
        both = [(1, *WHOLE)] * 4
        ours = write_faded(os.path.join(self.folder, "ours"), both, "compose")
        theirs = write_faded(os.path.join(self.folder, "theirs"), both)
        out = os.path.join(self.folder, "out")
        compare_series.compare_pair(ours, theirs, out)
        with open(os.path.join(out, "report.md"), encoding="utf-8") as handle:
            self.assertNotIn("not judged", handle.read())
        with open(os.path.join(out, "report.json"), encoding="utf-8") as handle:
            self.assertEqual(json.load(handle)["notJudged"], [])


class LeftOutTest(unittest.TestCase):
    """How the pictures around one that is left out are judged, on tracks."""

    def compare(self, widths, faint, until=11, mode="all", quantity="width", **more):
        # both have the part up to frame 10, the candidate up to `until`; without a move of x
        # the width is what the sizes are about
        gone = len(widths)
        ours = track([20.0] * 11 + [None] * (FRAMES - 11), source="compose",
                     widths=widths[:11] + [8.0] * (FRAMES - 11))
        theirs = track([20.0] * gone + [None] * (FRAMES - gone),
                       widths=widths + [8.0] * (FRAMES - gone))
        theirs.faint = {"thumb": tuple(faint)}
        data = {"thumb.presence": LONGER, **more}
        if mode != "all":
            data["thumb.width"] = dict(NORMALIZED, mode=mode)
        return compare_tracks(ours, theirs, expectations(data), align=False)

    def grown(self):
        # up to 28, 2 a frame
        return [8.0 + 2 * index for index in range(11)]

    def test_the_step_across_it_is_judged_against_the_last_judged_picture(self):
        # 13 is left out. From 12 to 14 it goes 2 lp, as in one step before
        even = self.grown() + [30.0, 32.0, 90.0, 34.0]
        result = self.compare(even, [13], mode="normalized")
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertEqual([(entry.part, entry.quantities, entry.frames)
                          for entry in result.unsized], [("thumb", ("width", "height"), (13,))])
        # and 6 lp are three times that
        leap = self.grown() + [30.0, 32.0, 90.0, 38.0]
        width = self.compare(leap, [13], mode="normalized").result("thumb", "width")
        self.assertIn("goes on faster than it went", width.worst)
        self.assertEqual([(jump.candidate_frame, round(jump.candidate_step_lp, 2))
                          for jump in width.jumps], [(14, 6.0)])

    def test_a_shrinking_behind_it_is_seen_from_the_last_judged_picture(self):
        rested = [20.0] * 11
        width = self.compare(rested + [20.0, 19.0, 18.0], [12]).result("thumb", "width")
        self.assertIn("at candidate frame 13 it is 2.00 lp", width.worst)

    def test_only_the_width_and_the_height_are_left_out(self):
        rested = [20.0] * 11
        for quantity in ("x", "y"):
            with self.subTest(quantity=quantity):
                ours = track([20.0] * 11 + [None] * (FRAMES - 11), source="compose")
                theirs = track([20.0] * 13 + [None] * (FRAMES - 13))
                theirs.parts["thumb"][quantity][12] += 1.0
                theirs.faint = {"thumb": (12,)}
                result = compare_tracks(ours, theirs, expectations(
                    {"thumb.presence": LONGER}), align=False)
                self.assertIn(WHERE + "moves", result.result("thumb", quantity).worst)
        self.assertTrue(self.compare(rested + [20.0, 12.0], [12]).passed)

    def test_a_frame_both_sides_have_is_judged_whatever_it_is(self):
        ours = track([20.0] * FRAMES, source="compose")
        theirs = track([20.0] * FRAMES, widths=[8.0] * (FRAMES - 1) + [5.0])
        theirs.faint = {"thumb": (FRAMES - 1,)}
        result = compare_tracks(ours, theirs, None, align=False)
        self.assertEqual(result.result("thumb", "width").verdict, "deviation")
        self.assertEqual(list(result.unsized), [])

    def earlier(self, widths, faint):
        """The candidate has the part from frame 5 on with `widths`, the reference from 10 on."""
        there = len(widths)
        ours = track([None] * 10 + [20.0] * (FRAMES - 10), source="compose")
        theirs = track([None] * 5 + [20.0] * (FRAMES - 5),
                       widths=[8.0] * 5 + widths + [8.0] * (FRAMES - 5 - there))
        theirs.faint = {"thumb": tuple(faint)}
        return compare_tracks(ours, theirs, expectations({"thumb.presence": EARLIER}),
                              align=False)

    def test_a_part_that_comes_is_left_out_in_the_same_way(self):
        width = [2.0, 8.0, 8.0, 8.0, 8.0]
        self.assertFalse(self.earlier(width, []).passed)
        result = self.earlier(width, [5])
        self.assertTrue(result.passed, [r.worst for r in result.results])
        self.assertEqual([entry.frames for entry in result.unsized], [(5,)])
        self.assertTrue(self.earlier([2.0, 3.0, 1.0, 2.0, 4.0], range(5, 10)).passed)
        # the step from 6 to 8, over the 7 that is left out
        self.assertTrue(self.earlier([8.0, 8.0, 90.0, 8.0, 8.0], [7]).passed)
        across = self.earlier([2.0, 2.0, 90.0, 8.0, 8.0], [7]).result("thumb", "width")
        self.assertIn(WHERE + "goes 6.00 lp", across.worst)

    def test_a_time_frame_of_a_size_does_not_look_at_it_either(self):
        # the width goes 8 to 20 on the reference; the candidate's goes nowhere but in the
        # picture that is left out
        ours = track([20.0] * 11 + [None] * (FRAMES - 11), source="compose",
                     widths=[8.0 + min(index, 10) * 1.2 for index in range(FRAMES)])
        theirs = track([20.0] * 13 + [None] * (FRAMES - 13),
                       widths=[8.0] * 12 + [20.0] * (FRAMES - 12))
        data = expectations({"thumb.presence": LONGER, "thumb.width": TIMED})
        entry = compare_tracks(ours, theirs, data, align=False).result("thumb", "width")
        theirs.faint = {"thumb": (12,)}
        result = compare_tracks(ours, theirs, data, align=False)
        self.assertNotEqual(entry.time_frame.candidate_range, 0)
        self.assertEqual(result.result("thumb", "width").time_frame.candidate_range, 0)
        self.assertEqual(result.result("thumb", "width").verdict, "deviation")

    def test_a_size_that_is_skipped_is_not_named(self):
        skip = {"mode": "skip", "reason": "another size"}
        result = self.compare([20.0] * 11 + [20.0, 19.0], [12], **{"thumb.width": skip})
        self.assertEqual([entry.quantities for entry in result.unsized], [("height",)])
        result = self.compare([20.0] * 11 + [20.0, 19.0], [12],
                              **{"thumb.width": skip, "thumb.height": skip})
        self.assertEqual(list(result.unsized), [])


if __name__ == "__main__":
    unittest.main()
