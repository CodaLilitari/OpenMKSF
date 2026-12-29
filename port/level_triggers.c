/* Triggers: the places of a level where something happens when the player comes there, or where he can do something: doors,
 * computers, teleporters, altars.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "level_triggers.h"

#include "codes_and_clues.h"
#include "controllers.h"
#include "floor_plans.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "level_geometry.h"
#include "objects.h"
#include "outworld.h"
#include "pause_menus.h"
#include "process.h"
#include "screen_drawing.h"
#include "screen_messages.h"
#include "text_fonts.h"
#include "vector_math.h"
#include "walls_and_floors.h"

enum {
    SOUND_COMPUTER_WRITES = 155, SOUND_ALL_GEMS_LAID = 192, SOUND_BOTH_EYES_LAID = 194, SOUND_TELEPORTER = 235,
    /* of doors: most of them, two with a code, the gate on the roof, in the sewers, a gate there, stone */
    SOUND_DOOR = 69, SOUND_CODE_DOOR = 208, SOUND_OFFICE_GATE = 212, SOUND_SEWER_DOOR = 222, SOUND_SEWER_GATE = 223,
    SOUND_STONE_DOOR = 226
};

static const struct point *place_of_player(void) { return &object_of(the_player())->place; }

/* ---- the list ----------------------------------------------------------------------------------------------------------- */

/* A bit for each, by its number in the level's list */
static uint32_t bit_of(int32_t number) { return 1u << (number & 31); }

void triggers_begin(void) {
    struct trigger *triggers = AT(struct trigger, AT(struct level, AT(struct level_file, g_level)->level)->triggers);
    if (!triggers) return;
    triggers_clear();
    for (int32_t i = 0; triggers[i].for_test[0] != NO_TRIGGER; i++)
        if (g_triggers_left & bit_of(i)) trigger_add(&triggers[i]);
    process_start(LEVEL_PROCESS, FUNCTION(triggers_process), 124);
}

/* The end of a list has a number as well. */
void triggers_begin_in_area(struct trigger *triggers) {
    triggers_clear();
    for (int32_t i = 0, area = 0; area <= g_area; i++) {
        if (triggers[i].for_test[0] == NO_TRIGGER) area++;
        else if (area == g_area && g_triggers_left & bit_of(i)) trigger_add(&triggers[i]);
    }
}

static uint32_t call_with_six(ref function, ref trigger, const uint32_t given[6]) {
    return CALL(function, trigger, given[0], given[1], given[2], given[3], given[4], given[5]);
}

void triggers_process(void) {
    for (;;) {
        for (ref at = g_triggers, next; at; at = next) {
            const struct trigger *trigger = AT(struct trigger, at);
            next = trigger->next;
            if (call_with_six(trigger->test, at, trigger->for_test)) call_with_six(trigger->action, at, trigger->for_action);
        }
        process_sleep(1);
    }
}

void triggers_clear(void) { g_triggers = 0; }

void trigger_add(struct trigger *trigger) {
    trigger->next = g_triggers;
    g_triggers = ADDRESS(trigger);
}

void trigger_remove(struct trigger *trigger) {
    for (REF(struct trigger) *at = &g_triggers; *at; at = &AT(struct trigger, *at)->next)
        if (*at == ADDRESS(trigger)) {
            *at = trigger->next;
            return;
        }
}

void trigger_use_up(const struct trigger *triggers, ref process) {
    enum { PROCESS = 5 };                               /* its place in for_action, with trigger_act */
    int32_t number = 0;
    while (triggers[number].for_action[PROCESS] != process) number++;
    g_triggers_left &= ~bit_of(number);
}

void trigger_use_up_number(const struct trigger *triggers, int32_t number) {
    (void)triggers;
    g_triggers_left &= ~bit_of(number);
}

void level_marks_set(uint32_t marks) { g_level_marks |= marks; }
void level_marks_set_process(uint32_t marks) { g_level_marks |= marks; }

/* ---- the usual test and action ------------------------------------------------------------------------------------------ */

static int is_in_zone(const struct point *place, const struct zone *zone) {
    enum { BELOW = 256 };                               /* He may be that much under its floor. */
    return place->x >= zone->x - zone->width / 2 && place->x <= zone->x + zone->width / 2 &&
           place->y >= zone->y - zone->height && place->y <= zone->y + BELOW &&
           place->z >= zone->z - zone->depth / 2 && place->z <= zone->z + zone->depth / 2;
}

