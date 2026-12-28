// main/bd_pixels.h - the app is drawn on 120 x 160 dots; every dot becomes 2 x 2 pixels of the
// 240 x 320 panel. Pure C, shared by the firmware, the simulator and the host tests.
#pragma once

#include <stdint.h>

#define BD_W      120
#define BD_H      160
#define BD_ZOOM   2
#define BD_RADIUS 15                   // the panel's rounded corners, in dots

// Dots hidden by the rounded corner at both ends of row y.
int bd_corner(int y);

// Blackens the corners in an area of RGB565 dots and enlarges it in place. The area starts at
// (x, y), is w x h dots, and its rows are `stride` dots apart. Afterwards the buffer holds
// 2w x 2h pixels without gaps, so it must have room for four times the dots.
void bd_pixels_enlarge(uint16_t *buf, int x, int y, int w, int h, int stride);
