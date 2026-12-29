/* The music and the effects of the original, from its bank 1, in the format of
 * docs/map.md. The music is on AY 1. The effects have AY 2 for themselves, so
 * neither stops the other.
 *
 * It is in main memory, because the interrupt runs it. sound_tick has bank 1 in
 * slots 6 and 7 for its time and puts them back. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "game/sound.h"

#define TUNE_PTR(a) ((const uint8_t *)(a))
#define TUNES     TUNE_PTR(0xD0D8)
#define TUNE_ROW  7
#define PATTERNS_AT TUNE_PTR(0xD0E6)
#define PERIODS   TUNE_PTR(0xC4AD)
#define ARPEGGIOS TUNE_PTR(0xC56D)
#define ENVELOPES TUNE_PTR(0xC6C4)
#define EFFECTS   TUNE_PTR(0xCA8C)

#define WORD(p) (*(const uint16_t *)(p))

#define VIB_ON   0x01
#define VIB_HALF 0x02           /* moves on every second tick */
#define VIB_UP   0x04

#define CLICK_ON  0x01          /* at the start of each row */
#define CLICK_NOW 0x02

#define AY_1 0xFF               /* both sides */
#define AY_2 0xFE

__sfr __banked __at 0xFFFD ay_select;
__sfr __banked __at 0xBFFD ay_value;

volatile uint8_t music_on;

typedef struct {
    uint8_t mask;               /* the channel's two bits of R7 */

    /* the list and the pattern */
    const uint8_t *list;        /* its first entry */
    const uint8_t *next;        /* the next entry */
    const uint8_t *again;       /* where `repeat` goes back to */
    uint8_t repeat;
    uint8_t transpose;
    const uint8_t *row;         /* the next row */
    uint8_t length, left;       /* steps: of a row, of this row */
    uint8_t each;               /* each row has its own length */

    /* the note */
    uint8_t note;
    uint8_t glide;              /* added at each further step */
    uint8_t has_noise;          /* the note is the noise period too */
    uint8_t odd;                /* changes on each tick of the row */
    uint8_t alternates;
    uint8_t click;

    const uint8_t *arp, *arp_at;

    const uint8_t *env, *env_at;
    uint8_t env_on, env_speed, env_left;
    uint8_t volume;

    uint8_t vib, vib_step, vib_depth, vib_at;

    uint8_t slides, slide_wait;
    int8_t slide;
    int16_t slide_sum;
} channel_t;

static channel_t channels[3];
static uint8_t transpose_all;
static uint8_t speed, speed_left;   /* ticks: of a step, of this step */
static uint8_t mixer;               /* R7 as the commands set it */
static uint8_t noise;               /* the noise period of the last note */
static uint8_t ay[11];              /* R0 to R10 of this tick */

/* An arpeggio of no change. As an envelope it is silence. */
static const uint8_t none[2] = { 0x80, 0x80 };

/* Writes ay to R0 to R10 of AY 1. */
static void ay_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0xFFFD
    ld a,0xFF                   ; AY 1, both sides
    out (c),a
    ld hl,_ay
    ld de,0x000B                ; d = register, e = count
ay_send_next:
    ld b,0xFF
    out (c),d
    ld a,(hl)
    ld b,0xBF
    out (c),a
    inc hl
    inc d
    dec e
    jr nz,ay_send_next
    ret
__endasm;
}
/* The same in C:
static void ay_send(void)
{
    uint8_t n;

    ay_select = AY_1;
    for (n = 0; n != 11; ++n) {
        ay_select = n;
        ay_value = ay[n];
    }
}
 */

static void ay_mute(void)
{
    ay[7] = 0x3F;
    ay[8] = ay[9] = ay[10] = 0;
    ay_send();
}

/* Silence, for the tune's state too: a tune can start with a hold. */
static void tune_mute(void)
{
    channels[0].volume = channels[1].volume = channels[2].volume = 0;
    ay_mute();
}

