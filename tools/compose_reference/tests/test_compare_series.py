# SPDX-License-Identifier: BSD-3-Clause
"""End to end tests of compare_series.py on synthetic series."""

import contextlib
import io
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest
import unittest.mock

import compare_series
from m3compare.png import read_png
from m3series.compare import Alignment, Jump, Outlast, PartAlignment

from .synthetic import course, ease, thumb_boxes, write_series

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(os.path.dirname(HERE), "compare_series.py")
FONTS = os.path.join(os.path.dirname(os.path.dirname(HERE)), "golden", "fonts")
FRAMES = 30


def run(*arguments):
    """Runs main() in this process; returns (exit code, stdout, stderr)."""
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            code = compare_series.main(list(arguments))
        except SystemExit as stop:  # argparse
            code = stop.code
    return code, out.getvalue(), err.getvalue()


class CompareSeriesTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = folder.name
        self.out = self.path("out")

    def path(self, *names):
        return os.path.join(self.root, *names)

    def series(self, name, xs, **arguments):
        return write_series(self.path(name), thumb_boxes(xs), **arguments)

    def reference(self, lead_in=3):
        return self.series("reference", course(ease, FRAMES, 8.0, 20.0, lead_in=lead_in),
                           source="compose")

    def report(self):
        with open(os.path.join(self.out, "report.json"), encoding="utf-8") as handle:
            return json.load(handle)

    def markdown(self):
        with open(os.path.join(self.out, "report.md"), encoding="utf-8") as handle:
            return handle.read()

    def sheets(self):
        return sorted(name for name in os.listdir(self.out) if name.startswith("sheet_"))

    def test_the_same_motion_passes_and_writes_both_reports(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        code, out, err = run("--reference", self.reference(), "--candidate", candidate,
                             "--out", self.out)
        self.assertEqual((code, err), (0, ""))
        self.assertIn("thumb.x  passed", out)
        report = self.report()
        self.assertTrue(report["passed"])
        self.assertEqual(report["alignment"]["reference"]["leadIn"],
                         report["alignment"]["candidate"]["leadIn"] + 2)
        self.assertEqual(report["jumps"], [])
        self.assertEqual([(q["part"], q["quantity"], q["verdict"]) for q in report["quantities"]],
                         [("thumb", "x", "passed"), ("thumb", "y", "passed"),
                          ("thumb", "width", "passed"), ("thumb", "height", "passed")])
        x = report["quantities"][0]
        self.assertAlmostEqual(x["normalized"]["limit"], 0.02 + (1 / 3) / 20, places=4)
        markdown = self.markdown()
        self.assertIn("Result: passed", markdown)
        self.assertIn("| thumb | x | all | passed |", markdown)
        self.assertRegex(markdown, r"Lead-in: reference 3 frames, candidate 1 frame;")
        self.assertEqual(self.sheets(), [])

    def test_a_displaced_frame_is_reported_with_a_sheet(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        xs[12] += 3.0
        candidate = self.series("candidate", xs)
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 1)
        self.assertIn("thumb.x  deviation", out)
        report = self.report()
        self.assertFalse(report["passed"])
        zero = report["alignment"]["candidate"]["leadIn"]
        self.assertEqual(
            [(j["part"], j["quantity"], j["candidateFrame"], j["referenceFrame"], j["timeMs"])
             for j in report["jumps"]], [("thumb", "x", 12, 14, (12 - zero) * 8)])
        markdown = self.markdown()
        self.assertIn("Result: FAILED", markdown)
        self.assertIn(f"| thumb | x | 12 | 14 | {(12 - zero) * 8} |", markdown)
        self.assertEqual(self.sheets(), ["sheet_0012.png"])
        self.assertEqual(report["sheets"], ["sheet_0012.png"])
        sheet = read_png(os.path.join(self.out, "sheet_0012.png"))
        # five frames of 120 x 60, three rows
        self.assertEqual((sheet.width, sheet.height), (4 + 5 * 124, 4 + 4 + 3 * 64))
        self.assertIn(bytes((255, 0, 0, 255)),
                      {bytes(sheet.pixels[o:o + 4]) for o in range(0, len(sheet.pixels), 4)})

    def test_the_sheets_of_an_earlier_run_are_removed(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        good = self.series("good", xs)
        xs[12] += 3.0
        bad = self.series("bad", xs)
        reference = self.reference()
        run("--reference", reference, "--candidate", bad, "--out", self.out)
        self.assertEqual(self.sheets(), ["sheet_0012.png"])
        run("--reference", reference, "--candidate", good, "--out", self.out)
        self.assertEqual(self.sheets(), [])

    def test_a_track_file_as_reference_gives_the_same_verdicts_as_the_pictures(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        xs[12] += 3.0
        ys = [x + 2.0 for x in course(ease, FRAMES, 8.0, 20.0, lead_in=2)]
        reference = self.reference()
        track = self.path("checked_in", "track.json")
        os.makedirs(os.path.dirname(track))
        code, out, err = run("--reference", reference, "--write-track", track)
        self.assertEqual((code, err), (0, ""))
        self.assertFalse(os.path.exists(self.out))
        with open(track, encoding="utf-8") as handle:
            written = json.load(handle)
        self.assertEqual((written["frames"], written["source"]), (FRAMES, "compose"))
        self.assertEqual(len(written["parts"]["thumb"]["x"]), FRAMES)

        for name, values in (("jump", xs), ("offset", ys)):
            candidate = self.series(name, values)
            with self.subTest(name=name):
                from_pictures = run("--reference", reference, "--candidate", candidate,
                                    "--out", self.out)[0]
                pictures = self.report()
                from_track = run("--reference", track, "--candidate", candidate,
                                 "--out", self.out)[0]
                tracked = self.report()
                self.assertEqual(from_track, from_pictures)
                self.assertEqual(from_track, 1)
                for key in ("passed", "quantities", "jumps", "absences", "alignment"):
                    self.assertEqual(tracked[key], pictures[key], key)
                self.assertEqual(tracked["reference"]["kind"], "track")
                self.assertEqual(pictures["reference"]["kind"], "pictures")
        # against a track the sheet has the candidate's row only
        sheet = read_png(os.path.join(self.out, self.sheets()[0]))
        self.assertEqual(sheet.height, 4 + 4 + 64)

    def test_expectations_are_applied_and_their_reasons_are_printed(self):
        candidate = self.series(
            "candidate", [x + 2.0 for x in course(ease, FRAMES, 8.0, 20.0, lead_in=1)])
        expectations = self.path("expectations.json")
        with open(expectations, "w", encoding="utf-8") as handle:
            json.dump({"thumb.x": {"mode": "normalized", "reason": "the port keeps its inset"},
                       "thumb.height": {"mode": "skip", "reason": "not ported yet"},
                       "tolerances": {"jump": 0.04, "reason": "a stiff spring"}}, handle)
        reference = self.reference()
        self.assertEqual(run("--reference", reference, "--candidate", candidate,
                             "--out", self.out)[0], 1)
        code, out, _ = run("--reference", reference, "--candidate", candidate,
                           "--expectations", expectations, "--out", self.out)
        self.assertEqual(code, 0)
        self.assertIn("thumb.height  skipped", out)
        markdown = self.markdown()
        self.assertIn("| thumb | x | normalized | passed |", markdown)
        self.assertIn("the port keeps its inset", markdown)
        self.assertRegex(markdown, r"\| thumb \| height \| skip \| skipped \|.*not ported yet")
        self.assertIn("jump 0.04", markdown)
        report = self.report()
        self.assertEqual(report["tolerances"]["jump"], 0.04)
        self.assertEqual(report["quantities"][0]["reason"], "the port keeps its inset")

    def test_a_part_that_may_last_longer_is_printed_with_its_frames_and_its_reason(self):
        xs = course(ease, FRAMES, 8.0, 20.0)
        reference = self.series("reference", xs[:21] + [None] * (FRAMES - 21), source="compose")
        candidate = self.series("candidate", xs[:25] + [None] * (FRAMES - 25))
        expectations = self.path("expectations.json")

        def expect(until_ms):
            with open(expectations, "w", encoding="utf-8") as handle:
                json.dump({"thumb.presence": {"mode": "longer", "untilMs": until_ms,
                                              "reason": "it fades where the original shrinks"}},
                          handle)
            return run("--reference", reference, "--candidate", candidate,
                       "--expectations", expectations, "--out", self.out)

        self.assertEqual(run("--reference", reference, "--candidate", candidate,
                             "--out", self.out)[0], 1)
        self.assertEqual(self.report()["presence"], [])
        self.assertNotIn("## Presence", self.markdown())

        code, out, _ = expect(192)
        self.assertEqual(code, 0, out)
        line = ("thumb: on the candidate alone in its frames 21 to 24, 168 to 192 ms after time "
                "zero, inside the 192 ms it may last longer than on the reference; these 4 "
                "frames are compared with the reference's last values, of its frame 20")
        self.assertIn(f"presence: {line}  [longer: it fades where the original shrinks]", out)
        markdown = self.markdown()
        self.assertIn("## Presence", markdown)
        self.assertIn(f"- {line}. Reason of the expectation: it fades where the original "
                      "shrinks", markdown)
        self.assertNotIn("## Parts absent on one side", markdown)
        self.assertEqual(self.report()["presence"], [
            {"part": "thumb", "mode": "longer", "untilMs": 192,
             "reason": "it fades where the original shrinks",
             "outlasts": [{"candidateFrame": 21, "lastCandidateFrame": 24, "referenceFrame": 20,
                           "timeMs": 168, "lastTimeMs": 192, "frames": 4}]}])
        self.assertEqual(self.sheets(), [])

        # beyond the bound it is an absence again, from the first frame that is too late
        code, out, _ = expect(176)
        self.assertEqual(code, 1)
        self.assertIn("absent: thumb on the reference side from candidate frame 23 to 24", out)
        self.assertIn("in its frames 21 to 22, 168 to 176 ms after time zero, inside the 176 ms",
                      self.markdown())
        self.assertIn("## Parts absent on one side", self.markdown())
        self.assertEqual(self.sheets(), ["sheet_0023.png"])

        # an entry that excuses nothing is printed all the same
        code, out, _ = run("--reference", reference, "--candidate", reference,
                           "--expectations", expectations, "--out", self.out)
        self.assertEqual(code, 0, out)
        self.assertIn("- thumb: may last up to 176 ms after time zero longer than on the "
                      "reference; it does not in this comparison. Reason of the expectation: "
                      "it fades where the original shrinks", self.markdown())

    def test_expectations_beside_the_reference_are_used_when_none_are_named(self):
        candidate = self.series(
            "candidate", [x + 2.0 for x in course(ease, FRAMES, 8.0, 20.0, lead_in=1)])
        reference = self.reference()
        entry = {"thumb.x": {"mode": "normalized", "reason": "the port keeps its inset"}}
        track = self.path("checked_in", "track.json")
        os.makedirs(os.path.dirname(track))
        run("--reference", reference, "--write-track", track)
        for beside, named in ((reference, reference), (os.path.dirname(track), track)):
            with self.subTest(reference=os.path.basename(named)):
                self.assertEqual(run("--reference", named, "--candidate", candidate,
                                     "--out", self.out)[0], 1)
                self.assertIsNone(self.report()["expectations"]["file"])
                with open(os.path.join(beside, "expectations.json"), "w",
                          encoding="utf-8") as handle:
                    json.dump(entry, handle)
                self.assertEqual(run("--reference", named, "--candidate", candidate,
                                     "--out", self.out)[0], 0)
                self.assertEqual(os.path.basename(self.report()["expectations"]["file"]),
                                 "expectations.json")
                self.assertIn("expectations.json", self.markdown())

    def test_other_numbers_of_frames_are_compared_and_both_are_printed(self):
        candidate = self.series("candidate", course(ease, FRAMES - 4, 8.0, 20.0, lead_in=1))
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 0)
        self.assertIn("Frames: reference 30, candidate 26", out)
        self.assertIn("Frames: reference 30, candidate 26", self.markdown())
        report = self.report()
        self.assertEqual((report["reference"]["frames"], report["candidate"]["frames"],
                          report["alignment"]["compared"]), (30, 26, 25))

    def test_the_shift_of_the_best_shift_search_is_printed(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(self.report()["alignment"]["shift"], 0)
        self.assertIn("candidate 1 frame; shift of the candidate +0 frames;", out)
        self.assertIn("candidate 1 frame; shift of the candidate +0 frames;", self.markdown())

    def test_a_candidate_that_starts_late_is_a_deviation_and_the_limit_is_printed(self):
        reference = self.reference()
        good = self.series("good", course(ease, FRAMES, 8.0, 20.0, lead_in=5))
        code, out, _ = run("--reference", reference, "--candidate", good, "--out", self.out)
        self.assertEqual(code, 0)
        limit = "a candidate may start 2 frames later than the reference"
        self.assertIn(limit, out)
        self.assertIn(limit, self.markdown())
        self.assertEqual(self.report()["tolerances"]["leadIn"], 2)
        late = self.series("late", course(ease, FRAMES, 8.0, 20.0, lead_in=7))
        code, out, _ = run("--reference", reference, "--candidate", late, "--out", self.out)
        self.assertEqual(code, 1)
        message = ("the candidate starts 4 frames (32 ms) later after the trigger than the "
                   "reference (limit 2 frames)")
        self.assertIn(message, out)
        self.assertIn(message, self.markdown())
        self.assertEqual(self.report()["problems"], [message])

    def test_a_tail_of_the_candidate_is_compared_and_printed(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=0))
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 0)
        line = ("Tail: 3 frames of the candidate after the reference's last frame, compared "
                "with the reference at rest")
        self.assertIn(line, out)
        self.assertIn(line, self.markdown())
        self.assertEqual(self.report()["alignment"]["tail"], 3)

    def test_a_candidate_that_ends_before_the_motion_does_is_a_deviation(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=3)
        candidate = self.series("candidate", [8.0] * 22 + xs[:FRAMES - 22])
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 1)
        self.assertIn("ends before the reference's motion does", out)
        self.assertIn("ends before the reference's motion does", self.markdown())

    def test_the_reports_of_an_earlier_run_do_not_outlive_a_run_that_cannot_start(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        xs[12] += 3.0
        reference = self.reference()
        self.assertEqual(run("--reference", reference, "--candidate",
                             self.series("candidate", xs), "--out", self.out)[0], 1)
        self.assertEqual(sorted(os.listdir(self.out)),
                         ["report.json", "report.md", "sheet_0012.png"])
        code, _, _ = run("--reference", reference, "--candidate", self.path("nowhere"),
                         "--out", self.out)
        self.assertEqual(code, 2)
        self.assertEqual(os.listdir(self.out), [])

    def test_a_report_that_cannot_be_written_is_exit_code_2_with_a_message(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        os.makedirs(os.path.join(self.out, "report.md", "in_the_way"))
        code, _, err = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 2)
        self.assertIn("compare_series.py: error: ", err)
        self.assertIn("report.md", err)

    def test_the_reason_of_a_tolerance_override_is_printed(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        reference = self.reference()
        expectations = self.path("expectations.json")
        with open(expectations, "w", encoding="utf-8") as handle:
            json.dump({"tolerances": {"jump": 0.04}}, handle)
        code, _, err = run("--reference", reference, "--candidate", candidate,
                           "--expectations", expectations, "--out", self.out)
        self.assertEqual(code, 2)
        self.assertIn("tolerances: an override needs a non-empty reason", err)
        with open(expectations, "w", encoding="utf-8") as handle:
            json.dump({"tolerances": {"jump": 0.04, "reason": "the spring is stiff"}}, handle)
        code, _, _ = run("--reference", reference, "--candidate", candidate,
                         "--expectations", expectations, "--out", self.out)
        self.assertEqual(code, 0)
        self.assertIn("(from the expectations: jump 0.04; reason: the spring is stiff)",
                      self.markdown())
        self.assertEqual(self.report()["toleranceReason"], "the spring is stiff")

    def test_no_align_compares_frame_by_frame(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        code, _, _ = run("--reference", self.reference(), "--candidate", candidate,
                         "--out", self.out, "--no-align")
        self.assertEqual(code, 1)
        self.assertFalse(self.report()["alignment"]["aligned"])
        self.assertIn("not aligned", self.markdown())

    def test_a_candidate_that_never_moves_is_a_deviation_with_a_message(self):
        candidate = self.series("candidate", [8.0] * FRAMES)
        code, out, _ = run("--reference", self.reference(), "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 1)
        self.assertIn("candidate never moves", out)
        self.assertIn("candidate never moves", self.markdown())

    def stamp(self, directory, **fields):
        """Adds header fields to the series.json of a directory."""
        path = os.path.join(directory, "series.json")
        with open(path, encoding="utf-8") as handle:
            header = json.load(handle)
        header.update(fields)
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(header, handle)
        return directory

    def test_a_scene_that_stands_still_passes_at_rest_and_says_so(self):
        gesture = {"points": [[0, 20, 10], [16, 20, 6], [32, 20, 2]]}
        reference = self.stamp(self.series("reference", [8.0] * FRAMES, source="compose"),
                               still=True, gesture=gesture)
        candidate = self.stamp(self.series("candidate", [8.0] * FRAMES),
                               still=True, gesture=gesture)
        code, out, _ = run("--reference", reference, "--candidate", candidate,
                           "--out", self.out)
        self.assertEqual(code, 0, out)
        self.assertIn("expected to stand still", out)
        report = self.report()
        self.assertEqual((report["passed"], report["still"], report["gesture"]),
                         (True, True, gesture))
        self.assertIn("- Still: the scene is expected to stand still", self.markdown())
        self.assertIn("- Gesture: 3 points in 32 ms, the lift at the last one: "
                      "[0, 20, 10], [16, 20, 6], [32, 20, 2]", self.markdown())

    def test_a_candidate_that_moves_in_a_scene_that_stands_still_is_a_deviation(self):
        reference = self.stamp(self.series("reference", [8.0] * FRAMES, source="compose"),
                               still=True)
        candidate = self.stamp(
            self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=4)), still=True)
        message = "expected to stand still (\"still\" in the reference's header), the " \
                  "candidate moves from frame 5 on"
        for arguments in ((), ("--no-align",)):
            with self.subTest(arguments=arguments):
                code, out, _ = run("--reference", reference, "--candidate", candidate,
                                   "--out", self.out, *arguments)
                self.assertEqual(code, 1)
                self.assertIn(message, out)
                self.assertIn(message, self.markdown())
                self.assertEqual(self.report()["problems"], ["the scene is " + message])

    def test_two_sides_that_were_not_played_alike_cannot_be_compared(self):
        gesture = {"points": [[0, 20, 10], [16, 20, 6]]}
        xs = course(ease, FRAMES, 8.0, 20.0)
        dragged = self.stamp(self.series("dragged", xs, source="compose"), gesture=gesture)
        resting = self.stamp(self.series("resting", xs, source="compose"), still=True)
        plain = self.series("plain", xs)
        other = self.stamp(self.series("other", xs),
                           gesture={"points": [[0, 20, 10], [16, 20, 7]]})
        cases = ((dragged, plain, "gesture: the reference has one, the candidate has none"),
                 (dragged, other, "gesture: the points differ"),
                 (resting, plain, "still: reference true, candidate false"))
        for reference, candidate, message in cases:
            with self.subTest(message=message):
                code, _, err = run("--reference", reference, "--candidate", candidate,
                                   "--out", self.out)
                self.assertEqual(code, 2)
                self.assertIn(message, err)
                self.assertFalse(os.path.exists(os.path.join(self.out, "report.json")))
        # a gesture that is none is an error of the series that has it
        broken = self.stamp(self.series("broken", xs), gesture={"points": [[0, 20, 10]]})
        code, _, err = run("--reference", dragged, "--candidate", broken, "--out", self.out)
        self.assertEqual(code, 2)
        self.assertRegex(err, r"broken.series\.json: gesture")

    def test_a_report_without_gesture_or_still_does_not_name_them(self):
        candidate = self.series("candidate", course(ease, FRAMES, 8.0, 20.0, lead_in=1))
        code, _, _ = run("--reference", self.reference(), "--candidate", candidate,
                         "--out", self.out)
        self.assertEqual(code, 0)
        self.assertNotIn("Still", self.markdown())
        self.assertNotIn("Gesture", self.markdown())
        self.assertEqual((self.report()["still"], self.report()["gesture"]), (False, None))

    def test_series_that_cannot_be_compared_end_with_exit_code_2_and_a_message(self):
        reference = self.reference()
        other = self.series("other", course(ease, FRAMES, 8.0, 20.0), scene="switch/off")
        standard = self.series("standard", course(ease, FRAMES, 8.0, 20.0), scheme="standard")
        slow = self.series("slow", course(ease, FRAMES, 8.0, 20.0), step_ms=16)
        holed = self.series("holed", course(ease, FRAMES, 8.0, 20.0))
        os.remove(os.path.join(holed, "frame_0007.png"))
        good = self.series("good", course(ease, FRAMES, 8.0, 20.0))
        unknown = self.path("unknown.json")
        with open(unknown, "w", encoding="utf-8") as handle:
            json.dump({"knob.x": {"mode": "skip", "reason": "r"}}, handle)
        cases = (
            (["--reference", reference, "--candidate", other],
             "scene: reference 'switch/on', candidate 'switch/off'"),
            (["--reference", reference, "--candidate", standard],
             "motionScheme: reference 'expressive', candidate 'standard'"),
            (["--reference", reference, "--candidate", slow], "stepMs: reference 8, candidate 16"),
            (["--reference", reference, "--candidate", holed], "frame_0007.png is missing"),
            (["--reference", reference, "--candidate", good, "--expectations", unknown],
             "no part 'knob'"),
            (["--reference", self.path("nowhere"), "--candidate", good], "nowhere"),
            (["--reference", reference, "--candidate", self.path("nowhere")], "series.json"),
            (["--reference", reference, "--candidate", good,
              "--expectations", self.path("none.json")], "none.json"),
        )
        for arguments, message in cases:
            with self.subTest(message=message):
                code, out, err = run(*arguments, "--out", self.out)
                self.assertEqual(code, 2)
                self.assertIn("compare_series.py: error: ", err)
                self.assertIn(message, err)
                self.assertFalse(os.path.exists(os.path.join(self.out, "report.json")))

    def test_wrong_arguments_end_with_exit_code_2(self):
        reference = self.reference()
        cases = ([], ["--reference", reference], ["--reference", reference, "--out", self.out],
                 ["--candidate", reference, "--out", self.out],
                 ["--write-track", self.path("t.json")],
                 ["--reference", reference, "--candidate", reference,
                  "--write-track", self.path("t.json")],
                 ["--reference", reference, "--write-track", self.path("t.json"),
                  "--out", self.out])
        for arguments in cases:
            with self.subTest(arguments=arguments):
                code, _, err = run(*arguments)
                self.assertEqual(code, 2)
                self.assertNotEqual(err, "")
        self.assertFalse(os.path.exists(self.path("t.json")))

    def test_write_track_takes_the_candidate_as_well(self):
        candidate = self.series("candidate", course(ease, 6, 8.0, 20.0))
        track = self.path("t.json")
        self.assertEqual(run("--candidate", candidate, "--write-track", track)[0], 0)
        with open(track, encoding="utf-8") as handle:
            self.assertEqual(json.load(handle)["source"], "qt")

    def test_the_program_runs_from_any_directory(self):
        xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        xs[12] += 3.0
        command = [sys.executable, SCRIPT, "--reference", self.reference(),
                   "--candidate", self.series("candidate", xs), "--out", self.out]
        done = subprocess.run(command, capture_output=True, text=True, cwd=self.root)
        self.assertEqual(done.returncode, 1, done.stderr)
        self.assertIn("thumb.x  deviation", done.stdout)
        self.assertIn("1 jump", done.stdout)
        self.assertEqual(self.sheets(), ["sheet_0012.png"])
        self.assertIn("sheet_0012.png", self.markdown())


FAKE_CAPTURE = r"""#!{python}
# Stands in for the capture program's series mode: copies prepared series as the Qt side.
import fnmatch, json, os, shutil, sys

arguments = sys.argv[1:]
with open({log!r}, "a", encoding="utf-8") as handle:
    handle.write(json.dumps(arguments) + "\n")
if {silent!r}:
    sys.exit({code!r})
values = {{}}
for position, word in enumerate(arguments):
    if word in ("--series", "--scenes", "--font-dir", "--out", "--only"):
        values[word] = arguments[position + 1]
captures = []
for component in sorted(os.listdir(values["--series"])):
    for name in sorted(os.listdir(os.path.join(values["--series"], component))):
        with open(os.path.join(values["--series"], component, name, "track.json"),
                  encoding="utf-8") as handle:
            track = json.load(handle)
        if not fnmatch.fnmatchcase(track["scene"], values.get("--only", "*")):
            continue
        entry = {{"scene": track["scene"], "motionScheme": track["motionScheme"]}}
        place = component + "/" + name
        if place in {todo!r}:
            entry["status"] = "not-implemented"
        elif place in {broken!r}:
            entry.update(status="failed", message="the scene has a QML warning")
        elif place in {skipped!r}:
            entry.update(status="skipped", message="needs the clipboard")
        elif place not in {silenced!r}:
            entry["status"] = "captured"
            shutil.copytree(os.path.join({made!r}, component, name),
                            os.path.join(values["--out"], component, name), dirs_exist_ok=True)
        if "status" in entry:
            captures.append(entry)
os.makedirs(values["--out"], exist_ok=True)
with open(os.path.join(values["--out"], "captures.series.json"), "w",
          encoding="utf-8") as handle:
    json.dump({{"schema": 1, "captures": captures}}, handle)
sys.exit({code!r})
"""

PLACES = ("switch/on.expressive", "switch/on.standard", "sheet/open.standard")


class ReportLinesTest(unittest.TestCase):
    """What the reports say about a part one side has alone and about a part's own lead-in."""

    def outlast(self, mode, reference_frame):
        return Outlast("dot", reference_frame, 1, 3, 8, 24, 432, 3, "r", mode)

    def test_a_part_the_candidate_shows_earlier(self):
        line = compare_series.outlast_line(self.outlast("earlier", 7), True)
        self.assertEqual(
            line, "dot: on the candidate alone in its frames 1 to 3, 8 to 24 ms after time "
            "zero, inside the 432 ms it may be there earlier than on the reference, which "
            "has it from its frame 7 on; these 3 frames are not compared")

    def test_a_part_the_candidate_loses_earlier(self):
        line = compare_series.outlast_line(self.outlast("shorter", 12), True)
        self.assertEqual(
            line, "dot: on the reference alone, beside the candidate's frames 1 to 3, 8 to "
            "24 ms after time zero, inside the 432 ms it may be gone earlier than on the "
            "reference, from whose frame 12 on that is; these 3 frames are not compared")

    def test_a_part_the_candidate_keeps_longer_reads_as_before(self):
        line = compare_series.outlast_line(self.outlast("longer", 20), False)
        self.assertEqual(
            line, "dot: on the candidate alone in its frames 1 to 3, 8 to 24 ms after frame "
            "0, inside the 432 ms it may last longer than on the reference; these 3 frames "
            "are compared with the reference's last values, of its frame 20")

    def test_a_jump_is_printed_with_both_steps_and_the_side_of_the_larger_one(self):
        jump = Jump("label", "y", 18, 14, 14, 112, 0.09, 0.077, 0.03, -0.058, 0.41, -0.78,
                    "reference")
        self.assertEqual(
            compare_series.jump_steps(jump),
            "candidate +0.410 lp (+0.030), reference -0.780 lp (-0.058): the reference's "
            "step is the larger one")
        even = jump._replace(candidate_step=0.05, reference_step=-0.05, larger="neither")
        self.assertIn("the two steps are equally large", compare_series.jump_steps(even))

    def test_the_lead_ins_of_parts_with_a_time_zero_of_their_own(self):
        scene = PartAlignment(False, 2, 0, 0, 2, 0, 80, 3)
        own = PartAlignment(True, 5, 0, 1, 5, 1, 76, 2)
        alignment = Alignment(True, 2, 0, 0, 80, 3, 2, 0, 84, 84, {"check": scene, "label": own})
        self.assertEqual(
            compare_series.part_alignment_lines(alignment),
            ["Lead-in of the part label, its own: reference 5 frames, candidate 0 frames; "
             "shift of the candidate +1 frame; 76 frames compared, from reference frame 5 and "
             "candidate frame 1 on, 2 of them after the reference's last frame"])
        alone = Alignment(True, 2, 0, 0, 80, 3, 2, 0, 84, 84, {"check": scene})
        self.assertEqual(compare_series.part_alignment_lines(alone), [])


class BatchTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = folder.name
        self.out = self.path("out")
        self.reference = self.path("reference")
        self.log = self.path("calls.log")

    def path(self, *names):
        return os.path.join(self.root, *names)

    def series(self, root, place, xs=None, **arguments):
        """Writes the series of `place` (<component>/<scene>.<scheme>) below `root`."""
        scene, _, scheme = place.rpartition(".")
        if xs is None:
            xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
        return write_series(self.path(root, *place.split("/")), thumb_boxes(xs), scene=scene,
                            scheme=scheme, **arguments)

    def originals(self, places=PLACES):
        """The original's series below "compose" and their tracks below "reference"."""
        for place in places:
            self.series("compose", place, course(ease, FRAMES, 8.0, 20.0, lead_in=3),
                        source="compose")
        return run("--write-tracks", self.path("compose"), "--to", self.reference)

    def candidates(self, root="qt", places=PLACES, displaced=()):
        for place in places:
            xs = course(ease, FRAMES, 8.0, 20.0, lead_in=1)
            if place in displaced:
                xs[12] -= 3.0
            self.series(root, place, xs)
        return self.path(root)

    def compare(self, *arguments):
        return run("--reference-root", self.reference, "--out", self.out, *arguments)

    def summary(self):
        with open(os.path.join(self.out, "report.json"), encoding="utf-8") as handle:
            return json.load(handle)

    def markdown(self):
        with open(os.path.join(self.out, "report.md"), encoding="utf-8") as handle:
            return handle.read()

    def program(self, code=0, silent=False, todo=(), broken=(), skipped=(), silenced=()):
        path = self.path("fake_capture")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(FAKE_CAPTURE.format(
                python=sys.executable, log=self.log, code=code, silent=silent,
                todo=tuple(todo), broken=tuple(broken), skipped=tuple(skipped),
                silenced=tuple(silenced), made=self.path("made")))
        os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
        return path

    def calls(self):
        with open(self.log, encoding="utf-8") as handle:
            return [json.loads(line) for line in handle]

    def verdicts(self):
        return {entry["id"]: entry["verdict"] for entry in self.summary()["pairs"]}

    def test_an_error_while_comparing_one_pair_fails_that_pair_and_the_run_goes_on(self):
        self.originals()
        root = self.candidates()
        compare_pair = compare_series.compare_pair

        def failing(reference_path, *arguments, **options):
            if "on.standard" in reference_path:
                raise TypeError("unsupported operand type(s) for -: 'float' and 'NoneType'")
            return compare_pair(reference_path, *arguments, **options)

        with unittest.mock.patch.object(compare_series, "compare_pair", failing):
            code, out, err = self.compare("--candidate-root", root)
        self.assertEqual(code, 1)
        verdicts = self.verdicts()
        self.assertEqual(verdicts["switch/on.standard"], "failed")
        self.assertEqual(sorted(set(verdicts.values())), ["failed", "passed"])
        self.assertEqual(list(verdicts.values()).count("failed"), 1)
        entry = [e for e in self.summary()["pairs"] if e["id"] == "switch/on.standard"][0]
        self.assertEqual(entry["worst"], "an error of the comparison, TypeError: unsupported "
                         "operand type(s) for -: 'float' and 'NoneType'")
        self.assertIn("switch/on.standard  failed", out)

    def test_write_tracks_writes_one_track_per_series_and_names_tracks_without_series(self):
        stale = self.path("reference", "slider", "drag.standard")
        os.makedirs(stale)
        with open(os.path.join(stale, "track.json"), "w", encoding="utf-8") as handle:
            handle.write("{}")
        kept = self.path("reference", "switch", "on.expressive", "expectations.json")
        os.makedirs(os.path.dirname(kept))
        with open(kept, "w", encoding="utf-8") as handle:
            handle.write('{"tolerances": {"jump": 0.04}}')
        code, out, err = self.originals()
        self.assertEqual((code, err), (0, ""))
        for place in PLACES:
            with open(self.path("reference", *place.split("/"), "track.json"),
                      encoding="utf-8") as handle:
                track = json.load(handle)
            self.assertEqual(f"{track['scene']}.{track['motionScheme']}", place)
            self.assertEqual(len(track["parts"]["thumb"]["x"]), FRAMES)
            self.assertIn(f"written  {place}", out)
        with open(kept, encoding="utf-8") as handle:
            self.assertEqual(handle.read(), '{"tolerances": {"jump": 0.04}}')
        self.assertIn("no series  slider/drag.standard", out)
        self.assertTrue(os.path.exists(os.path.join(stale, "track.json")))
        self.assertIn("3 tracks written", out)

    def test_write_tracks_stops_before_writing_when_a_series_is_broken(self):
        self.series("compose", "switch/on.expressive")
        broken = self.series("compose", "switch/on.standard")
        os.remove(os.path.join(broken, "frame_0003.png"))
        code, _, err = run("--write-tracks", self.path("compose"), "--to", self.reference)
        self.assertEqual(code, 2)
        self.assertIn("frame_0003.png is missing", err)
        self.assertFalse(os.path.exists(self.reference))
        code, _, err = run("--write-tracks", self.path("nothing"), "--to", self.reference)
        self.assertEqual(code, 2)
        self.assertIn("nothing", err)

    def test_write_tracks_refuses_a_series_that_is_not_where_its_header_says(self):
        self.series("compose", "switch/on.expressive")
        os.rename(self.path("compose", "switch"), self.path("compose", "toggle"))
        code, _, err = run("--write-tracks", self.path("compose"), "--to", self.reference)
        self.assertEqual(code, 2)
        self.assertIn("toggle/on.expressive", err)
        self.assertIn("switch/on", err)

    def stamp(self, place, versions):
        """Writes a "versions" block into the header of the original's series of `place`."""
        path = self.path("compose", *place.split("/"), "series.json")
        with open(path, encoding="utf-8") as handle:
            header = json.load(handle)
        header["versions"] = versions
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(header, handle)

    def test_write_tracks_refuses_series_of_different_versions(self):
        for place in PLACES:
            self.series("compose", place, source="compose")
            self.stamp(place, {"composeMaterial3": "1.5.0"})
        self.assertEqual(run("--write-tracks", self.path("compose"), "--to", self.reference)[0], 0)
        self.stamp(PLACES[2], {"composeMaterial3": "1.4.0"})
        os.remove(self.path("reference", "switch", "on.standard", "track.json"))
        code, _, err = run("--write-tracks", self.path("compose"), "--to", self.reference)
        self.assertEqual(code, 2)
        self.assertIn("the series are not of the same versions", err)
        self.assertRegex(err, r'\{"composeMaterial3": "1.4.0"\}: sheet/open.standard')
        self.assertRegex(
            err, r'\{"composeMaterial3": "1.5.0"\}: switch/on.expressive, switch/on.standard')
        self.assertFalse(os.path.exists(
            self.path("reference", "switch", "on.standard", "track.json")))
        # a series without the block is another version as well
        self.stamp(PLACES[2], None)
        code, _, err = run("--write-tracks", self.path("compose"), "--to", self.reference)
        self.assertEqual(code, 2)
        self.assertIn("null: sheet/open.standard", err)

    def test_the_reports_of_a_pair_that_is_not_compared_any_more_are_removed(self):
        self.originals()
        candidates = self.candidates(displaced=("switch/on.standard",))
        self.assertEqual(self.compare("--candidate-root", candidates)[0], 1)
        folder = os.path.join(self.out, "switch", "on.standard")
        self.assertEqual(sorted(os.listdir(folder)),
                         ["report.json", "report.md", "sheet_0012.png"])
        shutil.rmtree(self.path("qt", "switch", "on.standard"))
        self.series("qt", PLACES[0], step_ms=16)
        self.assertEqual(self.compare("--candidate-root", candidates)[0], 1)
        self.assertEqual(self.verdicts(), {"sheet/open.standard": "passed",
                                           "switch/on.expressive": "failed",
                                           "switch/on.standard": "not-captured"})
        self.assertEqual(os.listdir(folder), [])
        self.assertEqual(os.listdir(os.path.join(self.out, "switch", "on.expressive")), [])
        self.assertIsNone(self.summary()["pairs"][2]["report"])

    def test_a_batch_that_cannot_start_removes_the_summary_of_an_earlier_run(self):
        self.originals()
        candidates = self.candidates()
        self.assertEqual(self.compare("--candidate-root", candidates)[0], 0)
        self.assertTrue(os.path.exists(os.path.join(self.out, "report.md")))
        code, _, _ = self.compare("--candidate-root", candidates, "--only", "slider/*")
        self.assertEqual(code, 2)
        self.assertFalse(os.path.exists(os.path.join(self.out, "report.md")))
        self.assertFalse(os.path.exists(os.path.join(self.out, "report.json")))

    def test_a_summary_that_cannot_be_written_is_exit_code_2_with_a_message(self):
        self.originals()
        candidates = self.candidates()
        os.makedirs(os.path.join(self.out, "report.json", "in_the_way"))
        code, _, err = self.compare("--candidate-root", candidates)
        self.assertEqual(code, 2)
        self.assertIn("compare_series.py: error: ", err)
        self.assertIn("report.json", err)

    def test_expectations_that_are_not_valid_fail_their_pair(self):
        self.originals()
        candidates = self.candidates()
        with open(self.path("reference", "switch", "on.expressive", "expectations.json"), "w",
                  encoding="utf-8") as handle:
            json.dump({"tolerances": {"absolute": 100}}, handle)
        code, out, _ = self.compare("--candidate-root", candidates)
        self.assertEqual(code, 1)
        self.assertRegex(out, r"(?m)^switch/on.expressive  failed  .*needs a non-empty reason")

    def test_every_pair_is_compared_into_its_own_folder(self):
        self.originals()
        code, out, err = self.compare("--candidate-root", self.candidates())
        self.assertEqual((code, err), (0, ""))
        for place in PLACES:
            self.assertRegex(out, rf"(?m)^{place}  passed  0 deviations, 0 jumps  \S")
            folder = os.path.join(self.out, *place.split("/"))
            self.assertTrue(os.path.exists(os.path.join(folder, "report.md")))
            with open(os.path.join(folder, "report.json"), encoding="utf-8") as handle:
                self.assertTrue(json.load(handle)["passed"])
        self.assertIn("3 passed, 0 deviation, 0 not-captured, 0 not-implemented, 0 failed", out)
        summary = self.summary()
        self.assertTrue(summary["passed"])
        self.assertEqual([entry["id"] for entry in summary["pairs"]], sorted(PLACES))
        self.assertEqual(summary["pairs"][0]["report"], "sheet/open.standard/report.md")
        markdown = self.markdown()
        self.assertIn("Result: passed", markdown)
        self.assertIn("| switch/on | expressive | passed | 0 | 0 |", markdown)

    def test_a_deviation_in_one_pair_fails_the_run(self):
        self.originals()
        candidates = self.candidates(displaced=("switch/on.standard",))
        code, out, _ = self.compare("--candidate-root", candidates)
        self.assertEqual(code, 1)
        self.assertRegex(
            out, r"(?m)^switch/on.standard  deviation  1 deviation, 1 jump  thumb\.x: ")
        self.assertEqual(self.verdicts(), {"sheet/open.standard": "passed",
                                           "switch/on.expressive": "passed",
                                           "switch/on.standard": "deviation"})
        self.assertTrue(os.path.exists(
            os.path.join(self.out, "switch", "on.standard", "sheet_0012.png")))
        markdown = self.markdown()
        self.assertIn("Result: FAILED", markdown)
        self.assertRegex(markdown,
                         r"\| switch/on \| standard \| deviation \| 1 \| 1 \| thumb\.x: ")

    def test_a_missing_candidate_series_is_not_captured(self):
        self.originals()
        candidates = self.candidates(places=PLACES[:2])
        code, out, _ = self.compare("--candidate-root", candidates)
        self.assertEqual(code, 1)
        self.assertRegex(out, r"(?m)^sheet/open.standard  not-captured  ")
        self.assertEqual(self.verdicts()["sheet/open.standard"], "not-captured")
        self.assertIn("1 not-captured", out)

    def test_a_pair_that_does_not_fit_fails_and_the_others_are_compared(self):
        self.originals()
        candidates = self.candidates(places=PLACES[1:])
        self.series("qt", PLACES[0], step_ms=16)
        code, out, _ = self.compare("--candidate-root", candidates)
        self.assertEqual(code, 1)
        self.assertRegex(out, r"(?m)^switch/on.expressive  failed  .*stepMs: reference 8")
        self.assertEqual(sorted(self.verdicts().values()), ["failed", "passed", "passed"])

    def test_only_selects_pairs_by_scene_with_or_without_the_scheme(self):
        self.originals()
        candidates = self.candidates()
        for glob, expected in (("switch/*", PLACES[:2]), ("switch/on", PLACES[:2]),
                               ("*.standard", PLACES[1:]), ("sheet/open.standard", PLACES[2:])):
            with self.subTest(glob=glob):
                code, _, _ = self.compare("--candidate-root", candidates, "--only", glob)
                self.assertEqual(code, 0)
                self.assertEqual(sorted(self.verdicts()), sorted(expected))
        code, _, err = self.compare("--candidate-root", candidates, "--only", "slider/*")
        self.assertEqual(code, 2)
        self.assertIn("slider/*", err)

    def test_the_reference_root_may_hold_series_directories(self):
        self.originals()
        code, _, _ = run("--reference-root", self.path("compose"), "--candidate-root",
                         self.candidates(), "--out", self.out)
        self.assertEqual(code, 0)
        self.assertEqual(len(self.verdicts()), 3)

    def test_expectations_beside_a_track_are_used(self):
        self.originals()
        candidates = self.candidates(places=PLACES[1:])
        self.series("qt", PLACES[0], [x + 2.0 for x in course(ease, FRAMES, 8.0, 20.0)])
        self.assertEqual(self.compare("--candidate-root", candidates)[0], 1)
        with open(self.path("reference", "switch", "on.expressive", "expectations.json"), "w",
                  encoding="utf-8") as handle:
            json.dump({"thumb.x": {"mode": "normalized", "reason": "inset"}}, handle)
        self.assertEqual(self.compare("--candidate-root", candidates)[0], 0)

    def test_the_capture_program_is_run_first_and_its_series_are_compared(self):
        self.originals()
        self.candidates(root="made")
        scenes = self.path("scenes")
        code, out, err = self.compare("--capture", self.program(), "--scenes", scenes)
        self.assertEqual((code, err), (0, ""))
        qt = os.path.join(self.out, "qt")
        self.assertEqual(self.calls(),
                         [["--series", self.reference, "--scenes", scenes,
                           "--font-dir", FONTS, "--out", qt]])
        self.assertEqual(set(self.verdicts().values()), {"passed"})
        self.assertEqual(self.summary()["captureRun"], {"exitCode": 0})
        self.assertTrue(os.path.exists(os.path.join(qt, "switch", "on.standard", "series.json")))

    def test_the_fonts_that_are_named_are_passed_on_to_the_capture_program(self):
        self.originals()
        self.candidates(root="made")
        fonts = self.path("fonts")
        code, _, _ = self.compare("--capture", self.program(), "--scenes", self.path("scenes"),
                                  "--font-dir", fonts)
        self.assertEqual(code, 0)
        [call] = self.calls()
        self.assertEqual(call[call.index("--font-dir") + 1], fonts)

    def test_the_fonts_of_the_pictures_are_there(self):
        self.assertIn("Roboto-Regular.ttf", os.listdir(FONTS))

    def test_only_is_passed_on_to_the_capture_program(self):
        self.originals()
        self.candidates(root="made")
        code, _, _ = self.compare("--capture", self.program(), "--scenes", self.path("scenes"),
                                  "--only", "switch/*")
        self.assertEqual(code, 0)
        self.assertEqual(self.calls()[0][-2:], ["--only", "switch/*"])
        self.assertEqual(sorted(self.verdicts()), sorted(PLACES[:2]))

    def test_a_scene_that_is_not_implemented_is_listed_and_does_not_fail(self):
        self.originals()
        self.candidates(root="made")
        code, out, _ = self.compare("--capture", self.program(todo=PLACES[2:]),
                                    "--scenes", self.path("scenes"))
        self.assertEqual(code, 0)
        self.assertRegex(out, r"(?m)^sheet/open.standard  not-implemented")
        self.assertIn("2 passed, 0 deviation, 0 not-captured, 1 not-implemented, 0 failed", out)
        self.assertIn("| sheet/open | standard | not-implemented |", self.markdown())
        self.assertTrue(self.summary()["passed"])

    def test_failed_skipped_and_unmentioned_captures_fail_with_their_messages(self):
        self.originals()
        self.candidates(root="made")
        program = self.program(code=1, broken=PLACES[:1], skipped=PLACES[1:2],
                               silenced=PLACES[2:])
        code, out, _ = self.compare("--capture", program, "--scenes", self.path("scenes"))
        self.assertEqual(code, 1)
        self.assertRegex(out, r"(?m)^switch/on.expressive  failed  the scene has a QML warning")
        self.assertRegex(out, r"(?m)^switch/on.standard  failed  skipped: needs the clipboard")
        self.assertRegex(out, r"(?m)^sheet/open.standard  failed  no result from the capture")
        self.assertIn("the capture program ended with exit code 1", out)
        self.assertEqual(self.summary()["captureRun"], {"exitCode": 1})

    def test_an_exit_code_of_the_capture_program_fails_a_run_that_compares_well(self):
        self.originals()
        self.candidates(root="made")
        code, _, _ = self.compare("--capture", self.program(code=1),
                                  "--scenes", self.path("scenes"))
        self.assertEqual(code, 1)
        self.assertEqual(set(self.verdicts().values()), {"passed"})
        self.assertIn("Result: FAILED", self.markdown())

    def test_exit_code_2_of_the_capture_program_stops_the_run(self):
        self.originals()
        self.candidates(root="made")
        scenes = self.path("scenes")
        self.assertEqual(self.compare("--capture", self.program(), "--scenes", scenes)[0], 0)
        code, out, err = self.compare("--capture", self.program(code=2, silent=True),
                                      "--scenes", scenes)
        self.assertEqual(code, 1)
        self.assertIn("exit code 2", err)
        self.assertIn("nothing was compared", err)
        self.assertNotIn("switch/on.expressive  ", out)
        # the summary of the earlier run must not stand as this run's
        self.assertFalse(os.path.exists(os.path.join(self.out, "report.json")))
        self.assertFalse(os.path.exists(os.path.join(self.out, "report.md")))

    def test_a_capture_program_that_cannot_be_started_is_an_error(self):
        self.originals()
        code, _, err = self.compare("--capture", self.path("no_such_program"),
                                    "--scenes", self.path("scenes"))
        self.assertEqual(code, 2)
        self.assertIn("cannot start the capture program", err)

    def test_wrong_combinations_of_arguments_end_with_exit_code_2(self):
        self.originals()
        candidates = self.candidates()
        single = self.path("qt", "switch", "on.expressive")
        batch = ["--reference-root", self.reference, "--candidate-root", candidates,
                 "--out", self.out]
        cases = (
            ["--reference-root", self.reference, "--out", self.out],
            ["--reference-root", self.reference, "--candidate-root", candidates],
            ["--candidate-root", candidates, "--out", self.out],
            batch + ["--capture", self.program(), "--scenes", self.path("scenes")],
            ["--reference-root", self.reference, "--out", self.out, "--capture", self.program()],
            batch + ["--scenes", self.path("scenes")],
            batch + ["--font-dir", self.path("fonts")],
            batch + ["--candidate", single],
            batch + ["--expectations", self.path("e.json")],
            ["--reference", single, "--candidate", single, "--out", self.out, "--only", "*"],
            ["--write-tracks", self.path("compose")],
            ["--to", self.reference],
            ["--write-tracks", self.path("compose"), "--to", self.reference, "--out", self.out],
            ["--reference-root", self.path("nowhere"), "--candidate-root", candidates,
             "--out", self.out],
        )
        for arguments in cases:
            with self.subTest(arguments=arguments[-3:]):
                code, _, err = run(*arguments)
                self.assertEqual(code, 2)
                self.assertIn("compare_series.py: error: ", err)
        self.assertFalse(os.path.exists(self.out))

    def test_the_manual_names_every_option(self):
        for option in ("--reference", "--candidate", "--out", "--expectations", "--no-align",
                       "--write-track", "--write-tracks", "--to", "--reference-root",
                       "--candidate-root", "--only", "--capture", "--scenes",
                       "--font-dir"):
            self.assertIn(option + " ", compare_series.__doc__, option)


if __name__ == "__main__":
    unittest.main()
