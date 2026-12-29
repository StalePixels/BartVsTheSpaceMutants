/* Bart, his spray and his shot against the things. One call in a pass,
 * before Bart moves. */
#include "rules.h"
#include "touch.h"
#include "levels.h"
#include "bank.h"
#include "far.h"

#define BART_WIDE  0x0C
#define BART_HIGH  0x1F
#define SPRAY_WIDE 0x18
#define SPRAY_HIGH 6
#define HITS       0x78         /* sprays that a thing takes, in its shift */
#define ONE_HIT    0x08

#define POP_UP     (-0x400)
#define POP_SPEEDS 0x26         /* its x speeds are this far after the code of the action */

#define SAFE_AFTER 100
#define STOP_AFTER 50
#define WALK_AFTER 3
#define DONE_PLACE 0x12A0
#define DONE_HOW   0xC801
#define STAND_ON   0x1E         /* Bart's y is this far above what carries him */
#define SOUND_HURT 1
#define SOUND_TAKE 3
#define SOUND_GOAL 4
#define SOUND_JUMP_ON 5


#define FALLS_OFF  0xC4B9       /* level 2: the script of a hat when he jumps on its owner */
#define PRIZE      0xCEB6       /* level 3: the script of what a smiley gives */

BANK_ARRAY(uint8_t, box, BOX_SIZE);
uint8_t touch_ends;

static uint8_t meets(const thing_t *t, uint16_t x, uint8_t wide, uint16_t y, uint8_t high)
{
    uint16_t a = t->x + (int8_t)box[BOX_X];

    if (a >= (uint16_t)(x + wide) || (uint16_t)(a + box[BOX_WIDE]) < x)
        return 0;
    a = t->y + (int8_t)box[BOX_Y];
    return a < (uint16_t)(y + high) && (uint16_t)(a + box[BOX_HIGH]) >= y;
}

uint8_t touch_bart(const thing_t *t)
{
    return meets(t, bart.x, BART_WIDE, bart.y, BART_HIGH);
}

void goal_done(void)
{
    if (!game.goals)
        return;
    --game.goals;
    if ((game.goals & 0x0F) == 0x0F)
        game.goals -= 6;
    if (!game.goals) {
        bart.most = at.open;            /* the way to the end is free */
        text_show(at.done, DONE_PLACE, DONE_HOW);
    }
}

/* What Bart shoots: the rocket or bomb of level 1, the stone of 3, the dart of 4. */
typedef struct {
    uint8_t in, wide, high;
} shot_box_t;
static const shot_box_t shot_box_room[] = { { 0, 0x10, 0x0A }, { 0, 0, 0 }, { 2, 4, 4 }, { 0, 0x0C, 2 }, { 0, 0, 0 } };
BANK_TABLE(shot_box_t, shot_box);

uint8_t touch_shot(const thing_t *t)
{
    const shot_box_t *b = shot_box + level - 1;
    thing_t *shot = &things[SHOT];

    if (level == 3 && !(shot->touch & 0x80))
        return 0;                       /* it is on its way up */
    if (!(shot->flags & LIVE) || !meets(t, shot->x + b->in, b->wide, shot->y + b->in, b->high))
        return 0;
    shot->flags = 0;
    return 1;
}

void bart_stands(const thing_t *t)
{
    bart.hold = 0xFF;
    bart.v = 0;
    bart.in_air = 0;
    bart.gravity = 0;
    bart.y = t->y - STAND_ON;
    if (level == 2)
        bart.y_part = 0;
    on_carrier = 1;
}

/* The hits are in the shift. With none it has no end. */
uint8_t touch_hit(thing_t *t)
{
    uint8_t hits = t->shift >> 3;

    if (!hits)
        return 0;
    if (!--hits)
        return 1;
    t->shift = (t->shift & 7) | hits << 3;
    return 0;
}

static void jump_hits(thing_t *t)
{
    if (!bart.in_air) {
        bart_hurt();
        return;
    }
    if (bart.v < 0)
        return;
    bart.v = -0x100 - bart.v;
    if (touch_hit(t))
        touch_changes(t);
}

/* A jump on it takes one of its hits, which are in its shift. */
static void stomped(thing_t *t)
{
    uint8_t hits = t->shift >> 3;

    if (!bart.in_air || !hits)
        return;
    if (--hits)
        t->shift = hits << 3;
    else
        touch_changes(t);
}

/* The thing becomes what its box says. */
void touch_changes(thing_t *t)
{
    uint8_t kind = box[BOX_BECOMES];

    t->flags &= ~SPECS;
    if (level == 1 && kind & 1) {
        goal_done();
        --kind;
    }
    touch_become(t, kind);
}

void touch_become(thing_t *t, uint8_t kind)
{
    touch_ends = 1;
    t->kind = kind;
    t->script = script_of(kind);
    t->wait = 1;
    t->vx = t->vy = 0;
    t->ax = t->ay = 0;
}

void bart_hurt(void)
{
    if (game.safe)
        return;
    game.safe = SAFE_AFTER;
    game.stop = STOP_AFTER;
    sound = SOUND_HURT;
    if (game.mercy)
        ;
    else if (game.lives)
        --game.lives;
    else
        game.over = 1;
    game.walk = WALK_AFTER;
    game.walk_to = checkpoint_before(bart.x);
}

