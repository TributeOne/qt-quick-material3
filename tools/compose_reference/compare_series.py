#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Compares the motion of a Qt Quick scene with the original's, from two series of pictures.

Both sides play one scene with a stopped clock in fixed steps and write one picture per step.
This program measures where the scene's parts are in every picture and compares the two
courses. It does not make the pictures.

Usage:
  one pair:
    python3 tools/compose_reference/compare_series.py --reference DIR_OR_TRACK --candidate DIR
                                                      --out DIR [--expectations FILE]
                                                      [--no-align]
  everything:
    python3 tools/compose_reference/compare_series.py --reference-root DIR --out DIR
                                (--candidate-root DIR |
                                 --capture PROGRAM --scenes DIR [--font-dir DIR])
                                [--only GLOB] [--no-align]
  the tracks of the original:
    python3 tools/compose_reference/compare_series.py --write-tracks SERIES_ROOT --to DIR
    python3 tools/compose_reference/compare_series.py --write-track FILE
                                                      (--reference DIR | --candidate DIR)

  --reference DIR_OR_TRACK  the original: a series directory, or the track file written from
                            one (the original's pictures are not kept, its tracks are)
  --candidate DIR           the Qt side: a series directory
  --out DIR                 where the reports and the sheets go; made when missing
  --expectations FILE       the deliberate differences of this scene and scheme. Without it,
                            the file expectations.json beside the reference is used when
                            there is one: in the series directory, or in the directory of
                            the track file.
  --no-align                compare frame i with frame i instead of from each side's time zero

  --reference-root DIR      compare every <component>/<scene>.<scheme>/ below DIR that holds
                            a track.json (or, without one, a series.json with its pictures)
                            with the series at the same place below the candidate root. Each
                            takes the expectations.json beside it. The checked-in tracks are
                            in tools/compose_reference/reference.
  --candidate-root DIR      the Qt series, as the capture program wrote them
  --only GLOB               only the places that match: the glob is tried on
                            <component>/<scene>.<scheme> and on <component>/<scene>, so
                            'switch/*', 'switch/on' and '*.standard' all select. The capture
                            program gets the same glob and tries it on <component>/<scene>
                            only: with --capture, a glob that names a scheme captures nothing.
  --capture PROGRAM         run the capture program first, once:
                              PROGRAM --series REFERENCE_ROOT --scenes DIR
                                      --font-dir DIR --out OUT/qt [--only GLOB]
                            and compare with what it wrote to OUT/qt. Its result list
                            OUT/qt/captures.series.json says what became of every track.
                            When the program ends with exit code 2 it could not start: the
                            run stops there with exit code 1, compares nothing and removes
                            the summary of an earlier run.
  --scenes DIR              the Qt scenes, handed to the capture program
                            (tools/compose_reference/scenes)
  --font-dir DIR            the fonts, handed to the capture program (default
                            tools/golden/fonts). The original's texts are in Roboto; without
                            its files the system would draw them in a font of its own.

  --write-tracks SERIES_ROOT  measure every <component>/<scene>.<scheme>/ with a series.json
                            below SERIES_ROOT and write its track to the same place below
                            --to. Nothing is written when one of the series cannot be read
                            or does not lie where its header says, or when their "versions"
                            blocks are not all the same (series left from an older pin
                            would otherwise become checked-in tracks). An expectations.json
                            beside a track is left alone. Tracks below --to that have no
                            series are named and left as they are.
  --to DIR                  the root the tracks go to (tools/compose_reference/reference)
  --write-track FILE        measure the one series that is named, with --reference or with
                            --candidate, write its track to FILE and do nothing else

Inputs:
  A series directory (m3series/series.py has the format):
      series.json                 scene, motionScheme, source, stepMs, frames, dpr, size, and
                                  the parts with their marker colors
                                  Two more fields of the original's header are carried into
                                  its track and read by the capture program: "gesture", the
                                  way of a finger played before frame 0 and lifted as the
                                  trigger, and "still": true, a scene that is expected to
                                  stand still (m3series/series.py).
      frame_0000.png, ...         one picture per step, size * dpr device pixels each
  A track file: the header of series.json and, in each part, the lists x, y, width, height.
  An expectations file (m3series/compare.py has the format and the modes):
      {"thumb.x": {"mode": "normalized", "reason": "..."},
       "track.width": {"mode": "skip", "reason": "..."},
       "indicator.presence": {"mode": "longer", "untilMs": 248, "reason": "..."},
       "tolerances": {"absolute": 1.0, "reason": "..."}}
    A quantity's mode is all (the default), normalized, normalized-clamped (the
    reference's progress kept between 0 and 1, for a port that does not go beyond its end on
    purpose) or skip; a skipped quantity with "timeFrame": true is still compared by when it
    begins to change and from when on it rests, and with "restsAtMs": N its rest is judged
    against N ms after time zero, where the candidate is expected to rest, in the place of
    the reference's rest. "shift": -1, 0 or 1 in an entry states the frames the candidate
    of that part is compared later, in the place of the search of step 2; the reports
    name the entry.
    A part that one side has alone is an absence whatever of its box is skipped.
    "<part>.presence" has the modes longer, earlier (the candidate shows the part before
    the reference does) and shorter (the candidate is without it before the reference is),
    each bounded by untilMs after time zero.
    "<part>.presence" lets the candidate show a part for longer than the reference does, up
    to untilMs after time zero, in the frames that follow the reference's last one with the
    part. These frames are printed with their number and compared with the reference's last
    values: the values in mode all, and in every mode but skip the steps, each against
    the candidate's own step before it. In a frame it has alone, with "longer" and with
    "earlier", the width and the height of a part of which nothing is more than one of the 255
    steps of a channel from the ground are not judged: 8 bits do not give them there. The
    pictures say that, not the expectations (m3series/compare.py, "Faint").
    "tolerances" replaces defaults (absolute 0.5, normalized 0.02, jump 0.05, travel 1.0,
    leadIn 2) and needs its reason like every other entry; the reports print it.

