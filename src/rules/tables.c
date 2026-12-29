/* The tables of the level that starts, from this bank to main memory. */
#include <string.h>
#include "rules.h"
#include "touch.h"
#define ACTIONS_TABLE
#include "actions.h"
#define LEVELS_TABLE
#include "levels.h"
#include "tables.h"

#define COPY(n) \
    memcpy(actions_now, actions_##n, sizeof(actions_##n)); \
    memcpy(touches_now, touch_##n, sizeof(touch_##n)); \
    memcpy(owns_now, own_##n, sizeof(own_##n))

/* No level has more than there is room for. */
#define FITS(n) \
    typedef char fits_##n[sizeof(actions_##n) <= ACTIONS_MOST * sizeof(action_t) && \
        sizeof(touch_##n) <= TOUCHES_MOST * sizeof(touch_at_t) && \
        sizeof(own_##n) <= OWNS_MOST * sizeof(own_at_t) ? 1 : -1]
FITS(1);
FITS(2);
FITS(3);
FITS(4);
FITS(5);

void *rules_tables(void)
{
    at = levels[level - 1];
    switch (level) {
    case 1: COPY(1); break;
    case 2: COPY(2); break;
    case 3: COPY(3); break;
    case 4: COPY(4); break;
    default: COPY(5);
    }
    return 0;
}
