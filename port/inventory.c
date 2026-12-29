/* What the player carries, and the menu in which he looks at that, at the kombos he knows and at his messages.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "inventory.h"

#include "controllers.h"
#include "experience.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "inventory_screen.h"
#include "items_taken_and_used.h"
#include "lengths_and_blends.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "objects.h"
#include "pause_menus.h"
#include "playing_sequences.h"
#include "process.h"
#include "screen_messages.h"

static const struct item_kind *kind_of(const struct carried_item *carried) { return &g_item_kinds[carried->item]; }

/* ---- items that lie somewhere ---------------------------------------------------------------------------------------- */

struct object *item_place(int32_t item, int32_t marks, int32_t x, int32_t y, int32_t z) {
    enum { TURNS_BY = 24, NEAR = 96, SIGHT_RADIUS = 240, HALF_AS_BRIGHT = 64 };
    struct object *object = model_object_new_as_process(numbered_model(g_item_kinds[item].model));
    if (!object) return NULL;
    struct item_object *lying = (struct item_object *)object;
    lying->id = ITEM_OBJECT;
    lying->place = (struct point){x, y, z};
    lying->speed = (struct point){0, 0, 0};
    for (int i = 0; i < 3; i++) lying->angles[i] = lying->turning[i] = 0;
    lying->turning[1] = TURNS_BY;
    lying->item = item;
    lying->marks = marks;
    lying->near = NEAR;
    lying->flags = LYING_CAN_BE_TAKEN;
    object_place_to_fixed(object);
    lying->sight_radius = SIGHT_RADIUS;
    lying->companion = 0;
    for (int i = 0; i < 3; i++) lying->color[i] = HALF_AS_BRIGHT;
    object_add(object);
    return object;
}

/* ---- what he carries ------------------------------------------------------------------------------------------------- */

void inventory_reset(void) {
    g_carried_count = 0;
    g_chosen_item = 0;
    g_chosen_kombo = 0;
    g_first_shown_item = 0;
    g_first_shown_kombo = 0;
    messages_reset();
    g_boss = 0;
}

void inventory_drop_keys(void) {
    int32_t place = 0;
    while (place != g_carried_count) {
        if (kind_of(&g_carried[place])->rank == RANK_KEY) inventory_remove(place);
        else place++;
    }
}

/* That of the first one that is not ranked lower, or else the one behind the last */
static int32_t place_by_rank(int32_t rank) {
    for (int32_t i = 0; i < g_carried_count; i++)
        if (kind_of(&g_carried[i])->rank >= rank) return i;
    return g_carried_count;
}

void inventory_sort_in(void) {
    const struct carried_item added = g_carried[g_carried_count];
    int32_t place = place_by_rank(kind_of(&added)->rank);
    for (int32_t i = g_carried_count; i > place; i--) g_carried[i] = g_carried[i - 1];
    g_carried[place] = added;
}

/* Of what is counted, like ammunition, only one is on the list. If there is one already, the function `take` of its kind lowers
 * g_carried_count, and with that the new one is forgotten here. */
int32_t inventory_take(int16_t item, int16_t marks) {
    g_took_ammunition_instead = 0;
    int16_t taken = item_or_its_ammunition(item);
    const struct item_kind *kind = &g_item_kinds[taken];
    if (g_carried_count >= MOST_CARRIED) return 0;
    g_last_item = taken;
    item_name_show(AT(const char, kind->name));
    g_carried[g_carried_count] = (struct carried_item){taken, marks};
    if (kind->take) {
        if (kind->take == FUNCTION(item_take_key)) g_level_marks |= marks;
        CALL(kind->take, taken);
    }
    if (kind->rank == RANK_NOT_KEPT) return RANK_NOT_KEPT;
    inventory_sort_in();
    g_carried_count++;
    return 1;
}

/* It has two mistakes: it looks for `take` at the kind that has the new one's place as its number, and gives that place to it. */
int32_t inventory_take_if_useful(int16_t item, int16_t marks) {
    if (g_carried_count >= MOST_CARRIED || medipak_is_wasted(item)) return 0;
    int16_t taken = item_or_its_ammunition(item);
    int32_t place = g_carried_count;
    g_carried[place] = (struct carried_item){taken, marks};
    if (g_item_kinds[place].take) CALL(kind_of(&g_carried[place])->take, place);
    g_last_item = item;
    item_name_show(AT(const char, g_item_kinds[item].name));
    inventory_sort_in();
    g_carried_count++;
    return 1;
}

void inventory_remove(int32_t place) {
    g_carried_count--;
    for (int32_t i = place; i < g_carried_count; i++) g_carried[i] = g_carried[i + 1];
    g_chosen_item--;
    inventory_scroll();
}

struct carried_item *inventory_find(int16_t item, int16_t marks) {
    for (int32_t i = 0; i < g_carried_count; i++)
        if (g_carried[i].item == item && g_carried[i].marks == marks) return &g_carried[i];
    return NULL;
}

void item_take_key(int32_t item) { (void)item; }

void item_use_nothing(int32_t place, int32_t item) {
    (void)place;
    (void)item;
}

