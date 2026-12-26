# SPDX-License-Identifier: BSD-3-Clause
"""Compares the track of a candidate with the track of its reference.

Usage:
  from m3series.compare import compare_tracks, load_expectations
  expectations = load_expectations("expectations.json", reference.parts)
  comparison = compare_tracks(reference, candidate, expectations)     # Comparison
  comparison.passed, comparison.results, comparison.jumps, comparison.absences

Fit. Two tracks are compared only when they are of the same scene and motion scheme and have
the same step, the same size and the same part names; anything else raises ValueError. The
numbers of frames, the marker colors and the device pixel ratios may differ: what both sides
have is compared, in logical pixels.

Alignment, in two steps. The two sides do not start to move in the same frame: each needs its
own number of frames between the trigger and the first frame of the animation.
  1. On each side the first frame is looked for in which a compared quantity of a part
     differs from frame 0 by more than half a device pixel of that side (0.5 / dpr logical
     pixels), or in which a part is there that was not in frame 0 or the other way round. The
     frame before it is that side's time zero, and the number of frames before time zero its
     lead-in. A side that never moves while the other does is a deviation; the two are then
     compared from the mover's time zero and the other's frame 0, without step 2. Two sides
     that never move are compared frame by frame.
  2. A slow start crosses that threshold a frame earlier on the side that travels further.
     So the candidate is also tried one frame earlier and one frame later against the
     reference (a shift of -1 and +1; where the candidate has no earlier frame, the reference
     starts one frame later instead), and the shift is kept that makes the normalized courses
     fit best. The misfit of a shift is the mean of the absolute differences of the progress
     over all compared frames and all quantities with a course; a shift of -1 or +1 is taken
     only when its misfit is less than half of the misfit without a shift. It is the mean and
     not the largest difference, and it has to be that much better, because one displaced
     frame, which is what this comparison is there to find, makes the largest difference
     smaller one frame off, and a frame displaced beyond the range bends the whole progress
     of its side; neither may move the candidate.
The comparison runs from there on, step by step, over the frames both sides have. With
align=False frame i is compared with frame i.

A part with a lead-in of its own. The parts of a scene do not all begin with its first
motion: where the original takes one part away at once and moves another only when it has
laid itself out again, the second one begins some frames later, and that is the original's
latency once more. A part whose first motion on the reference lies `leadIn` frames or more
(at least one) after the scene's time zero, and which moves on the candidate too, is
therefore set on its own first motion on both sides, with step 2 by itself, and compared
from there: its frames, and the times of its findings, count from its own time zero. A
start that is later by less than that is within what finding the first motion can be off,
and keeps the scene's time zero, as does a part that does not move. Such a part of the
candidate that starts later after the trigger than the reference's by more than `leadIn`
frames is a deviation of its own: "the candidate's part P starts N frames (M ms) later
after the trigger than the reference's". Alignment.parts has every part's numbers.

The lead-ins themselves. The reference's lead-in is the original's own latency after the
trigger, a few frames, and nothing to reproduce: a candidate that starts earlier than the
reference is never a finding. One that starts later is, once it is later by more than
`leadIn` frames (after step 2, so the shift counts): "the candidate starts N frames (M ms)
later after the trigger than the reference". The motion is compared all the same. With
align=False nothing is known about the lead-ins, and nothing is said.

The ends. The frames both sides have from there on are not all there is to look at:
  - The compared frames have to reach the reference's last moving frame, the last one in
    which a compared quantity differs from its final value by more than the half device
    pixel of above. A candidate that starts so late, or ends so early, that they do not is a
    deviation: "the candidate's series ends before the reference's motion does".
  - Frames of the candidate after the reference's last one, its tail, are compared too, with
    the reference held at its last values, in the same modes. That needs a reference at rest
    at its end: its last REST_FRAMES frames do not differ from the final values by more than
    that half device pixel. Otherwise nothing can be said about the tail, and a tail is then
    a deviation: "the reference does not rest at its end; record a longer duration".

A scene that is expected to stand still. A reference whose header says "still": true (a
swipe that moves nothing, say) is one that rests on purpose: Comparison.still tells, and a
candidate that moves is then "the scene is expected to stand still ("still" in the
reference's header), the candidate moves from frame N on", N being the first frame that
differs from its frame 0. Nothing else changes: two sides that rest pass, as they do without
the word, and a reference that moves all the same is compared as every other. The rule
holds with align=False as well.

Played alike. The header fields "gesture" and "still" say how a scene was played, and both
sides carry them. Two tracks whose gestures are not the same points, or of which one has a
gesture and the other none, or which do not agree on "still", do not fit (ValueError).
With a gesture the first picture is the same moment on both sides, the finger down at the
gesture's last point with the lift to come, so step 2 of the alignment is left out: the
lead-ins are found and judged as ever, and the candidate is not moved by a frame, which a
side that starts faster than the other would otherwise cause.

Per part and quantity (x, y, width, height), over the compared frames in which both sides
have the part, v being the values and range the highest value minus the lowest:

  absolute     the largest |candidate - reference|, against `absolute` + 1 / dpr.
  normalized   only when the reference's range is above `travel` (a quantity that does not
               move has no course): progress = (v - first v) / range on each side by itself,
               so a quantity that goes out and comes back has a course as well; the largest
               |candidate's progress - reference's progress|, against
               `normalized` + (1 / dpr) / reference's range. It tells whether the course in
               time is the same when the port keeps other end positions or sizes on purpose.
  jumps        with the same progress: step = progress of a frame - progress of the frame
               before it. A frame is a jump when |candidate's step - reference's step| is
               above `jump` + (1 / dpr) / reference's range. Jumps in frames that follow
               each other are one jump, reported with its first frame: one displaced frame
               gives one jump at that frame (into it and out of it). A jump is a difference
               of two steps and says nothing about whose step it is: the Jump has both
               steps into the frame of the largest difference, as shares of the range and
               in logical pixels, and which side's is the larger one. A reference on whole
               device pixels steps where the candidate runs smoothly; that is a jump all
               the same, and its numbers show that it is the reference's.

dpr is the reference's: the original places parts on whole device pixels, so its values move
in steps of 1 / dpr, and that step is added to every limit as the floor of what can be told.

A part that one side has in a frame and the other has not is an absence, a deviation of its
own, reported with its frames. A quantity whose part is in no compared frame on both sides is
a deviation.

A part that one side has alone for a while, on purpose. Three modes, one per entry; each
covers one run of frames, bounded by `untilMs` after time zero, and what lies beyond the
bound stays an absence with its frame. A part that never comes or never goes on one side is
therefore still found, and so is the other direction.

  "longer"   the candidate keeps the part after the reference's last frame with it (below)
  "earlier"  the candidate shows the part before the reference's first frame with it, when
             the reference has not had the part before: the frames the candidate has alone
             are no absence while they are not later than `untilMs` after time zero. The
             reference's first motion is then the frame its part appears in, which is not
             where its motion began: its time zero is tried on every frame before that one
             as well, and the one is kept with which the normalized courses fit best, if
             that is less than half the misfit of where the part appears (the rule of a
             shift). The frames the candidate has alone are not compared with anything.
  "shorter"  the candidate is without the part before the reference is: the frames after
             the candidate's last one with the part, in which the reference still has it,
             when both had it in the frame before and the candidate never has it again,
             are no absence while they are not later than `untilMs`. They are not compared
             with anything. `untilMs` alone bounds the reference only, which is fixed, so
             an entry also says with `fromMs` from when on the candidate may be without
             the part: one that loses it before that is an absence. Without `fromMs` any
             frame may be the candidate's last, which is right only where something else
             of the scene holds that frame (a time frame of the part's quantities).

A part that may last longer. Where the port keeps a part in the picture for longer than the
original on purpose (it fades where the original shrinks to nothing), the expectations say
so for the part's presence:

  {"indicator.presence": {"mode": "longer", "untilMs": 248, "reason": "..."}}

The entry covers one run of frames: those that follow the reference's last frame with the
part, in which the candidate has had the part without a break since that frame, when the
reference never has the part again. They are no absence as long as they are not later than
`untilMs` after time zero (after frame 0 with align=False), and are listed in
Comparison.outlasts. A candidate that still shows the part after that is an absence from the
first such frame on, so a part that hangs is still found. Everything else stays an absence:
a part that goes with the reference and comes back, a gap of the reference in the middle of
its motion, a part the candidate has before the reference ever had, and a reference that
has the part for longer than the candidate.
In the frames the candidate has alone it is compared with the reference held at the values
of its last frame with the part, each quantity in its mode: in mode all the values
themselves (absolute), in mode normalized no values; and in both the steps, by the
candidate's own course, since the reference has none there: a frame there is a jump when
the candidate's step of progress, a share of its range over the frames both sides have,
differs from its own step before by more than the jump limit, the step before the first of
these frames being the last one both sides have. A part that goes on as it went has no
jump; one that leaps, or halts at once, has. The number of these frames is in the Outlast. `untilMs` and
`reason` are needed in every mode; the runs of all three modes are in Comparison.outlasts,
each with its mode.

Modes, from the expectations:
  all          absolute, normalized and jumps (the default)
  normalized   normalized and jumps only. A candidate that does not move where the reference
               does, or moves where the reference does not, is a deviation here, since there
               is no course to show it.
  normalized-clamped
               for a quantity that the port keeps between its ends on purpose where the
               original goes beyond its end and comes back: the progress is the share of the
               way from the first value to the last, (v - first v) / (last v - first v), on
               each side by itself, and the reference's is kept between 0 and 1. The largest
               difference and the jumps are found as in mode normalized, the floor being a
               share of the reference's way. A candidate that goes beyond its own end is
               beyond 1 and deviates; so does another course between the ends. A reference
               that ends where it begins (a way of not more than `travel`) has no such
               course, which is a deviation in this mode.
  skip         not compared; does not set time zero either. With "timeFrame": true the
               time it takes is still compared: the first frame in which the quantity
               differs from its frame 0, and the first frame from which on it no longer
               differs from its last value, both by the half device pixel of the alignment,
               each counted from its part's time zero. The candidate's may be up to `leadIn`
               frames earlier or later than the reference's, each of the two; a quantity
               that changes on one side only is a deviation, one that changes on neither
               passes. The verdict is then passed or deviation, and QuantityResult.time_frame
               has the frames. Such a quantity sets time zero as a compared one does: its
               time is looked at.

Expectations, the deliberate differences of one scene and scheme:

  {"thumb.x": {"mode": "normalized", "reason": "..."},
   "track.width": {"mode": "skip", "reason": "..."},
   "mark.width": {"mode": "skip", "timeFrame": true, "reason": "..."},
   "bar.height": {"mode": "normalized-clamped", "reason": "..."},
   "dot.presence": {"mode": "earlier", "untilMs": 432, "reason": "..."},
   "tolerances": {"absolute": 1.0, "reason": "..."}}

A key is <part>.<quantity>, split at the last dot, or <part>.presence (above). Every entry
whose mode is not "all" needs a reason. "tolerances" replaces defaults (absolute 0.5,
normalized 0.02, jump 0.05, travel 1.0, leadIn 2) for this scene and scheme and needs a
reason as well, a non-empty text beside the numbers: a limit set wide enough switches a
check off. An entry for a part or quantity that does not exist, an unknown mode or key, a
tolerance that is no number of at least 0 and a missing reason raise ValueError.
"""

