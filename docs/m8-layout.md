# M8 Controls

PocketTracker can be played with the buttons of the Dirtywave M8: **OPTION, EDIT, SHIFT and PLAY**,
plus the D-pad. Turn it on in **SETTINGS → CONTROLS = M8**; **DEFAULT** is PocketTracker's own A, B, L, R, SELECT and
START.

Nothing about what the tracker *does* changes. Every tool is still PocketTracker's; only the buttons
that reach it are the M8's. If you already play an M8, your hands should know where to go, and when
all you have is your phone, PocketTracker on the phone works the same way the M8 on your desk does.

The switch takes effect the moment you let go of every button, and it changes everything at once:
the keyboard, the controller, the on-screen buttons, the help pages, the top panel's hints and the
hint bars at the bottom of the file browser and the dialogs.

---

## The buttons

| M8 button | What it is in PocketTracker terms |
|---|---|
| **EDIT** | A: insert, confirm, edit with the D-pad |
| **OPTION** | B: back, cancel, copy a selection, pick the item with the D-pad |
| **SHIFT** | Moves between screens (R) and holds the clipboard (L) |
| **PLAY** | START |
| **HELP** | SELECT: the help page for the cell under the cursor. Also the fill modifier |
| **EXTRA** | A spare button with one action you choose (`config.json`, see below). Off by default |

The M8 has no HELP or EXTRA button. HELP is there because PocketTracker has a help page for every
cell, and the touch screen has room for it. Nothing needs EXTRA: every gesture can be made with the
other five.

---

## Default bindings

### Controller (by the letters printed on it)

| Pad button | M8 button |
|---|---|
| A | EDIT |
| B | OPTION |
| Y, SELECT | SHIFT |
| X, START | PLAY |
| L | HELP |
| R | EXTRA |

`SETTINGS → ABXY` still applies: with NINTENDO, the button *printed* A is EDIT.

### Keyboard (m8c's layout)

| Key | M8 button |
|---|---|
| Arrow keys | D-pad |
| X, Enter | EDIT |
| Z, Escape | OPTION |
| Left Shift | SHIFT |
| Space | PLAY |
| H | HELP |

WASD, K, J, U and I do nothing in this mode: A sits right beside Z and X. On Android the **Back** key
is OPTION.

### Touch screen

The L and R buttons go away. The right side holds the M8's block, OPTION and EDIT over SHIFT and
PLAY. The left side holds the D-pad with HELP below it. In portrait the grid is PocketTracker's own,
with the M8's buttons in it — OPTION (labelled **Opt**) and EDIT beside the D-pad's ↑, SHIFT and PLAY
below the D-pad, HELP top left — and the plate covers the top row where L Shift and R Shift were.

---

## Gestures

### Everywhere

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| D-pad | Move the cursor | D-pad |
| EDIT | Insert the last value; confirm | A |
| EDIT, EDIT (double tap) | New unused chain / phrase / instrument; on a SONG selection, render it | A, A |
| EDIT + D-pad | Edit the value: ←/→ small step, ↑/↓ large step | A + D-pad |
| EDIT + OPTION | Delete / reset the value | A + B |
| EDIT + PLAY | Audition the instrument | A + START |
| OPTION | Back / cancel (acts on release, so it can also be a modifier) | B |
| OPTION + D-pad | Previous / next item (chain, phrase, instrument, table…); on SONG ↑/↓ pages and ←/→ switches LIVE | B + D-pad |
| SHIFT + D-pad | Move between screens | R + D-pad |
| PLAY | Play / stop | START |
| SHIFT + PLAY | Play the song from where you came in; LIVE: stop the track | R + START |
| HELP | Help for the cell under the cursor | SELECT |