/* ---- the lists of the menu ------------------------------------------------------------------------------------------- */

/* Keeps what is chosen on the list, and moves what is shown of that by one line if it is not in there. */
static void scroll(int16_t *chosen, int16_t *first_shown, int32_t last, int32_t lines) {
    if (*chosen > last) *chosen = last;
    if (*chosen < 0) *chosen = 0;
    if (*chosen > *first_shown + lines - 1) ++*first_shown;
    else if (*chosen < *first_shown) --*first_shown;
}

static int32_t last_kombo(void) { return g_experience_levels[g_experience_level].last_kombo; }

void inventory_scroll(void) { scroll(&g_chosen_item, &g_first_shown_item, g_carried_count - 1, LINES_OF_ITEMS); }
void kombos_scroll(void) { scroll(&g_chosen_kombo, &g_first_shown_kombo, last_kombo(), LINES_OF_KOMBOS); }

/* What the chosen item is, is written letter by letter. */
void inventory_describe(void) {
    g_told_text = g_carried_count > 0 ? kind_of(&g_carried[g_chosen_item])->description : ADDRESS(g_no_items);
}

/* Takes the chosen weapon into the hand, uses up a medipak, or does what else can be done with the item. */
void inventory_use(void) {
    const struct carried_item *chosen = &g_carried[g_chosen_item];
    if (chosen->item >= ITEM_MACHINE_GUN && chosen->item <= ITEM_DYNAMITE) {
        play_sound(SOUND_MENU_CHOSEN, NULL);
        weapon_use(g_chosen_item);
    } else if (chosen->item >= ITEM_SMALL_MEDIPAK && chosen->item <= ITEM_FREE_LIFE) {
        play_sound(SOUND_MENU_CHOSEN, NULL);
        medipak_use(g_chosen_item, 0, 0);               /* The original leaves the last two to chance. */
    } else if (kind_of(chosen)->use) {
        CALL(kind_of(chosen)->use, g_chosen_item, chosen->item);
    } else {
        play_sound(SOUND_NO_USE, NULL);
    }
}

/* ---- the menu -------------------------------------------------------------------------------------------------------- */

/* Where the signs are when one looks at them, and when one looks at each of the pages */
struct spot { int16_t x, y; };
static const struct spot at_signs = {16, 0}, at_items = {16, 240}, at_kombos = {512, 0}, at_messages = {16, -240};

void inventory_open(void) {
    process_start(INVENTORY_PROCESS, FUNCTION(inventory_process), 1984);
    g_times_inventory_opened++;
}

void inventory_close(void) { g_inventory_closes = 1; }

static void choose_item(int32_t place) {
    play_sound(SOUND_MENU_MOVES, NULL);
    g_chosen_item = place;
    inventory_scroll();
    inventory_describe();
    told_text_begin();
}

static void look_at_items(uint16_t pressed) {
    if (pressed & BUTTON_UP && g_chosen_item > 0) choose_item(g_chosen_item - 1);
    if (pressed & BUTTON_DOWN && g_chosen_item < g_carried_count - 1) choose_item(g_chosen_item + 1);
    if (g_chosen_item < 0) g_chosen_item = 0;
    if (g_chosen_item > g_carried_count - 1) g_chosen_item = g_carried_count - 1;
    if (pressed & BUTTON_CROSS && g_carried_count != 0) {
        inventory_use();
        play_sound(SOUND_MENU_MOVES, NULL);
    }
    if (pressed == BUTTON_TRIANGLE) g_inventory_state = INVENTORY_BACK;     /* and no other button in the same frame */
}

static void look_at_kombos(uint16_t pressed) {
    if (pressed & BUTTON_DOWN) {
        g_chosen_kombo++;
        if (g_chosen_kombo <= last_kombo()) play_sound(SOUND_MENU_MOVES, NULL);
    }
    if (pressed & BUTTON_UP) {
        g_chosen_kombo--;
        if (g_chosen_kombo >= 0) play_sound(SOUND_MENU_MOVES, NULL);
    }
    kombos_scroll();
    if (pressed & BUTTON_TRIANGLE) g_inventory_state = INVENTORY_BACK;
}

static void write_message(void) {
    ref text = AT(struct message, g_messages[g_chosen_message])->text;
    g_message_lines = 0;
    g_message_shown_from = g_message_shown_to = text;
}

static void choose_message(int32_t number) {
    g_chosen_message = number;
    play_sound(SOUND_MENU_MOVES, NULL);
    write_message();
}

static void look_at_messages(uint16_t pressed) {
    int32_t last = g_message_count - 1;
    if (pressed & BUTTON_UP) {
        if (g_chosen_message > 0) choose_message(g_chosen_message - 1);
    } else if (pressed & BUTTON_DOWN) {
        if (g_chosen_message < last) choose_message(g_chosen_message + 1);
    }
    scroll(&g_chosen_message, &g_first_shown_message, last, LINES_OF_MESSAGES);
    if (pressed & BUTTON_TRIANGLE) g_inventory_state = INVENTORY_BACK;
}

