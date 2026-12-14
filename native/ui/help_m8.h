#pragma once

// CONTROLS = M8: the help and the guide, with the M8's buttons named. The text is PocketTracker's; each
// button combination in it is rewritten into the M8 gesture that does the same (ui/m8_mapper.h, read
// backwards): "R+B mute" → "OPT+SHIFT mute", "L+B select" → "SHIFT+OPT select".
//
// Combinations (a `+` between buttons) are rewritten wherever they stand. A bare A, B, L or R is a
// button only where the line says so — at the head of a control line, after "Tap" or "Hold", before a
// colon or a verb ("A on --", "B: back") — since in prose "A sample" is an article.

#include <string>
#include <string_view>

#include "ui/canvas.h"
#include "ui/help_text.h"

namespace pt::ui {

// What kind of line it is decides how bare letters are read.
enum class M8HelpLine {
    TITLE,     // line1: only combinations ("B+D-PAD NAVIGATION"), never words ("START FOLDER")
    PROSE,     // line2/3 and the body: bare letters only where context says button
    CONTROL,   // keys, guide: the head of the line is a button
};

std::string m8_help_text(std::string_view line, M8HelpLine kind);

// The whole entry rewritten, built once per topic and kept: the pointers stay valid for the run.
// Body paragraphs a rewrite makes too long are wrapped again at HELP_MAX_CHARS.
const HelpEntry& help_entry_m8(HelpTopic topic);

// The entry for the CONTROLS in force.
inline const HelpEntry& help_entry_for(HelpTopic topic, bool m8) {
    return m8 ? help_entry_m8(topic) : help_entry(topic);
}

// A hint bar's "A=YES  B=NO", under the CONTROLS in force.
inline std::string m8_hint(const std::string& line, bool m8) {
    return m8 ? m8_help_text(line, M8HelpLine::CONTROL) : line;
}

// A hint bar's line, in the canvas's CONTROLS and case: `c.cased("A=YES  B=NO")` with the M8 names.
// ⚠️ Rewritten before the case: the rewrite reads capitals.
inline std::string key_hint(const Canvas& c, const std::string& line) {
    return c.cased(m8_hint(line, c.m8_keys()));
}

// Columns a line takes on screen (an arrow is one, a highlight mark none).
int m8_help_columns(std::string_view line);

}  // namespace pt::ui
