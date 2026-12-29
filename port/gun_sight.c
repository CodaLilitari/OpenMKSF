/* Through Jax's own eyes: how he turns his head, sees things nearer and shoots at whom he looks at; and the sight that is drawn
 * over the picture.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "gun_sight.h"

#include <stdio.h>
#include <stdlib.h>

#include "controllers.h"
#include "enemy_presence.h"
#include "flat_drawing.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "lengths_and_blends.h"
#include "limb_places.h"
#include "objects.h"
#include "packets.h"
#include "process.h"
#include "shooting.h"
#include "text_fonts.h"
#include "vector_math.h"
#include "walls_and_floors.h"

enum { FRAMES_TO_LOOK = 14 };                           /* so long the camera takes to come to his eyes */

static struct object *sight(void) { return AT(struct object, g_sight); }

/* He has a weapon in his hand, or will have it there in a moment. */
static int is_armed(const struct character *character) { return character->weapon_in_hand || character->weapon_wanted; }

/* ---- beginning and ending -------------------------------------------------------------------------------------------- */

static void eyes_find(const struct character *character) {
    enum { EYE_HEIGHT = 256 };
    const struct point *feet = &object_of(character)->place;
    g_look_eyes = (struct point){feet->x, feet->y - EYE_HEIGHT, feet->z};
}

/* A place behind his eyes, or nearer to them if a wall is there: gives 1 then. */
static int32_t place_behind_eyes(int32_t to_side, int32_t pitch, int32_t yaw, struct vector *place) {
    enum { BEHIND = 60, OFF_WALLS = 90 };
    struct short_vector way = {to_side, 0, -BEHIND, 0};
    short_vector_turn_both(pitch, yaw, &way);
    place->x = g_look_eyes.x + way.x;
    place->y = g_look_eyes.y + way.y;
    place->z = g_look_eyes.z + way.z;
    return walls_keep_off(place, &g_look_eyes, place, OFF_WALLS);
}

void look_begin(struct character *character) {
    enum { SOUND = 225 };
    character->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK);
    character->flags2 &= ~FLAG2_AIMS;
    objects_free(SIGHT_OBJECT);
    processes_end(SIGHT_CLOSE_PROCESS);
    character->flags2 |= FLAG2_LOOKS;
    eyes_find(character);
    g_look_frames = g_look_turning = g_look_tilting = g_look_tilt = 0;
    g_look_angle = object_of(character)->angles[1];
    place_behind_eyes(0, 0, g_look_angle, &g_look_camera);

    g_look_leans_to = g_look_lean = 0;
    g_look_zoom = g_look_zoom_shown = g_look_zoom_wanted = g_look_farthest = LOOK_PLAIN;
    g_look_magnifies = 4096;
    g_camera_mode = CAMERA_LOOKS;
    /* Weapon 0 is his fists, which he always has: so nobody has ever heard this. */
    if (!(the_player()->weapons & 1)) play_sound(SOUND, &object_of(the_player())->place);
    struct object *opens = sight_new();
    if (!opens) return;
    opens->id = SIGHT_OBJECT;
    object_add(opens);
}

void look_end(struct character *character) {
    process_start(SIGHT_CLOSE_PROCESS, FUNCTION(sight_close_process), 124);
    g_camera_mode = CAMERA_FOLLOWS;
    character->flags2 &= ~FLAG2_LOOKS;
    g_look_frames = 0;
    g_look_zoom_shown = g_look_zoom_wanted = LOOK_PLAIN;
    SetGeomScreen(LOOK_PLAIN / 2);
    g_look_zoom = LOOK_PLAIN;
    if (!is_armed(the_player())) object_of(character)->flags &= ~OBJECT_HIDDEN;
    object_of(character)->angles[1] = g_look_angle;
}

static int may_look(const struct character *character) {
    return character->mode == MODE_GROUND && (character->flags & FLAG_CAN_ACT || character->flags2 & FLAG2_LOOKS) &&
           character->health > 0 && character->state != STATE_THROWN && !character->reaction;
}

