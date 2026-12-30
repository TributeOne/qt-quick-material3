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
     over all compared frames and all quantities with a course, of the parts that have the
     scene's time zero and no stated shift (below); a shift of -1 or +1 is taken
     only when its misfit is less than half of the misfit without a shift. It is the mean and
     not the largest difference, and it has to be that much better, because one displaced
     frame, which is what this comparison is there to find, makes the largest difference
     smaller one frame off, and a frame displaced beyond the range of a quantity that goes
     out and comes back bends the whole progress of its side; neither may move the
     candidate.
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
Only a part that moves is set so: one of its quantities differs from its first value by
more than that half device pixel on both sides. A part that only comes or goes has no
motion of its own, keeps the scene's time zero, and a candidate that takes it away or shows
it at another time than the reference has an absence.
How long after the scene such a part starts, its stagger, is compared as well: on each side
the frames from the scene's first compared frame to the part's. The reference's stagger
holds the original's own latency, which a candidate need not have, so the candidate's may
be shorter by the reference's lead-in (the frames before the scene's time zero) and
`leadIn` frames, and longer by `leadIn` frames; beyond that it is "the candidate's part P
starts N frames after the scene's first motion, the reference's M frames: K frames earlier
(or later)". So a stagger of the original that the candidate has lost is found, once it is
longer than the original's latency and the limit. PartAlignment has both staggers.

A stated shift. Where the first motion of a part is known to be found a frame off on one
side (an original that moves a part in whole device pixels shows the first step of a slow
start only in the second frame), an entry of a quantity of that part may say so:

  {"label.x": {"mode": "normalized", "shift": 1, "reason": "..."}}

"shift" is -1, 0 or 1, the frames the candidate of this part is compared later: with 1 the
candidate's frame after its time zero is beside the reference's time zero, with -1 the
candidate's frame before its time zero is (where the candidate has no earlier frame, the
reference's frame after its time zero is beside the candidate's time zero), exactly as the
shift that step 2 finds and the reports print. It is the shift of the part's time zero: the
part is compared at that pairing, all its quantities, absences and presence, and step 2 is
not run for it, so a stated 0 keeps the candidate where the first motions set it. A part
with a time zero of its own is moved from that; a part with the scene's time zero is moved
alone, from where the scene's first motions set the two sides, and takes no part in the
search for the scene's shift. Entries of one part that state different shifts are an error;
an entry with a shift needs a reason in every mode and cannot have the mode skip. The late
start of the part after the trigger is judged with the shift, whichever time zero the part
has ("the candidate's part P starts N frames later after the trigger than the
reference's"), and so is the stagger of a part with its own time zero.
PartAlignment.stated has the key of the entry, and the reports name it. With align=False,
and where one side never moves, nothing is shifted.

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
have the part, v being the values, range the highest value minus the lowest, and way the
last value minus the first, with its sign:

  absolute     the largest |candidate - reference|, against `absolute` + 1 / dpr.
  normalized   only when the reference's range is above `travel` (a quantity that does not
               move has no course). Where the reference travels, |its way| above `travel`:
               progress = (v - first v) / way on each side by its own way, 0 at the begin,
               1 at the end and beyond 1 where the quantity goes beyond its end. What one
               side goes further beyond its end than the other is so a difference at that
               peak alone, a value as every other, against the same limit. Where the
               reference goes out and comes back (|way| not above `travel`):
               progress = (v - first v) / range on each side by its own range, so that
               such a quantity has a course as well. Either way: the largest
               |candidate's progress - reference's progress|, against `normalized` +
               (1 / dpr) / what the reference's progress is a share of, |its way| or its
               range. It tells whether the course in time is the same when the port keeps
               other end positions or sizes on purpose.
               Where the reference travels, the candidate has to, the same way round. A
               candidate whose own |way| is not above `travel` has no course: "the
               candidate ends where it begins" ("does not move" when its range is not
               above `travel` either), a deviation in the modes normalized and
               normalized-clamped; in mode all it is a note, and the absolute comparison
               says it with a number. A candidate whose way has the other sign would fit
               by its own way, so it is "the candidate runs the other way", a deviation in
               every mode. Where the reference goes out and comes back, a candidate whose
               range is not above `travel` "does not move", in the same modes.
               QuantityResult.course_by says "way" or "range", and has both ways.
  jumps        with the same progress: step = progress of a frame - progress of the frame
               before it. A frame is a jump when |candidate's step - reference's step| is
               above `jump` + the same share of 1 / dpr. Jumps in frames that follow
               each other are one jump, reported with its first frame: one displaced frame
               gives one jump at that frame (into it and out of it). A jump is a difference
               of two steps and says nothing about whose step it is: the Jump has both
               steps into the frame of the largest difference, as steps of progress and
               in logical pixels, and which side's is the larger one. A reference on whole
               device pixels steps where the candidate runs smoothly; that is a jump all
               the same, and its numbers show that it is the reference's.

dpr is the reference's: the original places parts on whole device pixels, so its values move
in steps of 1 / dpr, and that step is added to every limit as the floor of what can be told.

