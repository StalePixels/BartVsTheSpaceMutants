/* Runs the scripts of the things and moves them. One call in a pass. */
#include "rules.h"
#include "touch.h"
#include "actions.h"
#include "levels.h"

#define FRAME_SHIFT 0x07        /* the part of shift that says how frames follow x */

#define SOUND_BOUNCE 10
#define BOUNCES     0x2D        /* its speeds are this far after the code of the action */

/* Offsets in an entry of the list. */
#define ENTRY_Y     4
#define ENTRY_KIND  6
#define ENTRY_FLAGS 8
#define ENTRY_OUT   0x20



static void show_table(thing_t *t, uint16_t table, uint8_t frames, uint8_t reload)
{
    t->table = table;
    t->frames = frames;
    t->count = reload;
    t->frame = 0;
}

/* The arguments: x and y from this thing, and the kind. */
static void new_thing(const thing_t *t, uint16_t a, uint8_t linked, thing_t *from)
{
    thing_t *n = things;
    uint8_t i;

    for (i = 0; i < action_places; ++i, ++n)
        if (!(n->flags & LIVE))
            break;
    if (i == action_places)
        return;
    from->link = linked ? i * sizeof(thing_t) + 1 : 0;
    n->kind = orig_byte(a + 2);
    n->script = script_of(n->kind);
    n->wait = 1;
    n->ax = n->ay = 0;
    n->vx = n->vy = 0;
    n->x = t->x + (int8_t)orig_byte(a);
    n->y = (t->y & 0xFF00) | (uint8_t)(t->y + orig_byte(a + 1));
    n->flags = at.new_flags;
    n->shift = t->y >> 8;
    n->entry = (n->shift << 8) | n->shift;
    if (at.new_touch == TOUCH_AS_LAST)
        n->touch = new_touch;
    else if (at.new_touch != TOUCH_STAYS)
        n->touch = at.new_touch;
}

static void move(thing_t *t)
{
    uint32_t x = (uint32_t)t->x << 8 | t->x_part;
    uint16_t y = t->y << 8 | t->y_part;

    t->vx += t->ax;
    x += t->vx;
    if (level == 5 && t->vx < 0)
        --x;                    /* as the original's subtraction */
    t->x_part = x;
    t->x = x >> 8;
    t->vy += t->ay;
    y += t->vy;
    t->y_part = y;
    t->y = (t->y & 0xFF00) | y >> 8;
    if (t->count && !--t->count) {
        t->count = t->reload;
        if (++t->frame == t->frames)
            t->frame = 0;
    }
}