void look_control(struct character *character) {
    enum { FRAMES_TO_PRESS = 4 };
    eyes_find(character);
    if (!may_look(character)) {
        character->flags2 &= ~(FLAG2_MAY_LOOK | FLAG2_WANTS_LOOK);
        g_look_button_frames = 0;
        return;
    }
    character->flags2 |= FLAG2_MAY_LOOK;
    if (!(g_buttons & g_button_look)) {
        character->flags2 &= ~FLAG2_WANTS_LOOK;
        g_look_button_frames = 0;
    } else if (character->flags2 & FLAG2_LOOKS) {
        character->flags2 |= FLAG2_WANTS_LOOK;
        character->state = STATE_STANDS;
        character->flags &= ~(FLAG_BLOCKS | FLAGS_OF_BLOWS);
        look_around(character);
    } else if (g_look_button_frames) {
        if (--g_look_button_frames == 0) character->flags2 |= FLAG2_WANTS_LOOK;
    } else if (!(character->flags2 & FLAG2_WANTS_LOOK)) {
        g_look_button_frames = FRAMES_TO_PRESS;
    }
}

/* ---- whom he shoots at ----------------------------------------------------------------------------------------------- */

int32_t look_at_head(void) {
    enum { ABOVE_NECK = 20, MIDDLE_X = 256, MIDDLE_Y = 120, MOST_POINTS = 75 };
    if (the_player()->weapon != WEAPON_SNIPER_RIFLE) return 0;
    for (struct character *who = AT(struct character, g_characters); who; who = AT(struct character, who->next)) {
        if (is_player(who) || who->health <= 0) continue;
        limbs_locate(object_of(who), 1, LIMB_HEAD, -1);
        const struct point *neck = &AT(struct part, object_of(who)->limbs[LIMB_HEAD])->spot_found;
        struct short_vector head = {neck->x, neck->y - ABOVE_NECK, neck->z, 0};
        if (line_blocked(&g_camera.place, neck)) continue;

        uint32_t shown;
        int32_t depth_cue, flags;
        gte_load_matrix(&g_view);
        int32_t distance = RotTransPers(&head, &shown, &depth_cue, &flags) * 4;
        /* It should go on with the next one. As it is, somebody behind Jax saves the heads of all who follow on the list. */
        if (distance <= 0) return 0;
        int32_t x = (int16_t)shown, y = (int16_t)(shown >> 16), radius = g_look_magnifies / distance;
        if (radius > MOST_POINTS) radius = MOST_POINTS;
        if (abs(x - MIDDLE_X) > radius || abs(y - MIDDLE_Y) > radius) continue;
        if (g_buttons & g_button_fire) player_shoot_at(who);
        return 1;
    }
    return 0;
}

/* Is what he aims at, the middle of the picture, within somebody? He is as high as the eyes are, and half as wide as his radius
 * says to either side; a little beside him counts, too. */
static int is_in_middle(const struct object *object, const struct matrix *view) {
    enum { FARTHEST = 4095, BESIDE = 5, HEIGHT = 256, ABOVE_AND_BELOW = 20 };
    struct vector place;
    ApplyMatrixLV(view, (const struct vector *)&object->place, &place);
    int32_t distance = place.z + view->t[2];
    if (distance < 1 || distance > FARTHEST) return 0;
    int32_t across = ((place.x + view->t[0]) << 12) / distance, feet = ((place.y + view->t[1]) << 12) / distance;
    int32_t half_width = ((object->radius << 11) + (BESIDE << 12)) / distance, height = (HEIGHT << 12) / distance;
    return -half_width < across && across < half_width && -ABOVE_AND_BELOW < feet && feet < height + ABOVE_AND_BELOW;
}

void look_shoot(struct character *character) {
    struct matrix view, direction;
    struct vector origin = {-g_camera.place.x, -(g_camera.place.y + g_camera_shake), -g_camera.place.z, 0};
    struct short_vector ahead = {0, 0, 100, 0};
    matrix_for_view(g_camera.angles, &view);
    ApplyMatrixLV(&view, &origin, (struct vector *)view.t);
    if (!character->weapon_in_hand || character->weapon_in_hand != character->weapon_wanted) return;
    if (!(g_buttons & g_button_fire)) return;
    RotMatrixYXZ((const struct short_vector *)g_camera.angles, &direction);
    ApplyMatrixSV(&direction, &ahead, &ahead);
    for (struct character *who = AT(struct character, g_characters); who; who = AT(struct character, who->next)) {
        if (who == character || who->health <= 0 || !is_in_middle(object_of(who), &view)) continue;
        limbs_locate(object_of(who), 1, LIMB_CHEST, -1);
        if (line_blocked(&g_camera.place, &AT(struct part, object_of(who)->limbs[LIMB_CHEST])->spot_found)) continue;
        player_shoot_at(who);
        return;
    }
    player_shoot_ahead(&g_camera.place, &ahead);
}