/* Once, before the first start. */
static void tune_reset(void)
{
    uint8_t n;
    channel_t *c = channels;

    for (n = 0; n != 3; ++n) {
        c->mask = 0x09 << n;
        c->arp = c->arp_at = c->env = c->env_at = none;
        ++c;
    }
    mixer = 0;
}

/* The next pattern of the channel's list. In the list a byte below 0x80 is the
 * number of a pattern. */
static const uint8_t *pattern_next(channel_t *c)
{
    const uint8_t *p = c->next;
    uint8_t b;

    if (!c->repeat)
        c->transpose = 0;
    else if (--c->repeat)
        p = c->again;
    for (;;) {
        b = *p++;
        if (b < 0x80) {
            c->next = p;
            p = PATTERNS_AT + (uint16_t)(b << 1);
            return TUNE_PTR(WORD(p));
        }
        switch (b) {
        case 0xFF:
            c->transpose = *p++;
            break;
        case 0xFE:                      /* what follows, so many times */
            c->repeat = *p++;
            c->again = p;
            break;
        case 0xFD:                      /* from the start */
            p = c->list;
            break;
        default:                        /* 0xFC: go on there */
            p = TUNE_PTR(WORD(p));
        }
    }
}

/* One step of a channel. Returns 0 when the tune ends. */
static uint8_t step(channel_t *c)
{
    const uint8_t *p;
    const uint8_t *q;
    uint8_t b;

    if (--c->left) {
        c->note += c->glide;
        return 1;
    }
    c->alternates = c->slides = c->env_on = c->odd = c->glide = 0;
    p = c->row;
    for (;;) {
        b = *p++;
        if (b < 0x80) {
            c->note = b + c->transpose;
            if (c->has_noise)
                noise = c->note;
            c->arp_at = c->arp;
            c->env_at = c->env;
            c->volume = *c->env;
            c->env_left = c->env_speed;
            c->env_on = 1;
            break;
        }
        if (b >= 0xE0) {
            q = ENVELOPES + (uint8_t)((b - 0xE0) << 1);
            q = TUNE_PTR(WORD(q));
            c->env = q;
            c->env_speed = q[-1];
            continue;
        }
        if (b >= 0xB0) {
            q = ARPEGGIOS + (uint8_t)(b - 0xB0);
            q += *q;
            c->arp = c->arp_at = q;
            continue;
        }
        if (b == 0x80) {
            c->volume = 0;
            break;
        }
        if (b == 0x8F)
            break;
        switch (b) {
        case 0x81:
            c->vib = 0;
            break;
        case 0x82:
            c->vib = VIB_ON;
            break;
        case 0x83:
            c->vib = VIB_ON | VIB_HALF;
            break;
        case 0x84:
            c->slide = (int8_t)*p++;
            c->slide_wait = *p++;
            c->slide_sum = 0;
            c->slides = 1;
            break;
        case 0x85:
            c->glide = 0xFF;
            break;
        case 0x86:
            c->glide = 1;
            break;
        case 0x87:
            p = pattern_next(c);
            break;
        case 0x88:
            c->vib_step = *p++;
            c->vib_depth = c->vib_at = *p++;
            break;
        case 0x89:
            transpose_all = *p++;
            break;
        case 0x8A:
            mixer = (mixer & ~c->mask) | (c->mask & 0x38);
            c->has_noise = 0;
            break;
        case 0x8B:
            mixer = (mixer & ~c->mask) | (c->mask & 0x07);
            c->has_noise = 1;
            break;
        case 0x8C:
            mixer &= ~c->mask;
            c->has_noise = 1;
            break;
        case 0x8D:
            c->alternates = 1;
            break;
        case 0x8E:
            return 0;
        case 0x90:
            c->click = CLICK_ON;
            break;
        case 0x91:
            c->click = 0;
            break;
        case 0x92:
            c->each = 1;
            break;
        case 0x93:
            c->length = *p++;
            c->each = 0;
        }
    }
    c->left = c->each ? *p++ : c->length;
    c->row = p;
    if (c->click)
        c->click = CLICK_ON | CLICK_NOW;
    return 1;
}

