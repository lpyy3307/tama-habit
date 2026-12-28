// main/bd_synth.h - tiny integer-only tune player (16 kHz, 16-bit mono).
// Pure C: the device streams it to the codec, the simulator plays it through Web Audio.
#pragma once

#include "bd_plat.h"

#include <stddef.h>
#include <stdint.h>

#define BD_SYNTH_HZ 16000

typedef struct {
    const uint16_t *notes;     // pairs {frequency Hz, milliseconds}; {0, 0} ends the tune
    uint32_t phase;
    uint32_t pos;              // sample position inside the current note
    int32_t  noise;            // filtered noise state for the stamp thud
    uint32_t seed;
    bool     thud;
} bd_synth_t;

void   bd_synth_start(bd_synth_t *s, bd_sfx_t sfx);
// Fills up to n samples and returns how many belong to the tune; 0 means it has ended.
size_t bd_synth_render(bd_synth_t *s, int16_t *out, size_t n);
