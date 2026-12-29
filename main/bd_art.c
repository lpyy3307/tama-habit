// main/bd_art.c - see bd_art.h.
#include "bd_art.h"

void bd_art_unpack(const bd_pack_t *pack, const bd_pic_t *pic, bool mirror, uint8_t *out) {
    const uint8_t *in = pack->data + pic->at;
    uint8_t *alpha = out + pic->w * pic->h * 2;
    int run = 0, index = 0;
    for (int y = 0; y < pic->h; y++) {
        for (int x = 0; x < pic->w; x++) {
            if (!run) {
                index = *in & 63;
                run = *in++ >> 6;
                if (!run) run = *in++;
            }
            run--;
            const int i = y * pic->w + (mirror ? pic->w - 1 - x : x);
            const uint16_t c = pack->pal[index];
            out[2 * i] = (uint8_t)c;
            out[2 * i + 1] = (uint8_t)(c >> 8);
            alpha[i] = index ? 255 : 0;
        }
    }
}

const bd_step_t *bd_clip_at(int form, bd_clip_id_t clip, int t) {
    const bd_clip_t *c = &bd_clips[form][clip];
    if (c->loop) t %= c->ticks;
    int i = 0;
    while (i < c->steps - 1 && t >= c->step[i].ticks) t -= c->step[i++].ticks;
    return &c->step[i];
}