/* The place of the vibrato moves between 0 and twice the depth. */
static void vibrato_move(channel_t *c)
{
    uint8_t top = c->vib_depth << 1;

    if (c->vib & VIB_UP) {
        c->vib_at += c->vib_step;
        if (c->vib_at >= top) {
            c->vib_at = top;
            c->vib &= ~VIB_UP;
        }
    } else if (c->vib_at < c->vib_step) {
        c->vib_at = 0;
        c->vib |= VIB_UP;
    } else {
        c->vib_at -= c->vib_step;
    }
}

/* One tick of a channel: its volume, its bits of R7 and, when it sets it, R6.
 * Returns the period. */
static uint16_t voice(channel_t *c)
{
    uint8_t b, k, bits;
    uint16_t period;
    int16_t offset;

    if (c->env_on && c->env_left-- == 0) {
        c->env_left = c->env_speed;
        b = c->env_at[1];
        if (b < 0x80) {
            ++c->env_at;
            c->volume = b;
        }
    }

    b = *c->arp_at++;
    if (b & 0x80) {
        c->arp_at = c->arp;
        b &= 0x7F;
    }
    k = (uint8_t)(transpose_all + c->note + b) << 1;
    period = WORD(PERIODS + k);

    if (c->vib) {
        if (!(c->vib & VIB_HALF) || !c->odd)
            vibrato_move(c);
        offset = (int16_t)c->vib_at - c->vib_depth;
        for (; k < 0x60; k += 0x18)
            offset <<= 1;
        period += offset;
    }
    c->odd ^= 1;

    if (c->slides && --c->slide_wait == 0) {
        c->slide_wait = 1;
        c->slide_sum += c->slide;
        period += c->slide_sum;
    }

    bits = mixer;
    if (c->alternates && c->odd) {
        ay[6] = noise ^ 8;
        bits = 0x07;
    }
    bits &= c->mask;
    if (c->click & CLICK_NOW) {
        c->click = CLICK_ON;
        bits &= 0x07;
        ay[6] = 0x41;
    }
    ay[7] |= bits;
    return period;
}

/* --- the effects ------------------------------------------------------------------
 *
 * 17 bytes for each, as here. The two tones are channels A and C, and each slides. */
typedef struct {
    uint8_t length;             /* ticks */
    uint8_t part;               /* ticks of a part. Then the tones start again */
    uint16_t tone_a, tone_c;
    uint8_t fade;               /* R12 */
    uint8_t mixer;
    uint16_t slide_a, slide_c;
    uint8_t way_a, way_c;       /* 0 none, bit 7 up, else down */
    uint8_t parts;
    uint8_t rough;              /* each part starts at a random tone */
    uint8_t shape;              /* R13 */
} effect_t;

static effect_t effect;
static uint8_t effect_on, part_left;
static uint16_t tone_a, tone_c;
static uint8_t rough;           /* the random numbers of the effects */

static void ay_2(uint8_t reg, uint8_t v)
{
    ay_select = reg;
    ay_value = v;
}

static void effect_tones(void)
{
    ay_2(0, (uint8_t)tone_a);
    ay_2(1, tone_a >> 8);
    ay_2(4, (uint8_t)tone_c);
    ay_2(5, tone_c >> 8);
    ay_2(6, (uint8_t)tone_a);
}

