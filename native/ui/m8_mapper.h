#pragma once

// LAYOUT = M8: the same handlers as `button_mapper.h`, reached by the M8's four buttons. What a gesture
// DOES is PocketTracker's; only the buttons that make it are the M8's (docs/m8-layout.md).
//
// The ten virtual buttons keep their slots and change their names, so the input, ONE HAND and the touch
// layer need no second model:
//
//     A = EDIT    B = OPTION    L_SHIFT = SHIFT    START = PLAY    SELECT = HELP    R_SHIFT = EXTRA
//
// EXTRA is the button the M8 does not have (a pad's R): config.json gives it one named action.
//
// A template so a test drives it with a recording stub; in the app `Dispatcher` is `InputDispatcher`.

#include "ui/buttons.h"

#include <cstdint>

namespace pt::ui {

// ── The M8 names of the slots ─────────────────────────────────────────────────────────────────────
inline constexpr Button M8_EDIT   = Button::A;
inline constexpr Button M8_OPTION = Button::B;
inline constexpr Button M8_SHIFT  = Button::L_SHIFT;
inline constexpr Button M8_PLAY   = Button::START;
inline constexpr Button M8_HELP   = Button::SELECT;
inline constexpr Button M8_EXTRA  = Button::R_SHIFT;

// The slot's name under LAYOUT = M8, as config.json's `m8` section spells it. ⚠️ Append, never rename.
inline const char* m8_button_name(Button b) {
    switch (b) {
        case Button::A:       return "EDIT";
        case Button::B:       return "OPTION";
        case Button::L_SHIFT: return "SHIFT";
        case Button::START:   return "PLAY";
        case Button::SELECT:  return "HELP";
        case Button::R_SHIFT: return "EXTRA";
        default:              return button_name(b);   // the D-pad keeps its names
    }
}

inline bool m8_button_from_name(const char* name, Button& out) {
    if (!name) return false;
    for (int i = 0; i < static_cast<int>(Button::COUNT); ++i) {
        const Button b = static_cast<Button>(i);
        if (same_name_any_case(name, m8_button_name(b))) { out = b; return true; }
    }
    return false;
}

// What EXTRA does. ⚠️ config.json spells these: append, never rename.
enum class M8Extra : uint8_t {
    NONE,        // nothing (the default)
    UNDO,        // OPTION+SHIFT+PLAY (L+R): one step back — selection, mutes, switched-off commands, clipboard
    TOGGLE_FX,   // OPTION+SHIFT on a command (R+B): switch it off / on
    AUDITION,    // EDIT+PLAY (A+START): hear the instrument
    COUNT
};

inline const char* m8_extra_name(M8Extra a) {
    switch (a) {
        case M8Extra::NONE:      return "NONE";
        case M8Extra::UNDO:      return "UNDO";
        case M8Extra::TOGGLE_FX: return "TOGGLE_FX";
        case M8Extra::AUDITION:  return "AUDITION";
        case M8Extra::COUNT:     break;
    }
    return "?";
}

inline bool m8_extra_from_name(const char* name, M8Extra& out) {
    if (!name) return false;
    for (int i = 0; i < static_cast<int>(M8Extra::COUNT); ++i) {
        const M8Extra a = static_cast<M8Extra>(i);
        if (same_name_any_case(name, m8_extra_name(a))) { out = a; return true; }
    }
    return false;
}

// Where the mapper stands, asked on each press: the few gestures that differ by place.
struct M8Context {
    bool selection = false;   // a grid selection is up, nothing on top of it
    bool song      = false;   // SONG, nothing on top
    bool browser   = false;   // the file browser, nothing on top
    bool keyboard  = false;   // the on-screen keyboard: OPTION is its backspace, and repeats
};

struct M8MapperState {
    uint64_t lastEditPress = 0;   // the EDIT,EDIT window

    // EDIT went down on a cell that opens something on release (as `MapperState::aPressedAlone`).
    bool editPressedAlone = false;

    // OPTION is a modifier first: alone, it acts on its release.
    bool optionPressedAlone = false;

