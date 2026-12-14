// CONTROLS = M8's touch rects: every M8 button present once, inside its box, none overlapping, no L/R.
//
//     c++ -std=c++17 -I native native/ui/tests/m8_touch_layout_test.cpp -o /tmp/m8_touch && /tmp/m8_touch

#include "ui/touch_layout.h"

#include <cstdio>
#include <initializer_list>

using namespace pt::ui;
namespace tl = pt::ui::touch_layout;

namespace {

int g_failures = 0;

void fail(const char* what, int w, int h) {
    ++g_failures;
    std::printf("FAIL %s at %dx%d\n", what, w, h);
}

void check(const char* name, const tl::BoxRects& box, int w, int h, std::initializer_list<Button> want) {
    for (Button b : want) {
        int n = 0;
        for (int i = 0; i < box.count; ++i)
            if (box.r[i].button == b) ++n;
        if (n != 1) fail(name, w, h);
    }
    if (box.count != static_cast<int>(want.size())) fail(name, w, h);
    for (int i = 0; i < box.count; ++i) {
        const tl::ButtonRect& a = box.r[i];
        if (a.button == Button::R_SHIFT) fail("R in an M8 layout", w, h);
        if (a.w <= 0 || a.h <= 0 || a.x < 0 || a.y < 0 || a.x + a.w > w || a.y + a.h > h)
            fail(name, w, h);
        for (int j = i + 1; j < box.count; ++j) {
            const tl::ButtonRect& b = box.r[j];
            const bool apart = a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
            if (!apart) fail("overlap", w, h);
        }
    }
}

}  // namespace

int main() {
    for (int w : {150, 200, 280, 400})
        for (int h : {480, 720, 1080}) {
            check("left_rects_m8", tl::left_rects_m8(w, h), w, h,
                  {Button::DPAD_UP, Button::DPAD_DOWN, Button::DPAD_LEFT, Button::DPAD_RIGHT, Button::SELECT});
            check("right_rects_m8", tl::right_rects_m8(w, h), w, h,
                  {Button::A, Button::B, Button::L_SHIFT, Button::START});
        }
    for (int w : {360, 720, 1080})
        for (int h : {300, 500, 700}) {
            check("portrait2_rects_m8", tl::portrait2_rects_m8(w, h), w, h,
                  {Button::DPAD_UP, Button::DPAD_DOWN, Button::DPAD_LEFT, Button::DPAD_RIGHT, Button::SELECT,
                   Button::A, Button::B, Button::L_SHIFT, Button::START});
        }
    if (g_failures) {
        std::printf("%d FAILED\n", g_failures);
        return 1;
    }
    std::printf("m8_touch_layout_test: all passed\n");
    return 0;
}