import dataclasses
import json
from dataclasses import dataclass
from typing import NamedTuple, Optional

from .series import QUANTITIES

CLAMPED = "normalized-clamped"
MODES = ("all", "normalized", CLAMPED, "skip")
PRESENCE = "presence"  # in the place of a quantity: the entry is about the part being there
PRESENCE_MODES = ("longer", "earlier", "shorter")
REST_FRAMES = 3  # frames at the reference's end that must not change, for a tail to be compared
SHIFT_GAIN = 0.5  # a shift is taken when its misfit is less than this share of shift 0's
# Slack for the float noise of differences; far below anything measured.
_EPSILON = 1e-9


@dataclass(frozen=True)
class Tolerances:
    """Limits; a deviation equal to its limit is inside. The floor 1 / dpr comes on top."""

    absolute: float = 0.5  # logical pixels
    normalized: float = 0.02  # share of the range
    jump: float = 0.05  # share of the range, per step
    travel: float = 1.0  # logical pixels; a quantity with a smaller range has no course
    lead_in: float = 2  # frames the candidate may start later than the reference ("leadIn")


# the key of a tolerance in an expectations file -> its field
TOLERANCE_KEYS = {"absolute": "absolute", "normalized": "normalized", "jump": "jump",
                  "travel": "travel", "leadIn": "lead_in"}