What is done:
  1. Measuring (m3series/measure.py): in every frame, for every part, the box of the pixels
     close to the part's marker color: its centre x and y, its width and its height in logical
     pixels; a part that is not in a frame is absent there.
  2. Alignment, unless --no-align, in two steps. On each side, time zero is the frame before
     the first one that differs from frame 0 by more than half a device pixel; the frames
     before it are that side's lead-in. Then the candidate is tried one frame earlier and one
     frame later as well, and the shift is kept with which the normalized courses fit best
     (0 unless another is better), because a slow start crosses the threshold a frame
     earlier on the side that travels further. The lead-ins and the shift are reported.
     The reference's lead-in is the original's own latency after the trigger, so a candidate
     that starts earlier is no finding; one that starts more than `leadIn` frames later than
     the reference is a deviation ("the candidate starts N frames (M ms) later after the
     trigger than the reference"), and its motion is compared all the same. The two sides
     are compared from there on, over the frames both have: the numbers of frames may
     differ. With --no-align the lead-ins are not known and not judged.
     A part whose first motion on the reference lies `leadIn` frames or more after the
     scene's has a lead-in of its own, on both sides: it is compared from its own first
     motion, the reports print its lead-ins, and it is judged for a late start by itself.
  3. Comparing (m3series/compare.py), per part and quantity:
       absolute     the largest |candidate - reference| in logical pixels
       normalized   the largest difference of the progress, each side's value taken from its
                    first compared value on as a share of its own way (last compared value
                    - first), or, where the reference's way is not above `travel` (it goes
                    out and comes back), of its own range (highest - lowest); only for a
                    quantity whose reference has a range above `travel`
       jumps        the frames in which the candidate's step of progress differs from the
                    reference's by more than the limit: what a sudden jump on one side is
     Every limit is its tolerance plus the floor of one device pixel of the reference
     (1 / dpr logical pixels, as a share of the reference's way or range, as the progress,
     for normalized and jumps),
     since the original places parts on whole device pixels. The limits used are printed.
     A part that one side has in a frame and the other has not is reported with its frames.
     A reference whose header says "still": true is of a scene that is expected to stand
     still: two sides that rest pass, and a candidate that moves is the deviation "the
     scene is expected to stand still ..., the candidate moves from frame N on".
  4. The ends. The compared frames have to reach the reference's last moving frame: a
     candidate that starts too late or ends too early for that is a deviation. Frames of the
     candidate after the reference's last one (its tail) are compared with the reference held
     at its last values, and their number is printed; that needs a reference that rests in
     its last 3 frames, and a tail after one that does not is a deviation ("record a longer
     duration").

Verdicts, per part and quantity:
  passed      inside the limits, no jump
  deviation   outside a limit, a jump, or nothing that could be compared
  skipped     the expectations say "skip"; the reason is printed

Verdicts of a pair, with --reference-root:
  passed           every quantity passed or is skipped, no part is absent on one side
  deviation        anything else that was compared
  not-captured     without --capture: the candidate root has no series at that place
  not-implemented  with --capture: the capture program has no such scene yet; does not fail
  failed           the pair could not be compared (unreadable, not two plays of the same
                   thing, or an error of the comparison itself, which is named and does not
                   end the run), or the capture program reported a failure, skipped the
                   capture or did not mention the track at all ("no result")

Output of one pair:
  The numbers of frames, the lead-ins and the shift; one line per part and quantity: verdict
  and the number that is worst against its limit; then the jumps, the frames in which a size
  is not judged, the absent parts and the totals.
  OUT/report.md        the same as a table, the limits and the reasons of the
                       expectations, the jumps with the frame numbers of both sides and the
                       time in ms since time zero
  OUT/report.json      every number, the two tracks included
  OUT/sheet_NNNN.png   one per reported candidate frame NNNN (a jump's first frame, the frame
                       of a number outside its limit, the first frame of an absence): the
                       frames from two before to two after it, the reported one marked by a
                       bar, in three rows: candidate, reference, difference (the reference in
                       grey, different pixels red). The reference's row holds the frames at
                       the same time since time zero. Against a track file there are no
                       reference pictures, and the sheet has the candidate's row only.
  The reports and sheets of an earlier run in OUT are removed before the pair is looked at,
  also when the run then cannot start.

Output with --reference-root:
  One line per pair: place, verdict, the numbers of deviations (quantities outside their
  limits, absent parts, a side that never moves) and of jumps, and the worst line (of a pair
  that passed: the quantity closest to its limit); then the totals.
  OUT/<component>/<scene>.<scheme>/   the reports and sheets of that pair, as above; those
                                      of an earlier run are removed for every selected pair,
                                      also for one that is not compared this time
  OUT/report.md, OUT/report.json      the summary of the run, the same as a table; the one
                                      of an earlier run is removed first

Exit code of one pair: 0 when everything is inside the limits, 1 for a deviation, a jump, an
absent part, a side that never moves while the other does, a candidate that starts too late
after the trigger or an end that is not compared (point 4), 2 when the run could not start:
wrong arguments, a series, track or expectations file that cannot be read or does not fit,
two series that are not two plays of the same thing (scene, motionScheme, stepMs, size, part
names, gesture, still), or a file in OUT that cannot be removed or written. Nothing is
written to OUT then.
Exit code with --reference-root: 0 only when no pair deviated, failed or was not captured and
the capture program ended with 0; 1 otherwise; 2 for wrong arguments, a root without a track
or series that matches, or a capture program that cannot be started. --write-tracks and
--write-track end with 0, or with 2 when nothing was written.
"""

import argparse
import fnmatch
import json
import os
import re
import subprocess
import sys

from m3series.compare import (
    TOLERANCE_KEYS, compare_tracks, gesture_points, load_expectations, parse_expectations)
from m3series.measure import FAINT, measure_series
from m3series.series import HEADER_FILE, load_series, load_track, write_track
from m3series.sheet import make_sheet

from m3compare.png import write_png

EXPECTATIONS_FILE = "expectations.json"
TRACK_FILE = "track.json"
CAPTURES_FILE = "captures.series.json"  # the capture program's result list
VERDICTS = ("passed", "deviation", "skipped")  # of a part's quantity
BATCH_VERDICTS = ("passed", "deviation", "not-captured", "not-implemented", "failed")
BATCH_OPTIONS = ("reference_root", "candidate_root", "only", "capture", "scenes",
                 "font_dir")
FONT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                        "golden", "fonts")
NO_RESULT = "no result from the capture program"
CAPTURE_CANNOT_START = 2  # the capture program's exit code when it could not start
SHEET_REACH = 2  # frames before and after the reported one on a sheet
_SHEET = re.compile(r"sheet_\d{4}\.png")


class UsageError(Exception):
    """Ends the run with exit code 2."""


def parse_arguments(arguments=None):
    parser = argparse.ArgumentParser(
        description="Compares the motion of a Qt Quick scene with the original's, from two "
                    "series of pictures.",
        epilog="The module docstring of compare_series.py is the manual.")
    parser.add_argument("--reference", metavar="DIR_OR_TRACK",
                        help="the original: a series directory or a track file")
    parser.add_argument("--candidate", metavar="DIR", help="the Qt side: a series directory")
    parser.add_argument("--expectations", metavar="FILE",
                        help="the deliberate differences (default: expectations.json beside "
                             "the reference, when there is one)")
    parser.add_argument("--out", metavar="DIR", help="where the reports and the sheets go")
    parser.add_argument("--no-align", action="store_true",
                        help="compare frame i with frame i")
    parser.add_argument("--write-track", metavar="FILE",
                        help="measure the one series named and write its track, nothing else")
    parser.add_argument("--write-tracks", metavar="SERIES_ROOT",
                        help="measure every series below this root and write its track below "
                             "--to")
    parser.add_argument("--to", metavar="REFERENCE_ROOT",
                        help="where --write-tracks writes the tracks")
    parser.add_argument("--reference-root", metavar="DIR",
                        help="compare every track or series below this root")
    parser.add_argument("--candidate-root", metavar="DIR",
                        help="the Qt series, at the same places as below --reference-root")
    parser.add_argument("--only", metavar="GLOB",
                        help="with --reference-root: only the scenes whose id matches")
    parser.add_argument("--capture", metavar="PROGRAM",
                        help="with --reference-root: run this capture program first; its "
                             "series go to OUT/qt")
    parser.add_argument("--scenes", metavar="DIR",
                        help="the Qt scenes, handed to the capture program")
    parser.add_argument("--font-dir", metavar="DIR",
                        help="the fonts, handed to the capture program (default: "
                             "tools/golden/fonts)")
    return parser.parse_args(arguments)


def _plural(count, word):
    return f"{count} {word}{'' if count == 1 else 's'}"


def _check_json(check):
    if check is None:
        return None
    return {"value": check.value, "limit": check.limit, "passed": check.passed,
            "referenceFrame": check.reference_frame, "candidateFrame": check.candidate_frame,
            "timeMs": check.time_ms}


def _time_frame_json(frame):
    if frame is None:
        return None
    return {"passed": frame.passed, "limit": frame.limit,
            "reference": {"first": frame.reference_first, "rest": frame.reference_rest},
            "candidate": {"first": frame.candidate_first, "rest": frame.candidate_rest},
            "firstLater": frame.first_later, "restLater": frame.rest_later,
            "restsAtMs": frame.rest_stated_ms, "restOff": frame.rest_off}


def report_json(reference, candidate, comparison, expectations, info):
    """Everything of one comparison as a dict for report.json."""
    alignment = comparison.alignment
    return {
        "passed": comparison.passed,
        "scene": candidate.scene, "motionScheme": candidate.motion_scheme,
        "stepMs": candidate.step_ms, "size": list(candidate.size),
        "reference": {"path": info["reference"], "kind": info["kind"],
                      "scene": reference.scene, "motionScheme": reference.motion_scheme,
                      "source": reference.source, "dpr": reference.dpr,
                      "frames": reference.frames},
        "candidate": {"path": info["candidate"], "source": candidate.source,
                      "dpr": candidate.dpr, "frames": candidate.frames},
        "expectations": {"file": info["expectations"]},
        "tolerances": {key: getattr(comparison.tolerances, field)
                       for key, field in TOLERANCE_KEYS.items()},
        "toleranceOverrides": dict(expectations.overrides),
        "toleranceReason": expectations.tolerance_reason,
        "floor": 1 / reference.dpr,
        "alignment": {
            "aligned": alignment.aligned, "shift": alignment.shift,
            "compared": alignment.length, "tail": alignment.tail,
            "reference": {"leadIn": alignment.reference_zero,
                          "firstFrame": alignment.reference_start},
            "candidate": {"leadIn": alignment.candidate_zero,
                          "firstFrame": alignment.candidate_start},
            "parts": {
                part: {"own": placed.own, "shift": placed.shift,
                       "shiftStatedBy": placed.stated or None,
                       "stagger": {"reference": placed.reference_stagger,
                                   "candidate": placed.candidate_stagger},
                       "compared": placed.length, "tail": placed.tail,
                       "reference": {"leadIn": placed.reference_zero,
                                     "firstFrame": placed.reference_start},
                       "candidate": {"leadIn": placed.candidate_zero,
                                     "firstFrame": placed.candidate_start}}
                for part, placed in alignment.parts.items()}},
        "problems": list(comparison.problems),
        "still": comparison.still,
        "gesture": reference.extra.get("gesture"),
        "quantities": [
            {"part": result.part, "quantity": result.quantity, "mode": result.mode,
             "reason": result.reason, "verdict": result.verdict, "worst": result.worst,
             "message": result.message, "referenceRange": result.reference_range,
             "candidateRange": result.candidate_range,
             "courseBy": result.course_by, "referenceWay": result.reference_way,
             "candidateWay": result.candidate_way,
             "normalizedMean": result.normalized_mean,
             "absolute": _check_json(result.absolute),
             "normalized": _check_json(result.normalized),
             "jumpLimit": result.jump_limit, "jumps": len(result.jumps),
             "timeFrame": _time_frame_json(result.time_frame)}
            for result in comparison.results],
        "jumps": [
            {"part": jump.part, "quantity": jump.quantity,
             "candidateFrame": jump.candidate_frame, "referenceFrame": jump.reference_frame,
             "lastCandidateFrame": jump.last_candidate_frame, "timeMs": jump.time_ms,
             "value": jump.value, "limit": jump.limit,
             "candidateStep": jump.candidate_step, "referenceStep": jump.reference_step,
             "candidateStepLp": jump.candidate_step_lp,
             "referenceStepLp": jump.reference_step_lp, "largerStep": jump.larger}
            for jump in comparison.jumps],
        "absences": [
            {"part": absence.part, "missingOn": absence.missing_on,
             "candidateFrame": absence.candidate_frame,
             "referenceFrame": absence.reference_frame,
             "lastCandidateFrame": absence.last_candidate_frame, "timeMs": absence.time_ms}
            for absence in comparison.absences],
        "presence": [
            {"part": part, "mode": entry.mode, "untilMs": entry.until_ms, "reason": entry.reason,
             "outlasts": [
                 {"candidateFrame": outlast.candidate_frame,
                  "lastCandidateFrame": outlast.last_candidate_frame,
                  "referenceFrame": outlast.reference_frame, "timeMs": outlast.time_ms,
                  "lastTimeMs": outlast.last_time_ms, "frames": outlast.frames}
                 for outlast in comparison.outlasts if outlast.part == part]}
            for part, entry in expectations.presence.items()],
        "notJudged": [
            {"part": entry.part, "quantities": list(entry.quantities),
             "candidateFrames": list(entry.frames), "reason": NOT_JUDGED}
            for entry in comparison.unsized],
        "sheets": list(info["sheets"]),
        "tracks": {"reference": reference.parts, "candidate": candidate.parts},
    }


def _cell(text):
    return str(text).replace("|", "\\|").replace("\n", " ")


def _row(*cells):
    return "| " + " | ".join(_cell(cell) for cell in cells) + " |"


def _lead_in(zero):
    return "never moves" if zero is None else _plural(zero, "frame")


def alignment_line(alignment, tolerances):
    """The line of the reports about the lead-ins and the limit for a late candidate."""
    if not alignment.aligned:
        return (f"Alignment: not aligned (--no-align), frame i is compared with frame i, "
                f"{_plural(alignment.length, 'frame')}")
    return (f"Lead-in: reference {_lead_in(alignment.reference_zero)}, candidate "
            f"{_lead_in(alignment.candidate_zero)}; shift of the candidate "
            f"{alignment.shift:+d} frame{'' if abs(alignment.shift) == 1 else 's'}; "
            f"{_plural(alignment.length, 'frame')} compared, from reference frame "
            f"{alignment.reference_start} and candidate frame {alignment.candidate_start} on; "
            f"a candidate may start {tolerances.lead_in:g} "
            f"frame{'' if tolerances.lead_in == 1 else 's'} later than the reference")


STILL_LINE = "Still: the scene is expected to stand still (\"still\" in the reference's header)"


def gesture_line(reference):
    """The line of the reports about the gesture that both sides played, or None without one."""
    points = gesture_points(reference)
    if points is None:
        return None
    return (f"Gesture: {_plural(len(points), 'point')} in {points[-1][0]:g} ms, the lift at "
            "the last one: " + ", ".join(json.dumps(point) for point in points))


def part_alignment_lines(alignment):
    """The lines of the reports about the parts that have a time zero of their own."""
    lines = []
    for part, placed in alignment.parts.items():
        if not placed.own and not placed.stated:
            continue
        shift = f"{placed.shift:+d} frame{'' if abs(placed.shift) == 1 else 's'}"
        if placed.stated:
            shift += f", stated by the expectation {placed.stated} and not searched"
        compared = (f"{_plural(placed.length, 'frame')} compared, from reference frame "
                    f"{placed.reference_start} and candidate frame {placed.candidate_start} "
                    f"on, {placed.tail} of them after the reference's last frame")
        if not placed.own:
            lines.append(f"Shift of the part {part}, which has the scene's time zero: the "
                         f"candidate {shift}; {compared}")
            continue
        line = (f"Lead-in of the part {part}, its own: reference "
                f"{_lead_in(placed.reference_zero)}, candidate "
                f"{_lead_in(placed.candidate_zero)}; shift of the candidate {shift}; "
                f"{compared}")
        if placed.reference_stagger is not None:
            line += ("; after the scene's first motion the part starts "
                     f"{_plural(placed.reference_stagger, 'frame')} later on the reference "
                     f"and {_plural(placed.candidate_stagger, 'frame')} later on the "
                     "candidate")
        lines.append(line)
    return lines


# "may <...> up to N ms after time zero <...> on the reference"
PRESENCE_WORDS = {"longer": ("last", "longer than"), "earlier": ("be there", "earlier than"),
                  "shorter": ("be gone", "earlier than")}


def outlast_line(outlast, aligned):
    """What the reports say about frames in which one side alone has a part, as the
    expectations allow it."""
    origin = "time zero" if aligned else "frame 0"
    if outlast.mode != "longer":
        frames = (f"frames {outlast.candidate_frame} to {outlast.last_candidate_frame}, "
                  f"{outlast.time_ms:g} to {outlast.last_time_ms:g} ms")
        if outlast.last_candidate_frame == outlast.candidate_frame:
            frames = f"frame {outlast.candidate_frame}, {outlast.time_ms:g} ms"
        compared = ("this frame is" if outlast.frames == 1
                    else f"these {outlast.frames} frames are")
        if outlast.mode == "earlier":
            return (f"{outlast.part}: on the candidate alone in its {frames} after {origin}, "
                    f"inside the {outlast.until_ms:g} ms it may be there earlier than on the "
                    f"reference, which has it from its frame {outlast.reference_frame} on; "
                    f"{compared} not compared")
        return (f"{outlast.part}: on the reference alone, beside the candidate's {frames} "
                f"after {origin}, inside the {outlast.until_ms:g} ms it may be gone earlier "
                f"than on the reference, from whose frame {outlast.reference_frame} on that "
                f"is; {compared} not compared")
    if outlast.last_candidate_frame == outlast.candidate_frame:
        frames = f"frame {outlast.candidate_frame}, {outlast.time_ms:g} ms"
    else:
        frames = (f"frames {outlast.candidate_frame} to {outlast.last_candidate_frame}, "
                  f"{outlast.time_ms:g} to {outlast.last_time_ms:g} ms")
    compared = ("this frame is" if outlast.frames == 1
                else f"these {outlast.frames} frames are")
    return (f"{outlast.part}: on the candidate alone in its {frames} after {origin}, inside "
            f"the {outlast.until_ms:g} ms it may last longer than on the reference; "
            f"{compared} compared with the reference's last values, of its frame "
            f"{outlast.reference_frame}")


def tail_line(alignment):
    """The line of the reports about the candidate's frames after the reference's last one."""
    return (f"Tail: {_plural(alignment.tail, 'frame')} of the candidate after the reference's "
            "last frame, compared with the reference at rest")


def frames_line(alignment, step_ms):
    """The line of the reports about the numbers of frames."""
    return (f"Frames: reference {alignment.reference_frames}, candidate "
            f"{alignment.candidate_frames}, {step_ms:g} ms apart")


def jump_steps(jump):
    """The two steps of a jump and whose is the larger one, as a text."""
    larger = ("the two steps are equally large" if jump.larger == "neither"
              else f"the {jump.larger}'s step is the larger one")
    return (f"candidate {jump.candidate_step_lp:+.3f} lp ({jump.candidate_step:+.3f}), "
            f"reference {jump.reference_step_lp:+.3f} lp ({jump.reference_step:+.3f}): "
            f"{larger}")


# Why a size is not judged in a frame (m3series/compare.py, "Faint")
NOT_JUDGED = (f"the candidate alone has the part there, and no pixel of it is more than {FAINT} "
              "of 255 steps from the ground, so its antialiased edges are rounded away")


def unsized_line(entry):
    """What the reports say about the frames in which the size of a part is not judged."""
    runs = [str(first) if first == last else f"{first} to {last}"
            for first, last in entry.runs()]
    several = len(entry.quantities) > 1
    return (f"{entry.part}: {' and '.join(entry.quantities)} {'are' if several else 'is'} not "
            f"judged in the candidate's frame{'' if len(entry.frames) == 1 else 's'} "
            f"{', '.join(runs)}: {NOT_JUDGED}")


def jump_frames(jump):
    """The candidate frames of a jump as a text: "12", or "12 to 14"."""
    if jump.last_candidate_frame - jump.candidate_frame > 1:
        return f"{jump.candidate_frame} to {jump.last_candidate_frame}"
    return str(jump.candidate_frame)


def report_markdown(reference, candidate, comparison, expectations, info):
    """report.md as a text."""
    tolerances = comparison.tolerances
    limits = (f"absolute {tolerances.absolute:g} lp, normalized {tolerances.normalized:g}, "
              f"jump {tolerances.jump:g}, travel {tolerances.travel:g} lp, "
              f"leadIn {tolerances.lead_in:g} frames")
    if expectations.overrides:
        limits += " (from the expectations: " + ", ".join(
            f"{name} {value:g}" for name, value in expectations.overrides.items())
        limits += f"; reason: {expectations.tolerance_reason})"
    kind = "a track file" if info["kind"] == "track" else "pictures"
    lines = [
        "# Comparison of two series", "",
        f"Result: {'passed' if comparison.passed else 'FAILED'}", "",
        f"- Scene: {candidate.scene}, motion scheme {candidate.motion_scheme}",
        f"- Reference: {reference.source}, {kind}, `{info['reference']}`",
        f"- Candidate: {candidate.source}, pictures, `{info['candidate']}`",
        f"- {frames_line(comparison.alignment, candidate.step_ms)}",
        f"- Size: {candidate.size[0]:g} x {candidate.size[1]:g} logical pixels",
        "- Expectations: " + (f"`{info['expectations']}`" if info["expectations"] else "none"),
        f"- Tolerances: {limits}",
        f"- Floor added to every limit: one device pixel of the reference, "
        f"{1 / reference.dpr:.3f} lp",
        f"- {alignment_line(comparison.alignment, comparison.tolerances)}",
        f"- {tail_line(comparison.alignment)}"]
    lines += [f"- {line}" for line in part_alignment_lines(comparison.alignment)]
    if gesture_line(reference):
        lines.append(f"- {gesture_line(reference)}")
    if comparison.still:
        lines.append(f"- {STILL_LINE}")
    lines.append("")
    for problem in comparison.problems:
        lines += [f"Deviation: {problem}.", ""]
    lines += [_row("Part", "Quantity", "Mode", "Verdict", "Worst number against its limit",
                   "Reason of the expectation"), "|---|---|---|---|---|---|"]
    for result in comparison.results:
        lines.append(_row(result.part, result.quantity, result.mode, result.verdict,
                          result.worst, result.reason))
    lines += ["", "lp: logical pixels. Normalized numbers and jumps are shares of the "
              "quantity's way, from its first compared value to its last, or of its range "
              "where the reference ends where it began.", "", "## Jumps", ""]
    if comparison.jumps:
        lines += [_row("Part", "Quantity", "Candidate frame", "Reference frame", "Time (ms)",
                       "Step difference", "Limit", "Frames", "The two steps"),
                  "|---|---|---|---|---|---|---|---|---|"]
        for jump in comparison.jumps:
            lines.append(_row(jump.part, jump.quantity, jump.candidate_frame,
                              jump.reference_frame, f"{jump.time_ms:g}", f"{jump.value:.3f}",
                              f"{jump.limit:.3f}", jump_frames(jump), jump_steps(jump)))
        lines += ["", "Time is counted from time zero. \"Frames\" are the candidate's frames "
                  "of the jump; one displaced frame is a jump into it and out of it. \"The "
                  "two steps\" are those into the frame of the largest difference, in logical "
                  "pixels and, in brackets, as shares of each side's way or range: a jump "
                  "is a difference of steps, and the step may be the reference's, which "
                  "places on whole device pixels."]
    else:
        lines.append("None.")
    if expectations.presence:
        lines += ["", "## Presence", ""]
        aligned = comparison.alignment.aligned
        for part, entry in expectations.presence.items():
            found = [outlast for outlast in comparison.outlasts if outlast.part == part]
            for outlast in found:
                lines.append(f"- {outlast_line(outlast, aligned)}. Reason of the expectation: "
                             f"{entry.reason}")
            if not found:
                lines.append(
                    f"- {part}: may {PRESENCE_WORDS[entry.mode][0]} up to {entry.until_ms:g} "
                    f"ms after {'time zero' if aligned else 'frame 0'} "
                    f"{PRESENCE_WORDS[entry.mode][1]} on the reference; it "
                    f"does not in this comparison. Reason of the expectation: {entry.reason}")
    if comparison.unsized:
        lines += ["", "## Sizes not judged", ""]
        lines += [f"- {unsized_line(entry)}." for entry in comparison.unsized]
    if comparison.absences:
        lines += ["", "## Parts absent on one side", "",
                  _row("Part", "Absent on", "Candidate frames", "Reference frame", "Time (ms)"),
                  "|---|---|---|---|---|"]
        for absence in comparison.absences:
            frames = str(absence.candidate_frame)
            if absence.last_candidate_frame != absence.candidate_frame:
                frames += f" to {absence.last_candidate_frame}"
            lines.append(_row(absence.part, absence.missing_on, frames,
                              absence.reference_frame, f"{absence.time_ms:g}"))
    if info["sheets"]:
        rows = ("candidate, reference, difference" if info["kind"] == "pictures"
                else "the candidate only, the reference is a track file")
        lines += ["", "## Sheets", "",
                  f"Named after the candidate's frame, which is marked; rows: {rows}.", ""]
        lines += [f"- `{name}`" for name in info["sheets"]]
    return "\n".join(lines) + "\n"


def reported_frames(comparison):
    """{candidate frame: reference frame} of everything a sheet is made for."""
    frames = {}
    for result in comparison.results:
        for check in (result.absolute, result.normalized):
            if check is not None and not check.passed:
                frames.setdefault(check.candidate_frame, check.reference_frame)
    for finding in list(comparison.jumps) + list(comparison.absences):
        frames.setdefault(finding.candidate_frame, finding.reference_frame)
    return dict(sorted(frames.items()))


def write_sheets(out, comparison, candidate, reference):
    """Writes one sheet per reported frame; returns the file names.

    `candidate` is a series.Series, `reference` one too or None without reference pictures.
    """
    cache = {}

    def picture(series, index):
        if not 0 <= index < series.frames:
            return None
        key = (series.directory, index)
        if key not in cache:
            cache[key] = series.read_frame(index)
        return cache[key]

    names = []
    for frame, reference_frame in reported_frames(comparison).items():
        offsets = range(-SHEET_REACH, SHEET_REACH + 1)
        ours = [picture(candidate, frame + offset) for offset in offsets]
        theirs = None
        if reference is not None:
            theirs = [picture(reference, reference_frame + offset) for offset in offsets]
        name = f"sheet_{frame:04d}.png"
        write_png(os.path.join(out, name), make_sheet(ours, theirs, marked=SHEET_REACH))
        names.append(name)
    return names


def clear_reports(out):
    """Removes the reports and sheets of an earlier comparison from `out`.

    Done before a pair is looked at, so that what is in `out` is never older than the last
    run that was to write there: not after a run that could not start, and not for a pair
    that is not captured any more.
    """
    if not os.path.isdir(out):
        return
    for name in sorted(os.listdir(out)):
        if name in ("report.json", "report.md") or _SHEET.fullmatch(name):
            os.remove(os.path.join(out, name))


def find_expectations(reference, named=None):
    """The expectations file to use, or None: the one named, else the one beside the reference."""
    if named:
        return named
    beside = reference if os.path.isdir(reference) else os.path.dirname(reference)
    path = os.path.join(beside, EXPECTATIONS_FILE)
    return path if os.path.isfile(path) else None


def compare_pair(reference_path, candidate_path, out, expectations_path=None, align=True):
    """Compares one candidate series with its reference; writes the reports and sheets to `out`.

    Returns (reference track, candidate track, Comparison). The reports of an earlier run in
    `out` are removed first. Raises ValueError for whatever cannot be read or does not fit,
    before anything is written, and OSError when `out` cannot be written.
    """
    clear_reports(out)
    reference_series = None
    if os.path.isdir(reference_path):
        reference_series = load_series(reference_path)
        reference = measure_series(reference_series)
    elif os.path.isfile(reference_path):
        reference = load_track(reference_path)
    else:
        raise ValueError(f"{reference_path}: neither a series directory nor a track file")
    if not os.path.isdir(candidate_path):
        raise ValueError(f"{candidate_path}: no series directory "
                         f"(a directory with {HEADER_FILE})")
    candidate_series = load_series(candidate_path)
    candidate = measure_series(candidate_series)
    expectations_file = find_expectations(reference_path, expectations_path)
    if expectations_file:
        expectations = load_expectations(expectations_file, list(reference.parts))
    else:
        expectations = parse_expectations(None, list(reference.parts))
    comparison = compare_tracks(reference, candidate, expectations, align=align)

    os.makedirs(out, exist_ok=True)
    info = {"reference": reference_path, "candidate": candidate_path,
            "kind": "pictures" if reference_series is not None else "track",
            "expectations": expectations_file,
            "sheets": write_sheets(out, comparison, candidate_series, reference_series)}
    with open(os.path.join(out, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(report_json(reference, candidate, comparison, expectations, info),
                  handle, indent=2)
        handle.write("\n")
    with open(os.path.join(out, "report.md"), "w", encoding="utf-8") as handle:
        handle.write(report_markdown(reference, candidate, comparison, expectations, info))
    return reference, candidate, comparison


def deviations(comparison):
    """The number of findings that fail a comparison, jumps apart."""
    return (sum(1 for result in comparison.results if result.verdict == "deviation")
            + len(comparison.absences) + len(comparison.problems))


def worst_line(comparison):
    """One line for the whole comparison: its first problem, or the quantity that is worst
    against its limit (of a comparison that passed: the one closest to its limit)."""
    if comparison.problems:
        return comparison.problems[0]
    compared = [result for result in comparison.results if result.verdict != "skipped"]
    if not compared:
        return "nothing compared, every quantity is skipped"
    worst = max(compared, key=lambda result: result.severity)
    return f"{worst.part}.{worst.quantity}: {worst.worst}"


def _refuse(options, names, why):
    for name in names:
        if getattr(options, name):
            raise UsageError(f"--{name.replace('_', '-')} {why}")


def _need(options, names, why=""):
    for name in names:
        if not getattr(options, name):
            raise UsageError(f"--{name.replace('_', '-')} is needed{why}")


def find_places(root, files):
    """{place: path} of the directories <component>/<scene>.<scheme> below `root` that hold
    one of `files`; the path is that of the first of them that is there, or of the directory
    when that file is series.json. Sorted by place."""
    if not os.path.isdir(root):
        raise UsageError(f"{root}: no directory")
    places = {}
    for component in sorted(os.listdir(root)):
        if not os.path.isdir(os.path.join(root, component)):
            continue
        for name in sorted(os.listdir(os.path.join(root, component))):
            folder = os.path.join(root, component, name)
            for file in files:
                if os.path.isfile(os.path.join(folder, file)):
                    places[f"{component}/{name}"] = (
                        folder if file == HEADER_FILE else os.path.join(folder, file))
                    break
    return places


def write_track_only(options):
    if options.reference and options.candidate:
        raise UsageError("--write-track measures one series: name it with --reference or with "
                         "--candidate, not with both")
    directory = options.reference or options.candidate
    if not directory:
        raise UsageError("--write-track needs the series to measure: --reference DIR or "
                         "--candidate DIR")
    _refuse(options, ("out", "expectations") + BATCH_OPTIONS + ("write_tracks", "to"),
            "has no meaning with --write-track, which compares nothing")
    try:
        track = measure_series(load_series(directory))
        write_track(options.write_track, track)
    except OSError as error:
        raise UsageError(f"{error.filename or options.write_track}: "
                         f"{error.strerror or error}") from None
    except ValueError as error:
        raise UsageError(str(error)) from None
    print(f"{_plural(track.frames, 'frame')} of {track.scene} ({track.motion_scheme}, "
          f"{track.source}) measured; track in {options.write_track}")
    return 0


def write_tracks(options):
    """Measures every series below --write-tracks and writes its track below --to."""
    _need(options, ("write_tracks",), ": --to says where the tracks go, not what is measured")
    _need(options, ("to",), ": the root the tracks are written to")
    _refuse(options, ("reference", "candidate", "out", "expectations", "write_track")
            + BATCH_OPTIONS, "has no meaning with --write-tracks, which compares nothing")
    series = find_places(options.write_tracks, (HEADER_FILE,))
    if not series:
        raise UsageError(f"{options.write_tracks}: no series below it "
                         f"(<component>/<scene>.<scheme>/{HEADER_FILE})")
    tracks = {}
    try:
        for place, directory in series.items():
            track = measure_series(load_series(directory))
            if f"{track.scene}.{track.motion_scheme}" != place:
                raise ValueError(
                    f"{directory}: the series is of {track.scene}.{track.motion_scheme}, "
                    f"but lies at {place}")
            tracks[place] = track
        versions = {}
        for place, track in tracks.items():
            versions.setdefault(json.dumps(track.extra.get("versions"), sort_keys=True),
                                []).append(place)
        if len(versions) > 1:
            raise ValueError(
                f"{options.write_tracks}: the series are not of the same versions, some are "
                "left from an older pin; play the original again or remove them: "
                + "; ".join(f"{block}: {', '.join(found)}"
                            for block, found in sorted(versions.items())))
        for place, track in tracks.items():
            folder = os.path.join(options.to, *place.split("/"))
            os.makedirs(folder, exist_ok=True)
            write_track(os.path.join(folder, TRACK_FILE), track)
            print(f"written  {place}  {_plural(track.frames, 'frame')}")
    except OSError as error:
        raise UsageError(f"{error.filename or options.to}: "
                         f"{error.strerror or error}") from None
    except ValueError as error:
        raise UsageError(str(error)) from None
    orphans = [place for place in find_places(options.to, (TRACK_FILE,)) if place not in tracks]
    for place in orphans:
        print(f"no series  {place}  (its track is left as it is)")
    print()
    print(f"{_plural(len(tracks), 'track')} written to {options.to}; "
          f"{_plural(len(orphans), 'track')} there without a series")
    return 0


def run_single(options):
    _need(options, ("reference", "candidate", "out"))
    try:
        reference, candidate, comparison = compare_pair(
            options.reference, options.candidate, options.out, options.expectations,
            align=not options.no_align)
    except OSError as error:
        raise UsageError(f"{error.filename or options.out}: "
                         f"{error.strerror or error}") from None
    except ValueError as error:
        raise UsageError(str(error)) from None

    print(frames_line(comparison.alignment, candidate.step_ms))
    print(alignment_line(comparison.alignment, comparison.tolerances))
    for line in part_alignment_lines(comparison.alignment):
        print(line)
    print(tail_line(comparison.alignment))
    if gesture_line(reference):
        print(gesture_line(reference))
    if comparison.still:
        print(STILL_LINE)
    for result in comparison.results:
        line = f"{result.part}.{result.quantity}  {result.verdict}  {result.worst}"
        if result.reason:
            line += f"  [{result.mode}: {result.reason}]"
        print(line)
    for jump in comparison.jumps:
        print(f"jump: {jump.part}.{jump.quantity} at candidate frame {jump.candidate_frame}, "
              f"reference frame {jump.reference_frame}, {jump.time_ms:g} ms: step differs by "
              f"{jump.value:.3f} (limit {jump.limit:.3f}); {jump_steps(jump)}")
    for outlast in comparison.outlasts:
        print(f"presence: {outlast_line(outlast, comparison.alignment.aligned)}  "
              f"[{outlast.mode}: {outlast.reason}]")
    for entry in comparison.unsized:
        print(f"not judged: {unsized_line(entry)}")
    for absence in comparison.absences:
        print(f"absent: {absence.part} on the {absence.missing_on} side from candidate frame "
              f"{absence.candidate_frame} to {absence.last_candidate_frame}")
    for problem in comparison.problems:
        print(f"deviation: {problem}")
    print()
    totals = ", ".join(
        f"{sum(1 for result in comparison.results if result.verdict == verdict)} {verdict}"
        for verdict in VERDICTS)
    print(f"{totals}; {_plural(len(comparison.jumps), 'jump')}")
    print(f"{'passed' if comparison.passed else 'FAILED'}; report in "
          f"{os.path.join(options.out, 'report.md')}")
    return 0 if comparison.passed else 1


def run_capture(options, out):
    """Runs the capture program in its series mode; returns its exit code."""
    command = [options.capture, "--series", options.reference_root, "--scenes", options.scenes,
               "--font-dir", options.font_dir or FONT_DIR, "--out", out]
    if options.only:
        command += ["--only", options.only]
    sys.stdout.flush()
    try:
        return subprocess.run(command, check=False).returncode
    except OSError as error:
        raise UsageError(f"cannot start the capture program {options.capture}: "
                         f"{error.strerror or error}") from None


def read_captures(path):
    """Reads the capture program's result list: {(scene, motion scheme): (status, message)}.

    The file is <out>/captures.series.json of the capture program's series mode:
      {"schema": 1, "captures": [{"scene": "switch/on", "motionScheme": "expressive",
                                  "status": "captured" | "not-implemented" | "failed" |
                                            "skipped", "message": "..."}]}
    Raises FileNotFoundError when there is no such file, ValueError when it does not fit.
    """
    with open(path, "r", encoding="utf-8") as handle:
        try:
            data = json.load(handle)
        except ValueError as error:
            raise ValueError(f"{path}: no valid JSON: {error}") from None
    if not isinstance(data, dict) or data.get("schema") != 1:
        raise ValueError(f"{path}: schema: expected 1")
    if not isinstance(data.get("captures"), list):
        raise ValueError(f"{path}: captures: expected a list")
    captures = {}
    for position, capture in enumerate(data["captures"]):
        if (not isinstance(capture, dict) or not isinstance(capture.get("scene"), str)
                or not isinstance(capture.get("motionScheme"), str)
                or not isinstance(capture.get("status"), str)):
            raise ValueError(f"{path}: captures[{position}]: expected scene, motionScheme and "
                             "status as texts")
        message = capture.get("message")
        captures[(capture["scene"], capture["motionScheme"])] = (
            capture["status"], message if isinstance(message, str) else "")
    return captures


def write_summary(options, entries, capture_run, passed):
    """Writes report.json and report.md of a batch into the out directory; returns the totals
    line."""
    totals = {verdict: sum(1 for entry in entries if entry["verdict"] == verdict)
              for verdict in BATCH_VERDICTS}
    totals_line = ", ".join(f"{totals[verdict]} {verdict}" for verdict in BATCH_VERDICTS)
    summary = {"passed": passed, "referenceRoot": options.reference_root,
               "candidateRoot": options.candidate_root, "only": options.only,
               "aligned": not options.no_align, "captureRun": capture_run, "totals": totals,
               "pairs": entries}
    with open(os.path.join(options.out, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(summary, handle, indent=2)
        handle.write("\n")
    lines = ["# Comparison of the series with the original", "",
             f"Result: {'passed' if passed else 'FAILED'}", "", f"Totals: {totals_line}", ""]
    notes = [f"--only {options.only}"] if options.only else []
    if options.no_align:
        notes.append("--no-align")
    if notes:
        lines += [f"Options: {', '.join(notes)}", ""]
    if capture_run and capture_run["exitCode"] != 0:
        lines += [f"The capture program ended with exit code {capture_run['exitCode']}.", ""]
    lines += [_row("Scene", "Scheme", "Verdict", "Deviations", "Jumps",
                   "Worst line, or the message", "Report"), "|---|---|---|---|---|---|---|"]
    for entry in entries:
        counted = entry["deviations"] is not None
        lines.append(_row(
            entry["scene"], entry["motionScheme"], entry["verdict"],
            entry["deviations"] if counted else "", entry["jumps"] if counted else "",
            entry["worst"], f"`{entry['report']}`" if entry["report"] else ""))
    lines += ["", "A passed pair shows the quantity that is closest to its limit."]
    with open(os.path.join(options.out, "report.md"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    return totals_line


def run_batch(options):
    """Compares every reference below --reference-root with the series of the same place."""
    if options.out and os.path.isdir(options.out):
        # whatever this run comes to, the summary of an earlier one is not its result
        for name in ("report.json", "report.md"):
            if os.path.isfile(os.path.join(options.out, name)):
                os.remove(os.path.join(options.out, name))
            elif os.path.exists(os.path.join(options.out, name)):
                raise UsageError(f"{os.path.join(options.out, name)}: in the way of the "
                                 "summary, and no file")
    _need(options, ("reference_root", "out"), " to compare all series of a root")
    _refuse(options, ("reference", "candidate", "expectations"),
            "is for one pair; a batch takes the expectations.json beside each reference")
    if options.capture:
        _refuse(options, ("candidate_root",), "and --capture are two sources of the Qt "
                "series: with --capture they are written to OUT/qt")
        _need(options, ("scenes",), ": the Qt scenes the capture program plays")
    else:
        _refuse(options, ("scenes", "font_dir"),
                "is handed to the capture program: it needs --capture")
        _need(options, ("candidate_root",), ", or --capture PROGRAM with --scenes DIR")
    references = find_places(options.reference_root, (TRACK_FILE, HEADER_FILE))
    if options.only:
        references = {place: path for place, path in references.items()
                      if fnmatch.fnmatchcase(place, options.only)
                      or fnmatch.fnmatchcase(place.rpartition(".")[0], options.only)}
    if not references:
        raise UsageError(f"no track or series in {options.reference_root} matches "
                         f"{options.only or '*'}")

    capture_run = None
    statuses = None  # {(scene, scheme): (status, message)} or an error text
    candidate_root = options.candidate_root
    try:
        os.makedirs(options.out, exist_ok=True)
    except OSError as error:
        raise UsageError(f"{options.out}: {error.strerror or error}") from None
    if options.capture:
        candidate_root = os.path.join(options.out, "qt")
        stale = os.path.join(candidate_root, CAPTURES_FILE)
        if os.path.exists(stale):
            os.remove(stale)
        code = run_capture(options, candidate_root)
        if code == CAPTURE_CANNOT_START:
            # Nothing was captured, so nothing is reported (the summary of an earlier run is
            # gone already)
            print(f"compare_series.py: the capture program stopped with exit code {code}: it "
                  "could not start (see its message above); nothing was compared",
                  file=sys.stderr)
            return 1
        capture_run = {"exitCode": code}
        try:
            statuses = read_captures(os.path.join(candidate_root, CAPTURES_FILE))
        except FileNotFoundError:
            statuses = f"{NO_RESULT} (no {CAPTURES_FILE})"
        except (OSError, ValueError) as error:
            statuses = str(error)

    entries = []
    for place, reference_path in references.items():
        scene, _, scheme = place.rpartition(".")
        candidate_path = os.path.join(candidate_root, *place.split("/"))
        status, message = "captured", ""
        if isinstance(statuses, str):
            status, message = "failed", statuses
        elif statuses is not None:
            status, message = statuses.get((scene, scheme), ("failed", NO_RESULT))
        elif not os.path.isfile(os.path.join(candidate_path, HEADER_FILE)):
            status, message = "not-captured", f"no series at {candidate_path}"
        entry = {"id": place, "scene": scene, "motionScheme": scheme, "deviations": None,
                 "jumps": None, "report": None}
        folder = os.path.join(options.out, *place.split("/"))
        clear_reports(folder)
        if status == "captured":
            try:
                _, _, comparison = compare_pair(reference_path, candidate_path, folder,
                                                align=not options.no_align)
                entry.update(verdict="passed" if comparison.passed else "deviation",
                             deviations=deviations(comparison), jumps=len(comparison.jumps),
                             worst=worst_line(comparison), report=f"{place}/report.md")
            except (OSError, ValueError) as error:
                entry.update(verdict="failed", worst=str(error))
            except Exception as error:
                # a fault of the comparison itself: this pair fails, the run goes on
                entry.update(verdict="failed", worst="an error of the comparison, "
                             f"{type(error).__name__}: {error}")
        elif status in ("not-implemented", "not-captured"):
            entry.update(verdict=status, worst=message)
        elif status == "failed":
            entry.update(verdict="failed",
                         worst=message or "the capture program reported a failure")
        elif status == "skipped":
            entry.update(verdict="failed", worst=f"skipped: {message}")
        else:
            entry.update(verdict="failed", worst=f"unknown status {status!r} in the result list")
        entries.append(entry)
        counts = ""
        if entry["deviations"] is not None:
            counts = (f"{_plural(entry['deviations'], 'deviation')}, "
                      f"{_plural(entry['jumps'], 'jump')}  ")
        print(f"{place}  {entry['verdict']}  {counts}{entry['worst']}".rstrip())

    passed = (not any(entry["verdict"] in ("deviation", "not-captured", "failed")
                      for entry in entries)
              and (capture_run is None or capture_run["exitCode"] == 0))
    totals_line = write_summary(options, entries, capture_run, passed)
    print()
    if capture_run and capture_run["exitCode"] != 0:
        print(f"the capture program ended with exit code {capture_run['exitCode']}")
    print(totals_line)
    print(f"{'passed' if passed else 'FAILED'}; summary in "
          f"{os.path.join(options.out, 'report.md')}")
    return 0 if passed else 1


def run(options):
    if options.write_tracks or options.to:
        return write_tracks(options)
    if options.write_track:
        return write_track_only(options)
    if any(getattr(options, name) for name in BATCH_OPTIONS):
        return run_batch(options)
    return run_single(options)


def main(arguments=None):
    options = parse_arguments(arguments)
    try:
        return run(options)
    except UsageError as error:
        print(f"compare_series.py: error: {error}", file=sys.stderr)
        return 2
    except OSError as error:
        # a file of an earlier run that cannot be removed, a report that cannot be written
        where = f"{error.filename}: " if error.filename else ""
        print(f"compare_series.py: error: {where}{error.strerror or error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
