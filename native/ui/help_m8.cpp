#include "ui/help_m8.h"

#include <array>
#include <cstring>
#include <deque>
#include <memory>
#include <vector>

namespace pt::ui {

namespace {

// ── Reading the line ──────────────────────────────────────────────────────────────────────────────

bool is_word_char(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

bool arrow_at(std::string_view s, size_t i) {
    return i + 3 <= s.size() && detail::help_arrow_at(s.data() + i);
}

// A PocketTracker button name at `i`: its length, or 0. An arrow may carry alternatives ("←/→").
size_t button_at(std::string_view s, size_t i) {
    if (arrow_at(s, i)) {
        size_t n = 3;
        while (i + n + 4 <= s.size() && s[i + n] == '/' && arrow_at(s, i + n + 1)) n += 4;
        return n;
    }
    // SEL is the hint bars' short SELECT ("SEL+A=RENAME").
    for (const char* name : {"START", "SELECT", "SEL", "D-PAD", "A", "B", "L", "R"}) {
        const size_t len = std::strlen(name);
        if (s.compare(i, len, name) == 0) return len;
    }
    return 0;
}

bool is_dir(std::string_view part) { return part == "D-PAD" || arrow_at(part, 0); }

// One button alone, by its M8 name.
std::string bare(std::string_view p) {
    if (p == "SEL") return "HELP";
    if (p == "A") return "EDIT";
    if (p == "B") return "OPT";
    if (p == "L" || p == "R") return "SHIFT";
    if (p == "SELECT") return "HELP";
    if (p == "START") return "PLAY";
    return std::string(p);
}

// A PocketTracker combination, as the M8 gesture that does the same (ui/m8_mapper.h).
std::string combo(const std::vector<std::string_view>& p) {
    if (p.size() == 3 && p[0] == "L" && p[1] == "B" && p[2] == "A") return "SHIFT+OPT+EDIT";
    if (p.size() == 2) {
        const std::string_view m = p[0], k = p[1];
        const std::string      ks(k);
        if (m == "A") {
            if (k == "B") return "EDIT+OPT";
            if (k == "START") return "EDIT+PLAY";
            if (is_dir(k)) return "EDIT+" + ks;
        }
        if (m == "B") {
            if (k == "A") return "EDIT+OPT";
            if (is_dir(k)) return "OPT+" + ks;
        }
        if (m == "L") {
            if (k == "B") return "SHIFT+OPT";
            if (k == "A") return "SHIFT+EDIT";
            if (k == "R") return "OPT+SHIFT+PLAY";
            if (k == "START") return "\xE2\x86\x90+PLAY";   // ←+PLAY
            if (is_dir(k)) return "HELP+" + ks;
        }
        if (m == "R") {
            if (k == "A") return "OPT+PLAY";
            if (k == "B") return "OPT+SHIFT";
            if (k == "L") return "OPT+SHIFT+PLAY";
            if (k == "START") return "SHIFT+PLAY";
            if (is_dir(k)) return "SHIFT+" + ks;
        }
        if (m == "SELECT" || m == "SEL") {
            if (k == "A") return "HELP+EDIT";
            if (k == "B") return "HELP+OPT";
            if (k == "R") return "HELP+SHIFT";
        }
    }
    std::string out;
    for (size_t i = 0; i < p.size(); ++i) {
        if (i) out += '+';
        out += bare(p[i]);
    }
    return out;
}

// The word before `i` and the word after `end`, for reading a bare letter.
std::string_view word_before(std::string_view s, size_t i) {
    size_t e = i;
    while (e > 0 && s[e - 1] == ' ') --e;
    size_t b = e;
    while (b > 0 && is_word_char(s[b - 1])) --b;
    return s.substr(b, e - b);
}

std::string_view word_after(std::string_view s, size_t end) {
    size_t b = end;
    while (b < s.size() && s[b] == ' ') ++b;
    size_t e = b;
    while (e < s.size() && is_word_char(s[e])) ++e;
    return s.substr(b, e - b);
}

bool any_of(std::string_view w, std::initializer_list<const char*> list) {
    for (const char* x : list)
        if (w == x) return true;
    return false;
}

// Is this bare A, B, L or R a button? The line's head in a control line; else the words around it.
bool bare_letter_is_button(std::string_view s, size_t i, size_t end, M8HelpLine kind) {
    if (kind == M8HelpLine::TITLE) return false;
    size_t head = 0;
    while (head < s.size() && s[head] == ' ') ++head;
    if (kind == M8HelpLine::CONTROL && i == head) return true;
    // "B: back", "B, then", and the hint bars' "A=YES".
    if (end < s.size() && (s[end] == ':' || s[end] == ',' || s[end] == '=')) return true;
    if (any_of(word_before(s, i), {"Tap", "tap", "Hold", "hold", "Holding", "holding", "Press", "press",
                                   "then", "with", "and", "or", "Use", "use"}))
        return true;
    return any_of(word_after(s, end), {"on", "opens", "open", "picks", "pick", "put", "press", "there",
                                       "type", "copy", "copies", "back", "leave", "repeat", "twice",
                                       "again", "cancels", "clones", "widens", "deletes", "cuts",
                                       "pastes", "closes", "close", "makes", "alone", "is", "plays", "goes",
                                       "steps", "moves", "selects"});
}

// SELECT and START: buttons, except where START names a point ("START and END", "the START of").
bool bare_word_is_button(std::string_view s, size_t i, size_t end, M8HelpLine kind) {
    if (kind == M8HelpLine::TITLE) return false;
    if (s.substr(i, end - i) != "START") return true;   // SELECT, SEL
    if (end < s.size() && s[end] == '=') return true;
    size_t head = 0;
    while (head < s.size() && s[head] == ' ') ++head;
    if (kind == M8HelpLine::CONTROL && i == head) return true;
    if (any_of(word_before(s, i), {"press", "Press", "so", "with", "hold", "Hold", "Tap", "tap"})) return true;
    return any_of(word_after(s, end), {"plays", "play", "queues", "stops", "again"});
}

// Lines no rule reads right: what they say under CONTROLS = M8. The same text where the line is about
// the PT buttons themselves.
struct Override {
    const char* pt;
    const char* m8;
};
constexpr Override OVERRIDES[] = {
    // ABXY is about the letters printed on the pad.
    {"NINTENDO if A and B work the", "NINTENDO if A and B work the"},
    {"wrong way round, or XBOX if A is", "wrong way round, or XBOX if A is"},
    // MIDI learn is OPTION's on the M8.
    {"Holding R on a value and turning", "Holding OPT on a value and turning"},
    {"hold R alone and turn a knob.", "hold OPT alone and turn a knob."},
    // ONE HAND locks the M8's buttons, PLAY excepted.
    {"A, B, L, R or SELECT held alone", "EDIT/OPT/SHIFT/HELP held alone"},
    // Written short: the rule runs over the width.
    {"A opens the keyboard. The name", "EDIT opens the keyboard. Name"},
    {"In ticks. A on -- adds a step,", "Ticks. EDIT on -- adds a step,"},
    {"R+B mutes it, R+A solos it.", "OPT+SHIFT mutes, OPT+PLAY solos."},
    {"A makes a random one. L+A keeps", "EDIT rolls one. SHIFT+EDIT keeps"},
    {"a row, R+A rolls just that row.", "a row, OPT+PLAY rolls only it."},
    {"In MANUAL, A cuts as it plays.", "MANUAL: EDIT cuts as it plays."},
    {"A+D-PAD drags it. A+B puts it", "EDIT+D-PAD drags it. EDIT+OPT:"},
    {"Press A in time, at least twice.", "Tap EDIT in time, twice or more."},
    {"A+B on --- put OFF: end note", "EDIT+OPT on ---: OFF, end note"},
    {"L+R switch all back on", "OPT+SHIFT+PLAY: all back on"},
    // The hint bars, where the rule runs over their width.
    {"B=COPY L+A=CUT L+B=ALL L+R=CANCEL", "OPT=COPY EDIT+OPT=CUT SHIFT+OPT=ALL"},
    {"SEL+A=SET HOME  SEL+B=FORGET", "HELP+EDIT=HOME  HELP+OPT=FORGET"},
    {"SEL+A=RENAME SEL+B=DEL SEL+R=NEW", "HELP+EDIT=REN +OPT=DEL +SHIFT=NEW"},
    // The pickers' bars: 18 columns (instrument) and 28 (folder).
    {"A=CHOOSE  B=CANCEL", "EDIT=PICK OPT=BACK"},
    {"A=LOAD  B=USE FOLDER  R+\xE2\x86\x90=UP", "EDIT=LOAD OPT=USE SHIFT+\xE2\x86\x90=UP"},
    {"A=OPEN  B=USE FOLDER  R+\xE2\x86\x90=UP", "EDIT=OPEN OPT=USE SHIFT+\xE2\x86\x90=UP"},
    // The confirm box grows to fit; one space between is enough.
    {"A=YES  B=NO", "EDIT=YES OPT=NO"},
    {"A=OPN B=BCK R+\xE2\x86\x90=UP R+\xE2\x86\x91\xE2\x86\x93=SRT", "EDIT=OPN OPT=BCK SHIFT+\xE2\x86\x90=UP"},
    // BUTTON REMAP: nine on the M8, EXTRA being config.json's.
    {"Asks for all ten buttons,", "Asks for all nine buttons,"},
    {"the new A within 10 seconds to", "the new EDIT within 10 seconds to"},
    {"The D-PAD, A, B and R always", "The D-PAD, EDIT, OPT and SHIFT always"},
    // CONTROLS describes both.
    {"DEFAULT: A, B, L, R and SELECT.", "DEFAULT: A, B, L, R and SELECT."},
    // The guide's own lines, written short where the rule runs over the width.
    {"L+B select, L+A paste", "SHIFT+OPT select, +EDIT paste"},
    {"B copy, L+A cut, L+R cancel", "OPT copy, EDIT+OPT cut"},
    {"L+B then A clone, L+START jump", "SHIFT+OPT,EDIT clone \xE2\x86\x90+PLAY jump"},
    {"L+A hold row, ROLL skips it", "SHIFT+EDIT hold row, ROLL skips"},
    {"START queue chain, L+START row", "PLAY queue chain, \xE2\x86\x90+PLAY row"},
    {"R+B mute, R+A solo, R+START stop", "OPT+SHIFT mute, OPT+PLAY solo"},
    {"R+B mute, R+A solo track", "OPT+SHIFT mute, +PLAY solo"},
    {"R+B mute, R+A solo fader", "OPT+SHIFT mute, +PLAY solo"},
    {"R+D-PAD: no screens from here", "SHIFT+D-PAD: no screens here"},
    {"L: copy, paste on SONG, CHAIN,", "SHIFT: copy, paste on SONG,"},
    {"PHRASE and TABLE", "CHAIN, PHRASE and TABLE"},
};

const char* override_for(std::string_view line) {
    for (const Override& o : OVERRIDES)
        if (line == o.pt) return o.m8;
    return nullptr;
}

// ── Wrapping ──────────────────────────────────────────────────────────────────────────────────────

std::vector<std::string> wrap(const std::string& text, int width) {
    std::vector<std::string> out;
    std::string              line;
    size_t                   i = 0;
    while (i < text.size()) {
        while (i < text.size() && text[i] == ' ') ++i;
        size_t e = i;
        while (e < text.size() && text[e] != ' ') ++e;
        if (e == i) break;
        const std::string word = text.substr(i, e - i);
        const std::string next = line.empty() ? word : line + " " + word;
        if (!line.empty() && m8_help_columns(next) > width) {
            out.push_back(line);
            line = word;
        } else {
            line = next;
        }
        i = e;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}

// ── The cache ─────────────────────────────────────────────────────────────────────────────────────

struct Built {
    HelpEntry               entry;
    std::deque<std::string> text;   // what `entry`'s pointers point into; a deque never moves them

    const char* keep(std::string s) {
        text.push_back(std::move(s));
        return text.back().c_str();
    }
    const char* rewrite(const char* line, M8HelpLine kind) {
        return line == nullptr ? nullptr : keep(m8_help_text(line, kind));
    }
};

void build_body(Built& b, const HelpEntry& src) {
    // Paragraph by paragraph: rewritten as written while each line still fits, else wrapped again.
    std::vector<const char*> out;
    std::vector<std::string> para;
    const auto flush = [&] {
        if (para.empty()) return;
        bool fits = true;
        for (const std::string& l : para)
            if (m8_help_columns(l) > HELP_MAX_CHARS) fits = false;
        if (fits) {
            for (std::string& l : para) out.push_back(b.keep(std::move(l)));
        } else {
            std::string joined;
            for (const std::string& l : para) joined += (joined.empty() ? "" : " ") + l;
            for (std::string& l : wrap(joined, HELP_MAX_CHARS)) out.push_back(b.keep(std::move(l)));
        }
        para.clear();
    };
    for (const char* line : src.body) {
        if (line == nullptr) break;
        if (line[0] == '\0' || std::strcmp(line, HELP_NEW_ROW) == 0) {
            flush();
            out.push_back(line);   // static, never rewritten
            continue;
        }
        para.push_back(m8_help_text(line, M8HelpLine::PROSE));
    }
    flush();
    // A rewrapped page may run longer: what does not fit is left out, as a long page is anyway.
    for (size_t i = 0; i < out.size() && i < static_cast<size_t>(HELP_BODY_LINES); ++i)
        b.entry.body[i] = out[i];
}

// line2 and line3 are one sentence in two lines: wrapped again together when either runs over.
void build_lines23(Built& b, const HelpEntry& src) {
    std::string l2 = src.line2 ? m8_help_text(src.line2, M8HelpLine::PROSE) : std::string();
    std::string l3 = src.line3 ? m8_help_text(src.line3, M8HelpLine::PROSE) : std::string();
    if (m8_help_columns(l2) > HELP_MAX_CHARS || m8_help_columns(l3) > HELP_MAX_CHARS) {
        const std::vector<std::string> w = wrap(l2 + " " + l3, HELP_MAX_CHARS);
        if (w.size() <= 2) {
            l2 = w.size() > 0 ? w[0] : std::string();
            l3 = w.size() > 1 ? w[1] : std::string();
        }
    }
    b.entry.line2 = src.line2 ? b.keep(std::move(l2)) : nullptr;
    b.entry.line3 = src.line3 ? b.keep(std::move(l3)) : nullptr;
}

// One gesture per control line: a line the rewrite makes too long splits at its commas, while the
// room lasts ("EDIT+←/→ semitone, EDIT+↑/↓ octave" → two lines).
void build_keys(Built& b, const HelpEntry& src) {
    std::vector<std::string> out;
    for (const char* k : src.keys) {
        if (k == nullptr) break;
        std::string line = m8_help_text(k, M8HelpLine::CONTROL);
        if (m8_help_columns(line) <= HELP_MAX_CHARS) {
            out.push_back(std::move(line));
            continue;
        }
        size_t from = 0;
        for (size_t comma = line.find(", "); comma != std::string::npos; comma = line.find(", ", from)) {
            out.push_back(line.substr(from, comma - from));
            from = comma + 2;
        }
        out.push_back(line.substr(from));
    }
    for (size_t i = 0; i < out.size() && i < static_cast<size_t>(HELP_KEY_LINES); ++i)
        b.entry.keys[i] = b.keep(std::move(out[i]));
}

std::unique_ptr<Built> build(HelpTopic topic) {
    const HelpEntry& src = help_entry(topic);
    auto             b   = std::make_unique<Built>();
    b->entry.line1 = b->rewrite(src.line1, M8HelpLine::TITLE);
    build_lines23(*b, src);
    build_body(*b, src);
    build_keys(*b, src);
    for (int i = 0; i < 2; ++i) {
        b->entry.guide[i]      = b->rewrite(src.guide[i], M8HelpLine::CONTROL);
        b->entry.guideEmpty[i] = b->rewrite(src.guideEmpty[i], M8HelpLine::CONTROL);
    }
    return b;
}

}  // namespace

int m8_help_columns(std::string_view s) {
    int n = 0;
    for (size_t i = 0; i < s.size();) {
        if (arrow_at(s, i)) { i += 3; ++n; continue; }
        if (s[i] != detail::HELP_MARK) ++n;
        ++i;
    }
    return n;
}

std::string m8_help_text(std::string_view s, M8HelpLine kind) {
    if (const char* o = override_for(s)) return o;
    std::string out;
    out.reserve(s.size() + 16);
    size_t i = 0;
    while (i < s.size()) {
        // Only at a word's start: the A of "PAD" is no button.
        const bool atStart = i == 0 || !is_word_char(s[i - 1]) || arrow_at(s, i);
        const size_t n = atStart && !(i > 0 && s[i - 1] == '-') ? button_at(s, i) : 0;
        if (n == 0) {
            out += s[i++];
            continue;
        }
        // The whole run: buttons joined by `+`.
        std::vector<std::string_view> parts{s.substr(i, n)};
        size_t end = i + n;
        while (end + 1 < s.size() && s[end] == '+') {
            const size_t m = button_at(s, end + 1);
            if (m == 0) break;
            parts.push_back(s.substr(end + 1, m));
            end += 1 + m;
        }
        // A letter running on into a word is the word ("Add", "LFO").
        if (end < s.size() && is_word_char(s[end]) && !arrow_at(s, end - 3)) {
            out.append(s.substr(i, end - i));
            i = end;
            continue;
        }
        // A,A: the double tap.
        if (parts.size() == 1 && parts[0] == "A" && s.compare(end, 2, ",A") == 0 &&
            (end + 2 == s.size() || !is_word_char(s[end + 2]))) {
            out += kind == M8HelpLine::TITLE ? "A,A" : "EDIT,EDIT";
            i = end + 2;
            continue;
        }
        if (parts.size() > 1) {
            out += combo(parts);
        } else {
            const std::string_view p = parts[0];
            const bool letter = p.size() == 1 && !arrow_at(p, 0);
            const bool word   = p == "SELECT" || p == "START" || p == "SEL";
            if ((letter && bare_letter_is_button(s, i, end, kind)) ||
                (word && bare_word_is_button(s, i, end, kind)))
                out += bare(p);
            else
                out.append(p);
        }
        i = end;
    }
    return out;
}

const HelpEntry& help_entry_m8(HelpTopic topic) {
    static std::vector<std::unique_ptr<Built>> cache(static_cast<size_t>(HelpTopic::COUNT));
    const size_t i = static_cast<size_t>(topic);
    if (i >= cache.size()) return help_entry(topic);
    if (!cache[i]) cache[i] = build(topic);
    return cache[i]->entry;
}

}  // namespace pt::ui