@dataclass(frozen=True)
class Expectation:
    mode: str = "all"
    reason: str = ""
    time_frame: bool = False  # mode skip: when it begins and rests is compared ("timeFrame")


@dataclass(frozen=True)
class Presence:
    """For how long a part may be there on one side alone: on the candidate after the
    reference's last frame with it ("longer") or before its first ("earlier"), on the
    reference after the candidate's last ("shorter")."""

    mode: str  # "longer", "earlier" or "shorter"
    until_ms: float  # since time zero
    reason: str
    from_ms: float = 0  # "shorter": the candidate has the part until then, since time zero


@dataclass(frozen=True)
class Expectations:
    tolerances: Tolerances = Tolerances()
    entries: dict = dataclasses.field(default_factory=dict)  # (part, quantity) -> Expectation
    overrides: dict = dataclasses.field(default_factory=dict)  # tolerances as written
    tolerance_reason: str = ""  # why the tolerances are overridden
    presence: dict = dataclasses.field(default_factory=dict)  # part -> Presence

    def entry(self, part, quantity):
        return self.entries.get((part, quantity), Expectation())


def parse_expectations(data, parts, source="<expectations>"):
    """The Expectations for the decoded JSON; None gives the defaults.

    `parts` are the part names of the tracks; ValueError names `source` and the key.
    """
    if data is None:
        return Expectations()
    if not isinstance(data, dict):
        raise ValueError(f"{source}: expected an object at the top level")
    known = list(TOLERANCE_KEYS)
    overrides = {}
    tolerance_reason = ""
    entries = {}
    presence = {}
    for key, value in data.items():
        where = f"{source}: {key}"
        if key == "tolerances":
            if not isinstance(value, dict):
                raise ValueError(f"{where}: expected an object, got {value!r}")
            reason = value.get("reason")
            if not isinstance(reason, str) or not reason.strip():
                raise ValueError(f"{where}: an override needs a non-empty reason")
            tolerance_reason = reason.strip()
            for name, limit in value.items():
                if name == "reason":
                    continue
                if name not in known:
                    raise ValueError(
                        f"{where}: unknown key {name!r} (known: {', '.join(known)}, reason)")
                if (isinstance(limit, bool) or not isinstance(limit, (int, float))
                        or not limit >= 0 or limit == float("inf")):
                    raise ValueError(
                        f"{where}: {name}: expected a number of at least 0, got {limit!r}")
                overrides[name] = limit
            if not overrides:
                raise ValueError(f"{where}: a reason without an override")
            continue
        part, dot, quantity = key.rpartition(".")
        if not dot:
            raise ValueError(f"{where}: expected <part>.<quantity> or tolerances")
        if part not in parts:
            raise ValueError(f"{where}: no part {part!r} (parts: {', '.join(parts)})")
        if quantity == PRESENCE:
            presence[part] = _parse_presence(value, where)
            continue
        if quantity not in QUANTITIES:
            raise ValueError(
                f"{where}: no quantity {quantity!r} (quantities: {', '.join(QUANTITIES)})")
        if not isinstance(value, dict):
            raise ValueError(f"{where}: expected an object, got {value!r}")
        for name in value:
            if name not in ("mode", "reason", "timeFrame"):
                raise ValueError(
                    f"{where}: unknown key {name!r} (known: mode, reason, timeFrame)")
        mode = value.get("mode", "all")
        if mode not in MODES:
            raise ValueError(
                f"{where}: mode: expected one of {', '.join(MODES)}, got {mode!r}")
        reason = value.get("reason", "")
        if not isinstance(reason, str):
            raise ValueError(f"{where}: reason: expected a text, got {reason!r}")
        if mode != "all" and not reason.strip():
            raise ValueError(f"{where}: mode {mode!r} needs a non-empty reason")
        time_frame = value.get("timeFrame", False)
        if not isinstance(time_frame, bool):
            raise ValueError(f"{where}: timeFrame: expected true or false, got {time_frame!r}")
        if time_frame and mode != "skip":
            raise ValueError(f"{where}: timeFrame is for mode 'skip', not for mode {mode!r}: "
                             "every other mode compares the course itself")
        entries[(part, quantity)] = Expectation(mode, reason.strip(), time_frame)
    fields = {TOLERANCE_KEYS[name]: limit for name, limit in overrides.items()}
    return Expectations(dataclasses.replace(Tolerances(), **fields), entries, overrides,
                        tolerance_reason, presence)


def _parse_presence(value, where):
    """The Presence of an entry <part>.presence; ValueError names `where`."""
    if not isinstance(value, dict):
        raise ValueError(f"{where}: expected an object, got {value!r}")
    for name in value:
        if name not in ("mode", "fromMs", "untilMs", "reason"):
            raise ValueError(
                f"{where}: unknown key {name!r} (known: mode, fromMs, untilMs, reason)")
    mode = value.get("mode")
    if mode not in PRESENCE_MODES:
        raise ValueError(
            f"{where}: mode: expected {', '.join(PRESENCE_MODES)}, got {mode!r}")
    until = value.get("untilMs")
    if (isinstance(until, bool) or not isinstance(until, (int, float)) or not until >= 0
            or until == float("inf")):
        raise ValueError(f"{where}: untilMs: expected a number of at least 0, the "
                         f"milliseconds after time zero, got {until!r}")
    start = value.get("fromMs", 0)
    if "fromMs" in value and mode != "shorter":
        raise ValueError(f"{where}: fromMs: only the mode 'shorter' has it, got {mode!r}")
    if isinstance(start, bool) or not isinstance(start, (int, float)) or not 0 <= start <= until:
        raise ValueError(f"{where}: fromMs: expected a number from 0 to untilMs, the "
                         f"milliseconds after time zero, got {start!r}")
    reason = value.get("reason")
    if not isinstance(reason, str) or not reason.strip():
        raise ValueError(f"{where}: reason: mode {mode!r} needs a non-empty reason")
    return Presence(mode, until, reason.strip(), start)


def load_expectations(path, parts):
    """Reads and checks an expectations file; ValueError names the file and the key."""
    try:
        with open(path, "r", encoding="utf-8") as handle:
            data = json.load(handle)
    except OSError as error:
        raise ValueError(f"{path}: {error.strerror or error}") from None
    except ValueError as error:
        raise ValueError(f"{path}: no valid JSON: {error}") from None
    return parse_expectations(data, parts, str(path))


