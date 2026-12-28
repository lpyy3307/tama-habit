// main/bd_pixels.c - see bd_pixels.h.
#include "bd_pixels.h"

#include <string.h>

int bd_corner(int y) {
    const int edge = y < BD_RADIUS ? BD_RADIUS - y : y >= BD_H - BD_RADIUS ? y - (BD_H - 1 - BD_RADIUS) : 0;
    if (edge <= 0) return 0;
    int inset = 0;
    while ((inset + 1) * (inset + 1) + edge * edge <= BD_RADIUS * BD_RADIUS) inset++;
    return BD_RADIUS - inset;
}

void bd_pixels_enlarge(uint16_t *buf, int x, int y, int w, int h, int stride) {
    // From the last dot to the first: a dot's new place is never before its old one, so nothing
    // is overwritten that is still needed.
    for (int r = h - 1; r >= 0; r--) {
        const uint16_t *src = buf + (size_t)r * (size_t)stride;
        uint16_t *dst = buf + (size_t)r * 4 * (size_t)w;
        const int hidden = bd_corner(y + r);
        for (int c = w - 1; c >= 0; c--) {
            const uint16_t dot = x + c < hidden || x + c >= BD_W - hidden ? 0 : src[c];
            dst[2 * c + 1] = dot;
            dst[2 * c] = dot;
        }
        memcpy(dst + 2 * w, dst, (size_t)w * 2 * sizeof(*dst));
    }
}
