// main/bd_synth.c - see bd_synth.h.
#include "bd_synth.h"

static const uint16_t TICK[]    = { 880, 28, 0, 0 };
static const uint16_t STAMP[]   = { 150, 150, 0, 0 };
static const uint16_t YUM[]     = { 523, 90, 659, 90, 784, 90, 1047, 170, 880, 90, 1047, 300, 0, 0 };
static const uint16_t CHIRP[]   = { 988, 60, 1319, 110, 0, 0 };
static const uint16_t MORPH[]   = {
    262, 260, 294, 260, 330, 220, 370, 220, 415, 180, 466, 180, 523, 140, 587, 140,
    659, 120, 740, 120, 831, 100, 932, 100, 1047, 90, 1175, 90, 1319, 80, 1480, 80, 0, 0,
};
static const uint16_t FANFARE[] = {
    523, 130, 523, 130, 523, 130, 698, 380, 784, 130, 880, 130, 1047, 620, 0, 0,
};
static const uint16_t MUNCH[]   = { 330, 45, 220, 60, 0, 0 };
static const uint16_t POKE[]    = { 660, 40, 990, 50, 1320, 60, 0, 0 };
static const uint16_t PURR[]    = { 392, 110, 494, 110, 587, 170, 0, 0 };
static const uint16_t BOUNCE[]  = { 440, 35, 740, 65, 0, 0 };
static const uint16_t DANCE[]   = {                          // 12 beats of 350 ms, like the steps
    523, 175, 659, 175, 784, 175, 659, 175, 587, 175, 698, 175, 880, 350,
    523, 175, 659, 175, 784, 175, 1047, 175, 988, 175, 784, 175, 1047, 350,
    880, 175, 784, 175, 659, 175, 587, 175, 523, 350, 0, 0,
};
static const uint16_t SPLASH[]  = { 392, 50, 523, 50, 440, 50, 587, 50, 494, 50, 784, 90, 0, 0 };
static const uint16_t LULLABY[] = { 659, 300, 784, 300, 587, 500, 523, 300, 587, 300, 392, 600, 0, 0 };
static const uint16_t DRUM1[]   = { 523, 260, 0, 0 };
static const uint16_t DRUM2[]   = { 659, 260, 0, 0 };
static const uint16_t DRUM3[]   = { 784, 260, 0, 0 };
static const uint16_t SILENT[]  = { 0, 0 };

void bd_synth_start(bd_synth_t *s, bd_sfx_t sfx) {
    static const uint16_t *const TUNES[BD_SFX_COUNT] = {
        SILENT, TICK, STAMP, YUM, CHIRP, MORPH, FANFARE, MUNCH, POKE, PURR, BOUNCE, DANCE,
        SPLASH, LULLABY, DRUM1, DRUM2, DRUM3,
    };
    *s = (bd_synth_t){ .notes = sfx < BD_SFX_COUNT ? TUNES[sfx] : SILENT, .seed = 0x2A6D365Bu,
                       .thud = sfx == BD_SFX_STAMP };
}

// Parabolic sine, input 0..65535 for one turn, output about +-32767. The C3 has no FPU.
static int32_t wave(uint32_t phase) {
    const int32_t x = (int32_t)(phase & 0x7FFF);
    const int32_t y = (x * (0x8000 - x)) >> 13;               // 0..32768
    return phase & 0x8000 ? -y : y;
}

size_t bd_synth_render(bd_synth_t *s, int16_t *out, size_t n) {
    size_t done = 0;
    while (done < n && s->notes[1]) {
        const uint32_t freq = s->notes[0];
        const uint32_t length = (uint32_t)s->notes[1] * BD_SYNTH_HZ / 1000;
        const uint32_t p16 = s->phase >> 16;
        // Fundamental plus a quiet octave gives a soft music-box tone.
        int32_t v = (wave(p16) * 3 + wave(p16 * 2)) / 4;
        if (s->thud) {
            s->seed = s->seed * 1664525u + 1013904223u;
            s->noise += ((int32_t)(s->seed >> 16) - 32768 - s->noise) / 6;
            v = (v + s->noise) / 2;
        }
        // Fast attack, then a falling envelope that reaches zero at the end of the note.
        const uint32_t attack = 48, left = length - s->pos;
        int32_t env = (int32_t)(left * 256 / length);
        env = env * (env + 256) / 512;
        if (s->pos < attack) env = env * (int32_t)s->pos / (int32_t)attack;
        out[done++] = (int16_t)(v * env / 256 * 5 / 8);
        // The thud drops in pitch as it decays.
        const uint32_t f = s->thud ? freq - freq * s->pos / length / 2 : freq;
        s->phase += (uint32_t)(((uint64_t)f << 32) / BD_SYNTH_HZ);
        if (++s->pos >= length) {
            s->pos = 0;
            s->notes += 2;
        }
    }
    return done;
}