class Check(NamedTuple):
    """The largest difference of one kind and the frame it is in."""

    value: float
    limit: float  # the limit used: the tolerance and the floor
    passed: bool
    reference_frame: int
    candidate_frame: int
    time_ms: float  # since time zero


class Jump(NamedTuple):
    part: str
    quantity: str
    reference_frame: int  # of the first frame of the jump
    candidate_frame: int
    last_candidate_frame: int  # of the last frame of the jump
    time_ms: float  # of the first frame, since time zero
    value: float  # the largest |candidate's step - reference's step|, in shares of the range
    limit: float
    # The two steps into the frame with that largest difference, as shares of each side's
    # range and in logical pixels, and whose share is the larger one: "candidate",
    # "reference" or "neither". A step of the reference is no fault of the candidate.
    candidate_step: float = 0.0
    reference_step: float = 0.0
    candidate_step_lp: float = 0.0
    reference_step_lp: float = 0.0
    larger: str = ""


class Absence(NamedTuple):
    """Frames that follow each other in which one side has a part and the other has not."""

    part: str
    missing_on: str  # "reference" or "candidate"
    reference_frame: int  # of the first frame
    candidate_frame: int
    last_candidate_frame: int
    time_ms: float


class Outlast(NamedTuple):
    """Frames that follow each other in which one side alone has a part, as the
    expectations allow it (<part>.presence): the candidate with the modes "longer" and
    "earlier", the reference with "shorter"."""

    part: str
    # "longer": the reference's last frame with the part, whose values are held; "earlier":
    # its first frame with the part (its last compared frame when it never has it);
    # "shorter": its frame beside the first of these frames
    reference_frame: int
    candidate_frame: int  # of the first frame
    last_candidate_frame: int
    time_ms: float  # of the first frame
    last_time_ms: float  # of the last frame
    until_ms: float  # the bound of the expectation
    frames: int  # how many frames these are ("longer": compared with the held values)
    reason: str
    mode: str = "longer"


class TimeFrame(NamedTuple):
    """When a skipped quantity begins to change and from when on it rests, on both sides
    ("timeFrame"). A frame is None on a side on which the quantity never changes."""

    reference_first: Optional[int]  # the first frame that differs from frame 0
    candidate_first: Optional[int]
    reference_rest: Optional[int]  # the first frame from which on nothing differs from the end
    candidate_rest: Optional[int]
    first_later: Optional[int]  # frames the candidate begins later, counted from time zero
    rest_later: Optional[int]  # frames the candidate rests later; None: one side never changes
    limit: float  # frames either may be apart: the tolerance leadIn
    passed: bool


class PartAlignment(NamedTuple):
    """From where on one part is compared. `own` is False for a part that has the scene's
    time zero, whose numbers these then are."""

    own: bool  # the part's own first motion sets its time zero, on both sides
    reference_zero: Optional[int]  # the frame found as time zero; None: not aligned
    candidate_zero: Optional[int]
    shift: int  # frames the candidate was moved against the reference after that
    reference_start: int  # the reference's frame compared first
    candidate_start: int
    length: int  # number of compared frames, the tail included
    tail: int


@dataclass(frozen=True)
class Alignment:
    aligned: bool  # False when it was switched off
    reference_zero: Optional[int]  # the frame found as time zero; None: the side never moves
    candidate_zero: Optional[int]
    shift: int  # frames the candidate was moved against the reference after that: -1, 0, 1
    length: int  # number of compared frames, the tail included
    tail: int  # of them, the candidate's frames after the reference's last one
    reference_start: int  # the reference's frame compared first
    candidate_start: int
    reference_frames: int  # number of frames of the side
    candidate_frames: int
    parts: dict = dataclasses.field(default_factory=dict)  # part -> PartAlignment

    def frames(self, index):
        """(reference frame, candidate frame) of the compared frame `index`; in the tail the
        reference's frame is its last one."""
        return (min(self.reference_start + index, self.reference_frames - 1),
                self.candidate_start + index)


@dataclass(frozen=True)
class QuantityResult:
    part: str
    quantity: str
    mode: str
    reason: str
    verdict: str  # "passed", "deviation" or "skipped"
    absolute: Optional[Check] = None  # None: not compared in this mode
    normalized: Optional[Check] = None  # None: no course
    normalized_mean: Optional[float] = None  # mean |difference of the progress|; None: no course
    jump_limit: Optional[float] = None  # None: no course
    jumps: tuple = ()
    reference_range: Optional[float] = None  # highest - lowest value over the compared frames
    candidate_range: Optional[float] = None
    message: str = ""  # what could not be compared, or why there is no course
    worst: str = ""  # the finding that is worst against its limit, as a text
    severity: float = 0.0  # that finding's number / its limit; infinite without a number
    time_frame: Optional[TimeFrame] = None  # of a skipped quantity with "timeFrame"


@dataclass(frozen=True)
class Comparison:
    passed: bool
    results: list  # QuantityResult, parts in the reference's order
    absences: list
    alignment: Alignment
    tolerances: Tolerances
    problems: list  # deviations of the whole comparison, as texts
    step_ms: float
    still: bool = False  # the reference says that its scene is expected to stand still
    outlasts: list = dataclasses.field(default_factory=list)  # Outlast, by candidate frame

    @property
    def jumps(self):
        return [jump for result in self.results for jump in result.jumps]

    def result(self, part, quantity):
        for result in self.results:
            if (result.part, result.quantity) == (part, quantity):
                return result
        raise KeyError(f"{part}.{quantity}")


def check_fit(reference, candidate):
    """Raises ValueError when the two tracks are not two plays of the same thing."""
    if reference.scene != candidate.scene:
        raise ValueError(f"scene: reference {reference.scene!r}, candidate {candidate.scene!r}")
    if reference.motion_scheme != candidate.motion_scheme:
        raise ValueError(f"motionScheme: reference {reference.motion_scheme!r}, "
                         f"candidate {candidate.motion_scheme!r}")
    if reference.step_ms != candidate.step_ms:
        raise ValueError(
            f"stepMs: reference {reference.step_ms:g}, candidate {candidate.step_ms:g}")
    if tuple(reference.size) != tuple(candidate.size):
        raise ValueError("size: reference {:g} x {:g}, candidate {:g} x {:g}".format(
            *reference.size, *candidate.size))
    if sorted(reference.parts) != sorted(candidate.parts):
        raise ValueError(f"parts: reference {', '.join(sorted(reference.parts))}; "
                         f"candidate {', '.join(sorted(candidate.parts))}")
    ours, theirs = reference.extra.get("still") is True, candidate.extra.get("still") is True
    if ours != theirs:
        raise ValueError(f"still: reference {str(ours).lower()}, candidate "
                         f"{str(theirs).lower()}")
    ours, theirs = gesture_points(reference), gesture_points(candidate)
    if (ours is None) != (theirs is None):
        has, lacks = ("reference", "candidate") if theirs is None else ("candidate", "reference")
        raise ValueError(f"gesture: the {has} has one, the {lacks} has none")
    if ours != theirs:
        raise ValueError(f"gesture: the points differ: reference {json.dumps(ours)}, "
                         f"candidate {json.dumps(theirs)}")


