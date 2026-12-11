# 0014. Icons: the fonts of Material Design icons, each name drawn by the glyph that has the original's drawing

Status: accepted (2026-12-11). Supersedes [0005](0005-material-icons-font.md) and the part
of [0004](0004-license-bsd-3-clause.md) that concerns the icon font.

## Context

Decision 0005 took the icon font from the Flutter SDK: one file with a glyph for every
constant of the source's class `Icons`, shipped with a license text of its own. The icons
are published by their maker in the repository
https://github.com/google/material-design-icons, which states the Apache License 2.0 for
them. The owner of this project chose that repository as the origin of the icon fonts, with
the Apache text, and no file of the Flutter SDK in this repository.

The two origins are not the same thing in another file:

- Upstream has four font files, one per style (regular, outlined, round, sharp), each with
  a list of its glyph names and code points (`.codepoints`). The SDK font has all styles
  in one file under code points of its own. Of the 8,825 names of `icons.dart`, one has
  the same code point in both.
- The names differ in part. `icons.dart` spells a leading number (`eight_k` is `8k`), adds
  an underscore to a Dart keyword (`class_`), marks the style by a suffix, and has names
  that upstream has under another name or not at all.
- The drawings differ in part. The SDK font often holds, under a regular name, the drawing
  upstream has in another style's file, and for some names a drawing no upstream file has.

The drawings were measured (`tools/icons/check_drawings.py`): the glyph of the SDK font
and an upstream glyph are each drawn white on black at 96 pixels into an image of 128 by
128 pixels, at the same place, and the pixels whose gray values are at least 64 of 255
apart are counted. One criterion, in pixels: 0 is equal, 1 to 12 is near (the difference
between the TrueType and the CFF form of the same curve), more than 12 differs.

## Decision

- The icon fonts are the four font files of Material Design icons at the commit in
  `cmake/SourcePin.cmake`, unchanged, with the repository's Apache License 2.0 text beside
  them and the four `.codepoints` lists. The build stops when a file is not the pinned one.
- The names stay those of `icons.dart`, with its `matchTextDirection` flags: the API is
  ported. No name is dropped and none is replaced silently.
- The table has, per name, a font file and a code point in that file. The principle: a
  name is drawn by the upstream glyph that has the SDK font's drawing whenever such a glyph
  exists; only where none exists it is drawn by the upstream glyph of its own name.
- By name (`tools/icons/gen_icons.py`): a name that ends in the word of a style and is, as
  a whole, a name of the regular list is that regular icon (`insert_chart_outlined`,
  `wifi_tethering_error_rounded`). Otherwise the suffix `_outlined`, `_rounded` or `_sharp`
  selects the file and the rest is the upstream name: as it is, without the trailing
  underscore, or with its leading number in digits. A name that resolves by nothing stops
  the generator.
- By alias (`tools/icons/aliases.txt`), 25 names whose drawing is upstream under another
  name, pixel-equal:

  | Upstream name | Names |
  |---|---|
  | `123` | `onetwothree`, `onetwothree_outlined`, `onetwothree_rounded`, `onetwothree_sharp` |
  | `3d_rotation` | `threed_rotation`, `threed_rotation_outlined`, `threed_rotation_rounded`, `threed_rotation_sharp` |
  | `content_copy` | `copy` |
  | `content_cut` | `cut` |
  | `content_paste` | `paste` |
  | `door_back` | `door_back_door`, `door_back_door_outlined`, `door_back_door_rounded`, `door_back_door_sharp` |
  | `door_front` | `door_front_door`, `door_front_door_outlined`, `door_front_door_rounded`, `door_front_door_sharp` |
  | `reviews` | `try_sms_star`, `try_sms_star_outlined`, `try_sms_star_rounded`, `try_sms_star_sharp` |

  These 23 have no upstream glyph of their own name. Plain `threed_rotation` is the
  outlined `3d_rotation`; the regular one is 13 pixels off. Two more have an upstream
  glyph of their own name that is another drawing, while the SDK font's drawing is
  upstream under another name: `add_ic_call` is `add_call` (its own name: 21 pixels),
  `leave_bags_at_home` is `no_luggage` (60 pixels).