A part that one side has in a frame and the other has not is an absence, a deviation of its
own, reported with its frames. That holds for every part, whatever of its box is compared:
a part is in the picture or not, also when its four quantities are skipped, with a time
frame or without, and an entry for its presence (below) holds for it as for any other. A
part of which nothing sets time zero (every quantity plainly skipped) is looked at in the
frames the scene's alignment pairs. A quantity whose part is in no compared frame on both
sides is a deviation.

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
             shift). The frames the candidate has alone are one run that ends with the
             frame before the reference's first one with the part: frames before a gap
             of the candidate are an absence, and so is the whole run when the candidate
             has the part in the first frame of its series, before the trigger, since a
             part that is always there does not come earlier. In these frames there is
             no reference to compare with; the candidate's own course is judged, in every
             mode but skip (below, "Alone").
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
the candidate's step of progress, a share of what its progress is a share of over the
frames both sides have, differs from its own step before by more than the jump limit, the
step before the first of these frames being the last one both sides have. A part that goes on as it went has no
jump; one that leaps, or halts at once, has. The number of these frames is in the Outlast.
`untilMs` and `reason` are needed in every mode; the runs of all three modes are in
Comparison.outlasts, each with its mode.

Alone. A step that is like the step before it says nothing about where a part goes: a
part that turns round smoothly or speeds up steadily has no jump. So in the frames the
candidate has alone each quantity that is not skipped is also judged by its own course in
the frames both sides have.
Under "longer" the part is leaving or settling, and it goes on at most as it went:
  - Which way it went is its last value in the frames both sides have less its first one
    there. In no frame it has alone the candidate is behind that last value, against that
    way, by more than one device pixel of the reference (1 / dpr logical pixels, here and
    below taken up to the next 0.01, the precision of a track): "in the frames the candidate
    has alone it goes back: ...".
  - No step it takes that way is larger than its last step in the frames both sides have;
    what its steps are larger, summed over these frames, is not more than that one device
    pixel: "... it goes on faster than it went: ...". So it goes no further than going on
    at its last pace takes it, which for a part that still moved fast when the reference
    lost it is far: that pace is the candidate's own, and no more is known.
  - A quantity whose way over the frames both sides have is not more than that device
    pixel rested, and stays within one device pixel of its last value there: "... it
    moves: ..., and it rests over the frames both sides have".
Under "earlier" the part is coming, and nothing is known of its pace before:
  - Over these frames and the two frames both sides have after them, as far as they
    follow each other, the candidate does not turn back: once it has gone one way by more
    than `absolute` + 1 / dpr logical pixels, it is never back by more than that from the
    furthest it had come. "in the frames the candidate has alone it turns back: ...".
  - The sum of its steps in these frames, with the step into the first frame both sides
    have, is not more than its range over the frames both sides have, plus that slack.
  - No step of these frames, the one into the first frame both sides have included,
    differs from the candidate's next step by more than `jump` of what its progress is a
    share of (its way over the frames both sides have, or its range; its range also
    where it has no course) + 1 / dpr logical pixels: no jump is looked for there
    otherwise.
Each is a deviation of the quantity. What a part looks like in the frame after the bound,
where it is gone, is not judged.

Faint. A part that fades in or out over a tint ends at one step of the 255 a channel has, and
there 8 bits do not give its size (measure.py). So its width and its height are not judged in
a frame
  - that the candidate has alone, as the expectations allow it ("longer", "earlier"), and
  - of which the measuring says that nothing of the part is more than one step from the ground
    (Track.faint of the candidate).
Both have to hold: a frame both sides have is judged whatever it shows, and so is the one the
candidate has alone at two steps. Only what is measured from pictures says it; a track file
does not, and is compared as if it had no such frame. The centre and whether the part is there
are judged as ever. The frames around one that is left out join: the step out of it is that
from the last frame that was judged, undivided. These frames are in Comparison.unsized, and
the reports name them.

Modes, from the expectations:
  all          absolute, normalized and jumps (the default)
  normalized   normalized and jumps only. A candidate that does not move where the reference
               does, or moves where the reference does not, is a deviation here, since there
               is no course to show it.
  normalized-clamped
               for a quantity that the port keeps between its ends on purpose where the
               original goes beyond its end and comes back: as mode normalized, with the
               reference's progress kept between 0 and 1. A candidate that goes beyond its
               own end is beyond 1 and deviates; so does another course between the ends. A
               reference that ends where it begins (a way of not more than `travel`) has no
               course between its ends, which is a deviation in this mode, and so is a
               candidate that ends where it begins or runs the other way, as in mode
               normalized.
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
               The quantity also has to go somewhere as the reference's does: its range
               over the candidate's series is at least half of the reference's range over
               its own, and where the reference's last value differs from its first one by
               more than that half device pixel, the candidate's does too, the same way.
               What the values do between the begin and the rest is not judged.
               With "restsAtMs": N the entry says where the candidate rests, for a port
               whose quantity is at its end at another time than the original's on purpose:
               the candidate's rest then has to be within `leadIn` frames of N ms after its
               time zero (N / stepMs frames after the first frame its part is compared
               from, parts of a frame counting), earlier or later, and where the reference
               rests is printed and not judged. The begin is compared with the reference's
               as without it. N is computed from what moves the quantity, never taken from
               a capture. A quantity that changes on neither side deviates from such an
               entry. Only an entry with "timeFrame" can have it.

Expectations, the deliberate differences of one scene and scheme:

  {"thumb.x": {"mode": "normalized", "reason": "..."},
   "track.width": {"mode": "skip", "reason": "..."},
   "mark.width": {"mode": "skip", "timeFrame": true, "reason": "..."},
   "surface.height": {"mode": "skip", "timeFrame": true, "restsAtMs": 64, "reason": "..."},
   "label.x": {"mode": "normalized", "shift": 1, "reason": "..."},
   "bar.height": {"mode": "normalized-clamped", "reason": "..."},
   "dot.presence": {"mode": "earlier", "untilMs": 432, "reason": "..."},
   "tolerances": {"absolute": 1.0, "reason": "..."}}