static void effect_begin(uint8_t n)
{
    const uint8_t *from = EFFECTS + (uint8_t)(n << 1);
    uint8_t *to = (uint8_t *)&effect;

    from = TUNE_PTR(WORD(from));
    for (n = sizeof(effect_t); n; --n)
        *to++ = *from++;
    tone_a = effect.tone_a;
    tone_c = effect.tone_c;
    part_left = effect.part;
    effect_on = 1;
    ay_select = AY_2;
    effect_tones();
    ay_2(7, 0x3F & effect.mixer);
    ay_2(8, 0x10);                      /* the volume is the envelope */
    ay_2(10, 0x10);
    ay_2(11, 0);
    ay_2(12, effect.fade);
    ay_2(13, effect.shape);
}

static void effect_tick(void)
{
    ay_select = AY_2;
    if (!effect.length--) {
        effect_on = 0;
        ay_2(8, 0);
        ay_2(10, 0);
        ay_2(7, 0x3F);
        return;
    }
    if (!part_left) {
        if (!effect.parts)
            return;
        --effect.parts;
        part_left = effect.part;
        rough = (uint8_t)(rough * 5) + 0x3B;
        tone_a = effect.tone_a;
        if (effect.rough)
            tone_a = ((tone_a & 0xFF00) + ((uint16_t)rough << 8) & 0x0F00) | (uint8_t)((uint8_t)tone_a + rough);
        tone_c = effect.tone_c;
    }
    --part_left;
    if (effect.way_a & 0x80)
        tone_a += effect.slide_a;
    else if (effect.way_a)
        tone_a -= effect.slide_a;
    if (effect.way_c & 0x80)
        tone_c += effect.slide_c;
    else if (effect.way_c)
        tone_c -= effect.slide_c;
    effect_tones();
}

/* --- the calls -------------------------------------------------------------------- */

static uint8_t slot_6, slot_7;

static void data_open(void)
{
    slot_6 = ZXN_READ_MMU6();
    slot_7 = ZXN_READ_MMU7();
    ZXN_WRITE_MMU6(PAGE_1);
    ZXN_WRITE_MMU7(PAGE_1 + 1);
}

static void data_close(void)
{
    ZXN_WRITE_MMU6(slot_6);
    ZXN_WRITE_MMU7(slot_7);
}

/* With interrupts off, or before they are on. */
void music_start(uint8_t tune)
{
    channel_t *c = channels;
    const uint8_t *p;
    uint8_t n;

    music_on = 0;
    tune_reset();
    data_open();
    p = TUNES + tune * TUNE_ROW;
    speed = *p++;
    speed_left = 1;
    transpose_all = 0;
    for (n = 3; n; --n) {
        c->list = c->next = TUNE_PTR(WORD(p));
        p += 2;
        c->repeat = c->transpose = c->each = 0;
        c->row = pattern_next(c);
        c->left = 1;
        c->alternates = c->slides = c->env_on = c->odd = c->glide = 0;
        c->vib = c->click = c->note = c->volume = 0;
        ++c;
    }
    channels[2].left = 2;               /* the third channel starts a step late */
    data_close();
    music_on = 1;
}

void music_stop(void)
{
    music_on = 0;
    tune_mute();
}

static void music_tick(void)
{
    uint8_t n, *r = ay;
    channel_t *c;
    uint16_t period;

    ay[6] = noise;                  /* a new noise note is heard from the next tick on */
    ay[7] = 0;
    if (--speed_left == 0) {
        c = channels;
        for (n = 3; n; --n) {
            if (!step(c)) {
                music_stop();
                return;
            }
            ++c;
        }
        speed_left = speed;
    }
    c = channels;
    for (n = 0; n != 3; ++n) {
        period = voice(c);
        *r++ = (uint8_t)period;
        *r++ = (uint8_t)(period >> 8);
        ay[8 + n] = c->volume;
        ++c;
    }
    ay_send();
}

void sound_tick(void)
{
    uint8_t n = sound;

    if (!music_on && !effect_on && !n)
        return;
    data_open();
    if (n) {                            /* the rules count from 1 */
        sound = 0;
        effect_begin(n - 1);
    } else if (effect_on) {
        effect_tick();
    }
    if (music_on)
        music_tick();
    data_close();
}