- By style (`tools/icons/reassigned.txt`), decision A: a name whose own glyph is not equal,
  while the glyph of the same upstream name in another style's file is closer and within 12
  pixels, is drawn by that file. Among several files the one with the fewest pixels, then
  the first of outlined, rounded, sharp, regular. 177 names: 125 drawn by the outlined
  file, 19 by the round one, 33 by the sharp one. `playlist_add`, for example, is the
  outlined `playlist_add` (0 pixels; the regular one is 96 pixels off). 173 of them are
  equal there. Four are near there and closer than in their own style:

  | Name | Drawn by | Pixels there | Pixels in its own style |
  |---|---|---|---|
  | `border_color` | sharp | 10 | 1190 |
  | `forward_5` | outlined | 3 | 29 |
  | `lightbulb_outline` | rounded | 1 | 11 |
  | `traffic` | rounded | 6 | 13 |

- Decision B (`tools/icons/differing.txt`): for 39 names no upstream file has the SDK
  font's drawing: no glyph of the name is equal or near in any style, and no glyph of any
  other name is equal. They keep their name and are drawn by the upstream glyph of that
  name in their own style. The
  class is reviewed per name, slight below 100 pixels and clear from there; all are of the
  regular style. With the pixels of each:

  Slight (25): `call` 22, `dialer_sip` 19, `forward_10` 27, `gps_off` 22, `leak_remove` 14,
  `location_disabled` 22, `notifications_active` 28, `notifications_on` 28,
  `panorama_photosphere` 35, `panorama_photosphere_select` 19, `perm_phone_msg` 21,
  `phone_bluetooth_speaker` 21, `phone_disabled` 19, `phone_forwarded` 21, `phone_in_talk`
  21, `phone_missed` 30, `phone_paused` 21, `ring_volume` 30, `screen_lock_rotation` 15,
  `sentiment_satisfied_alt` 30, `settings_phone` 21, `swipe` 87, `sync_disabled` 14,
  `update` 30, `wifi_off` 19.

  Clear (14): `account_balance` 523, `bed` 762, `cases` 3494, `desktop_mac` 3906,
  `desktop_windows` 4756, `directions` 414, `directions_off` 1127, `kitchen` 3202, `repeat_one_on` 1748,
  `settings` 526, `shuffle_on` 1424, `snowing` 430, `sunny_snowing` 947, `voice_chat` 2158.

- 73 names stay in their own style at 1 to 12 pixels (`tools/icons/near.txt`): the same
  drawing with another outline, and no other style's file has a closer one. They are a
  list with the pixels, not only a number, so that a new pin shows what changed.

## Consequences

- The numbers, for 8,825 names: 8,709 are drawn pixel-equal to the original (8,511 by
  their name in their own style, 25 by alias, 173 by another style's file), 77 near (73 in
  their own style, 4 in another), 39 differently (25 slight, 14 clear). The name rules
  find the glyph of 8,800 names, the aliases that of 25.
- The lists are reviewed data that the measurement produced. `check_drawings.py` repeats
  the measurement against the SDK font and fails on any difference; it is the CTest entry
  `icons/drawings`, skipped without the font, which is read from outside and never copied
  into the repository. `check_lists.py` needs nothing from outside and pins the numbers
  (`icons/lists`). The measure depends on the rasterizer: the lists were made with Pillow
  13.0.0 and FreeType 2.14.3.
- An icon is a code point in one of four families, so `Icon` sets the font family per
  name. A code point alone means nothing: `IconData.codePoint` is not the source's.
- The 39 names look different from the original. An app that needs the original's drawing
  of one of them brings it as its own image.
- The reference images of the image comparison (`tools/golden`) are still drawn by the
  original with its own font, which is not in this repository. For the 39 names, and
  within the edge pixels for the 77 near ones, an icon in a reference image is not what
  this port draws.
- The library ships four font files instead of one: about 1.4 MB of resources instead of
  1.6 MB.
- `THIRD_PARTY_NOTICES.md` names the repository, the commit, the files and the license.
  An app that ships the library reproduces
  `src/material3/icons/MaterialDesignIcons_LICENSE.txt`.
- Moving the pin of the source or of the fonts: run `gen_icons.py`, then
  `check_drawings.py --write`, review the changed lists, and change the numbers in
  `check_lists.py` and in a new record.