static void prompt_show(ref text, int16_t can_be_done) {
    g_prompt = text;
    g_prompt_can_be_done = can_be_done;
    g_prompt_frames = 2;
}

int32_t trigger_test_zone(struct trigger *trigger, const struct door *door, ref prompt, ref prompt_if_shut, int32_t how) {
    (void)trigger;
    if (!is_in_zone(place_of_player(), &AT(struct zone, g_level_zones)[door->zone])) return 0;
    if (how == TRIGGER_AT_ONCE) return 1;
    int is_open = (g_level_marks & door->marks) == door->marks;
    prompt_show(is_open ? prompt : prompt_if_shut, is_open);
    return is_open;
}

static void begin(ref process, uint32_t a, uint32_t b) { process_start_with(LEVEL_PROCESS, process, 500, a, b, 0, 0); }

int32_t trigger_act(struct trigger *trigger, ref door, ref then, ref other_door, int32_t stays, uint32_t with, ref process) {
    if (!(g_pressed & BUTTON_CROSS) && with != TRIGGER_AT_ONCE) return 1;
    g_pressed &= ~BUTTON_CROSS;
    g_buttons &= ~BUTTON_CROSS;
    if (process) begin(process, door, stays == TRIGGER_STAYS_FOR_NOW ? ADDRESS(trigger) : then);
    else begin(FUNCTION(door_open_process), door, 0);
    if (other_door) begin(FUNCTION(door_open_process), other_door, 0);
    if (then && !process) begin(then, with, 0);
    if (stays != TRIGGER_STAYS && stays != TRIGGER_STAYS_FOR_NOW) trigger_remove(trigger);
    return 1;
}

/* The press that opens something: as it begins, in each frame before the others have their turn, and after they had it */
static void press_begins(void) {
    g_press_goes_on = 1;
    the_player()->flags |= FLAGS_OF_PRESS_USED;
    g_press_goes_on_frames = 2;
}

static void press_is_used(void) {
    if (g_press_goes_on) the_player()->flags |= FLAGS_OF_PRESS_USED;
}

static void press_watch(void) {
    if (!g_press_goes_on) return;
    g_press_goes_on = g_buttons & BUTTON_CROSS;
    if (!g_press_goes_on_frames) return;
    g_press_goes_on_frames--;
    g_press_goes_on = 1;
}

/* ---- doors -------------------------------------------------------------------------------------------------------------- */

static struct fixture *fixture_of(const struct door *door) { return &AT(struct fixture, g_fixtures)[door->fixture]; }
static struct solid *solid_of(const struct fixture *fixture) { return &AT(struct solid, g_walls)[fixture->solid]; }

static struct short_vector angles_of(const struct door *door) {
    const int16_t *angles = fixture_of(door)->angles;
    return (struct short_vector){angles[0], angles[1], angles[2], 0};
}

static void door_turn_to(const struct door *door, const struct short_vector *angles) {
    RotMatrix(angles, &fixture_of(door)->placed);
    gte_load_matrix(&fixture_of(door)->placed);
}

/* How far its edge is from the player, squared, if it is turned by an angle */
static int32_t edge_distance(const struct door *door, int32_t turn) {
    struct short_vector angles = angles_of(door);
    struct vector edge;
    int32_t flags;
    angles.y += turn;
    door_turn_to(door, &angles);
    RotTrans(&g_door_edge, &edge, &flags);
    int32_t x = place_of_player()->x - edge.x, z = place_of_player()->z - edge.z;
    return x * x + z * z;
}

static void door_is_heard(const struct door *door, const struct point *place) {
    int32_t sound = SOUND_DOOR;
    switch (g_level_number) {
    case LEVEL_SEWERS:
        if (door == &g_sewer_gates[0]) return;
        sound = SOUND_SEWER_DOOR;
        if (door == &g_sewer_gates[1]) {
            sound = SOUND_SEWER_GATE;
            place = place_of_player();
        }
        break;
    case LEVEL_SEWER_2: case LEVEL_SEWER_3: sound = SOUND_SEWER_DOOR; break;
    case LEVEL_TOWERS: if (door == &g_towers_code_doors[0] || door == &g_towers_code_doors[1]) sound = SOUND_CODE_DOOR; break;
    case LEVEL_OFFICE_2: if (door == &g_office_gate) sound = SOUND_OFFICE_GATE; break;
    case LEVEL_TUNNELS: sound = SOUND_STONE_DOOR; break;
    }
    play_sound(sound, place);
}