/* ---- looking around -------------------------------------------------------------------------------------------------- */

/* It opens by fits and starts. */
static void sight_opens(void) {
    int32_t phase = g_ticks & 7;
    sight()->place.x += phase == 0 || phase == 2 || phase == 4 ? 4 : 8;
    if (sight()->place.y < 42) sight()->place.y += 3;
}

/* If he leaned out and a wall is in the way, he comes back. But he never leans. */
static void lean_less(const struct vector *camera) {
    enum { STEP = 6 << 12 };
    int32_t x = camera->x - g_look_eyes.x, z = camera->z - g_look_eyes.z;
    int32_t room = SquareRoot0(x * x + z * z), wanted = SquareRoot0(g_look_leans_to * g_look_leans_to);
    if (room - wanted >= 0) return;
    if (g_look_leans_to > 0) g_look_leans_to -= STEP;
    if (g_look_leans_to < 0) g_look_leans_to += STEP;
}

static void camera_goes_with_eyes(void) {
    struct vector camera = {0, 0, 0, 0};
    g_look_lean = blend_numbers_to_the_end(g_look_lean, g_look_leans_to, 50);
    if (place_behind_eyes(g_look_lean >> 12, g_look_tilt >> 2, g_look_angle, &camera)) lean_less(&camera);
    g_look_camera.x = camera.x;
    g_look_camera.y = camera.y;
    g_look_camera.z = camera.z;
}

/* What is straight ahead: there he aims, and as far as that is he can bring things nearer. */
static void look_ahead(const struct matrix *direction) {
    struct character *player = the_player();
    struct point met = {0, 0, 0};                       /* where nothing is, the original has something random */
    g_look_farthest = LOOK_FARTHEST;
    if (look_meets(&g_look_eyes, LOOK_FARTHEST, direction, &met)) {
        int32_t x = met.x - g_look_camera.x, y = met.y - g_look_camera.y, z = met.z - g_look_camera.z;
        int32_t distance = SquareRoot0(x * x + y * y + z * z);
        g_look_farthest = distance > LOOK_PLAIN ? distance : LOOK_PLAIN;
    }
    if (!is_armed(player) || !(g_weapon_kinds[player->weapon].flags & WEAPON_HAS_SCOPE)) g_look_farthest = LOOK_PLAIN;
    player->aim = met;
}

static void look_nearer(void) {
    enum { NEARER = 4218, FARTHER = 3891 };             /* 4096 for 1 */
    if (g_buttons & g_button_high_kick) g_look_zoom_wanted = g_look_zoom_wanted * NEARER >> 12;
    else if (g_buttons & g_button_low_punch) g_look_zoom_wanted = g_look_zoom_wanted * FARTHER >> 12;
    if (g_look_zoom_wanted > g_look_farthest) g_look_zoom_wanted = g_look_farthest;
    else if (g_look_zoom_wanted < LOOK_PLAIN) g_look_zoom_wanted = LOOK_PLAIN;
    g_look_magnifies = (g_look_zoom_wanted << 12) / LOOK_PLAIN;
}

/* The head follows the stick little by little, and turns slower the nearer he sees things. */
static int32_t turned_by_stick(int32_t turning, int32_t stick) {
    int32_t wanted = (stick << 12) / g_look_magnifies;
    if (wanted > 0) return blend_numbers_to_the_end(turning, wanted >> 7, 45);
    return -blend_numbers_to_the_end(-turning, -wanted >> 7, 45);
}

