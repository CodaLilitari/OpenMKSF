/* The Warehouse: what happens in level1.ovr and in the hall of its boss, beside the usual.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "warehouse.h"

#include <stdio.h>

#include "blood_and_debris.h"
#include "boss_weapons.h"
#include "controllers.h"
#include "disc_streams.h"
#include "distances_and_directions.h"
#include "enemy_posts.h"
#include "flat_drawing.h"
#include "floor_plans.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "heap.h"
#include "lengths_and_blends.h"
#include "level_geometry.h"
#include "level_start.h"
#include "level_triggers.h"
#include "levels_in_common.h"
#include "objects.h"
#include "packets.h"
#include "process.h"
#include "script_cues.h"
#include "text_fonts.h"
#include "texture_files.h"
#include "walls_and_floors.h"

/* ---- how each begins and ends ---------------------------------------------------------------------------------------- */

/* Which of the two looks of something is to be seen */
static void show(int32_t fixture, int32_t not_this_one) {
    fixture_numbered(not_this_one)->flags |= FIXTURE_HIDDEN;
    fixture_numbered(fixture)->flags &= ~FIXTURE_HIDDEN;
}

static void put_open(int32_t door, int32_t way) {
    process_start_with(LEVEL_PROCESS, FUNCTION(door_put_open_process), SMALL_STACK, ADDRESS(&g_warehouse_doors[door]), way, 0, 0);
}

/* He has been in the power room before. */
static void open_power_room(void) {
    show(POWER_SWITCH_ON, POWER_SWITCH_OFF);
    put_open(DOOR_OF_POWER_ROOM, 1);
    put_open(DOOR_OF_ENTRANCE, -1);
}

static void put_aside(int32_t fixture, int32_t by) {
    struct fixture *door = fixture_numbered(fixture);
    struct solid *wall = wall_numbered(door->solid);
    door->place.x += by;
    wall->place.x += by;
    solid_moved(wall);
}

static void open_security_doors(void) {
    put_aside(SECURITY_DOOR, 128);
    put_aside(OTHER_SECURITY_DOOR, -128);
}

void warehouse_begin(void) {
    g_level_marks = WAREHOUSE_HAS_BEGUN;
    g_lift_goes_to = (1 << LIFT_STOPS) - 1;
    g_lift_stop = g_kept.area + 1;
    g_lift_lamp = g_lift_stop;
    process_start(LEVEL_PROCESS, FUNCTION(lift_process), 2000);
    process_start(LEVEL_PROCESS, FUNCTION(chunks_process), SMALL_STACK);
    if (g_kept.area == 0) show(POWER_SWITCH_OFF, POWER_SWITCH_ON);
    else if (g_kept.area == 2) show(ALARM_SILENT, ALARM_RINGING);

    if (!(g_kept.level_marks & WAREHOUSE_HAS_KEY) && !(g_level_marks & WAREHOUSE_HAS_KEY)) return;
    if (g_kept.area == 0) {
        open_power_room();
    } else if (g_kept.area == 2) {
        show(ALARM_RINGING, ALARM_SILENT);
        open_security_doors();
    }
}

void warehouse_leave_process(void) {
    keep_for_next_level();
    picture_goes_dark();
    level_end_as_process();
    level_finish();
}

/* So that whoever is still alive there is there again if he comes back */
static void note_who_is_left(int32_t area) {
    const struct enemy_post *posts = AT(const struct enemy_post, g_warehouse_areas[area].posts);
    int32_t count = g_warehouse_areas[area].post_count;
    if (g_from_checkpoint) return;
    g_enemies_left_elsewhere[area] = 0;
    for (int32_t i = 0; i < count; i++)
        if (posts[i].made != 1) g_enemies_left_elsewhere[area] |= 1u << i;
}