def gesture_points(track):
    """The points of a track's gesture, [[ms, x, y], ...], or None without a gesture."""
    gesture = track.extra.get("gesture")
    return gesture["points"] if gesture is not None else None


def time_zero(track, quantities):
    """The frame before the first one that differs from frame 0, or None without such a frame.

    `quantities` are the (part, quantity) pairs that count. A value differs when it is more
    than half a device pixel away from frame 0's, or there when frame 0 has none, or missing
    when frame 0 has one.
    """
    epsilon = 0.5 / track.dpr + _EPSILON
    for index in range(1, track.frames):
        for part, quantity in quantities:
            values = track.parts[part][quantity]
            first, value = values[0], values[index]
            if (first is None) != (value is None):
                return index - 1
            if first is not None and abs(value - first) > epsilon:
                return index - 1
    return None


def last_motion(track, quantities):
    """The last frame that differs from the last one of all, or None when none does.

    `quantities` and "differs" are those of time_zero.
    """
    epsilon = 0.5 / track.dpr + _EPSILON
    for index in range(track.frames - 2, -1, -1):
        for part, quantity in quantities:
            values = track.parts[part][quantity]
            last, value = values[-1], values[index]
            if (last is None) != (value is None):
                return index
            if last is not None and abs(value - last) > epsilon:
                return index
    return None


def _severity(check):
    if check.limit > 0:
        return check.value / check.limit
    return float("inf") if check.value > 0 else 0.0


def _runs(indices):
    """[(first, last)] of the runs of indices that follow each other."""
    runs = []
    for index in indices:
        if runs and runs[-1][1] == index - 1:
            runs[-1][1] = index
        else:
            runs.append([index, index])
    return [tuple(run) for run in runs]


class _Frames:
    """Turns an index of the compared frames into what a finding says about its frame."""

    def __init__(self, reference_start, candidate_start, step_ms, reference_frames):
        self.starts = (reference_start, candidate_start)
        self.step_ms = step_ms
        self.last = reference_frames - 1

    def frames(self, index, hold=None):
        # in the tail the reference is held at its last frame; in a frame that the
        # candidate has alone, at the frame `hold` of its last values
        ours = index if hold is None or index <= hold else hold
        return min(self.starts[0] + ours, self.last), self.starts[1] + index

    def time(self, index):
        # Without alignment there is no time zero: the time is that of the frame
        return index * self.step_ms

    def check(self, value, limit, index, hold=None):
        ours, theirs = self.frames(index, hold)
        return Check(value, limit, value <= limit + _EPSILON, ours, theirs, self.time(index))


def _largest(differences):
    """(value, index) of the largest of [(index, difference)]."""
    index, value = max(differences, key=lambda entry: abs(entry[1]))
    return abs(value), index


def _solo_steps(theirs, alone, span):
    """{index: (step, step before it)} of the candidate in the frames it has alone, as
    shares of `span`. There the reference is held and has no course to compare with, so a
    step is judged by the candidate's own course: against its step before, which for the
    first of these frames is the last step both sides have (none before the first value)."""
    def step(index):
        if index < 1 or theirs[index] is None or theirs[index - 1] is None:
            return 0.0
        return (theirs[index] - theirs[index - 1]) / span

    return {index: (step(index), step(index - 1)) for index in alone}


def _jump(part, quantity, frames, hold, start, end, steps, limit, progress, values, solo):
    """The Jump of the frames start to end, with the two steps into the frame whose
    difference of steps is the largest. In a frame the candidate has alone (`solo`) the
    reference is held and its step is none: the difference is that of the candidate's
    step to its own step before."""
    worst = max(range(start, end + 1), key=lambda index: abs(steps[index]))
    ours, theirs = values
    if worst in progress[0] and worst - 1 in progress[0]:
        reference_step = progress[0][worst] - progress[0][worst - 1]
        candidate_step = progress[1][worst] - progress[1][worst - 1]
        reference_lp = ours[worst] - ours[worst - 1]
    else:
        reference_step, candidate_step, reference_lp = 0.0, solo[worst][0], 0.0
    difference = abs(candidate_step) - abs(reference_step)
    larger = ("neither" if abs(difference) <= _EPSILON
              else "candidate" if difference > 0 else "reference")
    reference_frame, candidate_frame = frames.frames(start, hold)
    return Jump(part, quantity, reference_frame, candidate_frame, frames.frames(end)[1],
                frames.time(start), abs(steps[worst]), limit, candidate_step, reference_step,
                theirs[worst] - theirs[worst - 1], reference_lp, larger)