### Selection and clipboard

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| SHIFT + OPTION | Start a selection; again: widen it (cell → row → screen) | L + B |
| OPTION *(in a selection)* | Copy and leave | B |
| EDIT + OPTION *(in a selection)* | **Cut** (as on the M8) | L + A |
| SHIFT + EDIT *(in a selection)* | Cut | L + A |
| SHIFT + EDIT | Paste | L + A |
| SHIFT held, OPTION, then EDIT | Deep clone the chain (SONG) or phrase (CHAIN). A second EDIT right after (the M8's deep clone) is the same clone | L + B, then A |
| OPTION + D-pad *(in a selection)* | Fill (see below) | L + D-pad |

### Fill (PHRASE)

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| HELP + → | Repeat the top row every 8, 6, 4, 3, 2 rows, every row, ramp | L + → |
| HELP + ← | Spread 3, 5, 6, 7, 9, 11 or 13 copies | L + ← |
| HELP + ↑ | Random values | L + ↑ |
| HELP + ↓ | Random rows | L + ↓ |

Inside a selection, OPTION + D-pad fills the same way.

### Mute, solo, undo

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| OPTION + SHIFT | Mute the track (SONG, MIXER); on a command in PHRASE or TABLE, switch it off/on | R + B |
| OPTION + PLAY | Solo the track | R + A |
| OPTION + SHIFT + PLAY | Undo one step: leave a selection, bring back mutes and solos, switch commands back on, then clear the clipboard | L + R |

Hold or latch, as on the M8: **let go of OPTION first** and the mute or solo stays; let go of SHIFT
or PLAY first and it is undone.

### SONG and LIVE

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| SHIFT + ← | Switch between SONG and LIVE | B + ← |
| ← + PLAY | Jump to the cursor row once the chains end; LIVE: queue the whole row | L + START |

### File browser

| M8 | Does | DEFAULT equivalent |
|---|---|---|
| EDIT + OPTION | Delete (asks first) | SELECT + B |
| HELP + EDIT | Rename | SELECT + A |
| HELP + OPTION | Delete (asks first) | SELECT + B |
| HELP + SHIFT | New folder | SELECT + R |
| SHIFT + ← | Folder up | R + ← |
| SHIFT + ↑/↓ | Sort | R + ↑/↓ |

### MIDI learn

Hold **OPTION** on a value and turn a knob (the M8's OPTION + MIDI CC). With CONTROLS = DEFAULT it is R.

### Theme editor

**SHIFT + EDIT** holds a colour row, so ROLL skips it (L + A); **OPTION + PLAY** rolls that row alone
(R + A).

---

## What differs from the M8

The gestures are the M8's, but the tools are PocketTracker's, so a few things do not match:

- **Clone is always deep.** PocketTracker has no shallow clone: SHIFT + OPTION, then EDIT copies the
  phrases too, and the M8's second EDIT does the same.
- **OPTION + ←/→ on SONG** switches LIVE mode, as B + ←/→ does under DEFAULT. The M8 solos tracks to one side
  there; PocketTracker has no such solo.
- **SHIFT + OPTION and SHIFT + EDIT** are PocketTracker's selection and paste everywhere. On
  INSTRUMENT, MODS and MIXER the M8 copies and pastes an instrument, a modulation slot or a snapshot
  with them; PocketTracker does what L + B and L + A do there.
- No bookmarks (OPTION × 3) and no track reordering (UP, UP on row 00).

---

## Changing the buttons

**SETTINGS → BTN REMAP** shows and changes the M8 buttons while CONTROLS = M8, and PocketTracker's own while it is
DEFAULT. Each keeps its own map, so switching never loses either.

- **EDIT** on a cell sets it, **EDIT + OPTION** clears it.
- **REMAP** asks for the D-pad, EDIT, OPTION, SHIFT, PLAY and HELP in turn. Press the new **EDIT** within 10 seconds to
  keep the map; **OPTION**, or nothing, brings the old one back.
- **PLAY + HELP** cancels while the app waits for a key.
- **EXTRA** is not on the list: its key and its action are set in `config.json`, below. A key it has can be given to
  another button without a question.
- The D-pad, EDIT, OPTION and SHIFT always keep at least one key.

The maps are saved in `settings.json` and win over the bindings below until RESET.

## config.json

CONTROLS = M8 has its own section, so switching never loses either map. It uses the M8 names, with
the same rules as the `keyboard` and `gamepad` sections (see the manual, section 27): a button listed
**replaces** its defaults, and `[]` unbinds it.

```json
"m8": {
  "keyboard": {
    "DPAD_UP": ["Up"], "DPAD_DOWN": ["Down"], "DPAD_LEFT": ["Left"], "DPAD_RIGHT": ["Right"],
    "EDIT": ["X", "Return"], "OPTION": ["Z", "Escape"], "SHIFT": ["Left Shift"],
    "PLAY": ["Space"], "HELP": ["H"]
  },
  "gamepad": {
    "EDIT": ["a"], "OPTION": ["b"], "SHIFT": ["y", "back"], "PLAY": ["x", "start"],
    "HELP": ["leftshoulder"], "EXTRA": ["rightshoulder"]
  },
  "extra": "NONE"
}
```

`extra` is what EXTRA does:

| Value | Does |
|---|---|
| `NONE` | Nothing (the default) |
| `UNDO` | OPTION + SHIFT + PLAY in one press |
| `TOGGLE_FX` | Switch the command under the cursor off/on |
| `AUDITION` | EDIT + PLAY: hear the instrument |

To put any M8 button on R instead, list it: `"SHIFT": ["y", "back", "rightshoulder"]`.

The Miyoo Mini names its buttons as printed (`"EDIT": ["A"]`, `"HELP": ["L1", "L2"]`); its seeded
`config.json` already has the section.