void warehouse_area_enter(int32_t area) {
    free_parts_free();
    const int32_t area_before = g_area;
    g_area = area;
    objects_free(LEVEL_OBJECT);
    if (!g_area_is_loaded) {
        level_geometry_exchange(AT(const char, g_warehouse_geometry[area]), &g_level_nodes, &g_geometry_file_unused);
        if (area == 0 && ((g_kept.level_marks | g_level_marks) & WAREHOUSE_HAS_KEY)) open_power_room();
    }
    if (area == 2) {
        if (g_level_marks & WAREHOUSE_ALARM_RINGS) {
            open_security_doors();
            show(ALARM_RINGING, ALARM_SILENT);
        } else {
            show(ALARM_SILENT, ALARM_RINGING);
        }
    }
    floor_plans_exchange(area);
    enemy_posts_change_area(area);
    level_object_add();
    triggers_begin_in_area(g_warehouse_triggers);
    if (area != 0) processes_end(WAREHOUSE_AREA_PROCESS);
    if (area == 1) process_start(WAREHOUSE_AREA_PROCESS, FUNCTION(warehouse_area_1_process), SMALL_STACK);
    if (area == 2) process_start(WAREHOUSE_AREA_PROCESS, FUNCTION(warehouse_area_2_process), SMALL_STACK);
    g_lift_at = ADDRESS(&g_lift_stops[area == 0 ? 0 : area + 1]);               /* The first area has two stops. */
    speech_stop();
    wall_tests_forget();
    note_who_is_left(area_before);
    broken_fixtures_apply();
    if (!g_area_is_loaded) level_faces_find_textures();
}

void warehouse_area_1_process(void) {}
void warehouse_area_2_process(void) {}

void warehouse_boss_begin(void) {
    process_start(LEVEL_PROCESS, FUNCTION(chunks_process), SMALL_STACK);
    process_start(LEVEL_PROCESS, FUNCTION(warehouse_boss_process), LARGE_STACK);
}

void warehouse_boss_process(void) {
    enum { MUSIC_AFTERWARDS = 266, WAY_OUT_X = 2169, WAY_OUT_Z = -5879, NEAR = 200 };
    process_sleep(1);
    g_camera_mode = CAMERA_WATCHES_FIGHT;
    g_warehouse_boss = 0;
    do process_sleep(15); while (!g_warehouse_boss);
    while (g_warehouse_boss == 1) process_sleep(1);
    stop_sound(FLAMES_SOUND);
    music_play(MUSIC_AFTERWARDS);
    process_sleep(30);
    int is_there;
    do {
        const struct point *place = &object_of(the_player())->place;
        is_there = flat_distance_squared(place->x, place->z, WAY_OUT_X, WAY_OUT_Z) <= NEAR * NEAR;
        process_sleep(1);
    } while (!is_there);
    the_player()->flags2 |= FLAG2_LED;
    picture_goes_dark();
    keep_for_next_level();
    leave_level_with_movie("trans1.str", 747);
}

/* ---- the press of a button ------------------------------------------------------------------------------------------- */

/* What he pressed the button for has happened: it is to do nothing else until he lets it go. */
static void press_is_used(void) {
    g_press_goes_on = 1;
    g_press_goes_on_frames = 2;
    the_player()->flags |= FLAGS_OF_PRESS_USED;
}

static void press_goes_on(void) {
    if (!g_press_goes_on) return;
    g_press_goes_on = g_buttons & g_button_use;
    if (!g_press_goes_on_frames) return;
    g_press_goes_on_frames--;
    g_press_goes_on = 1;
}

static void wait_until_he_lets_go(void) {
    while (g_press_goes_on_frames-- > 0 || g_press_goes_on) {
        if (g_press_goes_on) g_press_goes_on = g_buttons & g_button_use;
        the_player()->flags |= FLAGS_OF_PRESS_USED;
        process_sleep(1);
    }
}

/* ---- doors and switches ---------------------------------------------------------------------------------------------- */

static struct point middle_of(const struct door *door) {
    const struct zone *zone = AT(const struct zone, g_level_zones) + door->zone;
    return (struct point){zone->x, zone->y, zone->z};
}

/* Turns a door further about its hinge, and the wall with it. */
static void door_turn(const struct door *door, struct short_vector *angles, int32_t by) {
    struct fixture *fixture = fixture_numbered(door->fixture);
    angles->y += by;
    RotMatrix(angles, &fixture->placed);
    gte_load_matrix(&fixture->placed);
    solid_follows(wall_numbered(fixture->solid), fixture);
}

enum { SOUND_OF_FIRE_ESCAPE = 69 };