static void open_page(struct spot *goal) {
    switch (g_inventory_page) {
    case PAGE_ITEMS:
        inventory_describe();
        *goal = at_items;
        break;
    case PAGE_KOMBOS:
        *goal = at_kombos;
        break;
    case PAGE_MESSAGES:
        g_message_is_new = -1;
        g_message_shown_from = g_message_shown_to = ADDRESS(g_no_message);
        *goal = at_messages;
        break;
    default:
        return;
    }
    g_inventory_state = INVENTORY_TO_PAGE;
}

static void look_at_signs(uint16_t pressed, struct spot *goal) {
    if (pressed & BUTTON_UP && g_inventory_page > PAGE_ITEMS) {
        play_sound(SOUND_MENU_MOVES, NULL);
        g_inventory_page--;
    }
    if (pressed & BUTTON_DOWN && g_inventory_page < PAGE_MESSAGES) {
        play_sound(SOUND_MENU_MOVES, NULL);
        g_inventory_page++;
    }
    if (pressed & BUTTON_CROSS) open_page(goal);
    if (pressed & BUTTON_TRIANGLE) g_inventory_closes++;
}

static void slide_to(struct spot goal) {
    enum { MOST_ACROSS = 68, MOST_UP = 32 };
    play_sound(SOUND_MENU_SLIDES, NULL);
    while (g_inventory_x != goal.x || g_inventory_y != goal.y) {
        g_inventory_x = slide_toward(goal.x, g_inventory_x, 1, MOST_ACROSS);
        g_inventory_y = slide_toward(goal.y, g_inventory_y, 1, MOST_UP);
        process_sleep(1);
    }
}

static void begin_page(void) {
    switch (g_inventory_page) {
    case PAGE_ITEMS: g_inventory_state = INVENTORY_ITEMS; break;
    case PAGE_KOMBOS: g_inventory_state = INVENTORY_KOMBOS; break;
    case PAGE_MESSAGES: g_inventory_state = INVENTORY_MESSAGES; break;
    default: g_inventory_state = INVENTORY_SIGNS; return;
    }
    told_text_begin();
    if (g_inventory_page == PAGE_MESSAGES) write_message();
}

/* What runs, moves and is drawn */
struct masks { int32_t running; uint32_t animated, drawn; };

static struct masks masks(void) { return (struct masks){g_running_ids, g_animated_ids, g_drawn_ids}; }

static void set_masks(struct masks to) {
    processes_run_only(to.running);
    g_animated_ids = to.animated;
    g_drawn_ids = to.drawn;
}

enum { SEQUENCES = 263 };                               /* all that the sound driver knows */

static void silence(void) {
    const uint8_t volumes[4] = {0, 0, 0, 0};
    CdMix(volumes);
    g_sounds_broken_off = 1;
    for (int32_t i = 0; i < SEQUENCES; i++) sequence_hold(i, 1);
}

static void begin_menu(void) {
    g_inventory_page = g_message_is_new == -1 ? PAGE_ITEMS : PAGE_MESSAGES;
    g_inventory_state = INVENTORY_SIGNS;
    g_message_is_new = -1;
    g_first_shown_message = g_chosen_message = 0;
    g_chosen_item = g_chosen_kombo = 0;
    g_first_shown_item = g_first_shown_kombo = 0;
}

void inventory_process(void) {
    const struct masks all = {-1, 0xFFFFFFFF, 0xFFFFFFFF}, only_this = {PROCESSES_IN_PAUSE, ANIMATED_IN_PAUSE, DRAWN_IN_THE_DARK};
    struct masks before = all;
    struct spot goal = at_signs;
    silence();
    g_inventory_128 = 128;
    g_inventory_x = at_signs.x;
    g_inventory_y = at_signs.y;
    g_inventory_zero = 0;
    g_inventory_closes = 0;
    g_game_state = GAME_MENU;
    if (g_pause == PAUSE_FOR_PAGE) before = masks();
    set_masks(only_this);
    inventory_object_add();
    inventory_describe();
    begin_menu();
    for (;;) {
        uint16_t pressed = g_pressed;
        switch (g_inventory_state) {
        case INVENTORY_ITEMS: look_at_items(pressed); break;
        case INVENTORY_KOMBOS: look_at_kombos(pressed); break;
        case INVENTORY_MESSAGES: look_at_messages(pressed); break;
        case INVENTORY_SIGNS: look_at_signs(pressed, &goal); break;
        case INVENTORY_TO_PAGE:
            slide_to(goal);
            begin_page();
            break;
        case INVENTORY_BACK:
            slide_to(at_signs);
            g_inventory_state = INVENTORY_SIGNS;
            break;
        }
        if (g_inventory_closes) break;
        process_sleep(1);
    }
    g_buttons = 0;
    process_sleep(1);
    processes_end(TOLD_TEXT_PROCESS);
    struct object *screen = object_find(STATUS_OBJECT);
    if (screen) object_free(screen);
    set_masks(g_pause == PAUSE_FOR_PAGE ? before : all);
    for (int32_t i = 0; i < SEQUENCES; i++) sequence_go_on(i);
    g_game_state = GAME_PLAY;
}
