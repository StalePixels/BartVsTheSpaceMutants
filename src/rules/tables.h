/* The tables of the level that plays, in main memory. */
#ifndef TABLES_H
#define TABLES_H

#include "actions.h"
#include "levels.h"

#define ACTIONS_MOST 34
#define TOUCHES_MOST 18
#define OWNS_MOST    26

extern action_t actions_now[ACTIONS_MOST];
extern touch_at_t touches_now[TOUCHES_MOST];
extern own_at_t owns_now[OWNS_MOST];

#endif