/* The next two move what one sees of it, then what stops one, for a frame, and give the second. */
static struct solid *door_turns(const struct door *door, const struct short_vector *angles) {
    door_turn_to(door, angles);
    struct solid *solid = solid_of(fixture_of(door));
    solid->placed = fixture_of(door)->placed;
    return solid;
}

static void add_sixteenths(struct matrix *placed, const struct short_vector *way) {
    placed->t[0] += way->x >> 4;
    placed->t[1] += way->y >> 4;
    placed->t[2] += way->z >> 4;
}

static struct solid *door_slides(const struct door *door) {
    struct solid *solid;
    if (door->axis) {
        fixture_of(door)->placed.t[door->axis] += door->step;
        solid = solid_of(fixture_of(door));
        solid->placed.t[door->axis] += door->step;
    } else {                                            /* the way it faces */
        struct short_vector way = {(int16_t)(door->step * 16), 0, 0, 0};
        short_vector_turn(fixture_of(door)->angles[1], &way);
        add_sixteenths(&fixture_of(door)->placed, &way);
        solid = solid_of(fixture_of(door));
        add_sixteenths(&solid->placed, &way);
    }
    return solid;
}

void door_open_process(const struct door *door) {
    enum { FRAMES_TO_SLIDE = 32, TURN = 32 };
    int32_t frames = FRAMES_TO_SLIDE, turn = 0;
    press_begins();
    if (!door->slides) {
        frames = door->step;
        int32_t one_way = edge_distance(door, TURN), other_way = edge_distance(door, -TURN);
        turn = other_way < one_way ? TURN : -TURN;
    }
    struct short_vector angles = angles_of(door);
    const struct zone *zone = &AT(struct zone, g_level_zones)[door->zone];
    const struct point place = {zone->x, zone->y, zone->z};
    door_is_heard(door, &place);
    door_opens(&place);
    for (int32_t frame = 0; frame < frames; frame++) {
        press_is_used();
        angles.y += turn;
        solid_moved(door->slides ? door_slides(door) : door_turns(door, &angles));
        process_sleep(1);
        press_watch();
    }
    wall_tests_forget();
}

/* ---- computers and codes ------------------------------------------------------------------------------------------------ */

void computer_begin(const ref *text, uint32_t marks) {
    process_start_with(COMPUTER_PROCESS, FUNCTION(computer_process), 500, ADDRESS(text), marks, 0, 0);
}

void computer_process(const ref *text, uint32_t marks) {
    g_computer_letters = 0;
    g_level_marks |= marks;
    struct object *computer = object_new(128);
    computer->draw = computer->draws_as = FUNCTION(computer_draw);
    computer->id = COMPUTER_OBJECT;
    g_page_busy = PAGE_IS_BUSY;
    g_computer_text = *text;
    object_add(computer);
    pause_game(PAUSE_FOR_PAGE);
    while (g_pause == PAUSE_FOR_PAGE || g_game_state == GAME_MENU) {
        process_sleep(1);
        if (g_pause != PAUSE_MENU) continue;
        do process_sleep(1);                            /* The menu ends this pause as well: it has to begin anew. */
        while (g_pause == PAUSE_MENU);
        pause_game(PAUSE_FOR_PAGE);
    }
    g_computer_notice = 0;
    object_free(computer);
}

static void text_at(int32_t x, int32_t y) {
    g_text_x = g_text_left = (int16_t)x;
    g_text_y = (int16_t)y;
}

static void text_color(uint8_t red, uint8_t green, uint8_t blue) {
    g_text_red = red;
    g_text_green = green;
    g_text_blue = blue;
}

/* The letters that make up the digits of the code, over the same ones in the texts of the three computers */
struct code_letter { char text[2]; int16_t x, y; };
static const struct code_letter code_letters[3][7] = {
    {{"T", 100, 79}, {"H", 135, 79}, {"R", 207, 79}, {"E", 270, 79}, {"E", 100, 93}},
    {{"E", 100, 79}, {"V", 168, 79}, {"L", 246, 79}, {"E", 279, 79}, {"W", 100, 93}, {"T", 139, 93}},
    {{"N", 100, 79}, {"I", 182, 79}, {"E", 203, 79}, {"N", 270, 79}}
};

static void code_letters_draw(void) {
    int digit = 0;
    while (digit < 3 && g_computer_text != g_sewer_code_texts[digit]) digit++;
    if (digit == 3) return;
    text_color(120, 255, 120);
    for (const struct code_letter *letter = code_letters[digit]; letter->text[0]; letter++) {
        text_at(letter->x, letter->y);
        text_draw_small(letter->text);
    }
}

