# 0024. The selection parts of text on iOS and macOS are the source's Cupertino ones

Status: accepted (2026-12-17)

Supersedes the iOS and macOS part of [0023](0023-material-selection-parts-on-every-platform.md),
which stays in force for Android, Fuchsia, Linux and Windows. Adds to
[0022](0022-a-tool-may-make-a-menu-native.md).

## Context

0023 drew the Material selection parts on every platform. On the iPhone and the Mac that
does not feel like the system: the handles, their size, the double tap, the drag of a handle
through sentences, the loupe and the menu are what users of these platforms know. The source
itself does not draw the Material parts there. Where its platform is iOS, a `TextField` and a
`SelectableText` of `material_ui` 1.13.0 take the Cupertino handle controls
(`cupertinoTextSelectionHandleControls`, `text_field.dart:1630-1650`,
`selectable_text.dart:706-717`), the Cupertino magnifier (`CupertinoTextMagnifier`,
`magnifier.dart:36-58`), and on iOS 16 and later the system's edit menu
(`SystemContextMenu`, `text_field.dart:928-935`; framework 3.47.9
`widgets/system_context_menu.dart:130-148`), with the Cupertino toolbar where that menu is not
there (a text that cannot be edited, an older iOS). Where its platform is macOS, they take the
Cupertino desktop controls (`cupertinoDesktopTextSelectionHandleControls`) and the Cupertino
desktop menu. Those parts belong to the package `cupertino_ui` 1.1.8, which this project already
pins for the scroll bar of iOS.

The system's own parts are the best match. Qt draws its text itself, so the system shows
them only through code that talks to UIKit and AppKit, which this style does not hold (its
only such code asks the pasteboard whether it has a text). A toolkit from outside can: the
system's edit menu for a selection drawn by Qt (`UIEditMenuInteraction`), and the system's
loupe (`UITextLoupeSession`, iOS 17 and later). Whether UIKit's loupe shows Qt's content
without lag is still open.

## Decision

- With `Theme.StyleControls`, the selection on iOS (`Theme.platform: Theme.IOS`) has the
  source's Cupertino parts: `cupertino_ui`'s handles, its toolbar and its magnifier, with the
  labels of `CupertinoLocalizations`. The gestures stay the framework's branch of iOS, as before;
  what the Cupertino controls change is ported with them (a handle takes no tap, a press on a
  drawn handle begins its drag).
- The system's parts come first, through two hooks that a tool from outside fills, both
  inherited properties of `Theme`:
  - `Theme.selectionMenu`: an object with `supported`, `show(item, rect, actions, text)`,
    `hide()` and the signals `triggered(action, text)` and `closed()`. When it is there and
    supported, the style shows it where the source shows the system's edit menu, a field
    that can be edited, and draws no toolbar; otherwise the Cupertino toolbar.
  - `Theme.selectionLoupe`: an object with `supported`, `begin(item, point, caretRect,
    tracksCaret)`, `move(point, caretRect, tracksCaret)` and `end()`, the calls of the toolkit's loupe. When
    it is there, supported and accepts the begin, the style drives it from its handle drags
    and long presses, with the editor as the item and the finger and the caret in its
    coordinates, and draws no magnifier; otherwise the Cupertino magnifier.
  The style calls both by name and needs nothing else of them, so a tool needs no type of
  this style.
- The ported Cupertino magnifier and toolbar are the fallback, for builds without such a tool
  and for systems that do not have the native part: a port of what the source draws and does,
  without polish beyond it.
- On macOS (`Theme.MacOS`) the selection gets the source's desktop parts of the Cupertino
  library: the desktop menu of `cupertino_ui` and the macOS branches of the mouse (a drag that
  goes on from a double click goes word by word). Qt's editor keeps its own click, double
  click, triple click and drag. Where they differ, the mouse follows NSTextField and
  NSTextView, measured on macOS: a press with Shift selects from the selection's anchor, also
  to its other side, from a double click's word its start, and from the start of the text in a
  field without the focus (the source expands from the farther end); a secondary click in a
  field of one line selects all of a field without the focus, leaves a cursor as it is and
  selects the word beside a selection, and elsewhere selects the word unless it is in the
  selection. The context menu of a secondary click is the system's where a tool shows it
  through the same `Theme.selectionMenu` as on iOS, for every text, at the pointer (an empty
  rectangle there), as NSTextView's is; a tool can make it with its PopupMenu, which opens a
  Menu as NSMenu (0022), and the system's menu (a tool) has the native entries. The style's
  own menu keeps the source's entries and stands with its top left 1 right of the pointer. A
  mouse's drag held beyond the edge of a field of one line scrolls the text on steadily, 78 a
  second, and beyond 22.5 goes to its end or start at once (measured: steps at 5 outside, at
  once at 40; where the jump begins between them was not measured); in a text of several lines
  it scrolls by pixels as NSTextView's, at once and then every 0.1 s by 1 more than the mouse is
  beyond the field's visible edge (its container, as NSTextView's scroll view; not on the
  padding between it and the text), at the top as at the bottom, and the drag scrolls nothing else (no line that
  shows in part is brought into view). What is still to be measured, the double click's
  interval and slop and with them the drag word by word after it, is marked "native; to be
  measured against NSTextView".
