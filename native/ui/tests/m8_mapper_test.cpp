// LAYOUT = M8's mapper against a recording dispatcher: every M8 gesture reaches the PocketTracker
// handler docs/m8-layout.md promises. Header-only, no engine:
//
//     c++ -std=c++17 -I native native/ui/tests/m8_mapper_test.cpp -o /tmp/m8_mapper_test && /tmp/m8_mapper_test

#include "ui/m8_mapper.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace pt::ui;

namespace {

struct Recorder {
    std::vector<std::string> calls;
    M8Context ctx;
    bool deferA = false, helpOpen = false;

    void add(const char* s) { calls.emplace_back(s); }

    // Held state (not recorded: noise for every case).
    void on_a_held(bool) {}
    void on_b_held(bool) {}
    void on_l_held(bool) {}
    void on_nav_held(bool) {}
    void on_learn_held(bool) {}
    void on_learn_cancel() {}

    M8Context m8_context() const { return ctx; }
    bool help_full_open() const { return helpOpen; }
    bool defer_a_to_release() const { return deferA; }
    void on_stop_preview() {}
    void on_help_dismiss() { add("help_dismiss"); }

    void on_button_a() { add("A"); }
    void on_button_b() { add("B"); }
    void on_a_released() {}
    void on_a_deferred() {}
    void on_a_a() { add("A,A"); }
    void on_select() { add("SELECT"); }
    void on_start() { add("START"); }
    void on_a_b() { add("A+B"); }
    void on_a_up() { add("A+UP"); }
    void on_a_down() { add("A+DOWN"); }
    void on_a_left() { add("A+LEFT"); }
    void on_a_right() { add("A+RIGHT"); }
    void on_a_start() { add("A+START"); }
    void on_b_up() { add("B+UP"); }
    void on_b_down() { add("B+DOWN"); }
    void on_b_left() { add("B+LEFT"); }
    void on_b_right() { add("B+RIGHT"); }
    void on_r_up() { add("R+UP"); }
    void on_r_down() { add("R+DOWN"); }
    void on_r_left() { add("R+LEFT"); }
    void on_r_right() { add("R+RIGHT"); }
    void on_r_a() { add("R+A"); }
    void on_r_b() { add("R+B"); }
    void on_r_start() { add("R+START"); }
    void on_r_combo_commit() { add("commit"); }
    void on_r_combo_revert() { add("revert"); }
    void on_l_a() { add("L+A"); }
    void on_l_b() { add("L+B"); }
    void on_l_r() { add("L+R"); }
    void on_l_b_a() { add("L+B+A"); }
    void on_l_b_then_a() { add("L,B,A"); }
    void on_l_up() { add("L+UP"); }
    void on_l_down() { add("L+DOWN"); }
    void on_l_left() { add("L+LEFT"); }
    void on_l_right() { add("L+RIGHT"); }
    void on_l_start() { add("L+START"); }
    void on_select_a() { add("SELECT+A"); }
    void on_select_b() { add("SELECT+B"); }
    void on_select_r() { add("SELECT+R"); }
    void on_dpad_up() { add("UP"); }
    void on_dpad_down() { add("DOWN"); }
    void on_dpad_left() { add("LEFT"); }
    void on_dpad_right() { add("RIGHT"); }
};

// A hand on the M8's buttons: tracks what is held, as the input does, and stamps it on each event.
struct Hand {
    Recorder      d;
    M8MapperState ms;
    M8Extra       extra = M8Extra::NONE;
    bool          held[static_cast<size_t>(Button::COUNT)] = {};
    uint64_t      now = 1000;

    ButtonMods mods() const {
        ButtonMods m;
        m.a      = held[static_cast<size_t>(Button::A)];
        m.b      = held[static_cast<size_t>(Button::B)];
        m.l      = held[static_cast<size_t>(Button::L_SHIFT)];
        m.r      = held[static_cast<size_t>(Button::R_SHIFT)];
        m.select = held[static_cast<size_t>(Button::SELECT)];
        m.left   = held[static_cast<size_t>(Button::DPAD_LEFT)];
        return m;
    }
    void down(Button b) {
        held[static_cast<size_t>(b)] = true;
        handle_button_m8({b, ButtonAction::PRESSED, mods()}, d, ms, now, extra);
    }
    void up(Button b) {
        held[static_cast<size_t>(b)] = false;
        handle_button_m8({b, ButtonAction::RELEASED, mods()}, d, ms, now, extra);
    }
    void tap(Button b) { down(b); up(b); }
    void wait(uint64_t ms_) { now += ms_; }
};

int g_failures = 0;

void expect(const char* name, const Hand& h, std::vector<std::string> want) {
    if (h.d.calls == want) return;
    ++g_failures;
    std::printf("FAIL %s\n  want:", name);
    for (const auto& s : want) std::printf(" [%s]", s.c_str());
    std::printf("\n  got: ");
    for (const auto& s : h.d.calls) std::printf(" [%s]", s.c_str());
    std::printf("\n");
}

constexpr Button UP = Button::DPAD_UP, DOWN = Button::DPAD_DOWN, LEFT = Button::DPAD_LEFT,
                 RIGHT = Button::DPAD_RIGHT;

}  // namespace