A key is <part>.<quantity>, split at the last dot, or <part>.presence (above). Every entry
whose mode is not "all", and every entry with a "shift", needs a reason. "tolerances"
replaces defaults (absolute 0.5,
normalized 0.02, jump 0.05, travel 1.0, leadIn 2) for this scene and scheme and needs a
reason as well, a non-empty text beside the numbers: a limit set wide enough switches a
check off. An entry for a part or quantity that does not exist, an unknown mode or key, a
tolerance that is no number of at least 0, a "restsAtMs" that is no such number or has no
"timeFrame", a "shift" that is not -1, 0 or 1, has the mode skip or differs from another of
its part, and a missing reason raise ValueError.
"""

import dataclasses
import json
import math
from dataclasses import dataclass
from typing import NamedTuple, Optional

from .series import PRECISION, QUANTITIES

CLAMPED = "normalized-clamped"
MODES = ("all", "normalized", CLAMPED, "skip")
PRESENCE = "presence"  # in the place of a quantity: the entry is about the part being there
PRESENCE_MODES = ("longer", "earlier", "shorter")
SIZES = ("width", "height")  # the quantities 8 bits do not give of a part that is faint
REST_FRAMES = 3  # frames at the reference's end that must not change, for a tail to be compared
SHIFT_GAIN = 0.5  # a shift is taken when its misfit is less than this share of shift 0's
# Slack for the float noise of differences; far below anything measured.
_EPSILON = 1e-9


@dataclass(frozen=True)
class Tolerances:
    """Limits; a deviation equal to its limit is inside. The floor 1 / dpr comes on top."""

    absolute: float = 0.5  # logical pixels
    normalized: float = 0.02  # share of the way (of the range: the module docstring)
    jump: float = 0.05  # the same share, per step
    # logical pixels; a quantity with a smaller range has no course, and one with a
    # smaller way has a course by its range
    travel: float = 1.0
    lead_in: float = 2  # frames the candidate may start later than the reference ("leadIn")


# the key of a tolerance in an expectations file -> its field
TOLERANCE_KEYS = {"absolute": "absolute", "normalized": "normalized", "jump": "jump",
                  "travel": "travel", "leadIn": "lead_in"}


@dataclass(frozen=True)
class Expectation:
    mode: str = "all"
    reason: str = ""
    time_frame: bool = False  # mode skip: when it begins and rests is compared ("timeFrame")
    # with time_frame: the milliseconds after time zero at which the candidate is expected
    # to rest ("restsAtMs"); None: where the reference rests
    rests_at_ms: Optional[float] = None
    # the frames the candidate of this quantity's part is moved against the reference after
    # time zero was found, in the place of the search of step 2 ("shift"); None: not stated
    shift: Optional[int] = None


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
    shifts: dict = dataclasses.field(default_factory=dict)  # part -> (shift, the entry's key)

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
    shifts = {}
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
            if name not in ("mode", "reason", "timeFrame", "restsAtMs", "shift"):
                raise ValueError(f"{where}: unknown key {name!r} (known: mode, reason, "
                                 "timeFrame, restsAtMs, shift)")
        mode = value.get("mode", "all")
        if mode not in MODES:
            raise ValueError(
                f"{where}: mode: expected one of {', '.join(MODES)}, got {mode!r}")
        reason = value.get("reason", "")
        if not isinstance(reason, str):
            raise ValueError(f"{where}: reason: expected a text, got {reason!r}")
        if mode != "all" and not reason.strip():
            raise ValueError(f"{where}: mode {mode!r} needs a non-empty reason")
        shift = value.get("shift")
        if "shift" in value:
            if isinstance(shift, bool) or not isinstance(shift, int) or shift not in (-1, 0, 1):
                raise ValueError(f"{where}: shift: expected -1, 0 or 1, the frames the "
                                 f"candidate is compared later, got {shift!r}")
            if mode == "skip":
                raise ValueError(f"{where}: shift is for a quantity that is compared, not "
                                 "for mode 'skip'")
            if not reason.strip():
                raise ValueError(f"{where}: a shift needs a non-empty reason")
            if part in shifts and shifts[part][0] != shift:
                raise ValueError(
                    f"{where}: shift: {shift:+d}, but {shifts[part][1]} states "
                    f"{shifts[part][0]:+d}: the shift is that of the part's time zero, "
                    "one for all its quantities")
            shifts.setdefault(part, (shift, key))
        time_frame = value.get("timeFrame", False)
        if not isinstance(time_frame, bool):
            raise ValueError(f"{where}: timeFrame: expected true or false, got {time_frame!r}")
        if time_frame and mode != "skip":
            raise ValueError(f"{where}: timeFrame is for mode 'skip', not for mode {mode!r}: "
                             "every other mode compares the course itself")
        rests_at = value.get("restsAtMs")
        if "restsAtMs" in value:
            if (isinstance(rests_at, bool) or not isinstance(rests_at, (int, float))
                    or not rests_at >= 0 or rests_at == float("inf")):
                raise ValueError(f"{where}: restsAtMs: expected a number of at least 0, the "
                                 f"milliseconds after time zero, got {rests_at!r}")
            if not time_frame:
                raise ValueError(f"{where}: restsAtMs is for a skipped quantity with "
                                 "timeFrame: it says when that time frame ends")
        entries[(part, quantity)] = Expectation(mode, reason.strip(), time_frame, rests_at,
                                                shift)
    fields = {TOLERANCE_KEYS[name]: limit for name, limit in overrides.items()}
    return Expectations(dataclasses.replace(Tolerances(), **fields), entries, overrides,
                        tolerance_reason, presence, shifts)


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
    value: float  # the largest |candidate's step - reference's step|, as steps of progress
    limit: float
    # The two steps into the frame with that largest difference, as shares of each side's
    # way (or range, as the progress) and in logical pixels, and whose share is the larger
    # one: "candidate", "reference" or "neither". A step of the reference is no fault of the candidate.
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


class Unsized(NamedTuple):
    """The frames in which the width and the height of a part are not judged: the candidate
    has it alone there, and nothing of it is more than a step of 8 bits from the ground."""

    part: str
    quantities: tuple  # those of the two that are looked at elsewhere
    frames: tuple  # of the candidate, in order

    def runs(self):
        """[(first, last)] of the frames that follow each other."""
        return _runs(self.frames)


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
    # With "restsAtMs": the stated time after time zero, and the frames the candidate rests
    # later than that, which is then judged in the place of rest_later
    rest_stated_ms: Optional[float] = None
    rest_off: Optional[float] = None
    # highest - lowest value of each side over its whole series; None: no values
    reference_range: Optional[float] = None
    candidate_range: Optional[float] = None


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
    stated: str = ""  # the key of the expectation that states `shift`; "": it was searched
    # Of a part with its own time zero: the frames its comparison begins after the scene's,
    # on each side
    reference_stagger: Optional[int] = None
    candidate_stagger: Optional[int] = None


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
    # What the progress is a share of: "way" or "range"; "": no course
    course_by: str = ""
    reference_way: Optional[float] = None  # last compared value - first, with its sign
    candidate_way: Optional[float] = None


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
    unsized: list = dataclasses.field(default_factory=list)  # Unsized, parts in their order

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


def _moves(track, quantities):
    """Whether a value of one of the (part, quantity) pairs differs from the first one its
    part has by more than half a device pixel. A part that only comes or goes does not."""
    epsilon = 0.5 / track.dpr + _EPSILON
    for part, quantity in quantities:
        values = [value for value in track.parts[part][quantity] if value is not None]
        if values and max(values) - min(values) > epsilon:
            return True
    return False


def _turn(values, limit):
    """(index, way back) of the first value at which a course that has gone one way by more
    than `limit` is back by more than `limit` from the furthest it had come; None for a
    course that keeps its direction."""
    low = high = values[0]
    risen = fallen = 0.0  # the largest way up from a low before, and down from a high
    for index, value in enumerate(values):
        high, low = max(high, value), min(low, value)
        up, down = value - low, high - value
        if up > limit + _EPSILON and fallen > limit + _EPSILON:
            return index, up
        if down > limit + _EPSILON and risen > limit + _EPSILON:
            return index, down
        risen, fallen = max(risen, up), max(fallen, down)
        if down > limit + _EPSILON:
            low = value  # a new way down: what rises from here is a turn
        if up > limit + _EPSILON:
            high = value
    return None


def _outlast_problem(theirs, both, hold, alone, floor, frames):
    """What is wrong with the candidate's course in the frames it has alone after the
    reference's last one with the part ("longer"), as a text, or "".

    `both` are the frames both sides have, `hold` the last of them, `alone` the frames
    after it, `floor` one device pixel in logical pixels. The candidate goes on at most
    as it went: its way over the frames both sides have says which way that is, and its
    last step there how large a step may be. The values are rounded to the precision of a
    track, by which a difference of one device pixel can come out a little larger: the pixel
    is taken as the next number of that precision. The steps that are summed get no more than
    that together.
    """
    reach = math.ceil(floor * 10 ** PRECISION - _EPSILON) / 10 ** PRECISION
    start = theirs[hold]
    way = start - theirs[both[0]]
    if abs(way) <= reach + _EPSILON:
        # a quantity that rested goes nowhere
        for index in alone:
            if abs(theirs[index] - start) > reach + _EPSILON:
                return ("in the frames the candidate has alone it moves: at candidate frame "
                        f"{frames.frames(index)[1]} it is {abs(theirs[index] - start):.2f} lp "
                        "from where both sides had it last, and it rests over the frames "
                        f"both sides have (limit {reach:.2f} lp)")
        return ""
    sign = 1 if way > 0 else -1
    pace = abs(start - theirs[hold - 1]) if hold - 1 in both else 0.0
    more = 0.0  # what its steps are larger than that last step, summed
    before = start
    for index in alone:
        on = sign * (theirs[index] - start)
        if on < -reach - _EPSILON:
            return ("in the frames the candidate has alone it goes back: at candidate frame "
                    f"{frames.frames(index)[1]} it is {-on:.2f} lp behind where both sides "
                    f"had it last, against its way of {way:+.2f} lp over the frames both "
                    f"sides have (limit {reach:.2f} lp)")
        more += max(0.0, sign * (theirs[index] - before) - pace)
        before = theirs[index]
        if more > reach + _EPSILON:
            return ("in the frames the candidate has alone it goes on faster than it went: "
                    f"up to candidate frame {frames.frames(index)[1]} its steps are "
                    f"{more:.2f} lp more in all than its last step in the frames both "
                    f"sides have, {pace:.2f} lp, each (limit {reach:.2f} lp)")
    return ""


def _alone_problem(theirs, context, alone, after, span, slack, leap, frames):
    """What is wrong with the candidate's course in the frames it has alone before the
    reference's first one with the part ("earlier"), as a text, or "".

    `alone` are these frames, `context` the frames both sides have right after them, which
    say where the candidate goes on (`after`), `span` the
    candidate's range over the frames both sides have, `slack` what a value may be off in
    logical pixels, `leap` what a step may differ from the next one in logical pixels (the
    jump limit, of what the candidate's progress is a share of).
    The frames of `alone` and `context` follow each other, but for those that are not judged:
    a step is that from the frame before it in these.
    """
    order = sorted(alone + context)
    values = [theirs[index] for index in order]
    turn = _turn(values, slack)
    if turn is not None:
        return ("in the frames the candidate has alone it turns back: "
                f"{turn[1]:.2f} lp from the furthest it had come, at candidate frame "
                f"{frames.frames(order[turn[0]])[1]} (limit {slack:.2f} lp)")
    # the steps between the frames it has alone and into or out of them
    inside = [(before, index) for before, index in zip(order, order[1:])
              if index in alone or (after and before in alone)]
    total = sum(abs(theirs[index] - theirs[before]) for before, index in inside)
    gone = 0.0
    for before, index in inside:
        gone += abs(theirs[index] - theirs[before])
        if gone > span + slack + _EPSILON:
            return (f"in the frames the candidate has alone it goes {total:.2f} lp, further "
                    f"than its range over the frames both sides have, {span:.2f} lp (limit "
                    f"{span + slack:.2f} lp), from candidate frame "
                    f"{frames.frames(index)[1]} on")
    if leap is not None:
        for first, middle, index in zip(order, order[1:], order[2:]):
            step = theirs[index] - theirs[middle]
            before = theirs[middle] - theirs[first]
            if abs(step - before) > leap + _EPSILON:
                return ("in the frames the candidate has alone its step into candidate "
                        f"frame {frames.frames(middle)[1]}, {before:+.2f} lp, differs "
                        f"from its next one, {step:+.2f} lp, by more than {leap:.2f} lp")
    return ""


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


def _solo_steps(theirs, hold, alone, span):
    """{index: (step, step before it, step in logical pixels)} of the candidate in the frames
    it has alone, `alone`, which follow the frame `hold`; the first two are shares of `span`,
    what its progress is a share of. There the reference is held and has no course to compare
    with, so a step is judged by the candidate's own course: against its step before, which
    for the first of these frames is the last step both sides have (none before the first
    value). A step is that from the last frame that is judged, `hold` or one of `alone`."""
    if not alone:
        return {}
    steps = {}
    known = hold >= 1 and theirs[hold - 1] is not None
    before = theirs[hold] - theirs[hold - 1] if known else 0.0
    last = hold
    for index in alone:
        step = theirs[index] - theirs[last]
        steps[index] = (step / span, before / span, step)
        before, last = step, index
    return steps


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
        candidate_lp = theirs[worst] - theirs[worst - 1]
        reference_lp = ours[worst] - ours[worst - 1]
    else:
        reference_step, reference_lp = 0.0, 0.0
        candidate_step, _, candidate_lp = solo[worst]
    difference = abs(candidate_step) - abs(reference_step)
    larger = ("neither" if abs(difference) <= _EPSILON
              else "candidate" if difference > 0 else "reference")
    reference_frame, candidate_frame = frames.frames(start, hold)
    return Jump(part, quantity, reference_frame, candidate_frame, frames.frames(end)[1],
                frames.time(start), abs(steps[worst]), limit, candidate_step, reference_step,
                candidate_lp, reference_lp, larger)


def _compare_quantity(part, quantity, ours, theirs, expectation, tolerances, floor, frames,
                      solo=None, early=None, faint=()):
    """The QuantityResult for the two lists of values over the compared frames.

    `solo`, with a part that may last longer on the candidate: (hold, indices), the frames
    the candidate has alone and the frame of the reference's last values, which are held for
    them. They count for the values (mode all) and for the steps, not for the courses.
    `early`, with a part the candidate may show earlier: the frames it has alone before
    the reference's first one with the part. In both the candidate's own course is judged.
    `faint` are those of these frames in which the quantity is not judged.
    """
    base = dict(part=part, quantity=quantity, mode=expectation.mode, reason=expectation.reason)
    if expectation.mode == "skip":
        return QuantityResult(verdict="skipped", worst="not compared", **base)
    both = [index for index, (a, b) in enumerate(zip(ours, theirs))
            if a is not None and b is not None]
    hold, alone = solo or (None, [])
    alone = [index for index in alone if index not in faint]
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
    # What the progress is a share of, on each side by its own: the way from the first
    # compared value to the last where the reference has one, the range where it goes out
    # and comes back. None: no course
    last = both[-1]
    way_r, way_c = ours[last] - ours[first], theirs[last] - theirs[first]
    travels = abs(way_r) > tolerances.travel
    clamped = expectation.mode == CLAMPED
    span_r = span_c = None
    if clamped and not travels:
        problem = (f"the reference ends where it begins (a way of {abs(way_r):.2f} lp, "
                   f"not more than {tolerances.travel:g}): no course between its ends")
    elif range_r <= tolerances.travel:
        note = (f"no course: the reference's range is {range_r:.2f} lp, "
                f"not more than {tolerances.travel:g}")
        if expectation.mode == "normalized" and reach_c > tolerances.travel:
            problem = (f"the candidate moves (range {reach_c:.2f} lp), the reference does not "
                       f"({range_r:.2f} lp)")
    elif (range_c if not travels else abs(way_c)) <= tolerances.travel:
        if range_c <= tolerances.travel and not clamped:
            problem = (f"the candidate does not move (range {range_c:.2f} lp), "
                       f"the reference does ({range_r:.2f} lp)")
        else:
            problem = (f"the candidate ends where it begins (a way of {abs(way_c):.2f} lp), "
                       f"the reference does not ({abs(way_r):.2f} lp)")
        if expectation.mode == "all":
            # the absolute comparison says it with a number; no course can be compared
            note, problem = problem, ""
    elif travels and (way_c > 0) != (way_r > 0):
        # each progress is a share of its own way, so the two would fit all the same
        problem = (f"the candidate runs the other way: {way_c:+.2f} lp from its first "
                   f"value to its last, the reference {way_r:+.2f} lp")
    elif travels:
        span_r, span_c = way_r, way_c
    else:
        span_r, span_c = range_r, range_c
    if span_r is not None:
        share = floor / abs(span_r)
        progress_r = {index: (ours[index] - ours[first]) / span_r for index in both}
        if clamped:
            # what the reference does beyond its end is not asked of the candidate, whose
            # own progress is not kept
            progress_r = {index: min(1.0, max(0.0, value))
                          for index, value in progress_r.items()}
        progress_c = {index: (theirs[index] - theirs[first]) / span_c for index in both}
        differences = [(index, progress_c[index] - progress_r[index]) for index in both]
        value, index = _largest(differences)
        mean = sum(abs(difference) for _, difference in differences) / len(differences)
        normalized = frames.check(value, tolerances.normalized + share, index)
        checks.append(("normalized", "", normalized))
        jump_limit = tolerances.jump + share
        steps = {index: ((progress_c[index] - progress_c[index - 1])
                         - (progress_r[index] - progress_r[index - 1]))
                 for index in both if index - 1 in progress_r}
        solo = _solo_steps(theirs, hold, alone, span_c)
        steps.update({index: step - before for index, (step, before, _) in solo.items()})
        for start, end in _runs([index for index in sorted(steps)
                                 if abs(steps[index]) > jump_limit + _EPSILON]):
            jumps.append(_jump(part, quantity, frames, hold, start, end, steps,
                               jump_limit, (progress_r, progress_c), (ours, theirs), solo))
    # In frames the candidate has alone it keeps its direction and does not go further
    # than it goes in the frames both sides have
    slack = tolerances.absolute + floor
    lonely = ""
    if alone:
        lonely = _outlast_problem(theirs, both, hold, alone, floor, frames)
    judged = [index for index in early or () if index not in faint]
    if judged and not lonely:
        # the frames both sides have right after them, as far as they follow each other
        after = []
        for index in (early[-1] + 1, early[-1] + 2):
            if index not in both:
                break
            after.append(index)
        # a step there is judged as a share of what the progress is a share of
        scale = abs(span_c) if span_c is not None else range_c
        lonely = _alone_problem(theirs, after, judged, True, range_c, slack,
                                tolerances.jump * scale + floor, frames)

    problem = problem or lonely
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
        reference_range=range_r, candidate_range=range_c,
        course_by="" if span_r is None else "way" if travels else "range",
        reference_way=way_r, candidate_way=way_c, message=problem or note,
        worst=worst, severity=severity, **base)


def _frames(count):
    return f"{count:g} frame{'' if count == 1 else 's'}"


def _relation(frames):
    """How many frames later, as a text: "2 frames later", "1 frame earlier"."""
    if frames == 0:
        return "in the same frame"
    return (f"{abs(frames):g} frame{'' if abs(frames) == 1 else 's'} "
            f"{'later' if frames > 0 else 'earlier'}")


def _without(track, part, quantity, frames):
    """The track with the quantity of the part in these frames, which are not judged, as in
    the judged frame before them, or as in the one after them where the part is not before."""
    values = list(track.parts[part][quantity])
    for index in frames:
        values[index] = values[index - 1] if index > 0 else None
    for index in reversed(frames):
        if values[index] is None and index + 1 < len(values):
            values[index] = values[index + 1]
    return dataclasses.replace(
        track, parts={**track.parts, part: {**track.parts[part], quantity: values}})


def _with_time_frame(result, reference, candidate, expectations, starts, unsized):
    """The result of a skipped quantity with "timeFrame": compared by when it begins to
    change and from when on it rests, each counted from its side's time zero (`starts`).
    Every other result is returned as it is."""
    entry = expectations.entry(result.part, result.quantity)
    if entry.mode != "skip" or not entry.time_frame:
        return result
    for left_out in unsized:
        if left_out.part == result.part and result.quantity in left_out.quantities:
            candidate = _without(candidate, result.part, result.quantity, left_out.frames)
    one = [(result.part, result.quantity)]
    limit = expectations.tolerances.lead_in
    first = [time_zero(track, one) for track in (reference, candidate)]
    first = [None if zero is None else zero + 1 for zero in first]
    rest = [last_motion(track, one) for track in (reference, candidate)]
    rest = [None if last is None else last + 1 for last in rest]
    stated = entry.rests_at_ms
    if first[0] is None or first[1] is None:
        neither = first[0] is None and first[1] is None
        passed = neither and stated is None
        frame = TimeFrame(first[0], first[1], rest[0], rest[1], None, None, limit, passed,
                          stated)
        if passed:
            worst = "time frame: the quantity changes on neither side"
        elif neither:
            worst = ("time frame: the quantity changes on neither side, and the expectation "
                     f"says that the candidate's rests {stated:g} ms after time zero "
                     "(restsAtMs)")
        else:
            still, moves, since = (("reference", "candidate", first[1]) if first[0] is None
                                   else ("candidate", "reference", first[0]))
            worst = (f"time frame: the {still} never changes, the {moves} does from frame "
                     f"{since} on")
    else:
        first_later = (first[1] - starts[1]) - (first[0] - starts[0])
        rest_later = (rest[1] - starts[1]) - (rest[0] - starts[0])
        begins = (f"time frame: begins {_relation(first_later)} (candidate frame {first[1]}, "
                  f"reference frame {first[0]}), rests ")
        if stated is None:
            rest_off = None
            passed = abs(first_later) <= limit and abs(rest_later) <= limit
            rests = (f"{_relation(rest_later)} (from candidate frame {rest[1]}, reference "
                     f"frame {rest[0]} on)")
        else:
            # where the candidate rests is said: its rest is judged against that time, and
            # the reference's rest is told only
            step = reference.step_ms
            rest_off = (rest[1] - starts[1]) - stated / step
            if abs(rest_off - round(rest_off)) <= _EPSILON:
                rest_off = round(rest_off)
            passed = abs(first_later) <= limit and abs(rest_off) <= limit + _EPSILON
            rests = (f"{_relation(rest_off)} {'as' if rest_off == 0 else 'than'} stated (from "
                     f"candidate frame {rest[1]} on, {(rest[1] - starts[1]) * step:g} ms "
                     f"after time zero; stated: {stated:g} ms, restsAtMs; the reference "
                     f"rests from its frame {rest[0]} on, {(rest[0] - starts[0]) * step:g} "
                     "ms after its time zero)")
        worst = f"{begins}{rests}; limit {limit:g} frame{'' if limit == 1 else 's'}"
        # The quantity has to go somewhere as the reference's does: over at least half its
        # range, and from its first value to its last the same way
        ranges, ways = [], []
        for track in (reference, candidate):
            values = [value for value in track.parts[result.part][result.quantity]
                      if value is not None]
            ranges.append(round(max(values) - min(values), 9))
            ways.append(values[-1] - values[0])
        still = [abs(way) <= 0.5 / track.dpr + _EPSILON
                 for way, track in zip(ways, (reference, candidate))]
        if ranges[1] < ranges[0] / 2 - _EPSILON:
            passed = False
            worst = (f"time frame: the candidate's quantity has a range of {ranges[1]:.2f} "
                     f"lp, less than half of the reference's {ranges[0]:.2f} lp")
        elif not still[0] and (still[1] or (ways[1] > 0) != (ways[0] > 0)):
            passed = False
            worst = (f"time frame: the candidate's quantity ends {ways[1]:+.2f} lp from "
                     f"where it began, the reference's {ways[0]:+.2f} lp: not the same way")
        frame = TimeFrame(first[0], first[1], rest[0], rest[1], first_later, rest_later, limit,
                          passed, stated, rest_off, ranges[0], ranges[1])
    return dataclasses.replace(
        result, verdict="passed" if passed else "deviation", worst=worst, time_frame=frame,
        severity=0.0 if passed else float("inf"))


def _held(values, start, length):
    """`length` values from `start` on; past the end the last value is held."""
    part = values[start:start + length]
    return part + [values[-1]] * (length - len(part))


def _compare_from(reference, candidate, expectations, starts, rests):
    """(results, absences, length, tail, outlasts, unsized) for the two tracks compared from
    the frames `starts` on. `rests` says that the reference is at rest at its end: then the
    candidate's frames after the reference's last one are compared as well, with the
    reference's last values."""
    start_r, start_c = starts
    ours_left, theirs_left = reference.frames - start_r, candidate.frames - start_c
    tail = max(0, theirs_left - ours_left) if rests else 0
    length = max(0, min(ours_left, theirs_left) + tail)
    frames = _Frames(start_r, start_c, reference.step_ms, reference.frames)
    floor = 1 / reference.dpr
    results = []
    absences = []
    outlasts = []
    unsized = []
    for part in reference.parts:
        ours = _held(reference.parts[part]["x"], start_r, length)
        theirs = candidate.parts[part]["x"][start_c:start_c + length]
        solo = early = None
        # A part is in a frame or not, whatever of its box is compared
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
                #   one with the part, up to that frame without a break, when the
                #   reference has not had the part before and the candidate has not had
                #   it in the first frame of its series, before the trigger;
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
                        and all(value is None for value in ours[:first])
                        and last + 1 < length and ours[last + 1] is not None
                        and all(value is None
                                for value in candidate.parts[part]["x"][:1])):
                    beside = frames.frames(last + 1)[0]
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
                        elif mode == "earlier" and inside[-1] == last:
                            early = inside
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
        faint = [index for index in (solo[1] if solo else early or ())
                 if frames.frames(index)[1] in candidate.faint.get(part, ())]
        looked_at = tuple(
            quantity for quantity in SIZES
            if expectations.entry(part, quantity).mode != "skip"
            or expectations.entry(part, quantity).time_frame)
        if faint and looked_at:
            unsized.append(Unsized(part, looked_at,
                                   tuple(frames.frames(index)[1] for index in faint)))
        for quantity in QUANTITIES:
            results.append(_compare_quantity(
                part, quantity,
                _held(reference.parts[part][quantity], start_r, length),
                candidate.parts[part][quantity][start_c:start_c + length],
                expectations.entry(part, quantity), expectations.tolerances, floor, frames,
                solo, early, faint if quantity in SIZES else ()))
    absences.sort(key=lambda absence: absence.candidate_frame)
    outlasts.sort(key=lambda outlast: outlast.candidate_frame)
    return results, absences, length, tail, outlasts, unsized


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
    outcome = _compare_from(reference, candidate, expectations, starts, rests)
    # A part that the candidate may show earlier ("earlier"): the reference's first motion is
    # then not where its motion began, which was up to its whole lead-in before. Its time
    # zero is tried on every frame before, and the one is kept with which the courses fit
    # best, if any fits that much better than where the part appears (as for a shift)
    if (align and ours is not None and theirs is not None
            and any(entry.mode == "earlier" for entry in expectations.presence.values())):
        best = SHIFT_GAIN * _misfit(outcome[0])
        for before in range(1, ours + 1):
            moved = (ours - before, starts[1])
            tried = _compare_from(reference, candidate, expectations, moved, rests)
            if tried[2] > 0 and _misfit(tried[0]) < best - _EPSILON:
                best, starts, outcome = _misfit(tried[0]), moved, tried
    # A part whose shift the expectations state is placed by that and takes no part in the
    # search for the scene's
    stated = expectations.shifts if align else {}
    # A part whose motion begins clearly later than the scene's on the reference, by the
    # lead-in limit or more, has a lead-in of its own there (below). Only a part that moves
    # is one: a part that only comes or goes has no motion of its own to be set on
    apart = set()
    for part in reference.parts:
        own = [pair for pair in timed if pair[0] == part]
        if not (align and own and ours is not None and theirs is not None):
            continue
        zero_r, zero_c = time_zero(reference, own), time_zero(candidate, own)
        if (zero_r is not None and zero_c is not None
                and zero_r - ours >= max(1, tolerances.lead_in)
                and _moves(reference, own) and _moves(candidate, own)):
            apart.add(part)

    def searched(tried):
        # neither kind of part says where the scene is: each is placed by itself
        return [result for result in tried[0]
                if result.part not in stated and result.part not in apart]

    found = starts  # where the first motions set the two sides, before any shift
    # With a gesture frame 0 is the same moment on both sides: the candidate is not shifted
    if (align and ours is not None and theirs is not None
            and gesture_points(reference) is None):
        best = SHIFT_GAIN * _misfit(searched(outcome))
        for other in (-1, 1):
            moved = _shifted(*starts, other)
            tried = _compare_from(reference, candidate, expectations, moved, rests)
            if tried[2] > 0 and _misfit(searched(tried)) < best - _EPSILON:
                best, shift, outcome = _misfit(searched(tried)), other, tried
        starts = _shifted(*starts, shift)
    results, absences, length, tail, outlasts, unsized = outcome

    # A part with a lead-in of its own: its time zero is its own first motion, on both
    # sides, and it is compared from there
    placed = {part: PartAlignment(False, ours if align else None, theirs if align else None,
                                  shift, starts[0], starts[1], length, tail)
              for part in reference.parts}
    for part in reference.parts:
        own = [pair for pair in timed if pair[0] == part]
        if not (align and own and ours is not None and theirs is not None):
            continue
        zero_r, zero_c = time_zero(reference, own), time_zero(candidate, own)
        alone = part in apart
        said = stated.get(part)
        if not alone and said is None:
            continue

        def of_part(tried):
            return [result for result in tried[0] if result.part == part]

        # a part that keeps the scene's time zero is moved from where the scene was found
        begins = (zero_r, zero_c) if alone else found
        zero_r, zero_c = begins
        moved_by = 0
        if said is not None:
            # the shift is stated: it is applied, and none is searched
            moved_by = said[0]
            begins = _shifted(zero_r, zero_c, moved_by)
        taken = _compare_from(reference, candidate, expectations, begins, rests)
        if said is None and gesture_points(reference) is None:
            best = SHIFT_GAIN * _misfit(of_part(taken))
            for other in (-1, 1):
                moved = _shifted(zero_r, zero_c, other)
                tried = _compare_from(reference, candidate, expectations, moved, rests)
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
        unsized = ([entry for entry in unsized if entry.part != part]
                   + [entry for entry in taken[5] if entry.part == part])
        # how long after the scene the part starts, on each side
        stagger_r, stagger_c = begins[0] - starts[0], begins[1] - starts[1]
        placed[part] = PartAlignment(
            alone, zero_r if alone else ours, zero_c if alone else theirs, moved_by,
            begins[0], begins[1], taken[2], taken[3], said[1] if said is not None else "",
            stagger_r if alone else None, stagger_c if alone else None)
        later = begins[1] - begins[0]
        if later > tolerances.lead_in:
            problems.append(
                f"the candidate's part {part} starts {later} frame{'' if later == 1 else 's'} "
                f"({later * reference.step_ms:g} ms) later after the trigger than the "
                f"reference's (limit {tolerances.lead_in:g} "
                f"frame{'' if tolerances.lead_in == 1 else 's'})")
        if not alone:
            continue
        # The reference's stagger holds its own latency, which a candidate need not have:
        # it may be shorter by the reference's lead-in and the limit, and longer by the limit
        staggers = (f"the candidate's part {part} starts {_frames(stagger_c)} after the "
                    f"scene's first motion, the reference's {_frames(stagger_r)}: ")
        if stagger_c - stagger_r > tolerances.lead_in:
            problems.append(f"{staggers}{_frames(stagger_c - stagger_r)} later (limit "
                            f"{_frames(tolerances.lead_in)})")
        elif stagger_r - stagger_c > ours + tolerances.lead_in:
            problems.append(
                f"{staggers}{_frames(stagger_r - stagger_c)} earlier (limit "
                f"{_frames(ours + tolerances.lead_in)}: the reference's lead-in of "
                f"{_frames(ours)}, which a candidate need not have, and "
                f"{_frames(tolerances.lead_in)})")
    order = {part: index for index, part in enumerate(reference.parts)}
    results.sort(key=lambda result: (order[result.part], QUANTITIES.index(result.quantity)))
    unsized.sort(key=lambda entry: order[entry.part])
    results = [_with_time_frame(
        result, reference, candidate, expectations,
        (placed[result.part].reference_start, placed[result.part].candidate_start), unsized)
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
                      reference.step_ms, still, outlasts, unsized)
