// tests/test_bd_games.c - coins, and every game played by its bot, by nobody and by random keys.
#include "bd_games.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void coins(void) {
    bd_save_t s;
    bd_arcade_t a;
    const int32_t today = bd_day_from_date(2026, 12, 27);
    bd_save_init(&s);
    bd_set_read(&s, today, true);
    bd_set_read(&s, today - 2, true);
    bd_arcade_init(&a, &s, today);
    assert(bd_arcade_valid(&a) && a.coins == 3);
    assert(bd_arcade_pay(&a, today) == 0);                 // ticked before the arcade came
    assert(bd_arcade_pay(&a, today - 2) == 0);
    assert(bd_arcade_pay(&a, today - 1) == 3);             // a day caught up later
    assert(bd_arcade_pay(&a, today - 1) == 0);             // tick taken away and set again
    assert(bd_arcade_pay(&a, today + 1) == 3 && a.coins == 9);
    assert(bd_arcade_pay(&a, today + 1) == 0 && bd_arcade_pay(&a, today - 1) == 0);
    assert(bd_arcade_pay(&a, today + 2) == 0 && a.coins == 9);    // the purse is full
    a.coins = 8;
    assert(bd_arcade_pay(&a, today + 3) == 1 && a.coins == 9);
    a.coins = 0;
    assert(bd_arcade_pay(&a, today + 100) == 3 && bd_arcade_pay(&a, today + 3) == 0);
    a.coins = 10;
    assert(!bd_arcade_valid(&a));
}

static void sane(const bd_round_t *r) {
    assert(r->count > 0 && r->count < BD_ITS);
    for (int i = 0; i < r->count; i++) {
        const bd_it_t *o = &r->it[i];
        assert(o->kind != BD_IT_NONE && o->kind <= BD_IT_BIG);
        if (o->kind == BD_IT_PAL) assert(o->x >= 22 && o->x <= 218 && o->y >= 66 && o->y <= 262);
        if (o->kind == BD_IT_BOX || o->kind == BD_IT_FLAT) assert(o->w > 0 && o->h > 0);
    }
}

static int play(int game, uint32_t seed, int how, int *most) {     // how: 0 bot, 1 nobody, 2 random
    bd_round_t r;
    uint32_t dice = seed * 7919u + 1;
    int ticks = 0, busy = 0;
    bd_round_start(&r, game, seed);
    while (r.live) {
        dice = dice * 1103515245u + 12345u;
        int key = how == 0 ? BD_GAMES[game].bot(&r) : how == 2 && dice >> 16 & 4 ? (int)(dice >> 20) % 3 : -1;
        if (busy > 0) busy--;
        else if (key >= 0) {                                // a finger is not faster than this
            bd_round_key(&r, (bd_key_t)key);
            busy = how == 0 ? 3 : 0;
        }
        bd_round_tick(&r);
        sane(&r);
        if (r.count > *most) *most = r.count;
        ticks++;
    }
    assert(ticks == BD_ROUND_TICKS);
    const int score = r.score;
    bd_round_key(&r, BD_KEY_OK);
    bd_round_tick(&r);
    assert(r.score == score);                               // over is over
    return score;
}

int main(void) {
    coins();
    for (int g = 0; g < BD_GAME_COUNT; g++) {
        int low = 1 << 20, high = 0, idle = 0, mash = 0, most = 0;
        for (uint32_t seed = 1; seed <= 40; seed++) {
            const int n = play(g, seed, 0, &most), i = play(g, seed, 1, &most), m = play(g, seed, 2, &most);
            if (n < low) low = n;
            if (n > high) high = n;
            if (i > idle) idle = i;
            if (m > mash) mash = m;
        }
        printf("  %-15s played well %3d..%-3d  random keys up to %3d  nobody up to %2d  things %2d\n",
               BD_GAMES[g].name, low, high, mash, idle, most);
        assert(low >= 10 && low > idle);
    }
    puts("test_bd_games: PASS");
    return 0;
}