def _compare_quantity(part, quantity, ours, theirs, expectation, tolerances, floor, frames,
                      solo=None):
    """The QuantityResult for the two lists of values over the compared frames.

    `solo`, with a part that may last longer on the candidate: (hold, indices), the frames
    the candidate has alone and the frame of the reference's last values, which are held for
    them. They count for the values (mode all) and for the steps, not for the courses.
    """
    base = dict(part=part, quantity=quantity, mode=expectation.mode, reason=expectation.reason)
    if expectation.mode == "skip":
        return QuantityResult(verdict="skipped", worst="not compared", **base)
    both = [index for index, (a, b) in enumerate(zip(ours, theirs))
            if a is not None and b is not None]
    hold, alone = solo or (None, [])
    if not both:
        message = "the part is on both sides in no frame that is compared"
        return QuantityResult(verdict="deviation", message=message, worst=message,
                              severity=float("inf"), **base)

    checks = []  # (name, unit, Check)
    absolute = None
    if expectation.mode == "all":
        value, index = _largest([(index, theirs[index] - ours[index]) for index in both]
                                + [(index, theirs[index] - ours[hold]) for index in alone])
        absolute = frames.check(value, tolerances.absolute + floor, index, hold)
        checks.append(("absolute", " lp", absolute))

    first = both[0]
    range_r = max(ours[index] for index in both) - min(ours[index] for index in both)
    range_c = max(theirs[index] for index in both) - min(theirs[index] for index in both)
    # with the frames the candidate has alone: whether it moves at all
    reach_c = (max(theirs[index] for index in both + alone)
               - min(theirs[index] for index in both + alone))
    normalized = jump_limit = mean = None
    jumps = []
    problem = ""
    note = ""
    if expectation.mode == CLAMPED:
        # The progress is a share of the way from the first value to the last, and the
        # reference's is kept between 0 and 1: what it does beyond its end is not asked of
        # the candidate, whose own progress is not kept
        last = both[-1]
        way_r, way_c = ours[last] - ours[first], theirs[last] - theirs[first]
        if abs(way_r) <= tolerances.travel:
            problem = (f"the reference ends where it begins (a way of {abs(way_r):.2f} lp, "
                       f"not more than {tolerances.travel:g}): no course between its ends")
        elif abs(way_c) <= tolerances.travel:
            problem = (f"the candidate ends where it begins (a way of {abs(way_c):.2f} lp), "
                       f"the reference does not ({abs(way_r):.2f} lp)")
        else:
            share = floor / abs(way_r)
            progress_r = {index: min(1.0, max(0.0, (ours[index] - ours[first]) / way_r))
                          for index in both}
            progress_c = {index: (theirs[index] - theirs[first]) / way_c for index in both}
            differences = [(index, progress_c[index] - progress_r[index]) for index in both]
            value, index = _largest(differences)
            mean = sum(abs(difference) for _, difference in differences) / len(differences)
            normalized = frames.check(value, tolerances.normalized + share, index)
            checks.append(("normalized", "", normalized))
            jump_limit = tolerances.jump + share
            steps = {index: ((progress_c[index] - progress_c[index - 1])
                             - (progress_r[index] - progress_r[index - 1]))
                     for index in both if index - 1 in progress_r}
            solo = _solo_steps(theirs, alone, way_c)
            steps.update({index: step - before for index, (step, before) in solo.items()})
            for start, end in _runs([index for index in sorted(steps)
                                     if abs(steps[index]) > jump_limit + _EPSILON]):
                jumps.append(_jump(part, quantity, frames, hold, start, end, steps,
                                   jump_limit, (progress_r, progress_c), (ours, theirs), solo))
    elif range_r > tolerances.travel:
        if range_c <= tolerances.travel:
            problem = (f"the candidate does not move (range {range_c:.2f} lp), "
                       f"the reference does ({range_r:.2f} lp)")
            if expectation.mode == "all":
                # the absolute comparison says it with a number; no course can be compared
                note, problem = problem, ""
        else:
            share = floor / range_r
            progress_r = {index: (ours[index] - ours[first]) / range_r for index in both}
            progress_c = {index: (theirs[index] - theirs[first]) / range_c for index in both}
            differences = [(index, progress_c[index] - progress_r[index]) for index in both]
            value, index = _largest(differences)
            mean = sum(abs(difference) for _, difference in differences) / len(differences)
            normalized = frames.check(value, tolerances.normalized + share, index)
            checks.append(("normalized", "", normalized))
            jump_limit = tolerances.jump + share
            steps = {index: ((progress_c[index] - progress_c[index - 1])
                             - (progress_r[index] - progress_r[index - 1]))
                     for index in both if index - 1 in progress_r}
            solo = _solo_steps(theirs, alone, range_c)
            steps.update({index: step - before for index, (step, before) in solo.items()})
            for start, end in _runs([index for index in sorted(steps)
                                     if abs(steps[index]) > jump_limit + _EPSILON]):
                jumps.append(_jump(part, quantity, frames, hold, start, end, steps,
                                   jump_limit, (progress_r, progress_c), (ours, theirs), solo))
    else:
        note = (f"no course: the reference's range is {range_r:.2f} lp, "
                f"not more than {tolerances.travel:g}")
        if expectation.mode == "normalized" and reach_c > tolerances.travel:
            problem = (f"the candidate moves (range {reach_c:.2f} lp), the reference does not "
                       f"({range_r:.2f} lp)")

    passed = not problem and not jumps and all(check.passed for _, _, check in checks)
    severity = max([_severity(check) for _, _, check in checks]
                   + [jump.value / jump.limit for jump in jumps], default=0.0)
    if problem:
        worst = problem
        severity = float("inf")
    elif checks:
        name, unit, check = max(checks, key=lambda entry: _severity(entry[2]))
        worst = (f"{name} {check.value:.3f}{unit} (limit {check.limit:.3f}{unit}) at candidate "
                 f"frame {check.candidate_frame}, reference frame {check.reference_frame}")
        if jumps:
            worst += f"; {len(jumps)} jump{'s' if len(jumps) != 1 else ''}"
    else:
        worst = note
    return QuantityResult(
        verdict="passed" if passed else "deviation", absolute=absolute, normalized=normalized,
        normalized_mean=mean, jump_limit=jump_limit, jumps=tuple(jumps),
        reference_range=range_r, candidate_range=range_c, message=problem or note,
        worst=worst, severity=severity, **base)


def _relation(frames):
    """How many frames later, as a text: "2 frames later", "1 frame earlier"."""
    if frames == 0:
        return "in the same frame"
    return (f"{abs(frames)} frame{'' if abs(frames) == 1 else 's'} "
            f"{'later' if frames > 0 else 'earlier'}")