int32_t fire_escape_open(const struct door *door, int32_t by) {
    const struct point place = middle_of(door);
    struct short_vector angles = angles_of(fixture_numbered(door->fixture));
    const int32_t frames = door->step;
    play_sound(SOUND_OF_FIRE_ESCAPE, &place);
    for (int32_t i = 0; i < frames; i++) {
        door_turn(door, &angles, by);
        process_sleep(1);
    }
    wall_tests_forget();
    return angles.y;
}

void fire_escape_shut(const struct door *door, int32_t angle, int32_t by) {
    enum { FRAMES = 16 };
    const struct point place = middle_of(door);
    struct short_vector angles = {.y = angle};
    play_sound(SOUND_OF_FIRE_ESCAPE, &place);
    for (int i = 0; i < FRAMES; i++) {
        if (door->slides) {                             /* It does not. */
            struct fixture *fixture = fixture_numbered(door->fixture);
            struct solid *wall = wall_numbered(fixture->solid);
            (&fixture->place.x)[door->axis] += door->step;
            (&wall->place.x)[door->axis] += door->step;
            solid_moved(wall);
        } else {
            door_turn(door, &angles, by);
        }
        process_sleep(1);
    }
}

/* Below 0 on the one side of a door, above on the other */
static int32_t side_of(const struct plane *door, const struct point *place) {
    return ((place->x * door->x + place->z * door->z) >> 12) + door->distance;
}

/* He is on the other side than before, not next to the door any more, but not far away either; and on the same storey. */
static int has_gone_through(const struct door *door, const struct plane *plane, int32_t side_before, int32_t y_before) {
    enum { AWAY = 450, NOT_FAR = 1024, STOREY = 256 };
    const struct point *place = &object_of(the_player())->place;
    const struct zone *zone = AT(const struct zone, g_level_zones) + door->zone;
    int32_t distance_squared = flat_distance_squared(place->x, place->z, zone->x, zone->z);
    int32_t side = side_of(plane, place), climbed = place->y - y_before;
    if (distance_squared <= AWAY * AWAY || distance_squared >= NOT_FAR * NOT_FAR) return 0;
    return ((side > 0 && side_before < 0) || (side < 0 && side_before > 0)) && climbed < STOREY && climbed > -STOREY;
}

void fire_escape_process(const struct door *door) {
    const struct solid *wall = wall_numbered(fixture_numbered(door->fixture)->solid);
    const struct plane plane = AT(const struct surface, wall->surfaces)->plane;
    const struct point before = object_of(the_player())->place;
    const int32_t side_before = side_of(&plane, &before);
    press_is_used();
    wait_until_he_lets_go();
    int32_t angle = fire_escape_open(door, 32);
    while (!has_gone_through(door, &plane, side_before, before.y)) process_sleep(1);
    fire_escape_shut(door, angle, -64);
    warehouse_area_enter(2);
}

void door_put_open_process(const struct door *door, int32_t way) {
    enum { QUARTER_TURN = 1024 };
    struct fixture *fixture = fixture_numbered(door->fixture);
    struct solid *wall = wall_numbered(fixture->solid);
    struct short_vector angles = angles_of(fixture);
    angles.y += way > 0 ? QUARTER_TURN : -QUARTER_TURN;
    RotMatrix(&angles, &fixture->placed);
    solid_follows(wall, fixture);
}

void power_room_door_process(void) {
    ref door = ADDRESS(&g_warehouse_doors[DOOR_OF_POWER_ROOM]);
    process_start_with(LEVEL_PROCESS, FUNCTION(door_open_process), LARGE_STACK, door, 0, 0, 0);
}

enum { SOUND_OF_SWITCH = 186 };

void power_switch_process(void) {
    enum { SOUND_OF_POWER = 178 };
    press_is_used();
    g_level_marks |= WAREHOUSE_HAS_POWER;
    trigger_use_up(g_warehouse_triggers, FUNCTION(power_switch_process));
    trigger_use_up(g_warehouse_triggers, FUNCTION(power_room_door_process));
    trigger_use_up_number(g_warehouse_triggers, TRIGGER_OF_ENTRANCE);
    game_keep(904, 256, -7594, 1);
    play_sound(SOUND_OF_POWER, &object_of(the_player())->place);
    play_sound(SOUND_OF_SWITCH, &object_of(the_player())->place);
    show(POWER_SWITCH_ON, POWER_SWITCH_OFF);
    wait_until_he_lets_go();
    process_sleep(30);
    g_sounds_broken_off = 0;
    for (int32_t volume = 100; volume > 0; volume--) {
        sound_goes_on(SOUND_OF_POWER, volume);
        process_sleep(2);
    }
    stop_sound(SOUND_OF_POWER);
}