/* Does actions until one waits. 0: the thing is gone. */
static uint8_t run(thing_t *t)
{
    uint16_t s = t->script, a;
    uint8_t act, b;

    for (;;) {
        a = orig_word(s);
        s += 2;
        if (!a) {
            t->wait = orig_byte(s);
            t->script = s + 1;
            return 1;
        }
        act = action_of(a);
        switch (act) {
        case ACT_GOTO:
            s = orig_word(s);
            break;
        case ACT_OWN:
            a = orig_word(s);
            s += 2;
            b = own_code(t, a, &s);
            if (b)
                return b - 1;
            break;
        case ACT_SPEED_Y:
            t->vy = orig_word(s);
            t->y_part = orig_byte(s);
            s += 2;
            break;
        case ACT_SPEED_X:
            t->vx = orig_word(s);
            t->x_part = 0;
            s += 2;
            break;
        case ACT_ADD_Y:
            t->ay = orig_byte(s++);
            break;
        case ACT_AT_Y:
            t->y = (t->y & 0xFF00) | orig_byte(s);
            ++s;
            break;
        case ACT_ADD_X:
            t->ax = orig_byte(s);
            s += 2;
            break;
        case ACT_ONE_S:
            t->shift &= ~FRAME_SHIFT;
            /* falls through */
        case ACT_ONE:
            show_table(t, orig_word(s), 1, 1);
            s += 2;
            break;
        case ACT_STILL:
            t->shift &= ~FRAME_SHIFT;
            show_table(t, orig_word(s), 0, 0);
            s += 2;
            break;
        case ACT_FRAMES_X:
            show_table(t, orig_word(s), 0, 0);
            t->reload = 0;
            t->shift = (t->shift & ~FRAME_SHIFT) | orig_byte(s + 2);
            s += 3;
            break;
        case ACT_FRAMES:
            b = orig_byte(s + 2);
            show_table(t, orig_word(s), orig_byte(s + 3), b);
            t->reload = b;
            s += 4;
            break;
        case ACT_PAINT_HIT:
            if (t->touch & 3)
                paint_at(t, orig_word(s), orig_word(s + 2), orig_word(s + 4));
            s += 6;
            break;
        case ACT_PAINT:
        case ACT_PAINT_NEG:             /* from where the mark of the lift started */
            paint_at(t, orig_word(s), orig_word(s + 2), orig_word(s + 4) - (act == ACT_PAINT_NEG ? game.lift : 0));
            s += 6;
            break;
        case ACT_TOUCH:
            t->touch |= 0x80;
            break;
        case ACT_NO_TOUCH:
            t->touch &= 0x7F;
            break;
        case ACT_HIT:
            if (t->touch & 3)
                t->touch = (t->touch & 0x80) | ((t->touch & 3) - 1);
            break;
        case ACT_TWO_HITS:
            t->touch = (t->touch & 0x80) | 2;
            break;
        case ACT_WAIT_Y:
            a = (uint8_t)t->y << 8 | t->y >> 8;
            if (a < orig_word(s)) {
                t->wait = 1;
                t->script = s - 2;
                return 1;
            }
            s += 2;
            break;
        case ACT_GO:
            t->flags = 0;
            return 0;
        case ACT_FORGET:
            orig_put(t->entry + ENTRY_FLAGS, 0);
            t->entry = 0;
            break;
        case ACT_CHANGE:
            orig_put(t->entry + ENTRY_KIND, orig_byte(s));
            orig_put(t->entry + ENTRY_FLAGS, orig_byte(s + 1));
            t->flags = 0;
            return 0;
        case ACT_BECOME:
            t->kind = orig_byte(s++);
            orig_put(t->entry + ENTRY_Y, t->y - at.list_y);
            break;
        case ACT_SHOW:
            t->flags &= ~HIDDEN;
            break;
        case ACT_HIDE:
            t->flags |= HIDDEN;
            break;
        case ACT_LOOK_LEFT:
            t->flags |= LEFT;
            break;
        case ACT_LOOK_RIGHT:
            t->flags &= ~LEFT;
            break;
        case ACT_LEFT_OF:
            s = t->x < bart.x ? s + 2 : orig_word(s);
            break;
        case ACT_STOP:
            t->vx = t->vy = 0;
            t->ax = t->ay = 0;
            t->x_part = t->y_part = 0;
            break;
        case ACT_NEW_NONE:
            new_touch = 0;
            new_thing(t, s, 0, t);
            s += 3;
            break;
        case ACT_NEW_TOUCH:
            new_touch = 0x80;
            new_thing(t, s, 0, t);
            s += 3;
            break;
        case ACT_NEW:
            new_thing(t, s, 0, t);
            s += 3;
            break;
        case ACT_NEW_LINK:
            new_thing(t, s, 1, t);
            s += 3;
            break;
        case ACT_BOUNCE:
            t->shift += 8;
            t->vy = (uint16_t)orig_byte(a + BOUNCES + (t->shift >> 3 & 7)) << 8;
            t->wait = 2;
            t->script = s;
            sound = SOUND_BOUNCE;
            return 1;
        case ACT_TEXT_NOW:
        case ACT_TEXT:
            if (act == ACT_TEXT_NOW || !text_shows())
                text_show(orig_word(s), orig_word(s + 2), orig_word(s + 4));
            s += 6;
            break;
        default:
            t->flags = 0;               /* a fault in the tables */
            return 0;
        }
    }
}

static uint16_t from;           /* the first entry that is near, in this pass */

/* Whether a thing goes, because it or its place in the list is too far away. */
static uint8_t is_out(const thing_t *t)
{
    if (t->flags & STAYS || (level == 3 && t->touch & STAYS)) {
        if (level == 1)
            return 0;
        from = 0;       /* the original loses the value here */
        return t->x < x_from || t->x >= x_to;
    }
    return t->entry && (t->entry < from || t->entry >= list_to);
}

static void thing_pass(thing_t *t)
{
    if (!(t->flags & LIVE))
        return;
    if (is_out(t)) {
        if (t->entry) {
            orig_put(t->entry + ENTRY_KIND, t->kind);
            orig_put(t->entry + ENTRY_FLAGS, orig_byte(t->entry + ENTRY_FLAGS) & ~ENTRY_OUT);
        }
        t->flags = 0;
        from = 0;       /* a fault of the original: one from the left in a pass */
        return;
    }
    if (!--t->wait && !run(t))
        return;
    move(t);
}

void things_pass(void)
{
    thing_t *t = things;
    uint8_t i;

    from = list_from;
    if (level == 3) {
        thing_pass(&things[THINGS]);        /* the shot */
        from = list_from;
    }
    for (i = THINGS; i; --i, ++t)
        thing_pass(t);
}