int main() {
    { Hand h; h.tap(UP); h.tap(LEFT); expect("D-pad moves", h, {"UP", "LEFT"}); }
    { Hand h; h.tap(M8_EDIT); expect("EDIT inserts", h, {"A"}); }
    { Hand h; h.tap(M8_EDIT); h.wait(100); h.tap(M8_EDIT); expect("EDIT,EDIT", h, {"A", "A,A"}); }
    { Hand h; h.tap(M8_EDIT); h.wait(400); h.tap(M8_EDIT); expect("EDIT, slow EDIT", h, {"A", "A"}); }
    { Hand h; h.d.deferA = true; h.down(M8_EDIT); h.d.calls.clear(); h.up(M8_EDIT);
      expect("deferred EDIT fires on release", h, {"A"}); }
    { Hand h; h.d.deferA = true; h.down(M8_EDIT); h.tap(RIGHT); h.up(M8_EDIT);
      expect("deferred EDIT + RIGHT edits, never opens", h, {"A+RIGHT"}); }
    { Hand h; h.down(M8_EDIT); h.tap(UP); h.tap(LEFT); h.up(M8_EDIT);
      expect("EDIT + D-pad", h, {"A", "A+UP", "A+LEFT"}); }

    // OPTION: alone on release; a modifier otherwise.
    { Hand h; h.down(M8_OPTION); expect("OPTION waits", h, {}); h.up(M8_OPTION);
      expect("OPTION alone = B on release", h, {"B"}); }
    { Hand h; h.down(M8_OPTION); h.tap(RIGHT); h.tap(DOWN); h.up(M8_OPTION);
      expect("OPTION + D-pad = B + D-pad, no B", h, {"B+RIGHT", "B+DOWN"}); }
    { Hand h; h.d.ctx.selection = true; h.down(M8_OPTION); h.tap(RIGHT); h.up(M8_OPTION);
      expect("OPTION + D-pad in a selection fills", h, {"L+RIGHT"}); }
    { Hand h; h.d.ctx.selection = true; h.tap(M8_OPTION);
      expect("OPTION alone in a selection copies (B)", h, {"B"}); }
    { Hand h; h.d.ctx.keyboard = true; h.down(M8_OPTION);
      expect("the keyboard's OPTION is at once", h, {"B"}); }

    // EDIT + OPTION.
    { Hand h; h.down(M8_EDIT); h.tap(M8_OPTION); h.up(M8_EDIT);
      expect("EDIT+OPTION deletes", h, {"A", "A+B"}); }
    { Hand h; h.down(M8_OPTION); h.tap(M8_EDIT); h.up(M8_OPTION);
      expect("OPTION+EDIT deletes too, no B after", h, {"A+B"}); }
    { Hand h; h.d.ctx.selection = true; h.down(M8_EDIT); h.d.calls.clear(); h.tap(M8_OPTION); h.up(M8_EDIT);
      expect("EDIT+OPTION in a selection cuts", h, {"L+A"}); }
    { Hand h; h.d.ctx.browser = true; h.down(M8_EDIT); h.d.calls.clear(); h.tap(M8_OPTION); h.up(M8_EDIT);
      expect("EDIT+OPTION in the browser deletes the file", h, {"SELECT+B"}); }

    // SHIFT.
    { Hand h; h.down(M8_SHIFT); h.tap(RIGHT); h.tap(UP); h.up(M8_SHIFT);
      expect("SHIFT + D-pad moves screens", h, {"R+RIGHT", "R+UP"}); }
    { Hand h; h.d.ctx.song = true; h.down(M8_SHIFT); h.tap(LEFT); h.up(M8_SHIFT);
      expect("SHIFT+LEFT on SONG = LIVE", h, {"B+LEFT"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_OPTION); h.tap(M8_OPTION); h.up(M8_SHIFT);
      expect("SHIFT+OPTION selects, again widens", h, {"L+B", "L+B"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_EDIT); h.up(M8_SHIFT); expect("SHIFT+EDIT pastes", h, {"L+A"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_PLAY); h.up(M8_SHIFT); expect("SHIFT+PLAY", h, {"R+START"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_OPTION); h.tap(M8_EDIT); h.up(M8_SHIFT);
      expect("SHIFT+OPTION, then EDIT clones", h, {"L+B", "L,B,A"}); }
    { Hand h; h.down(M8_SHIFT); h.down(M8_OPTION); h.tap(M8_EDIT); h.up(M8_OPTION); h.up(M8_SHIFT);
      expect("SHIFT+OPTION+EDIT clones", h, {"L+B", "L+B+A"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_OPTION); h.tap(M8_EDIT); h.up(M8_SHIFT); h.wait(120); h.tap(M8_EDIT);
      expect("the deep clone's second EDIT is eaten", h, {"L+B", "L,B,A"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_OPTION); h.tap(M8_EDIT); h.up(M8_SHIFT); h.wait(400); h.tap(M8_EDIT);
      expect("a later EDIT is an EDIT", h, {"L+B", "L,B,A", "A"}); }
    { Hand h; h.down(M8_SHIFT); h.tap(M8_OPTION); h.tap(UP); h.tap(M8_EDIT); h.up(M8_SHIFT);
      expect("a move between breaks the clone: SHIFT+EDIT", h, {"L+B", "R+UP", "L+A"}); }

    // Mute, solo, undo.
    { Hand h; h.down(M8_OPTION); h.down(M8_SHIFT); h.up(M8_OPTION); h.up(M8_SHIFT);
      expect("OPTION+SHIFT mutes, OPTION up first keeps", h, {"R+B", "commit"}); }
    { Hand h; h.down(M8_OPTION); h.down(M8_SHIFT); h.up(M8_SHIFT); h.up(M8_OPTION);
      expect("SHIFT up first reverts, OPTION is no B", h, {"R+B", "revert"}); }
    { Hand h; h.down(M8_OPTION); h.down(M8_PLAY); h.up(M8_OPTION); h.up(M8_PLAY);
      expect("OPTION+PLAY solos", h, {"R+A", "commit"}); }
    { Hand h; h.down(M8_OPTION); h.down(M8_SHIFT); h.tap(M8_PLAY); h.up(M8_SHIFT); h.up(M8_OPTION);
      expect("OPTION+SHIFT+PLAY = L+R", h, {"R+B", "revert", "L+R"}); }

    // PLAY.
    { Hand h; h.tap(M8_PLAY); expect("PLAY", h, {"START"}); }
    { Hand h; h.down(M8_EDIT); h.tap(M8_PLAY); h.up(M8_EDIT); expect("EDIT+PLAY auditions", h, {"A", "A+START"}); }
    { Hand h; h.down(LEFT); h.tap(M8_PLAY); h.up(LEFT); expect("LEFT+PLAY", h, {"LEFT", "L+START"}); }

    // HELP.
    { Hand h; h.down(M8_HELP); expect("HELP waits", h, {}); h.up(M8_HELP); expect("HELP alone", h, {"SELECT"}); }
    { Hand h; h.down(M8_HELP); h.tap(RIGHT); h.tap(UP); h.up(M8_HELP);
      expect("HELP + D-pad fills, no help", h, {"L+RIGHT", "L+UP"}); }
    { Hand h; h.down(M8_HELP); h.tap(M8_EDIT); h.tap(M8_OPTION); h.tap(M8_SHIFT); h.up(M8_HELP);
      expect("HELP + EDIT/OPTION/SHIFT = the browser's verbs", h, {"SELECT+A", "SELECT+B", "SELECT+R"}); }
    { Hand h; h.d.helpOpen = true; h.tap(M8_EDIT); expect("a press closes the help", h, {"help_dismiss"}); }

    // EXTRA.
    { Hand h; h.tap(M8_EXTRA); expect("EXTRA unset does nothing", h, {}); }
    { Hand h; h.extra = M8Extra::UNDO; h.tap(M8_EXTRA); expect("EXTRA = UNDO", h, {"L+R"}); }
    { Hand h; h.extra = M8Extra::TOGGLE_FX; h.tap(M8_EXTRA); expect("EXTRA = TOGGLE_FX", h, {"R+B", "commit"}); }
    { Hand h; h.extra = M8Extra::AUDITION; h.tap(M8_EXTRA); expect("EXTRA = AUDITION", h, {"A+START"}); }

    // Names.
    {
        Button b;
        M8Extra a;
        if (!m8_button_from_name("shift", b) || b != Button::L_SHIFT) { ++g_failures; std::printf("FAIL name SHIFT\n"); }
        if (!m8_button_from_name("Dpad up", b) || b != Button::DPAD_UP) { ++g_failures; std::printf("FAIL name DPAD\n"); }
        if (!m8_extra_from_name("toggle fx", a) || a != M8Extra::TOGGLE_FX) { ++g_failures; std::printf("FAIL extra\n"); }
    }

    if (g_failures) {
        std::printf("%d FAILED\n", g_failures);
        return 1;
    }
    std::printf("m8_mapper_test: all passed\n");
    return 0;
}