void fire_alarm_process(void) {
    press_is_used();
    play_sound(SOUND_OF_SWITCH, &object_of(the_player())->place);
    g_level_marks |= WAREHOUSE_ALARM_RINGS;
    show(ALARM_RINGING, ALARM_SILENT);
    trigger_use_up(g_warehouse_triggers, FUNCTION(fire_alarm_process));
    /* The same one again. Meant are, it seems, the security doors, one before it: they stand open when he begins here once more,
     * and he can open them even wider. */
    trigger_use_up_number(g_warehouse_triggers, TRIGGER_OF_ALARM);
    game_keep(-1814, -2048, -6148, 1);
    wait_until_he_lets_go();
}

/* ---- the lift -------------------------------------------------------------------------------------------------------- */

static const struct lift_stop *lift_stop_now(void) { return AT(const struct lift_stop, g_lift_at); }

static struct point spot(int32_t number) {
    const struct short_vector *spot = AT(const struct short_vector, g_level_spots) + number;
    return (struct point){spot->x, spot->y, spot->z};
}

int32_t lift_holds(const struct character *character, const struct lift_stop *stop) {
    enum { HALF = 256 };
    const struct point cabin = spot(stop->inside), *place = &object_of(character)->place;
    if (place->x < cabin.x - HALF || place->x > cabin.x + HALF) return 0;
    if (place->z < cabin.z - HALF || place->z > cabin.z + HALF) return 0;
    return place->y == cabin.y;
}

/* The place in a texture goes on along x. None gets below 0 or above 255 here: the original would spoil what lies beside it. */
static uint32_t slid(uint32_t uv, int32_t by) { return (uv & ~0xFFu) | ((uv & 0xFF) + by); }

static void slide_both(uint16_t *uv, uint16_t *beside, int32_t by) {
    uint32_t both = slid((uint32_t)*beside << 16 | *uv, by);
    *uv = both;
    *beside = both >> 16;
}

void fixture_slide_texture(int32_t fixture, int32_t by) {
    const struct fixture *it = fixture_numbered(fixture);
    struct level_face *face = AT(struct level_face, it->faces);
    for (int32_t i = 0; i < it->face_count; i++, face++) {
        slide_both(&face->uv_0, &face->palette, by);
        slide_both(&face->uv_1, &face->texture_page, by);
        face->uv_2 = slid(face->uv_2, by);
        face->uv_3 = slid(face->uv_3, by);
    }
}

/* The two halves themselves stay where they are. Only their textures slide, and the walls that go with them. */
void lift_door_move(int32_t left, int32_t right, int32_t by) {
    enum { FRAMES = 32, SOUND_OPENS = 70, SOUND_SHUTS = 72, FIRST_STOREY = 1000 };
    const int opens = by > 0, side = opens ? 1 : -1;
    struct short_vector way = {.x = by * side << 4};    /* that of the right half as it opens */
    press_is_used();
    play_sound(opens ? SOUND_OPENS : SOUND_SHUTS, &fixture_numbered(right)->place);
    short_vector_turn(fixture_numbered(right)->angles[1], &way);
    const int32_t x = (way.x >> 4) * side, z = (way.z >> 4) * side;
    for (int i = 0; i < FRAMES; i++) {
        if (g_press_goes_on) the_player()->flags |= FLAGS_OF_PRESS_USED;
        if (i < FRAMES - 1) {
            fixture_slide_texture(left, -side);
            fixture_slide_texture(right, -side);
        }
        struct solid *left_wall = wall_numbered(fixture_numbered(left)->solid);
        struct solid *right_wall = wall_numbered(fixture_numbered(right)->solid);
        right_wall->place.x += x;
        right_wall->place.z += z;
        left_wall->place.x -= x;
        left_wall->place.z -= z;
        solid_moved(right_wall);
        solid_moved(left_wall);
        process_sleep(1);
        wall_tests_forget();
        press_goes_on();
    }
    /* In the first area there are two stops. */
    if (g_lift_lamp < 2) g_lift_lamp = object_of(the_player())->place.y < FIRST_STOREY;
}