static void look_turn(void) {
    enum { LOWEST = -568, HIGHEST = 685 };              /* 50 degrees down and 60 up */
    int32_t to_side = 0, up = 0;
    if (g_stick_step) {
        to_side = rcos(g_stick_angle_rounded);
        up = -rsin(g_stick_angle_rounded);              /* as in an aircraft: pushed ahead, it makes him look down */
    }
    g_look_zoom = g_look_zoom_shown = (g_look_zoom * 7 + g_look_zoom_wanted) >> 3;
    g_look_turning = turned_by_stick(g_look_turning, to_side);
    g_look_tilting = turned_by_stick(g_look_tilting, up);
    g_look_angle = (g_look_angle + g_look_turning) & 4095;
    g_look_tilt = ((g_look_tilt + g_look_tilting + 2048) & 4095) - 2048;
    if (g_look_tilt < LOWEST) g_look_tilt = LOWEST;
    if (g_look_tilt > HIGHEST) g_look_tilt = HIGHEST;
}

void look_around(struct character *character) {
    sight_opens();
    if (g_look_frames < FRAMES_TO_LOOK) {
        g_look_on_head = 0;
        g_look_frames++;
        return;
    }
    g_look_on_head = look_at_head();
    if (!g_look_on_head) look_shoot(character);
    struct short_vector angles = {g_look_tilt, g_look_angle, 0, 0};
    struct matrix direction;
    RotMatrixYXZ_gte(&angles, &direction);
    camera_goes_with_eyes();
    look_ahead(&direction);
    look_nearer();
    look_turn();
}

void look_move_camera(void) {
    enum { FRAMES_TO_HIDE = 5 };                        /* then the camera is so near that he would be in the way */
    struct character *player = the_player();
    if (player->weapon_in_hand) object_of(player)->flags |= OBJECT_HIDDEN;
    if (g_look_frames >= FRAMES_TO_LOOK) {
        g_camera.place = (struct point){g_look_camera.x, g_look_camera.y, g_look_camera.z};
    } else {
        if (g_look_frames >= FRAMES_TO_HIDE) object_of(player)->flags |= OBJECT_HIDDEN;
        g_camera.place.x = blend_numbers_to_the_end(g_camera.place.x, g_look_camera.x, 70);
        g_camera.place.y = blend_numbers_to_the_end(g_camera.place.y, g_look_camera.y, 70);
        g_camera.place.z = blend_numbers_to_the_end(g_camera.place.z, g_look_camera.z, 70);
    }
    if (g_look_frames <= FRAMES_TO_LOOK) enemies_must_look(1);  /* always, since it does not count any further */
    g_camera.angles[0] = g_look_tilt;
    g_camera.angles[1] = g_look_angle;
    g_camera.angles[2] = 0;
    SetGeomScreen(g_look_zoom >> 1);
}

/* ---- lines and bars -------------------------------------------------------------------------------------------------- */

void sight_draw_stroke(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, int32_t g, int32_t b) {
    struct line_f2 *line = packet_new();
    PACKET_BEGIN(line, LINE_F2);
    line->x0 = x0, line->y0 = y0;
    line->x1 = x1, line->y1 = y1;
    line->r = r, line->g = g, line->b = b;
    packet_hang(line, order_entry(0));
}

void sight_draw_bar(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, int32_t g, int32_t b) {
    struct poly_f4 *bar = packet_new();
    PACKET_BEGIN(bar, POLY_F4);
    PACKET_RECTANGLE(bar, x0, y0, x1, y1);
    bar->r = r, bar->g = g, bar->b = b;
    packet_hang(bar, order_entry(0));
}

void sight_darken(int32_t left, int32_t right, int32_t top, int32_t bottom) {
    enum { DARKER_BY = 100 };
    struct poly_f4 *shade = packet_new();
    PACKET_BEGIN(shade, POLY_F4);
    PACKET_RECTANGLE(shade, left, top, right, bottom);
    shade->r = shade->g = shade->b = DARKER_BY;
    SetSemiTrans((struct poly_f3 *)shade, 1);
    packet_hang(shade, order_entry(0));
}

/* Goes from one number so far towards another and stops there. */
static int32_t gone_towards(int32_t from, int32_t to, int32_t way) {
    if (from < to) return from + way < to ? from + way : to;
    return from - way > to ? from - way : to;
}