/* As the original: one long pass, and the things live on meanwhile. */
void bart_walk(void)
{
    uint8_t right = bart.x < game.walk_to;

    do {
        /* a long way goes a screen at a time */
        if (right && bart.x + 2 * SCREEN_STEP < game.walk_to) {
            bart.x += SCREEN_STEP;
            camera += SCREEN_STEP;
            turn = 1;
            FAR(list_turn);
            continue;
        }
        if (!right && bart.x > game.walk_to + 2 * SCREEN_STEP) {
            bart.x -= SCREEN_STEP;
            camera -= SCREEN_STEP;
            turn = -1;
            FAR(list_turn);
            continue;
        }
        if (right)
            ++bart.x;
        else
            --bart.x;
        FAR(bart_look);
        things_pass();
        if (turn)
            FAR(list_turn);
    } while (right ? bart.x < game.walk_to : bart.x >= game.walk_to);
    bart.y = at.ground;
    bart.y_part = 0;
    bart.v = 0;
    bart.in_air = bart.hold = 0;
}

static void hurts(thing_t *t)
{
    if (box[BOX_BECOMES])
        touch_changes(t);
    else
        bart_hurt();
}

static thing_t *linked(const thing_t *t)
{
    return &things[(uint8_t)(t->link - 1) / sizeof(thing_t)];
}

static void jump_on(thing_t *t)
{
    thing_t *hat;

    if (!bart.in_air || bart.v < 0)
        return;
    bart.v = -0x200 - bart.v;
    if (t->flags & SPECS) {
        if (level == 2 && t->link) {
            hat = linked(t);
            if (!hat->ay) {
                hat->wait = 2;
                hat->script = FALLS_OFF;
            }
        }
        sound = SOUND_JUMP_ON;
        touch_changes(t);
    } else {
        bart_hurt();
    }
}

static void wall(const thing_t *t)
{
    if (t->x > bart.x)
        bart.x = t->x - 0x10;
    else if (t->x < bart.x)
        bart.x = t->x + 0x18;
}

void touch_pass(uint16_t actions, uint16_t boxes)
{
    thing_t *t = things;
    uint8_t i, k;
    uint16_t action, at;

    touch_ends = on_carrier = 0;
    bart.gravity = BART_GRAVITY;
    own_pass();
    if (burnt) {
        burnt = 0;
        game.safe = 0;
        bart_hurt();
    }
    for (i = 0; i < THINGS && !touch_ends; ++i, ++t) {
        if (!(t->flags & LIVE) || (level == 5 ? t->kind & 1 : !(t->touch & 0x80)))
            continue;
        at = boxes + 3 * t->kind;
        for (k = 0; k < BOX_SIZE; ++k)
            box[k] = orig_byte(at + k);
        action = orig_word(actions + box[BOX_ACTION]);
        switch (touch_of(action)) {
        case TOUCH_NOTHING:
            break;
        case TOUCH_HURTS_MOVING:
            if (!t->vx)
                break;
            /* falls through */
        case TOUCH_HURTS:
            if (touch_bart(t))
                hurts(t);
            break;
        case TOUCH_SPRAY:
            if (!spray.on || !meets(t, spray.x, SPRAY_WIDE, spray.y, SPRAY_HIGH) || pass_count & 3)
                break;
            if ((t->shift & HITS) == ONE_HIT)
                touch_changes(t);
            else
                t->shift = (t->shift & 7) | ((t->shift & HITS) - ONE_HIT);
            break;
        case TOUCH_JUMP_ON:
            if (touch_bart(t))
                jump_on(t);
            break;
        case TOUCH_JUMP_HITS:
            if (touch_bart(t))
                jump_hits(t);
            break;
        case TOUCH_CHANGES:
            if (touch_bart(t))
                touch_changes(t);
            break;
        case TOUCH_SHOWS_UP:                /* from below */
            if (bart.v >= 0)
                break;
            /* falls through */
        case TOUCH_SHOWS:
            if (!touch_bart(t))
                break;
            t->flags &= ~HIDDEN;
            touch_changes(t);
            break;
        case TOUCH_POPS_OUT:
            if (!touch_bart(t))
                break;
            t->flags &= ~HIDDEN;
            touch_changes(t);
            t->vx = (uint16_t)orig_byte(action + POP_SPEEDS + (t->shift >> 3 & 3)) << 8;
            t->vy = POP_UP;
            touch_ends = 0;
            break;
        case TOUCH_WALL:
            if (touch_bart(t))
                wall(t);
            break;
        case TOUCH_SHOT:
            if (touch_shot(t))
                touch_changes(t);
            break;
        case TOUCH_SHOT_GOES:
            if (touch_shot(t))
                t->flags &= ~LIVE;
            break;
        case TOUCH_GOAL_SHOT:
            if (!touch_shot(t) && !touch_bart(t))
                break;
            t->flags &= ~LIVE;
            sound = SOUND_GOAL;
            goal_done();
            if (level == 3) {
                points(0x00, 0x01);
                if (t->link) {
                    thing_t *prize = linked(t);

                    prize->wait = 1;
                    prize->link = 0;
                    prize->script = PRIZE;
                }
            }
            break;
        case TOUCH_GOAL_TAKE:
            if (!touch_bart(t))
                break;
            t->flags = 0;
            points(0x00, 0x01);
            goal_done();
            break;
        case TOUCH_POINTS:
            if (!touch_bart(t))
                break;
            t->flags = 0;
            points(0x00, 0x01);
            letter_give();
            break;
        case TOUCH_STOMPS:
            if (bart.v >= 0 && touch_bart(t))
                stomped(t);
            break;
        case TOUCH_PUSHES:                  /* it carries him along at half speed */
            if (!touch_bart(t))
                break;
            on_carrier = 1;
            if (!(pass_count & 1))
                bart.x += t->vx < 0 || t->flags & LEFT ? -1 : 1;
            break;
        case TOUCH_TAKE:
            if (!touch_bart(t))
                break;
            t->flags = 0;
            sound = SOUND_TAKE;
            touch_own(t, action, box);
            break;
        default:
            touch_own(t, action, box);
        }
    }
}
