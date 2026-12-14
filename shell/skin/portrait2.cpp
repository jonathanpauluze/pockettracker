#include "skin/portrait2.h"

#include "skin/button_glyphs.h"
#include "skin/font.h"
#include "sdl/sdl-input.h"
#include "skin/skin.h"

#include "ui/canvas.h"  // DESIGN_W / DESIGN_H

#include <algorithm>
#include <cmath>

namespace ptshell {

namespace tl = pt::ui::touch_layout;
using pt::ui::Button;

namespace {

SDL_Rect to_sdl(const tl::LayoutRect& lr) { return SDL_Rect{lr.x, lr.y, lr.w, lr.h}; }

// Shifts are wide, A/B the dark square (or the plain one if the theme has no dark PNG — resolved
// against what loaded), the rest the plain square.
SkinPiece piece_for(const Skin& skin, Button b, bool pressed, bool m8) {
    // M8: its four buttons are alike — all the dark square; HELP and the D-pad the plain one.
    if (m8 && (b == Button::L_SHIFT || b == Button::START)) b = Button::A;
    switch (b) {
        case Button::L_SHIFT:
        case Button::R_SHIFT:
            return pressed ? SkinPiece::BtnWidePressed : SkinPiece::BtnWideNormal;
        case Button::A:
        case Button::B: {
            const SkinPiece dark =
                pressed ? SkinPiece::BtnSquarePressedDark : SkinPiece::BtnSquareNormalDark;
            if (skin.piece(dark)) return dark;
            return pressed ? SkinPiece::BtnSquarePressed : SkinPiece::BtnSquareNormal;
        }
        default:
            return pressed ? SkinPiece::BtnSquarePressed : SkinPiece::BtnSquareNormal;
    }
}

// A button's label — a word or a D-pad arrow — large (A/B, arrows) or small, and the wide (shift) or
// square X offset.
struct Portrait2Label {
    const char* text;
    bool        large;
    bool        wide;
};

Portrait2Label label_for(Button b, bool m8) {
    if (m8) {
        switch (b) {
            case Button::A:       return {"Edit",   false, false};
            case Button::B:       return {"Opt",    false, false};
            case Button::L_SHIFT: return {"Shift",  false, false};
            case Button::START:   return {"Play",   false, false};
            case Button::SELECT:  return {"Help",   false, false};
            default: break;
        }
    }
    switch (b) {
        case Button::L_SHIFT:    return {"L Shift",      false, true};
        case Button::R_SHIFT:    return {"R Shift",      false, true};
        case Button::A:          return {"A",            true,  false};
        case Button::B:          return {"B",            true,  false};
        case Button::SELECT:     return {"Sel",          false, false};
        case Button::START:      return {"Start",        false, false};
        case Button::DPAD_UP:    return {"\xE2\x86\x91", true,  false};  // ↑ U+2191
        case Button::DPAD_DOWN:  return {"\xE2\x86\x93", true,  false};  // ↓ U+2193
        case Button::DPAD_LEFT:  return {"\xE2\x86\x90", true,  false};  // ← U+2190
        case Button::DPAD_RIGHT: return {"\xE2\x86\x92", true,  false};  // → U+2192
        default:                 return {"?",            true,  false};
    }
}

}  // namespace

void PortraitSkin::layout(int outW, int outH, bool enabled, bool fit, bool m8) {
    outW_ = outW;
    outH_ = outH;
    m8_   = m8;

    // Portrait = taller than wide (a phone upright, or a desktop window dragged tall).
    active_ = enabled && outW > 0 && outH > 0 && outH > outW;
    if (!active_) {
        buttons_.count = 0;
        frame_         = SDL_Rect{0, 0, 0, 0};
        return;
    }

    // The output size alone decides the geometry (density and the dp fallback are inert with a bezel
    // PNG). Chromeless takes the bare layout: no bands, the cluster below a full-width screen.
    geom_ = chromeless() ? tl::portrait2_skin_bare(outW, outH)
                         : tl::portrait2_skin(outW, outH, /*density=*/1.0f, /*bezelThicknessDp=*/9.0f,
                                              /*bezelThicknessX=*/bezelX_);

    // FIT: the largest 4:3 fit inside the bezel, centred; INTEGER: `geom_.frame`.
    if (fit && !geom_.innerBezel.empty()) {
        const tl::LayoutRect ib = geom_.innerBezel;
        const float s = std::min(static_cast<float>(ib.w) / pt::ui::DESIGN_W,
                                 static_cast<float>(ib.h) / pt::ui::DESIGN_H);
        const int   w = static_cast<int>(pt::ui::DESIGN_W * s);
        const int   h = static_cast<int>(pt::ui::DESIGN_H * s);
        frame_ = SDL_Rect{ib.x + (ib.w - w) / 2, ib.y + (ib.h - h) / 2, w, h};
    } else {
        frame_ = to_sdl(geom_.frame);
    }

    // The ten buttons in the cluster band, at least 100 px tall.
    buttons_ = m8 ? tl::portrait2_rects_m8(geom_.buttons.w, std::max(geom_.buttons.h, 100))
                  : tl::portrait2_rects(geom_.buttons.w, std::max(geom_.buttons.h, 100));
}

void PortraitSkin::draw_chrome(SDL_Renderer* r, const Skin& skin, uint32_t innerBezelArgb) const {
    if (!active_) return;

    // Chromeless: no bands, and the casing clear is already its ground.
    if (chromeless()) return;

    // Band 1 — the vent panel (absent in case C).
    if (!geom_.topPanel.empty()) skin.draw(r, SkinPiece::TopPanel, to_sdl(geom_.topPanel));

    // Band 2 — the bezel, its inner area filled with the live tracker background.
    skin.draw(r, SkinPiece::ScreenBezel, to_sdl(geom_.bezel));
    if (!geom_.innerBezel.empty()) {
        const SDL_Rect ib = to_sdl(geom_.innerBezel);
        SDL_SetRenderDrawColor(r, static_cast<Uint8>((innerBezelArgb >> 16) & 0xFF),
                               static_cast<Uint8>((innerBezelArgb >> 8) & 0xFF),
                               static_cast<Uint8>(innerBezelArgb & 0xFF), 255);
        SDL_RenderFillRect(r, &ib);
    }

    // Band 3 — branding (full width); band 4 — the button backing.
    skin.draw(r, SkinPiece::BrandingPanel, to_sdl(geom_.branding));
    skin.draw(r, SkinPiece::ButtonBacking, to_sdl(geom_.buttons));
}

// M8: the backing's well is cut for PT's top row (L Shift, R Shift), and HELP fills only its first
// slot. The rest of that row is covered with the plate itself, out to the cluster's top and right
// edges so it joins the frame. The corners the cover makes are copied from the art's own corners of the
// same shape, so their bevel and shadow match.
// ⚠️ Positions are the ART's, in its pixels — its grid is PORTRAIT2's (1.5-unit inset, 33-unit rows,
// unit = width / 135) at its own size — then scaled as the art is stretched: the button rects follow
// the cluster's height, the art does not.
void PortraitSkin::draw_m8_cover(SDL_Renderer* r, const Skin& skin) const {
    const SkinTexture& art = skin.piece(SkinPiece::ButtonBacking);
    if (!art || geom_.buttons.w <= 0 || geom_.buttons.h <= 0) return;

    const float aw = static_cast<float>(art.width), ah = static_cast<float>(art.height);
    const float sx = static_cast<float>(geom_.buttons.w) / aw;   // art → screen
    const float sy = static_cast<float>(geom_.buttons.h) / ah;
    const int   ox = geom_.buttons.x, oy = geom_.buttons.y;

    // The art's grid, in art pixels.
    const float u    = aw / 135.0f;
    const float pad  = 1.5f * u, cell = 33.0f * u;
    const float slot = (aw - 2.0f * pad) / 4.0f;
    const float left   = pad + slot;              // HELP's right, ↑'s left
    const float top    = pad;                     // the well's top
    const float bottom = pad + cell;              // row 0's bottom
    const float right  = aw - pad;                // the well's right
    const float ebot   = pad + 2.0f * cell;       // row 1's bottom: the art's bottom-right corner
    const float wleft  = pad;                     // the art's top-left corner

    // Art pixels [x, x+w) × [y, y+h) onto the screen at art position (dx, dy). ⚠️ Clipped to the art
    // here, source and destination together: SDL clips a source that runs off the texture but leaves
    // the destination as asked, which slides the piece (a corner by the top edge rose 12 px).
    const auto blit = [&](float x, float y, float w, float h, float dx, float dy) {
        if (x < 0.0f) { dx -= x; w += x; x = 0.0f; }
        if (y < 0.0f) { dy -= y; h += y; y = 0.0f; }
        if (x + w > aw) w = aw - x;
        if (y + h > ah) h = ah - y;
        if (w <= 0.0f || h <= 0.0f) return;
        const int x0 = ox + static_cast<int>(std::lround(dx * sx));
        const int y0 = oy + static_cast<int>(std::lround(dy * sy));
        const int x1 = ox + static_cast<int>(std::lround((dx + w) * sx));
        const int y1 = oy + static_cast<int>(std::lround((dy + h) * sy));
        skin.draw_part(r, SkinPiece::ButtonBacking, x / aw, y / ah, w / aw, h / ah,
                       SDL_Rect{x0, y0, std::max(1, x1 - x0), std::max(1, y1 - y0)});
    };
    // A plain patch of plate (the art's row 1, slot 0), stretched over art area (dx, dy, w, h).
    const auto plate = [&](float dx, float dy, float w, float h) {
        const int x0 = ox + static_cast<int>(std::lround(dx * sx));
        const int y0 = oy + static_cast<int>(std::lround(dy * sy));
        const int x1 = ox + static_cast<int>(std::lround((dx + w) * sx));
        const int y1 = oy + static_cast<int>(std::lround((dy + h) * sy));
        skin.draw_part(r, SkinPiece::ButtonBacking, 0.03f, 0.28f, 0.2f, 0.18f,
                       SDL_Rect{x0, y0, std::max(1, x1 - x0), std::max(1, y1 - y0)});
    };
    // The art's square around corner (cx, cy), offsets from it, onto the same square around (dx, dy).
    const auto corner = [&](float cx, float cy, float dx, float dy, float x0, float y0, float w, float h) {
        blit(cx + x0, cy + y0, w, h, dx + x0, dy + y0);
    };

    plate(left, 0.0f, aw - left, bottom);

    // The corner and its bevel: a little over the art's radius.
    const float s = aw * 0.025f;
    // HELP's and EDIT's top right: the art's top-right corner, whole.
    corner(right, top, left, top, -s, -s, 2 * s, 2 * s);
    corner(right, top, right, bottom, -s, -s, 2 * s, 2 * s);
    // Where HELP and ↑ meet at a point: HELP's bottom right from the art's bottom-right corner, ↑'s
    // top left from its top-left corner, each in its own quarter; below left, plate.
    corner(right, ebot, left, bottom, -s, -s, s, s);
    corner(wleft, top, left, bottom, 0.0f, 0.0f, s, s);
    plate(left - s, bottom, s, s);
}

void PortraitSkin::draw_buttons(SDL_Renderer* r, const Skin& skin, Font& font,
                                const SdlInput& input, const pt::ui::StickyButtons& sticky) const {
    if (!active_) return;

    const int ox = geom_.buttons.x;
    const int oy = geom_.buttons.y;

    // In pixels: density cancels, so `portrait2(…, 1)`'s `large_sp` is the pixel size.
    const bool          useLabelFont = font.loaded();
    const tl::Portrait2 fm = tl::portrait2(geom_.buttons.w, std::max(geom_.buttons.h, 100), 1.0f);
    const auto          R = [](float v) { return static_cast<int>(std::lround(v)); };

    // One colour for a button and its character. The transparent art is white and takes the tint;
    // chrome art is finished and must not be multiplied.
    const uint32_t ink   = ink_rgb();
    const bool     tinted = chromeless();

    // M8: the backing's well is cut for PT's top row (L Shift, R Shift) and HELP fills only its first
    // slot. The rest is covered with the plate itself, out to the cluster's top and right edges so it
    // joins the frame there. A plain patch of plate from the backing's left side (row 1, slot 0).
    if (m8_ && !tinted) draw_m8_cover(r, skin);

    for (int i = 0; i < buttons_.count; ++i) {
        const tl::ButtonRect& br = buttons_.r[i];
        const SDL_Rect        dst{br.x + ox, br.y + oy, br.w, br.h};
        const bool            pressed = sticky.drawn_down(br.button, input.is_held(br.button));
        // Stretched to the cell; a missing piece shows the backing through.
        const SkinPiece piece = piece_for(skin, br.button, pressed, m8_);
        if (tinted) skin.draw_tinted(r, piece, dst, ink);
        else        skin.draw(r, piece, dst);

        // No label font → the shared 5×5 font.
        if (!useLabelFont) {
            draw_label(r, br.button, dst, ink, m8_);
            continue;
        }

        const Portrait2Label lab  = label_for(br.button, m8_);
        const float          px   = lab.large ? fm.large_sp : fm.small_sp;
        const int            offX = R(lab.wide ? fm.wide_off_x_dp : fm.sq_off_x_dp);
        const int            offY = R(fm.off_y_dp) + (pressed ? R(fm.pressed_dp) : 0);

        font.draw_text(lab.text, dst.x + offX, dst.y + offY, px, ink);
    }
}

uint64_t PortraitSkin::signature(const SdlInput& input, const pt::ui::StickyButtons& sticky) const {
    if (!active_) return 0;

    uint64_t bits = 0;
    for (int i = 0; i < buttons_.count; ++i)
        if (sticky.drawn_down(buttons_.r[i].button, input.is_held(buttons_.r[i].button)))
            bits |= (1ull << static_cast<int>(buttons_.r[i].button));

    // ⚠️ A chromeless skin's ink is applied at blit time, so a TXT VALUE edit changes nothing the pixel
    // gate compares — fold it into bits 10–15 (button flags end at 9, geometry starts at 16).
    if (chromeless()) {
        const uint32_t ink = ink_rgb();
        const uint32_t f   = (ink ^ (ink >> 12)) ^ ((ink ^ (ink >> 12)) >> 6);
        bits ^= static_cast<uint64_t>(f & 0x3Fu) << 10;
    }

    // Geometry too; bit 62 marks portrait (SdlTouch uses 63), so a mode switch always changes it.
    // Bit 61: CONTROLS = M8 — other rects, other labels.
    return bits | (static_cast<uint64_t>(outW_ & 0xFFFF) << 16) |
           (static_cast<uint64_t>(outH_ & 0xFFFF) << 32) | (m8_ ? (1ull << 61) : 0) | (1ull << 62);
}

}  // namespace ptshell
