// main/bd_art.h - packed pictures of the monsters. Pure C, shared by the firmware, the simulator and the
// host tests. tools/art/gen_assets.mjs packs them; tools/art/MOTION.md explains the movements.
#pragma once

#include "assets/bd_moves.h"

// x: empty dots left of it on the canvas, whose middle is BD_ART_CENTRE; y: dots between it and the floor.
typedef struct { uint32_t at; uint8_t x, y, w, h; } bd_pic_t;
// What a key picture is made of. `front` goes over the clothes: arms with something in their hands.
typedef struct { bd_pic_t body, front; } bd_drawing_t;

typedef struct {
    const uint16_t *pal;                                      // RGB565; colour 0 is a hole
    const uint8_t *data;
} bd_pack_t;

#define BD_ART_BYTES (BD_ART_W * BD_ART_H * 3)

// Unpacks a picture as RGB565 dots followed by one alpha byte for each dot, seen from the other side
// when `mirror` is set. `out` has room for w * h * 3 bytes.
void bd_art_unpack(const bd_pack_t *pack, const bd_pic_t *pic, bool mirror, uint8_t *out);
// The step of a movement that is on screen `t` ticks after it began.
const bd_step_t *bd_clip_at(int form, bd_clip_id_t clip, int t);