void computer_draw(struct object *object) {
    enum { X = 100, FIRST_LINE = 65, LAST_LINE = 160 };
    (void)object;
    if (g_pause == PAUSE_MENU) return;
    const char *text = AT(const char, g_computer_text);
    strcpy(g_text_line, text);
    if (g_computer_letters < strlen(text)) {
        g_computer_letters++;
        if (g_text_line[g_computer_letters] == ' ') play_sound(SOUND_COMPUTER_WRITES, NULL);
        g_text_line[g_computer_letters] = 0;
    } else if (g_page_busy != PAGE_HAS_KEYPAD) {
        g_page_busy = 0;
    }
    if (g_computer_letters >= strlen(text)) code_letters_draw();
    text_color(64, 255, 64);
    text_at(X, FIRST_LINE);
    text_draw_small(g_text_line);
    text_at(X, LAST_LINE);
    text_draw_small(AT(const char, g_computer_notice));
    if (!g_keypad_there) {
        text_color(128, 128, 128);
        text_at(205, 176);
        text_draw_red("\x01 - EXIT");                   /* the first one is the sign of Cross */
    }
    screen_texture_draw((uint16_t)g_computer_texture, (uint16_t)g_computer_palette, 40, 40, 210, 151, BLENDS_NOT, 0);
    screen_texture_draw((uint16_t)g_computer_texture + 1, (uint16_t)g_computer_palette + 1, 250, 40, 200, 151, BLENDS_NOT, 0);
    screen_box_draw(70, 58, 350, 120, 0, 48, 0, BLENDS_ADDS);
}

int32_t typed_code_is_right(const int16_t *code) {
    for (int i = 0; code[i] != -1; i++)
        if (code[i] != g_typed_code[i] - '0') return 0;
    return 1;
}

/* ---- places ------------------------------------------------------------------------------------------------------------- */

void player_teleport(int32_t spot) {
    const struct short_vector to = AT(struct short_vector, g_level_spots)[spot];
    play_sound(SOUND_TELEPORTER, place_of_player());
    struct object *object = object_of(the_player());
    object->place = (struct point){to.x, (int16_t)(to.y - 512), to.z};
    object_place_to_fixed(object);
    object_place_to_drawn(object);
    camera_jump();
}

void level_leave_process(void) {
    level_end_as_process();
    g_game_state = GAME_LEAVES;
    g_goes_to = TO_NEXT_LEVEL;
    process_end();
}

/* ---- gems and altars ---------------------------------------------------------------------------------------------------- */

enum { GEM_LIGHT = 8160, GEM_REACH = 750, GEM_FLICKER = 50 };

/* What belongs to each: which item lies on the altar then (the amethyst for the purple eye), the altar, the place there, its
 * marks, and its light */
static const struct gem {
    int16_t item, laid_as;
    REF(struct door) altar;
    int16_t x, y, z;
    uint16_t carried, laid;
    void (*light_place)(int16_t x, int16_t y, int16_t z);
} gems[] = {
    {ITEM_EMERALD, ITEM_EMERALD, ADDRESS_g_altar_of_eliza, 1405, -350, -916,
     CARRIES_GREEN_GEM, GREEN_GEM_LAID, green_gem_light_place},
    {ITEM_AMETHYST, ITEM_AMETHYST, ADDRESS_g_altar_of_adrina, -1667, -350, 900,
     CARRIES_PURPLE_GEM, PURPLE_GEM_LAID, purple_gem_light_place},
    {ITEM_RUBY, ITEM_RUBY, ADDRESS_g_altar_of_rhiana, 4137, -350, 2935,
     CARRIES_RED_GEM, RED_GEM_LAID, red_gem_light_place},
    {ITEM_RED_DRAGON_EYE, ITEM_RED_DRAGON_EYE, ADDRESS_g_altar_of_tsung, 5850, 150, 1150,
     CARRIES_RED_GEM, RED_GEM_LAID, red_gem_light_place},
    {ITEM_PURPLE_DRAGON_EYE, ITEM_AMETHYST, ADDRESS_g_altar_of_kang, 5850, 150, 2480,
     CARRIES_PURPLE_GEM, PURPLE_GEM_LAID, purple_gem_light_place}
};

static struct moving_light *carried_gem_light(void) { return AT(struct moving_light, g_carried_gem_light); }