def _with_time_frame(result, reference, candidate, expectations, starts):
    """The result of a skipped quantity with "timeFrame": compared by when it begins to
    change and from when on it rests, each counted from its side's time zero (`starts`).
    Every other result is returned as it is."""
    entry = expectations.entry(result.part, result.quantity)
    if entry.mode != "skip" or not entry.time_frame:
        return result
    one = [(result.part, result.quantity)]
    limit = expectations.tolerances.lead_in
    first = [time_zero(track, one) for track in (reference, candidate)]
    first = [None if zero is None else zero + 1 for zero in first]
    rest = [last_motion(track, one) for track in (reference, candidate)]
    rest = [None if last is None else last + 1 for last in rest]
    if first[0] is None or first[1] is None:
        passed = first[0] is None and first[1] is None
        frame = TimeFrame(first[0], first[1], rest[0], rest[1], None, None, limit, passed)
        if passed:
            worst = "time frame: the quantity changes on neither side"
        else:
            still, moves, since = (("reference", "candidate", first[1]) if first[0] is None
                                   else ("candidate", "reference", first[0]))
            worst = (f"time frame: the {still} never changes, the {moves} does from frame "
                     f"{since} on")
    else:
        first_later = (first[1] - starts[1]) - (first[0] - starts[0])
        rest_later = (rest[1] - starts[1]) - (rest[0] - starts[0])
        passed = abs(first_later) <= limit and abs(rest_later) <= limit
        frame = TimeFrame(first[0], first[1], rest[0], rest[1], first_later, rest_later, limit,
                          passed)
        worst = (f"time frame: begins {_relation(first_later)} (candidate frame {first[1]}, "
                 f"reference frame {first[0]}), rests {_relation(rest_later)} (from candidate "
                 f"frame {rest[1]}, reference frame {rest[0]} on); limit {limit:g} "
                 f"frame{'' if limit == 1 else 's'}")
    return dataclasses.replace(
        result, verdict="passed" if passed else "deviation", worst=worst, time_frame=frame,
        severity=0.0 if passed else float("inf"))


def _held(values, start, length):
    """`length` values from `start` on; past the end the last value is held."""
    part = values[start:start + length]
    return part + [values[-1]] * (length - len(part))


def _compare_from(reference, candidate, expectations, compared, starts, rests):
    """(results, absences, length, tail, outlasts) for the two tracks compared from the frames
    `starts` on. `rests` says that the reference is at rest at its end: then the candidate's
    frames after the reference's last one are compared as well, with the reference's last
    values."""
    start_r, start_c = starts
    ours_left, theirs_left = reference.frames - start_r, candidate.frames - start_c
    tail = max(0, theirs_left - ours_left) if rests else 0
    length = max(0, min(ours_left, theirs_left) + tail)
    frames = _Frames(start_r, start_c, reference.step_ms, reference.frames)
    floor = 1 / reference.dpr
    results = []
    absences = []
    outlasts = []
    for part in reference.parts:
        ours = _held(reference.parts[part]["x"], start_r, length)
        theirs = candidate.parts[part]["x"][start_c:start_c + length]
        solo = None
        if any((part, quantity) in compared for quantity in QUANTITIES):
            entry = expectations.presence.get(part)
            mode = entry.mode if entry is not None else None
            for side, has, lacks in (("candidate", ours, theirs), ("reference", theirs, ours)):
                for first, last in _runs([index for index in range(length)
                                          if has[index] is not None and lacks[index] is None]):
                    # One side may have the part alone, up to the bound of the expectation:
                    # - "longer", the candidate in the frames after the reference's last
                    #   one with the part, when it has had the part in that frame too and
                    #   the reference never has it again;
                    # - "earlier", the candidate in the frames before the reference's first
                    #   one with the part, when the reference has not had the part before;
                    # - "shorter", the reference in the frames after the candidate's last
                    #   one with the part, when it has had the part in that frame too, the
                    #   candidate never has it again and has not lost it before `fromMs`
                    held = None
                    if (side == "reference" and mode == "longer" and first > 0
                            and ours[first - 1] is not None and theirs[first - 1] is not None
                            and all(value is None for value in ours[first:])):
                        held = first - 1
                        beside = frames.frames(first, first - 1)[0]
                    elif (side == "reference" and mode == "earlier"
                            and all(value is None for value in ours[:first])):
                        beside = frames.frames(min(last + 1, length - 1))[0]
                    elif (side == "candidate" and mode == "shorter" and first > 0
                            and ours[first - 1] is not None and theirs[first - 1] is not None
                            and all(value is None for value in theirs[first:])
                            and frames.time(first) >= entry.from_ms - _EPSILON):
                        beside = frames.frames(first)[0]
                    else:
                        beside = None
                    if beside is not None:
                        inside = [index for index in range(first, last + 1)
                                  if frames.time(index) <= entry.until_ms + _EPSILON]
                        if inside:
                            if held is not None:
                                solo = (held, inside)
                            outlasts.append(Outlast(
                                part, beside, frames.frames(first)[1],
                                frames.frames(inside[-1])[1], frames.time(inside[0]),
                                frames.time(inside[-1]), entry.until_ms, len(inside),
                                entry.reason, mode))
                            first = inside[-1] + 1
                        if first > last:
                            continue
                    reference_frame, candidate_frame = frames.frames(first)
                    absences.append(Absence(part, side, reference_frame, candidate_frame,
                                            frames.frames(last)[1], frames.time(first)))
        for quantity in QUANTITIES:
            results.append(_compare_quantity(
                part, quantity,
                _held(reference.parts[part][quantity], start_r, length),
                candidate.parts[part][quantity][start_c:start_c + length],
                expectations.entry(part, quantity), expectations.tolerances, floor, frames,
                solo))
    absences.sort(key=lambda absence: absence.candidate_frame)
    outlasts.sort(key=lambda outlast: outlast.candidate_frame)
    return results, absences, length, tail, outlasts


def _misfit(results):
    """How badly the normalized courses fit: the mean of the quantities' mean differences."""
    means = [result.normalized_mean for result in results if result.normalized_mean is not None]
    return sum(means) / len(means) if means else float("inf")


def _shifted(start_r, start_c, shift):
    """The two first frames with the candidate moved by `shift` frames against the reference."""
    if start_c + shift < 0:
        return start_r - shift, start_c  # no earlier frame: the reference starts later instead
    return start_r, start_c + shift


