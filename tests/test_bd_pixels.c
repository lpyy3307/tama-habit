// Host test: every dot becomes a 2 x 2 block, in place, whatever the area and row distance.
#include "bd_pixels.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t dot(int x, int y) { return (uint16_t)(1 + x * 251 + y * 7919); }

static void test_area(int x, int y, int w, int h, int stride) {
    static uint16_t buf[BD_W * BD_H * 4 + 1];
    memset(buf, 0xEE, sizeof(buf));
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) buf[r * stride + c] = dot(x + c, y + r);
    buf[w * h * 4] = 0xBEEF;
    bd_pixels_enlarge(buf, x, y, w, h, stride);
    for (int r = 0; r < 2 * h; r++) for (int c = 0; c < 2 * w; c++) {
        const int px = x + c / 2, py = y + r / 2, hidden = bd_corner(py);
        const uint16_t want = px < hidden || px >= BD_W - hidden ? 0 : dot(px, py);
        assert(buf[r * 2 * w + c] == want);
    }
    assert(buf[w * h * 4] == 0xBEEF);                         // nothing behind the picture is touched
}

int main(void) {
    test_area(0, 0, BD_W, BD_H, BD_W);
    for (int w = 1; w <= BD_W; w += 7) for (int h = 1; h <= 20; h += 3) {
        test_area(BD_W - w, 0, w, h, w);
        test_area(0, BD_H - h, w, h, w + w % 2);              // LVGL pads odd rows to 4 bytes
        test_area((BD_W - w) / 2, 70, w, h, w);
    }
    assert(bd_corner(0) > 8 && bd_corner(0) == bd_corner(BD_H - 1) && bd_corner(BD_H / 2) == 0);
    for (int y = 1; y < BD_H / 2; y++) assert(bd_corner(y) <= bd_corner(y - 1));
    puts("bd_pixels: PASS");
    return 0;
}
