// Host test: whatever the monster does, it stays in its room and every activity comes around.
#include "bd_pet.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { LO = 24, HI = 96, FLOOR = 100 };

static void check(const bd_pet_t *p) {
    assert(p->x >= LO && p->x <= HI && p->y <= FLOOR && p->y >= FLOOR - 8);
    assert(p->draw_x >= LO - 3 && p->draw_x <= HI + 3);
    assert(p->draw_y <= FLOOR + 1 && p->draw_y >= FLOOR - 40);
    assert(p->form == BD_EGG ? p->pose == BD_POSE_IDLE || p->pose == BD_POSE_BLINK || p->pose == BD_POSE_HAPPY
                             : p->pose < BD_POSE_COUNT);
    for (int i = 0; i < BD_PROPS; i++) {
        const bd_prop_t *o = &p->prop[i];
        assert(o->kind < BD_PROP_COUNT);
        if (o->kind) assert(o->x > -110 && o->x < 230 && o->y >= 5 && o->y < FLOOR);
        if (p->form == BD_EGG) assert(o->kind != BD_PROP_SNACK && o->kind != BD_PROP_BALL && o->kind != BD_PROP_BRUSH);
    }
}

// Left alone for an hour it does everything the room offers, and never plays a sound by itself.
static void test_alone(bd_form_t form, bd_room_t room, bool sleepy, bool hungry) {
    bd_pet_t p;
    int seen[BD_ACT_COUNT] = { 0 }, left = 999, right = 0;
    bd_pet_init(&p, form, LO, HI, FLOOR, 7);
    bd_pet_enter(&p, room);
    p.sleepy = sleepy;
    p.hungry = hungry;
    for (int i = 0, jump = 0; i < 72000; i++) {
        const int x = p.draw_x;
        seen[p.act] += p.t == 0;
        bd_pet_tick(&p);
        check(&p);
        assert(p.cue == BD_CUE_NONE && p.room == room);
        if (form == BD_EGG) assert(!p.talk && p.draw_y == p.y);
        jump = x > p.draw_x ? x - p.draw_x : p.draw_x - x;
        assert(jump <= 6);                                    // it moves, it never teleports
        if (p.x < left) left = p.x;
        if (p.x > right) right = p.x;
    }
    const bool pet = form != BD_EGG, living = room == BD_ROOM_LIVING, bed = room == BD_ROOM_BED;
    if (pet) assert(left < LO + 8 && right > HI - 8);         // uses the whole room
    else assert(left == right && left == (LO + HI) / 2);      // an egg has no legs
    assert(pet ? seen[BD_ACT_WALK] > 50 && seen[BD_ACT_JUMP] > 20 : !seen[BD_ACT_WALK] && !seen[BD_ACT_JUMP]);
    assert(!!seen[BD_ACT_WOBBLE] == !pet && !!seen[BD_ACT_WAVE] == pet);
    assert(!!seen[BD_ACT_READ] == (pet && (living || bed)));
    assert(!!seen[BD_ACT_NAP] == (pet && (bed || (living && sleepy))));
    assert(!!seen[BD_ACT_DANCE] == (pet && (living || room == BD_ROOM_KITCHEN)));
    assert(!!seen[BD_ACT_BUBBLES] == (pet && room == BD_ROOM_BATH));
    assert(!!seen[BD_ACT_SNACK] == (pet && !hungry && room == BD_ROOM_KITCHEN));
    assert(!!seen[BD_ACT_CHASE] == (pet && living && !sleepy));
    assert(!!seen[BD_ACT_FLY] == (form == BD_SUPER));
    for (int a = BD_ACT_FIRST_GAME; a < BD_ACT_COUNT; a++) assert(a == BD_ACT_DANCE || a == BD_ACT_BUBBLES || !seen[a]);
}

// Games: random, never twice in a row, each with a line and a sound, from any spot and moment.
static unsigned test_games(bd_form_t form, bd_room_t room) {
    bd_pet_t p;
    int seen[BD_ACT_COUNT] = { 0 }, kinds = 0;
    unsigned all = 0;
    bd_pet_init(&p, form, LO, HI, FLOOR, 99);
    bd_pet_enter(&p, room);
    p.spicy = form == BD_BIG;
    bd_act_t before = BD_ACT_COUNT;
    for (int n = 0; n < 600; n++) {
        for (int i = 0; i < n * 37 % 211; i++) { bd_pet_tick(&p); check(&p); }
        while (!bd_pet_play(&p)) bd_pet_tick(&p);
        const bd_act_t act = p.act;
        assert(act >= BD_ACT_FIRST_GAME && act != before);
        before = act;
        seen[act]++;
        assert(!bd_pet_play(&p));                             // an eager second press is ignored
        if (n % 3 == 0) {                                     // sometimes watch it to the end
            int talk = 0, cues = 0;
            while (p.act == act) {
                bd_pet_tick(&p);
                check(&p);
                talk += p.talk;
                cues += p.cue != BD_CUE_NONE;
            }
            assert(talk == 1 && cues >= 1 && p.act == BD_ACT_STAND);
        }
    }
    for (int i = 0; i < 20000; i++) {                         // alone again: quiet, dances included
        const bool own = !p.game;
        bd_pet_tick(&p);
        assert(!own || p.cue == BD_CUE_NONE);
    }
    for (int a = 0; a < BD_ACT_COUNT; a++) if (seen[a]) {
        assert(seen[a] > 40);
        kinds++;
        all |= 1u << a;
    }
    assert(kinds >= (form == BD_EGG ? 2 : 3));
    return all;
}

int main(void) {
    for (int form = BD_EGG; form <= BD_SUPER; form++) {
        unsigned all = 0;
        for (int room = 0; room < BD_ROOM_COUNT; room++) {
            for (int k = 0; k < 4; k++) test_alone((bd_form_t)form, (bd_room_t)room, k & 1, k & 2);
            all |= test_games((bd_form_t)form, (bd_room_t)room);
        }
        // Between them the rooms offer every game; an egg is only touched, patted or tucked in.
        if (form != BD_EGG) for (int a = BD_ACT_FIRST_GAME; a < BD_ACT_COUNT; a++) assert(all & 1u << a);
        else assert(all == (1u << BD_ACT_POKE | 1u << BD_ACT_PAT | 1u << BD_ACT_TUCK));
    }
    puts("bd_pet: PASS");
    return 0;
}