enum { DOOR_OPENS = 4, DOOR_SHUTS = -4 };

/* Opens the door for him, and shuts it once he has come in, or has gone out. If that takes him too long, it stays open: 1. */
static int lift_lets_him(int in) {
    enum { LOOKS = 15 };
    lift_door_move(lift_stop_now()->left, lift_stop_now()->right, DOOR_OPENS);
    for (int i = 0; i < LOOKS; i++) {
        if (lift_holds(the_player(), lift_stop_now()) == in) {
            lift_door_move(lift_stop_now()->left, lift_stop_now()->right, DOOR_SHUTS);
            return 0;
        }
        process_sleep(10);
    }
    return 1;
}

static void lift_says_no(ref text) {
    g_prompt = text;
    g_prompt_can_be_done = 0;
    g_prompt_frames = 2;
}

/* Is he at the button of a stop, and does it work? Then the cabin is there. */
static int lift_is_called(void) {
    for (int32_t i = 0; i < g_lift_stop_count; i++) {
        const struct lift_stop *stop = &g_lift_stops[i];
        if (!(lift_stop_now()->in_area & 1u << i)) continue;
        const struct point button = spot(stop->button);
        if (!player_is_near(&button)) continue;
        if (!(g_level_marks & WAREHOUSE_HAS_POWER)) {
            lift_says_no(ADDRESS(g_lift_no_power_text));
        } else if ((g_level_marks & stop->marks) != stop->marks) {
            lift_says_no(ADDRESS(g_lift_key_card_text));
        } else {
            g_prompt_can_be_done = 1;
            g_lift_at = ADDRESS(stop);
            g_lift_stop = i;
            g_buttons &= ~g_button_use;
            return 1;
        }
    }
    return 0;
}

/* Everything around the cabin is exchanged, and he stands in the same place of it as before. */
static void lift_go(int32_t to) {
    enum { SOUND_OF_LIFT = 71 };
    play_sound(SOUND_OF_LIFT, NULL);
    const struct point from = spot(lift_stop_now()->inside);
    const struct lift_stop *stop = AT(const struct lift_stop, g_lift_stop_table) + to;
    warehouse_area_enter(to < 2 ? 0 : to - 1);
    const struct point there = spot(stop->inside);
    camera_shake(SHAKE_RUMBLE, 0);
    struct point *place = &object_of(the_player())->place;
    place->x += there.x - from.x;
    place->z += there.z - from.z;
    place->y = there.y;
    object_place_to_fixed(object_of(the_player()));
    object_place_to_drawn(object_of(the_player()));
    camera_jump();
    g_lift_stop = to;
    g_lift_at = g_lift_stop_table + to * sizeof(struct lift_stop);
    process_sleep(60);
}

void lift_process(void) {
    int is_open = 0;
    g_lift_stop_table = ADDRESS(g_lift_stops);
    g_lift_stop_count = LIFT_STOPS;
    g_lift_at = ADDRESS(&g_lift_stops[g_kept.area]);
    for (;;) {
        if (is_open) {
            lift_door_move(lift_stop_now()->left, lift_stop_now()->right, DOOR_SHUTS);
            process_sleep(30);
            is_open = 0;
            continue;
        }
        if (lift_holds(the_player(), lift_stop_now())) {
            while (g_buttons & g_button_low_punch) process_sleep(1);
            int32_t to = lift_panel_ask(g_lift_goes_to, g_lift_stop);
            if (to != g_lift_stop) lift_go(to);
            is_open = lift_lets_him(0);
        } else if (lift_is_called()) {
            is_open = lift_lets_him(1);
        }
        process_sleep(1);
    }
}

/* ---- the panel in the cabin ------------------------------------------------------------------------------------------ */

int32_t lift_stop_above(int32_t now, uint32_t goes_to) {
    for (int32_t stop = now + 1; stop < 32; stop++)
        if (goes_to & 1u << stop) return stop;
    return now;
}

