// CONTROLS = M8's help: every rewritten line fits the width, and the rewrite reads the lines right.
//
//     c++ -std=c++17 -I native native/ui/help_m8.cpp native/ui/tests/m8_help_test.cpp -o /tmp/m8_help && /tmp/m8_help

#include "ui/help_m8.h"

#include <cstdio>
#include <string>

using namespace pt::ui;

namespace {

int g_failures = 0;

void fits(const char* what, int topic, const char* line) {
    if (line == nullptr || m8_help_columns(line) <= HELP_MAX_CHARS) return;
    ++g_failures;
    std::printf("FAIL too wide (%s, topic %d): %s\n", what, topic, line);
}

void same(const char* pt, M8HelpLine kind, const char* want) {
    const std::string got = m8_help_text(pt, kind);
    if (got == want) return;
    ++g_failures;
    std::printf("FAIL \"%s\"\n  want: %s\n  got:  %s\n", pt, want, got.c_str());
}

void guide_fits(const char* line) {
    if (line == nullptr || line[0] == '\0') return;
    const std::string m8 = m8_help_text(line, M8HelpLine::CONTROL);
    if (m8_help_columns(m8) <= HELP_MAX_CHARS) return;
    ++g_failures;
    std::printf("FAIL guide line too wide: %s -> %s\n", line, m8.c_str());
}

}  // namespace

int main() {
    for (int t = 0; t < static_cast<int>(HelpTopic::COUNT); ++t) {
        const HelpEntry& e = help_entry_m8(static_cast<HelpTopic>(t));
        fits("line2", t, e.line2);
        fits("line3", t, e.line3);
        for (const char* l : e.body) fits("body", t, l);
        for (const char* l : e.keys) fits("key", t, l);
        for (const char* l : e.guide) fits("guide", t, l);
        for (const char* l : e.guideEmpty) fits("guideEmpty", t, l);
    }

    guide_fits(GUIDE_R_TITLE);
    for (const char* l : GUIDE_R_NOWHERE) guide_fits(l);
    for (const GuideScreenLines& row : GUIDE_L)
        for (const char* l : row.line) guide_fits(l);
    for (const char* l : GUIDE_L_ELSEWHERE) guide_fits(l);
    for (const char* l : GUIDE_SELECTION) guide_fits(l);
    for (const char* l : GUIDE_LIVE) guide_fits(l);
    for (const char* l : GUIDE_LIVE_L) guide_fits(l);
    guide_fits(GUIDE_LIVE_R);

    // Combinations.
    same("R+B mute", M8HelpLine::CONTROL, "OPT+SHIFT mute");
    same("L+B select, B copy", M8HelpLine::CONTROL, "SHIFT+OPT select, OPT copy");
    same("L+D-PAD fill rows below", M8HelpLine::CONTROL, "HELP+D-PAD fill rows below");
    same("A+\xE2\x86\x90/\xE2\x86\x92 by 1", M8HelpLine::CONTROL, "EDIT+\xE2\x86\x90/\xE2\x86\x92 by 1");
    same("R+\xE2\x86\x92 open chain", M8HelpLine::CONTROL, "SHIFT+\xE2\x86\x92 open chain");
    same("A+START play instrument", M8HelpLine::CONTROL, "EDIT+PLAY play instrument");
    same("L+B then A clone chain", M8HelpLine::CONTROL, "SHIFT+OPT then EDIT clone chain");
    same("SELECT+B delete it", M8HelpLine::CONTROL, "HELP+OPT delete it");
    same("B+D-PAD NAVIGATION", M8HelpLine::TITLE, "OPT+D-PAD NAVIGATION");
    // Bare letters: buttons by context, articles left alone.
    same("A sample, a SoundFont, or an", M8HelpLine::PROSE, "A sample, a SoundFont, or an");
    same("A held row shows", M8HelpLine::PROSE, "A held row shows");
    same("Tap A twice for a new phrase.", M8HelpLine::PROSE, "Tap EDIT twice for a new phrase.");
    same("A there: load, B: back", M8HelpLine::CONTROL, "EDIT there: load, OPT: back");
    same("A,A new chain", M8HelpLine::CONTROL, "EDIT,EDIT new chain");
    // Words that are no buttons.
    same("START FOLDER", M8HelpLine::TITLE, "START FOLDER");
    same("START and END. An edge lands", M8HelpLine::PROSE, "START and END. An edge lands");
    same("so START plays just that slice.", M8HelpLine::PROSE, "so PLAY plays just that slice.");
    same("Add a LFO", M8HelpLine::PROSE, "Add a LFO");
    // Hint bars.
    same("A=YES  B=NO", M8HelpLine::CONTROL, "EDIT=YES OPT=NO");
    same("SEL+A=RENAME SEL+B=DEL SEL+R=NEW", M8HelpLine::CONTROL, "HELP+EDIT=REN +OPT=DEL +SHIFT=NEW");
    // Hint bars fit their boxes: the pickers' columns, the browser's bar.
    const struct { const char* pt; int cols; } bars[] = {
        {"A=CHOOSE  B=CANCEL", 18},
        {"A=LOAD  B=USE FOLDER  R+\xE2\x86\x90=UP", 28},
        {"A=OPEN  B=USE FOLDER  R+\xE2\x86\x90=UP", 28},
        {"B=COPY L+A=CUT L+B=ALL L+R=CANCEL", 36},
        {"SEL+A=SET HOME  SEL+B=FORGET", 36},
        {"SEL+A=RENAME SEL+B=DEL SEL+R=NEW", 36},
        {"A=OPN B=BCK R+\xE2\x86\x90=UP R+\xE2\x86\x91\xE2\x86\x93=SRT", 28},
    };
    for (const auto& b : bars) {
        const std::string m8 = m8_help_text(b.pt, M8HelpLine::CONTROL);
        if (m8_help_columns(m8) > b.cols) {
            ++g_failures;
            std::printf("FAIL bar too wide (%d > %d): %s\n", m8_help_columns(m8), b.cols, m8.c_str());
        }
    }

    // Rewriting an M8 line changes nothing.
    same("OPT+SHIFT mute, OPT+PLAY solo", M8HelpLine::CONTROL, "OPT+SHIFT mute, OPT+PLAY solo");

    if (g_failures) {
        std::printf("%d FAILED\n", g_failures);
        return 1;
    }
    std::printf("m8_help_test: all passed\n");
    return 0;
}