def compare_tracks(reference, candidate, expectations=None, align=True):
    """Compares two series.Track; returns a Comparison. The module docstring says how.

    Raises ValueError when the tracks do not fit each other.
    """
    check_fit(reference, candidate)
    expectations = expectations or Expectations()
    tolerances = expectations.tolerances
    compared = [(part, quantity) for part in reference.parts for quantity in QUANTITIES
                if expectations.entry(part, quantity).mode != "skip"]
    # what sets time zero: every quantity whose values or whose time is looked at
    timed = [(part, quantity) for part in reference.parts for quantity in QUANTITIES
             if expectations.entry(part, quantity).mode != "skip"
             or expectations.entry(part, quantity).time_frame]
    problems = []
    ours, theirs = time_zero(reference, timed), time_zero(candidate, timed)
    ends = last_motion(reference, compared)
    rests = ends is None or ends <= reference.frames - 1 - REST_FRAMES
    shift = 0
    starts = (0, 0)
    still = reference.extra.get("still") is True
    # A scene that is expected to stand still, and does on the reference: a candidate that
    # moves is the finding, with alignment and without
    stirs = still and ours is None and theirs is not None
    if stirs:
        problems.append("the scene is expected to stand still (\"still\" in the reference's "
                        f"header), the candidate moves from frame {theirs + 1} on")
    if align:
        for side, zero, other, other_zero in (("reference", ours, "candidate", theirs),
                                              ("candidate", theirs, "reference", ours)):
            if zero is None and other_zero is not None and not stirs:
                problems.append(f"the {side} never moves, the {other} moves from frame "
                                f"{other_zero + 1} on; the {side} is compared from its frame 0")
        starts = (ours or 0, theirs or 0)
    outcome = _compare_from(reference, candidate, expectations, compared, starts, rests)
    # A part that the candidate may show earlier ("earlier"): the reference's first motion is
    # then not where its motion began, which was up to its whole lead-in before. Its time
    # zero is tried on every frame before, and the one is kept with which the courses fit
    # best, if any fits that much better than where the part appears (as for a shift)
    if (align and ours is not None and theirs is not None
            and any(entry.mode == "earlier" for entry in expectations.presence.values())):
        best = SHIFT_GAIN * _misfit(outcome[0])
        for before in range(1, ours + 1):
            moved = (ours - before, starts[1])
            tried = _compare_from(reference, candidate, expectations, compared, moved, rests)
            if tried[2] > 0 and _misfit(tried[0]) < best - _EPSILON:
                best, starts, outcome = _misfit(tried[0]), moved, tried
    # With a gesture frame 0 is the same moment on both sides: the candidate is not shifted
    if (align and ours is not None and theirs is not None
            and gesture_points(reference) is None):
        best = SHIFT_GAIN * _misfit(outcome[0])
        for other in (-1, 1):
            moved = _shifted(*starts, other)
            tried = _compare_from(reference, candidate, expectations, compared, moved, rests)
            if tried[2] > 0 and _misfit(tried[0]) < best - _EPSILON:
                best, shift, outcome = _misfit(tried[0]), other, tried
        starts = _shifted(*starts, shift)
    results, absences, length, tail, outlasts = outcome

    # A part whose motion begins clearly later than the scene's on the reference, by the
    # lead-in limit or more, has a lead-in of its own there: its time zero is its own first
    # motion, on both sides, and it is compared from there
    placed = {part: PartAlignment(False, ours if align else None, theirs if align else None,
                                  shift, starts[0], starts[1], length, tail)
              for part in reference.parts}
    for part in reference.parts:
        own = [pair for pair in timed if pair[0] == part]
        if not (align and own and ours is not None and theirs is not None):
            continue
        zero_r, zero_c = time_zero(reference, own), time_zero(candidate, own)
        if zero_r is None or zero_c is None or zero_r - ours < max(1, tolerances.lead_in):
            continue

        def of_part(tried):
            return [result for result in tried[0] if result.part == part]

        begins = (zero_r, zero_c)
        moved_by = 0
        taken = _compare_from(reference, candidate, expectations, compared, begins, rests)
        if gesture_points(reference) is None:
            best = SHIFT_GAIN * _misfit(of_part(taken))
            for other in (-1, 1):
                moved = _shifted(zero_r, zero_c, other)
                tried = _compare_from(reference, candidate, expectations, compared, moved,
                                      rests)
                if tried[2] > 0 and _misfit(of_part(tried)) < best - _EPSILON:
                    best, moved_by, taken = _misfit(of_part(tried)), other, tried
            begins = _shifted(zero_r, zero_c, moved_by)
        results = [result for result in results if result.part != part] + of_part(taken)
        absences = sorted([absence for absence in absences if absence.part != part]
                          + [absence for absence in taken[1] if absence.part == part],
                          key=lambda absence: absence.candidate_frame)
        outlasts = sorted([outlast for outlast in outlasts if outlast.part != part]
                          + [outlast for outlast in taken[4] if outlast.part == part],
                          key=lambda outlast: outlast.candidate_frame)
        placed[part] = PartAlignment(True, zero_r, zero_c, moved_by, begins[0], begins[1],
                                     taken[2], taken[3])
        later = begins[1] - begins[0]
        if later > tolerances.lead_in:
            problems.append(
                f"the candidate's part {part} starts {later} frame{'' if later == 1 else 's'} "
                f"({later * reference.step_ms:g} ms) later after the trigger than the "
                f"reference's (limit {tolerances.lead_in:g} "
                f"frame{'' if tolerances.lead_in == 1 else 's'})")
    order = {part: index for index, part in enumerate(reference.parts)}
    results.sort(key=lambda result: (order[result.part], QUANTITIES.index(result.quantity)))
    results = [_with_time_frame(
        result, reference, candidate, expectations,
        (placed[result.part].reference_start, placed[result.part].candidate_start))
        for result in results]

    # The compared frames have to show the reference's motion to its end
    reached = starts[0] + length - tail - 1  # the reference's last compared frame
    if ends is not None and reached < ends:
        first = 0 if ours is None else ours + 1
        problems.append(
            "the candidate's series ends before the reference's motion does: "
            f"{max(0, reached - first + 1)} of {ends - first + 1} moving frames compared")
    left = (candidate.frames - starts[1]) - (reference.frames - starts[0])
    if left > 0 and not rests:
        problems.append(
            "the reference does not rest at its end; record a longer duration "
            f"({left} frame{'' if left == 1 else 's'} of the candidate after it "
            f"{'is' if left == 1 else 'are'} not compared)")

    later = starts[1] - starts[0]
    if align and ours is not None and theirs is not None and later > tolerances.lead_in:
        problems.append(
            f"the candidate starts {later} frame{'' if later == 1 else 's'} "
            f"({later * reference.step_ms:g} ms) later after the trigger than the reference "
            f"(limit {tolerances.lead_in:g} frame{'' if tolerances.lead_in == 1 else 's'})")

    alignment = Alignment(align, ours if align else None, theirs if align else None, shift,
                          length, tail, starts[0], starts[1], reference.frames,
                          candidate.frames, placed)
    passed = (not problems and not absences
              and all(result.verdict != "deviation" for result in results))
    return Comparison(passed, results, absences, alignment, expectations.tolerances, problems,
                      reference.step_ms, still, outlasts)