int32_t lift_stop_below(int32_t now, uint32_t goes_to) {
    for (int32_t stop = now - 1; stop >= 0; stop--)
        if (goes_to & 1u << stop) return stop;
    return now;
}

static void lift_choose(int32_t stop) {
    if (stop != g_lift_chosen) play_sound(SOUND_MENU_MOVES, NULL);
    g_lift_chosen = stop;
}

CHECK_WITH(lift_panel_ask, "goes_to=17", "now=4")
int32_t lift_panel_ask(uint32_t goes_to, int32_t now) {
    press_is_used();
    the_player()->flags2 |= FLAG2_LED;
    cue_stand_still(object_of(the_player()), 0, 0);
    g_lift_panel_goes_to = goes_to;
    the_player()->flags2 &= ~(FLAG2_FIRES | FLAG2_FIRED);
    struct object *panel = object_new(128);
    panel->id = LIFT_PANEL_OBJECT;
    panel->draws_as = panel->draw = FUNCTION(lift_panel_draw);
    object_add(panel);
    g_lift_chosen = now;
    for (;;) {
        the_player()->flags2 &= ~(FLAG2_FIRES | FLAG2_FIRED);
        if (g_press_goes_on) the_player()->flags |= FLAGS_OF_PRESS_USED;
        if (g_pressed & BUTTON_UP) lift_choose(lift_stop_above(g_lift_chosen, goes_to));
        if (g_pressed & BUTTON_DOWN) lift_choose(lift_stop_below(g_lift_chosen, goes_to));
        if (g_buttons & BUTTON_CROSS) break;
        process_sleep(1);
        press_goes_on();
    }
    play_sound(SOUND_MENU_CHOSEN, NULL);
    objects_free(LIFT_PANEL_OBJECT);
    g_lift_lamp = g_lift_chosen;
    the_player()->flags2 &= ~FLAG2_LED;
    the_player()->flags |= FLAGS_OF_PRESS_USED | FLAG_CAN_ACT;
    return g_lift_chosen;
}

static void panel_draw_piece(int32_t texture, int32_t x, int32_t y) {
    ref packet = ADDRESS(packet_new());
    flat_texture_draw(packet, texture, texture, &x, &y, 128, 128, 128, order_entry(0));
}

/* What is drawn first lies on top. */
void lift_panel_draw(struct object *object) {
    enum { ARROW, PANEL, FIRST_LAMP };                  /* the textures of "elev": a lamp has a number on it */
    enum { LEFT = 30, TOP = 45, A_ROW = 14 };
    (void)object;
    texture_find("elev", &g_lift_panel_first_texture, &g_lift_panel_first_palette);
    const uint16_t first_texture = g_first_texture, first_palette = g_first_palette;
    g_first_texture = g_lift_panel_first_texture;
    g_first_palette = g_lift_panel_first_palette;
    const uint32_t lamp = g_lift_lamp, chosen = g_lift_chosen;
    if (lamp < LIFT_STOPS) panel_draw_piece(FIRST_LAMP + lamp, LEFT + 19, TOP + A_ROW * (LIFT_STOPS - lamp));
    panel_draw_piece(ARROW, LEFT + 42, TOP + 2 + (chosen < LIFT_STOPS ? A_ROW * (LIFT_STOPS - chosen) : 0));
    panel_draw_piece(PANEL, LEFT, TOP);
    g_first_texture = first_texture;
    g_first_palette = first_palette;
}

/* ---- what is left over ----------------------------------------------------------------------------------------------- */

void key_card_mark(void) { g_level_marks |= WAREHOUSE_HAS_KEY_CARD; }

void sleep_for_ever_process(void) {
    for (;;) process_sleep(64);
}

void go_to_area_2_process(void) {
    process_sleep(15);
    warehouse_area_enter(2);
    object_of(the_player())->place = (struct point){2145, -2048, -2965};
    object_place_to_fixed(object_of(the_player()));
    object_place_to_drawn(object_of(the_player()));
}

int32_t fixture_texture(int32_t fixture) {
    return AT(const struct level_face, fixture_numbered(fixture)->faces)->uv_1 + g_level_first_texture;
}