void sight_draw_line(const struct sight_line *line, int32_t time) {
    int32_t frames = time - line->begins, way = frames * line->speed;
    if (frames <= 0) return;
    int32_t x = gone_towards(line->x0, line->x1, way), y = gone_towards(line->y0, line->y1, way);
    switch (line->kind) {
        case SIGHT_LINE_ACROSS: sight_draw_stroke(line->x0, line->y0, x, line->y0, line->r, line->g, line->b); break;
        case SIGHT_LINE_DOWN: sight_draw_stroke(line->x0, line->y0, line->x0, y, line->r, line->g, line->b); break;
        case SIGHT_BAR_ACROSS: sight_draw_bar(line->x0, line->y0, x, line->y1, line->r, line->g, line->b); break;
        case SIGHT_BAR_DOWN: sight_draw_bar(line->x0, line->y0, line->x1, y, line->r, line->g, line->b); break;
    }
}

void sight_draw_lines(const struct sight_line *lines, int32_t time) {
    for (const struct sight_line *line = lines; line->kind >= 0; line++) sight_draw_line(line, time);
}

/* The sides of a frame around the middle of the picture, which lies between its points */
struct sides { int32_t left, right, top, bottom; };
static struct sides sides_of(int32_t width, int32_t height) {
    return (struct sides){255 - (width >> 1), 256 + (width >> 1), 119 - (height >> 1), 120 + (height >> 1)};
}

void sight_draw_frame(int32_t width, int32_t height, int32_t r, int32_t g, int32_t b) {
    struct sides at = sides_of(width, height);
    sight_draw_stroke(at.left, at.top, at.right, at.top, r, g, b);
    sight_draw_stroke(at.left, at.bottom, at.right, at.bottom, r, g, b);
    sight_draw_stroke(at.left, at.top, at.left, at.bottom, r, g, b);
    sight_draw_stroke(at.right, at.top, at.right, at.bottom, r, g, b);
}

void sight_draw_corners(int32_t width, int32_t height, int32_t across, int32_t down, int32_t r, int32_t g, int32_t b) {
    struct sides at = sides_of(width, height);
    int32_t from_left = at.left - 1 + across, from_right = at.right + 1 - across;
    int32_t from_top = at.top - 1 + down, from_bottom = at.bottom + 1 - down;
    sight_draw_stroke(at.left, at.top, from_left, at.top, r, g, b);
    sight_draw_stroke(at.right, at.top, from_right, at.top, r, g, b);
    sight_draw_stroke(at.left, at.bottom, from_left, at.bottom, r, g, b);
    sight_draw_stroke(at.right, at.bottom, from_right, at.bottom, r, g, b);
    sight_draw_stroke(at.left, at.top, at.left, from_top, r, g, b);
    sight_draw_stroke(at.right, at.top, at.right, from_top, r, g, b);
    sight_draw_stroke(at.left, at.bottom, at.left, from_bottom, r, g, b);
    sight_draw_stroke(at.right, at.bottom, at.right, from_bottom, r, g, b);
}

/* ---- the sight ------------------------------------------------------------------------------------------------------- */

enum { GREEN = 200, MIDDLE = 120 };

struct object *sight_new(void) {
    struct object *object = object_new(SIGHT_BYTES);
    if (!object) {
        fault(222);
        return NULL;
    }
    object->place.x = 0;
    object->place.y = 10;
    object->draw = object->draws_as = FUNCTION(sight_draw);
    g_sight = ADDRESS(object);
    return object;
}

void sight_close_process(void) {
    enum { OPEN = 45, STEP = 9 };
    if (sight()->place.x > OPEN) sight()->place.x = OPEN;
    while (sight()->place.x > STEP) {
        sight()->place.x -= STEP;
        enemies_must_look(1);
        process_sleep(1);
    }
    g_look_on_head = 0;
    objects_free(SIGHT_OBJECT);
    object_of(the_player())->flags &= ~OBJECT_HIDDEN;
    process_end();
}

static void mark_draw(int32_t from, int32_t to, int32_t y, int32_t green) { sight_draw_stroke(from, y, to, y, 0, green, 0); }

static void text_at(int32_t x) {
    g_text_x = g_text_left = x;
    g_text_y = MIDDLE - 4;
}

static void numbers_begin(void) {
    g_text_cell_width = g_text_cell_height = 8;
    g_text_letter_width = 9;
    g_text_line_height = 10;
    g_text_space_width = 4;
    g_text_red = g_text_blue = 0;
    g_text_green = GREEN;
    g_text_texture = g_first_texture + 1;
    g_text_palette = g_first_palette + 1;
}

