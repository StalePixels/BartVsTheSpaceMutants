/* Some of the rules are in the bank of the loader: list.c and bart.c. */
#ifndef FAR_H
#define FAR_H

#ifdef HOST
#define FAR(f) f()
#else
#include "mem/mem.h"
#include "game/game.h"
#define FAR(f) sp_far16(f, SP_BANK16(BANK_LOAD))
#endif

#endif