/* In the colors of all that he carries */
static void carried_gem_light_shines(void) {
    struct moving_light *light = carried_gem_light();
    light->red = light->green = light->blue = 0;
    if (g_level_marks & CARRIES_GREEN_GEM) light->green = GEM_LIGHT;
    if (g_level_marks & CARRIES_RED_GEM) light->red = GEM_LIGHT;
    if (g_level_marks & CARRIES_PURPLE_GEM) light->red = light->blue = GEM_LIGHT;
    light->reach = GEM_REACH;
    light->flicker = GEM_FLICKER;
}

static void carried_gem_light_goes_out(void) {
    struct moving_light *light = carried_gem_light();
    light->red = light->green = light->blue = 0;
    light->reach = 0;
    light->flicker = 10;
}

void gem_take(int32_t item) {
    ref light;                                          /* the one that shone where it lay */
    switch (item) {
    case ITEM_EMERALD: light = g_green_gem_light; g_level_marks |= CARRIES_GREEN_GEM; break;
    case ITEM_AMETHYST: case ITEM_PURPLE_DRAGON_EYE: light = g_purple_gem_light; g_level_marks |= CARRIES_PURPLE_GEM; break;
    default: light = g_red_gem_light; g_level_marks |= CARRIES_RED_GEM;
    }
    AT(struct moving_light, light)->frames = 1;
    carried_gem_light_shines();
}

void gem_use(int32_t place, int32_t item) {
    (void)item;
    const struct gem *gem = gems;
    while (gem->item != (int16_t)g_carried[place].item)
        if (++gem == gems + sizeof gems / sizeof gems[0]) return;
    if (!trigger_test_zone(NULL, AT(const struct door, gem->altar), 0, 0, TRIGGER_AT_ONCE)) return;

    struct item_object *laid = (struct item_object *)item_place(gem->laid_as, 0, gem->x, gem->y, gem->z);
    gem->light_place(gem->x, gem->y, gem->z);
    g_level_marks = (g_level_marks & ~gem->carried) | gem->laid;
    enum { BOTH_EYES = RED_GEM_LAID | PURPLE_GEM_LAID, ALL_GEMS = BOTH_EYES | GREEN_GEM_LAID };
    int is_eye = gem->item == ITEM_RED_DRAGON_EYE || gem->item == ITEM_PURPLE_DRAGON_EYE;
    if (is_eye && (g_level_marks & BOTH_EYES) == BOTH_EYES) outworld_portal_open();
    laid->turning[1] = 64;
    laid->flags &= ~(LYING_CAN_BE_TAKEN | LYING_STILL);
    inventory_remove(place);

    int in_tunnels = g_level_number == LEVEL_TUNNELS;
    uint32_t all = in_tunnels ? ALL_GEMS : BOTH_EYES;
    if ((g_level_marks & all) == all) play_sound(in_tunnels ? SOUND_ALL_GEMS_LAID : SOUND_BOTH_EYES_LAID, place_of_player());
    uint32_t carried = CARRIES_RED_GEM | CARRIES_PURPLE_GEM | (in_tunnels ? CARRIES_GREEN_GEM : 0);
    if (g_level_marks & carried) carried_gem_light_shines();
    else carried_gem_light_goes_out();
}

void carried_gem_light_process(void) {
    for (;;) {
        struct moving_light *light = carried_gem_light();
        const struct point *player = place_of_player();
        light->place.x = player->x;
        light->place.y = player->y;
        light->place.z = player->z;
        process_sleep(1);
    }
}

static ref gem_light_new(int16_t x, int16_t y, int16_t z, int16_t red, int16_t green, int16_t blue) {
    struct moving_light *light = moving_light_new();
    light->place.x = x;
    light->place.y = y;
    light->place.z = z;
    light->red = red;
    light->green = green;
    light->blue = blue;
    light->reach = GEM_REACH;
    light->flicker = GEM_FLICKER;
    light->frames = 0;
    return ADDRESS(light);
}

void green_gem_light_place(int16_t x, int16_t y, int16_t z) { g_green_gem_light = gem_light_new(x, y, z, 0, GEM_LIGHT, 0); }
void red_gem_light_place(int16_t x, int16_t y, int16_t z) { g_red_gem_light = gem_light_new(x, y, z, GEM_LIGHT, 0, 0); }
void purple_gem_light_place(int16_t x, int16_t y, int16_t z) {
    g_purple_gem_light = gem_light_new(x, y, z, GEM_LIGHT, 0, GEM_LIGHT);
}