/* On the left: how far he looks up or down, in degrees, and a scale that moves past it, with two points for each of them */
static void tilt_draw(void) {
    char text[16];
    int32_t degrees = g_look_tilt * 720 >> 13, points = g_look_tilt * 720 >> 12;
    text_at(20);
    text_draw_fixed(g_look_tilt < 0 ? "-" : " ");
    text_at(29);
    sprintf(text, "%03d", degrees < 0 ? -degrees : degrees);
    text_draw_fixed(text);
    while (points < 0) points += 20;
    for (int32_t y = 40 + points % 20; y <= 210; y += 20) {
        if (y >= 50) mark_draw(85, 90, y - 10, GREEN);
        if (y <= 200) mark_draw(85, 95, y, GREEN);
    }
}

/* On the right: how large he sees things, in per cent, and marks that draw together the nearer they are, the outer ones thicker
 * and brighter. A per cent sign was meant to follow the number, but it was written in a way that shows nothing. */
static void zoom_draw(void) {
    enum { MOST = 999, FARTHEST_MARK = 80 };
    char text[16];
    int32_t per_cent = g_look_zoom_shown >> 1;
    if (per_cent > MOST) per_cent = MOST;
    sprintf(text, "%03d", per_cent);
    text_at(457);
    if (sight()->place.x > 40) text_draw_fixed(text);
    for (int32_t off = 280000 / (per_cent * 4 - 300); off > 0; off = off * 3 >> 2) {
        int32_t lines = off >= FARTHEST_MARK ? 0 : off > 50 ? 3 : off > 20 ? 2 : 1;
        for (int32_t i = 0; i < lines; i++) {
            mark_draw(434, 440, MIDDLE - off + i, 140 + off);
            mark_draw(434, 440, MIDDLE + off - i, 140 + off);
        }
    }
    mark_draw(434, 440, MIDDLE, GREEN);
}

/* What lies outside of it is darker. */
static void surroundings_darken(int32_t width, int32_t height) {
    enum { SUBTRACT = 2, RIGHT = 511, BOTTOM = 239 };
    int32_t left = 256 - (width >> 1), right = 256 + (width >> 1), top = MIDDLE - (height >> 1), bottom = MIDDLE + (height >> 1);
    sight_darken(0, RIGHT, 0, top);
    sight_darken(0, RIGHT, bottom, BOTTOM);
    sight_darken(0, left, top, bottom);
    sight_darken(right, RIGHT, top, bottom);
    struct draw_mode *mode = packet_new();
    SetDrawMode(mode, 1, 1, GetTPage(0, SUBTRACT, 0, 0));
    packet_hang(mode, order_entry(0));
}

/* First the frame opens, then the cross in its middle, and at last there are the scales. */
CHECK_WITH(sight_draw, "g_look_zoom_shown=2010")
void sight_draw(struct object *object) {
    enum { WIDEST = 260, LOWEST = 12, HIGHEST = 160, LARGEST_CROSS = 20 };
    (void)object;
    if (!is_armed(the_player())) return;
    int32_t opened = sight()->place.x, width = opened * 24 + 10, height = (opened - 12) * 14 + 10;
    if (width > WIDEST) width = WIDEST;
    if (height < LOWEST) height = LOWEST;
    if (height > HIGHEST) height = HIGHEST;
    sight_draw_frame(width, height, 0, GREEN, 0);
    sight_draw_corners(width + 4, height + 2, 24, 14, 0, GREEN, 0);
    sight_draw_corners(width + 2, height + 2, 22, 14, 0, GREEN, 0);
    sight_draw_corners(width - 2, height - 2, 22, 12, 0, GREEN, 0);
    sight_draw_lines(g_sight_lines, opened);
    surroundings_darken(width, height);
    if (opened > 17) {
        int32_t size = (opened - 17) * 4;
        if (size > LARGEST_CROSS) size = LARGEST_CROSS;
        sight_draw_corners(size + 14, size + 2, 8, 20, 0, GREEN, 0);
        sight_draw_corners(size + 16, size + 4, 9, 20, 0, GREEN, 0);
    }
    if (opened > 30) {
        numbers_begin();
        tilt_draw();
        zoom_draw();
    }
}
