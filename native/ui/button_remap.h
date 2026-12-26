#pragma once

// SETTINGS > BTN REMAP: which key or pad button presses each of the ten, changed in the app. No SDL here:
// inputs are the names config.json uses ("K", "Left Shift", "leftshoulder"); the shell reports what went
// down and up, and turns the maps into codes.
//
// Three maps, the first one that exists in force: the one on trial, the one saved in settings.json, and
// the base (the defaults as config.json edited them). ⚠️ config.json is never written.
//
// CONTROLS = M8 has maps of its own, over the same slots by their M8 names (ui/m8_mapper.h). `m8` below
// says whose. The screen shows and changes the maps of the CONTROLS in force.

#include "ui/input_config.h"

#include <string>
#include <utility>
#include <vector>

namespace pt::ui {

enum class RemapDevice { KEYBOARD, GAMEPAD };
inline constexpr int REMAP_DEVICE_COUNT = 2;

inline const char* remap_device_name(RemapDevice d) {
    return d == RemapDevice::KEYBOARD ? "KEYBOARD" : "GAMEPAD";
}

// The buttons in the order they are listed and asked for.
inline constexpr Button REMAP_ORDER[] = {
    Button::DPAD_UP, Button::DPAD_DOWN, Button::DPAD_LEFT, Button::DPAD_RIGHT, Button::A,
    Button::B,       Button::L_SHIFT,   Button::R_SHIFT,   Button::SELECT,     Button::START,
};
inline constexpr int REMAP_ORDER_COUNT = static_cast<int>(sizeof(REMAP_ORDER) / sizeof(REMAP_ORDER[0]));
static_assert(REMAP_ORDER_COUNT == static_cast<int>(Button::COUNT));

// …and under CONTROLS = M8. ⚠️ Not EXTRA: the M8 has no such button, and it does nothing until config.json
// gives it an action, so it is that file's alone. The maps still carry it.
inline constexpr Button M8_REMAP_ORDER[] = {
    Button::DPAD_UP, Button::DPAD_DOWN, Button::DPAD_LEFT, Button::DPAD_RIGHT, M8_EDIT,
    M8_OPTION,       M8_SHIFT,          M8_PLAY,           M8_HELP,
};
inline constexpr int M8_REMAP_ORDER_COUNT = static_cast<int>(sizeof(M8_REMAP_ORDER) / sizeof(M8_REMAP_ORDER[0]));

inline constexpr Button remap_order(int i, bool m8) { return m8 ? M8_REMAP_ORDER[i] : REMAP_ORDER[i]; }
inline constexpr int    remap_order_count(bool m8) { return m8 ? M8_REMAP_ORDER_COUNT : REMAP_ORDER_COUNT; }

// "UP", "A", "SELECT"; under M8 "EDIT", "HELP".
const char* remap_button_label(Button b, bool m8);

// ⚠️ Without one of these nobody gets back to SETTINGS to put it right: they always keep an input.
bool remap_essential(Button b, bool m8);

// An input as printed: "leftshoulder" is L1. A key's name in capitals.
std::string remap_input_label(RemapDevice d, const std::string& name);

// The inputs of `b`; empty where it has none.
const std::vector<std::string>& remap_inputs(const ButtonBindings& map, Button b);

// Who has `name`; COUNT for nobody.
Button remap_owner(const ButtonBindings& map, const std::string& name);

// Every button listed, the essential ones with an input, and no input on two buttons. A saved map that
// is not whole is not used.
bool remap_usable(const ButtonBindings& map, bool m8);

// The buttons with no input, in order. Not the M8's EXTRA, which may well have none.
std::vector<Button> remap_unset(const ButtonBindings& map, bool m8);

// `name` onto `b`'s MAIN (slot 0) or ALT (slot 1), taken from whoever has it. Already on `b`'s other
// slot, the two change places.
void remap_put(ButtonBindings& map, Button b, int slot, const std::string& name);

// What is down on each device while an input is asked for. An input counts on its RELEASE, if nothing
// else of its device was down with it, so START and SELECT can be answers and START+SELECT still cancel.
class RemapListener {
public:
    enum class Heard { NOTHING, INPUT, CANCEL };

    // `cancel` is the map START+SELECT is read from, per device.
    void start(const ButtonBindings (&cancel)[REMAP_DEVICE_COUNT]);

    // One input went down or up; INPUT means `name` is the answer.
    Heard hear(RemapDevice d, const std::string& name, bool down);

    // The window lost the focus: the releases will not come.
    void forget();

private:
    struct Device {
        std::vector<std::string> down;
        bool                     alone = true;   // nothing else since the first went down
        std::vector<std::string> start, select;
    };
    Device devices_[REMAP_DEVICE_COUNT];
};

// The box over BUTTON REMAP while an input is asked for or a new map is on trial.
struct ButtonRemapState {
    enum class Mode {
        OFF,
        CELL,   // one cell
        WALK,   // all ten in turn, into `draft`
        TRIAL,  // `draft` is in force until A keeps it or the time runs out
    };
    static constexpr int TRIAL_MS = 10000;

    // ── The screen ───────────────────────────────────────────────────────────────────────────────
    RemapDevice    device = RemapDevice::KEYBOARD;   // the one shown

    // The defaults as config.json edited them, all ten listed. Set once by the shell.
    ButtonBindings base[REMAP_DEVICE_COUNT];
    ButtonBindings baseM8[REMAP_DEVICE_COUNT];

    // Raised whenever the maps in force change; the shell compares it.
    int revision = 0;

    // ── The box ──────────────────────────────────────────────────────────────────────────────────
    Mode           mode = Mode::OFF;
    Button         target = Button::A;   // CELL
    int            slot = 0;             // CELL: 0 MAIN, 1 ALT
    int            step = 0;             // WALK: an index into the order
    bool           m8 = false;           // whose map it is, for as long as the box is open
    ButtonBindings draft;
    std::string    note;                 // why the last input was refused
    std::string    cancelHint;           // "SPACE + LEFT SHIFT"
    int            secondsLeft = 0;      // TRIAL

    // An input another button has, waiting for the question's answer.
    std::string    pendingInput;

    bool open() const { return mode != Mode::OFF; }
    // Raw inputs are asked for. ⚠️ They are then not button presses.
    bool listening() const { return mode == Mode::CELL || mode == Mode::WALK; }

    // The button being asked for.
    Button asked() const { return mode == Mode::WALK ? remap_order(step, m8) : target; }
};

}  // namespace pt::ui
