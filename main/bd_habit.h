// main/bd_habit.h - the habits a grown-up can choose from, and the words that go with each.
// Pure data. The number of a habit is stored in the record: never change the order.
#pragma once

#include "bd_core.h"

#define BD_HABIT_LINES     3
#define BD_HABIT_QUESTIONS 6

typedef struct {
    const char *name;                             // in the menu and on the habit screen
    const char *goal;                             // what earns a tick
    const char *done;                             // the OK key in the calendar
    const char *hungry[BD_HABIT_LINES];           // the monster asks for it
    const char *full[BD_HABIT_LINES];             // and is happy about it
    const char *yum[BD_HABIT_LINES];              // heading after a tick
    const char *question[BD_HABIT_QUESTIONS];     // to talk about with someone at home
} bd_habit_t;

extern const bd_habit_t BD_HABIT[BD_HABITS];
