/* The state of the game. It is in main memory, for the rules and the view. */
#include "rules.h"
#include "touch.h"
#include "levels.h"
#include "tables.h"

bart_t bart;
thing_t things[PLACES];
spray_t spray;
game_t game;
uint16_t camera;
uint8_t screen;
int8_t turn;
uint8_t keys;
uint8_t sound;
uint8_t pass_count;
uint8_t new_touch;
uint16_t list_from, list_to;
uint16_t come_from, come_to;
uint16_t floor_from, floor_to;
uint8_t object;
uint8_t have[OBJECTS];
paint_t paints[PAINTS];
uint8_t paint_count;
level_at_t at;
uint8_t quake;
uint8_t object_place;
uint8_t cell_colours[640];
uint8_t coloured = 0xFF;
hint_t hint;
uint8_t action_places;
uint16_t x_from, x_to;
uint8_t on_carrier;
action_t actions_now[ACTIONS_MOST];
touch_at_t touches_now[TOUCHES_MOST];
own_at_t owns_now[OWNS_MOST];
uint8_t burnt;