- Every value of these parts names its source line in one place, so that a value measured on
  the native platform can replace it with a note where the two differ and it is felt.

## Native values on iOS

Measured on the native control, UITextView or UITextField, and taken where the difference
shows in use; each stands at its one named place, marked "native, measured on iOS against
UITextView" (or UITextField). They deviate from the source:

- The handle's knob is 16.7 across (the source's 12); the bar stays 2 wide. The start's knob's
  middle is 5 above its line and its bar reaches down to the line's bottom; the end's bar
  begins 1 above its line and its knob's middle is 5.7 below it, at every size of the text
  (the source's bar is the line and the ball less 1.5 long).
- The area that takes the finger reaches 26 to either side of the knob's middle (the
  source's 24), 37 below the end's knob in a text of several lines (34 takes the finger, 40
  does not; the middle taken), and not below the box of a field of one line, a
  supporting text below it not counted (but for the knob itself where it reaches below the
  box).
- The system's edit menu of the cursor, in a text that is not empty and not hidden, has
  Select after Paste and before Select All, as UIKit's; it selects the word that ends or
  starts at the cursor, as UIKit's (measured against UITextField; after a space at the end
  of the text the word before it, whether with the space was not settled), and the menu
  shows again with the selection's actions. The source's system menu has no
  Select, and the style's toolbars have none either.
- The system's edit menu is given the selection's box with the handles' knobs as its target,
  as UITextView gives it, so that it stands clear of the knobs and a press on a knob drags
  its handle.
- The knob is not drawn while its handle is dragged; the bar and the loupe are.
- The handles, the knob and the bar, have the cursor's color, the field's primary, as UIKit
  tints the handles and the caret alike. The source's are `CupertinoColors.systemBlue`, which
  its Material theme leaves `CupertinoTheme`'s handle color at.
- A long press in a text of several lines with the focus: on its line and while the finger
  goes up the loupe shows, and the cursor is on the finger's line at its x. The first move
  down by more than 30 (measured at a line of 19.1; whether it grows with the line was not
  measured) ends the loupe, and the floating cursor shows from the line above the finger's,
  going 0.55 as far as the finger vertically, at the finger's x; the cursor under it is drawn in a neutral grey (176, 176,
  176), one line high. At the release the floating cursor slides to it in 150 ms. The
  floating cursor has the cursor's color and opacity. The source floats it from the press on,
  half a line above the finger, in the cursor's color at 0.75 over CupertinoColors'
  inactiveGray, and slides back in 125 ms.
- The loupe stays on the line of the caret, the cursor that a long press moves or the
  dragged end, and moves line by line: the tool's loupe tracks the caret for a long press and
  a handle's drag alike, and the fallback magnifier stands on that line.
- A second finger moves nothing and drags no handle while a long press holds; its tap shows
  the menu (the system's of a tool, or the toolbar) for the cursor or the selection there,
  and the long press goes on with its finger. The native cursor's short jump to the second
  finger's tap, UIKit's own responder, is not ported. A lift outside the field ends a long
  press, its loupe and its floating cursor at once, where the source's floating cursor goes
  back in 125 ms.
- A long press in a field that can be edited, of one line or of several, takes the focus and
  goes the cursor's way, with the loupe, also where the field had no focus, as UITextField
  and UITextView do: it selects no word, resting or moving. The source selects the word in a
  field without the focus. A field that can only be read selects the word.
- The release of a long press that went the cursor's way, resting or moving, shows no menu
  in a field of one line, as UITextField's, nor in a text of several lines that had no focus
  when it began; in a text of several lines that had the focus it shows the menu, as
  UITextView's. The source shows the toolbar after every long press.
- The long press takes 0.5 s, as in the source, which the native 0.45 to 0.5 s agrees with.
- While a finger that drags a handle or holds a long press is beyond what shows of the
  text, the text scrolls as long as it is held: a field of one line from 12 beyond its edge
  at 150 a second, a text of several lines from 5 beyond it after 0.1 s, at 60, then 400,
  then 830 a second; what the finger selects stays in what shows meanwhile. A field of one
  line that can only be read goes on word by word, as a text of several lines does: UIKit
  has no such field that scrolls sideways. The source scrolls only as far as the finger moves
  (EditableText.bringIntoView), which Android and the other platforms keep.

## Consequences

- A Material style draws a second family of selection parts. The shapes of the handles, the
  magnifier and the toolbar on iOS no longer follow the theme's Material tokens; the handles
  keep the cursor's color, the field's primary, as the native ones do (see above), and the
  magnifier's border is the theme's primary.
- The image comparison of these parts runs against the source with its platform set to iOS.
- The native menu and the native loupe are drawn by the system: they are not in the window's
  picture, are not tested by this project and do not follow `Theme`.
- A tool that shows the system's parts is in charge of when the system supports them; the
  style asks it before every opening.