void process_list_add(void) {
    struct object *object = object_new(128);
    if (!object) return;
    object->id = PROCESS_LIST_OBJECT;
    object->draws_as = object->draw = FUNCTION(process_list_draw);
    object_add(object);
}

/* The id of each, how long it had the CPU when it ran last, and the longest that it ever had it */
void process_list_draw(struct object *object) {
    enum { LEFT = 350, TOP = 32, LINE = 10 };
    int32_t y = TOP;
    (void)object;
    g_text_cell_width = g_text_cell_height = 8;
    g_text_letter_width = 9;
    g_text_line_height = LINE;
    g_text_space_width = 4;
    g_text_red = g_text_green = g_text_blue = 255;
    g_text_texture = g_first_texture + 1;
    g_text_palette = g_first_palette + 1;
    for (ref at = g_processes; at; at = AT(const struct process, at)->next, y += LINE) {
        const struct process *process = AT(const struct process, at);
        char line[256];
        sprintf(line, "[%04x]=%03d  %03d\n", process->id, process->took, process->longest);
        g_text_x = g_text_left = LEFT;
        g_text_y = y;
        text_draw_fixed(line);
    }
}

void flicker_start(int32_t percent, int32_t frames) {
    process_start_with(FLICKER_PROCESS, FUNCTION(flicker_process), SMALL_STACK, percent, frames, 0, 0);
}

void flicker_process(int32_t percent, int32_t frames) {
    const uint32_t drawn = g_drawn_ids;
    for (; frames; frames--) {
        g_drawn_ids = random_up_to(100) <= percent ? 0 : drawn;
        process_sleep(1);
    }
    g_drawn_ids = drawn;
}

static struct rect place_in_video_memory(int32_t texture) {
    const struct texture *it = &g_textures[texture];
    return (struct rect){it->x, it->y, it->widths, it->height};
}

void cylinder_texture_process(void) {
    enum { FIRST_FRAME = 80, FRAMES = 8 };
    int16_t cylinder, effects, palette;
    texture_find("cyl_r", &cylinder, &palette);
    texture_find("fxmaps", &effects, &palette);
    const struct rect to = place_in_video_memory(cylinder);
    for (int32_t frame = FRAMES - 1;; frame = frame ? frame - 1 : FRAMES - 1) {
        const struct rect from = place_in_video_memory(effects + FIRST_FRAME + frame);
        MoveImage(&from, to.x, to.y);
        process_sleep(2);
    }
}

/* Each dot gets the mean of the four that touch its corners, and all of it goes up by a row. New heat comes in at the bottom. */
void fire_texture_process(int32_t unused, int32_t texture) {
    enum { FRAMES = 64, SIZE_OF_SIDE = 32, EMBERS = 20, SPARKS = 46 };
    (void)unused;
    const struct rect place = place_in_video_memory(texture);
    uint8_t *pictures[2];
    for (int i = 0; i < 2; i++) pictures[i] = heap_allocate_kept(SIZE_OF_SIDE * SIZE_OF_SIDE);
    for (int i = 0; i < 2; i++) memset(pictures[i], 0, SIZE_OF_SIDE * SIZE_OF_SIDE);
    for (int frame = 0; frame < FRAMES; frame++) {
        uint8_t *from = pictures[frame & 1], *to = pictures[~frame & 1];
        for (int row = 1; row < SIZE_OF_SIDE - 1; row++)
            for (int column = 0; column < SIZE_OF_SIDE - 2; column++) {
                uint8_t *dot = from + row * SIZE_OF_SIDE + column;
                const uint8_t *above = dot - SIZE_OF_SIDE, *below = dot + SIZE_OF_SIDE;
                *dot = (above[-1] + above[1] + below[-1] + below[1]) >> 2;
                to[(row - 1) * SIZE_OF_SIDE + column] = *dot;
            }
        uint8_t *bottom = from + (SIZE_OF_SIDE - 1) * SIZE_OF_SIDE;
        memset(bottom, EMBERS, SIZE_OF_SIDE);
        for (int i = 0; i < 3; i++) memset(bottom + random_up_to(SIZE_OF_SIDE - 3), SPARKS, 3);
        LoadImage(&place, ADDRESS(to));
        process_sleep(1);
    }
}