    // OPTION+SHIFT / OPTION+PLAY changed the mix on the press: OPTION let go first keeps it.
    bool muteArmed = false;

    // HELP went down alone: help on the release.
    bool helpPressedAlone = false;

    // SHIFT held, OPTION pressed, nothing else since: the next EDIT clones.
    bool shiftThenOption = false;

    // A clone just happened: a second EDIT inside the double-tap window (the M8's deep clone) is eaten.
    uint64_t cloneAt = 0;
};

inline constexpr uint64_t M8_DOUBLE_TAP_MS = 300;

// ⚠️ As in `handle_button`, the order of the checks is the specification: most specific first, each arm
// returns. Modifiers come from the event (`e.mods`): a = EDIT, b = OPTION, l = SHIFT, select = HELP,
// r = EXTRA, left = the D-pad's LEFT.
template <class Dispatcher>
Chord handle_button_m8(const ButtonEvent& e, Dispatcher& d, M8MapperState& ms, uint64_t now,
                       M8Extra extra = M8Extra::NONE) {
    // The OTHER buttons held. ⚠️ A press's own mods include itself (the input sets the flag first).
    ButtonMods m = e.mods;
    switch (e.button) {
        case M8_EDIT:          m.a = false; break;
        case M8_OPTION:        m.b = false; break;
        case M8_SHIFT:         m.l = false; break;
        case M8_HELP:          m.select = false; break;
        case M8_EXTRA:         m.r = false; break;
        case Button::DPAD_LEFT: m.left = false; break;
        default: break;
    }
    constexpr uint16_t EDIT = button_bit(M8_EDIT), OPTION = button_bit(M8_OPTION),
                       SHIFT = button_bit(M8_SHIFT), HELP = button_bit(M8_HELP);
    const auto one_go  = [](uint16_t uses) { return Chord{ChordEnd::LET_GO, uses}; };
    const bool pressed = e.action == ButtonAction::PRESSED;

    // Held state for what is drawn. SHIFT moves between screens (R's map cursor) and holds the
    // clipboard (L's hints); OPTION picks the item (B's); EDIT edits (A's).
    if (e.button == M8_EDIT) d.on_a_held(pressed);
    if (e.button == M8_OPTION) d.on_b_held(pressed);
    if (e.button == M8_SHIFT) {
        d.on_l_held(pressed);
        d.on_nav_held(pressed);
    }
    // MIDI learn is "hold OPTION, turn a knob" (the M8's OPTION + MIDI CC).
    if (e.button == M8_OPTION) d.on_learn_held(pressed);
    else if (pressed && m.b) d.on_learn_cancel();

    // ── Release ──────────────────────────────────────────────────────────────────────────────────
    if (!pressed) {
        if (e.button == M8_SHIFT) ms.shiftThenOption = false;
        // The mute/solo latch: OPTION up first keeps it; SHIFT or PLAY up first (OPTION still down)
        // puts it back. Consumes the release.
        if (ms.muteArmed) {
            if (e.button == M8_OPTION) {
                ms.muteArmed          = false;
                ms.optionPressedAlone = false;
                d.on_r_combo_commit();
                return {};
            }
            if ((e.button == M8_SHIFT || e.button == M8_PLAY) && m.b) {
                ms.muteArmed = false;
                d.on_r_combo_revert();
                return {};
            }
        }
        if (e.button == M8_EDIT) {
            if (ms.editPressedAlone) {
                ms.editPressedAlone = false;
                d.on_button_a();
            }
            d.on_a_released();
        }
        if (e.button == M8_OPTION && ms.optionPressedAlone) {
            ms.optionPressedAlone = false;
            d.on_button_b();
        }
        if (e.button == M8_HELP && ms.helpPressedAlone) {
            ms.helpPressedAlone = false;
            d.on_select();
        }
        if (e.button == M8_EXTRA && extra == M8Extra::TOGGLE_FX) d.on_r_combo_commit();
        return {};
    }

    // The full help: any press closes it and is consumed.
    if (d.help_full_open()) {
        ms.helpPressedAlone = false;
        d.on_help_dismiss();
        if (e.button != M8_PLAY && !m.a) d.on_stop_preview();
        return {};
    }

    // Any other press makes these modifiers, not taps.
    if (e.button != M8_HELP) ms.helpPressedAlone = false;
    if (e.button != M8_OPTION) ms.optionPressedAlone = false;
    if (e.button != M8_EDIT) ms.editPressedAlone = false;

    // Any plain press silences an audition; PLAY and EDIT-combos do not.
    if (e.button != M8_PLAY && !m.a) d.on_stop_preview();

    // SHIFT, OPTION, then EDIT is one gesture: any press but another OPTION ends it.
    const bool shiftThenOption = ms.shiftThenOption;
    if (e.button != M8_OPTION) ms.shiftThenOption = false;

    const M8Context c = d.m8_context();

    // ── EXTRA: the named action ──────────────────────────────────────────────────────────────────
    if (e.button == M8_EXTRA) {
        switch (extra) {
            case M8Extra::UNDO:      d.on_l_r(); return {};
            case M8Extra::TOGGLE_FX: d.on_r_b(); return {};   // committed on EXTRA's release
            case M8Extra::AUDITION:  d.on_a_start(); return {};
            default:                 return {};
        }
    }

    // ── HELP + … : the fill, and the file browser's verbs ────────────────────────────────────────
    if (m.select && !m.l && !m.b && !m.a) {
        switch (e.button) {
            case Button::DPAD_UP:    d.on_l_up();    return {};
            case Button::DPAD_DOWN:  d.on_l_down();  return {};
            case Button::DPAD_LEFT:  d.on_l_left();  return {};
            case Button::DPAD_RIGHT: d.on_l_right(); return {};
            case M8_EDIT:            d.on_select_a(); return one_go(HELP);   // rename
            case M8_OPTION:          d.on_select_b(); return one_go(HELP);   // delete (asks first)
            case M8_SHIFT:           d.on_select_r(); return one_go(HELP);   // new folder
            default: break;
        }
    }

    // ── SHIFT + … ────────────────────────────────────────────────────────────────────────────────
    if (m.l) {
        // SHIFT, OPTION, then EDIT: clone (L, B, then A). OPTION may be let go first, SHIFT may not.
        if (e.button == M8_EDIT && (m.b || shiftThenOption)) {
            if (m.b) d.on_l_b_a();
            else     d.on_l_b_then_a();
            ms.cloneAt       = now;
            ms.lastEditPress = 0;
            return one_go(SHIFT | (m.b ? OPTION : 0));
        }
        if (!m.b && !m.a) {
            switch (e.button) {
                // OPTION: enter the selection, then widen it.
                case M8_OPTION:
                    d.on_l_b();
                    ms.shiftThenOption = true;
                    return {ChordEnd::WIDEN, SHIFT};
                // EDIT: paste outside a selection, cut inside one.
                case M8_EDIT: d.on_l_a(); return one_go(SHIFT);
                // PLAY: the song from here; LIVE's stop.
                case M8_PLAY: d.on_r_start(); return one_go(SHIFT);
                case Button::DPAD_UP:    d.on_r_up();    return {};
                case Button::DPAD_DOWN:  d.on_r_down();  return {};
                case Button::DPAD_RIGHT: d.on_r_right(); return {};
                // On SONG there is nothing to the left: LIVE is there, as on the M8.
                case Button::DPAD_LEFT:
                    if (c.song) d.on_b_left();
                    else        d.on_r_left();
                    return {};
                default: break;
            }
        }
    }

    // ── OPTION + … ───────────────────────────────────────────────────────────────────────────────
    if (m.b && !m.l) {
        switch (e.button) {
            // OPTION+SHIFT: mute (R+B). OPTION+PLAY: solo (R+A). OPTION up first keeps it.
            case M8_SHIFT:
                d.on_r_b();
                ms.muteArmed = true;
                return {};
            case M8_PLAY:
                d.on_r_a();
                ms.muteArmed = true;
                return {};
            default: break;
        }
        if (!m.a) {
            // In a selection OPTION + a direction fills (L + a direction); elsewhere it picks the item.
            switch (e.button) {
                case Button::DPAD_UP:    c.selection ? d.on_l_up()    : d.on_b_up();    return {};
                case Button::DPAD_DOWN:  c.selection ? d.on_l_down()  : d.on_b_down();  return {};
                case Button::DPAD_LEFT:  c.selection ? d.on_l_left()  : d.on_b_left();  return {};
                case Button::DPAD_RIGHT: c.selection ? d.on_l_right() : d.on_b_right(); return {};
                default: break;
            }
        }
    }

    // OPTION+SHIFT+PLAY: undo one step (L+R). The mute OPTION+SHIFT armed on the way is put back first.
    if (m.b && m.l && e.button == M8_PLAY) {
        if (ms.muteArmed) {
            ms.muteArmed = false;
            d.on_r_combo_revert();
        }
        d.on_l_r();
        return {ChordEnd::ASK_L_R, OPTION | SHIFT};
    }

    // ── EDIT + OPTION, either way round ──────────────────────────────────────────────────────────
    // Delete; in a selection cut (the M8's), in the browser delete the file (asks first).
    if ((m.a && e.button == M8_OPTION && !m.l) || (m.b && e.button == M8_EDIT && !m.l)) {
        if (c.browser)        d.on_select_b();
        else if (c.selection) d.on_l_a();
        else                  d.on_a_b();
        return one_go(m.a ? EDIT : OPTION);
    }

    // ── EDIT + … ─────────────────────────────────────────────────────────────────────────────────
    if (m.a && !m.l && !m.b) {
        switch (e.button) {
            case Button::DPAD_UP:    d.on_a_up();    return {};
            case Button::DPAD_DOWN:  d.on_a_down();  return {};
            case Button::DPAD_RIGHT: d.on_a_right(); return {};
            case Button::DPAD_LEFT:  d.on_a_left();  return {};
            case M8_PLAY:            d.on_a_start(); return {};   // audition
            default: break;
        }
    }

    // LEFT + PLAY: jump to / queue the cursor row (L+START).
    if (e.button == M8_PLAY && m.left && !m.a && !m.b && !m.l) {
        d.on_l_start();
        return {};
    }

    // ── EDIT, and EDIT,EDIT ──────────────────────────────────────────────────────────────────────
    if (e.button == M8_EDIT && !m.l && !m.b) {
        // The second EDIT of the M8's deep clone: the clone already happened.
        if (ms.cloneAt && now - ms.cloneAt < M8_DOUBLE_TAP_MS) {
            ms.cloneAt = 0;
            return {};
        }
        ms.cloneAt = 0;
        if (d.defer_a_to_release()) {
            ms.editPressedAlone = true;
            ms.lastEditPress    = 0;
            d.on_a_deferred();
            return {};
        }
        if (ms.lastEditPress && now - ms.lastEditPress < M8_DOUBLE_TAP_MS) {
            ms.lastEditPress = 0;
            d.on_a_a();
        } else {
            ms.lastEditPress = now;
            d.on_button_a();
        }
        return {};
    }

    // ── OPTION: on its release, unless it becomes a modifier. The keyboard's backspace acts at once.
    if (e.button == M8_OPTION && !m.l && !m.a) {
        if (c.keyboard) {
            d.on_button_b();
            return {};
        }
        ms.optionPressedAlone = true;
        return {};
    }

    if (e.button == M8_HELP && !m.l && !m.a && !m.b) {
        ms.helpPressedAlone = true;
        return {};
    }
    if (e.button == M8_PLAY && !m.l && !m.a && !m.b && !m.select) {
        d.on_start();
        return {};
    }

    // ── The plain D-pad ──────────────────────────────────────────────────────────────────────────
    if (m.l || m.a || m.b || m.select) return {};
    switch (e.button) {
        case Button::DPAD_UP:    d.on_dpad_up();    break;
        case Button::DPAD_DOWN:  d.on_dpad_down();  break;
        case Button::DPAD_LEFT:  d.on_dpad_left();  break;
        case Button::DPAD_RIGHT: d.on_dpad_right(); break;
        default: break;
    }
    return {};
}

}  // namespace pt::ui
