/* The controllers: reading them, what their buttons are for, and how the first one shakes.
 *
 * The library writes what a controller says into g_pads by itself, 60 times a second, and takes the speeds of the motors from
 * g_motors. The second controller has buttons as well, but nothing in the game is for them any more.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "controllers.h"

#include "frame_timing.h"
#include "game_loop.h"
#include "inventory.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "process.h"

void controllers_start(void) {
    PadInitDirect(ADDRESS(&g_pads[0]), ADDRESS(&g_pads[1]));
    PadSetAct(0, ADDRESS(g_motors), sizeof g_motors);
    g_motors[0] = g_motors[1] = 0;
    PadSetActAlign(0, ADDRESS(g_motor_settings));
    PadStartCom();
    g_buttons = g_buttons_read = 0;
    g_presses_first = g_presses_end = 0;
    g_pressed_this_tick = 0;
    g_no_pad = 1;
    vibration_reset();

    /* the same as button_actions_reset and button_actions_use make it */
    g_button_low_punch = g_button_hold = g_button_use = BUTTON_CROSS;
    g_button_high_punch = g_button_fire = BUTTON_SQUARE;
    g_button_high_kick = BUTTON_TRIANGLE;
    g_button_low_kick = BUTTON_CIRCLE;
    g_button_look = BUTTON_L1;
    g_button_weapon = BUTTON_L2;
    g_button_block = BUTTON_R1;
    g_button_turbo = BUTTON_R2;
    g_button_style = g_button_walk = g_button_walk_2 = 0;
}

void controllers_stop(void) { PadStop(); }

/* ---- reading them ------------------------------------------------------------------------------------------------ */

static uint32_t buttons_down(const struct pad_data *pad) { return ~(uint32_t)(pad->buttons_low | pad->buttons_high << 8); }

static void stick_from_buttons(void) {
    int32_t angle = g_directions[(g_buttons_read & BUTTONS_DIRECTIONS) >> 12];
    g_stick_distance = angle == -1 ? 0 : 255;
    g_stick_angle = angle == -1 ? 0 : angle;
}

static void stick_from(uint8_t x, uint8_t y, int32_t *angle, int32_t *distance) {
    int32_t right = x - 128, down = y - 128;
    *angle = ratan2(-down, right);
    *distance = SquareRoot0(down * down + right * right);
}

/* So that one can use the stick in menus. Up and down have to be met better than left and right, and between two directions there
 * is nothing. */
static uint32_t buttons_from_stick(void) {
    int32_t angle = g_stick_angle;
    uint32_t buttons = 0;
    if (g_stick_distance <= 100) return 0;
    if (angle > 624 && angle < 1280) buttons |= BUTTON_UP;
    if (angle < -624 && angle > -1280) buttons |= BUTTON_DOWN;
    if (angle < 512 && angle > -512) buttons |= BUTTON_RIGHT;
    if (angle > 1536 || angle < -1536) buttons |= BUTTON_LEFT;
    return buttons;
}

static void first_controller_read(void) {
    const struct pad_data *pad = &g_pads[0];
    int kind = pad->type >> 4;
    if (pad->failed || (kind != PAD_DIGITAL && kind != PAD_ANALOG && kind != PAD_ANALOG_JOYSTICK)) return;
    g_no_pad = 0;
    g_buttons_read = buttons_down(pad);
    if (kind == PAD_DIGITAL || g_buttons_read & BUTTONS_DIRECTIONS) {
        stick_from_buttons();
    } else {
        stick_from(pad->left_x, pad->left_y, &g_stick_angle, &g_stick_distance);
        stick_from(pad->right_x, pad->right_y, &g_right_stick_angle, &g_right_stick_distance);
    }
    if (kind == PAD_ANALOG && !g_demo) g_buttons_read |= buttons_from_stick();
}

static void demo_go_on(void) {
    enum { ENDS_IT = 0xF8F0 };                                  /* any button but Select and the four at the back */
    uint32_t *buttons = AT(uint32_t, g_demo_buttons);
    switch (g_demo) {
    case DEMO_PLAYS:
        if (g_buttons_read & ENDS_IT) g_demo = DEMO_ENDS;
        g_buttons_read = buttons[g_demo_tick++];
        if (g_demo_tick >= DEMO_TICKS) g_demo = DEMO_ENDS;
        stick_from_buttons();
        break;
    case DEMO_RECORDS:
        buttons[g_demo_tick++] = g_buttons_read;
        if (g_demo_tick >= DEMO_TICKS) g_demo = DEMO_OFF;
        break;
    case DEMO_ENDS:
        g_buttons_read = 0;
        g_stick_angle = g_stick_distance = 0;
        g_demo_over = 1;
        break;
    }
}

static int32_t rounded_to(int32_t step, int32_t angle) { return (angle + step / 2) & -step; }

/* The stick as a direction in the world: up is away from the camera. */
static int32_t walk_angle(int32_t stick_angle) {
    int32_t angle = rounded_to(128, g_camera.angles[1] - stick_angle + 1024) & 4095;
    return angle < 2048 ? angle : angle - 4096;
}

static int32_t step_of(int32_t distance, int32_t walks_from) { return distance < walks_from ? 0 : distance < 120 ? 1 : 2; }

static void walk_where_the_stick_points(void) {
    g_stick_step = step_of(g_stick_distance, 90);
    g_stick_angle_rounded = rounded_to(g_stick_step == 2 ? 128 : 256, g_stick_angle);
    g_stick_angle_fine = rounded_to(128, g_stick_angle);
    g_right_stick_step = g_right_stick_step_again = step_of(g_right_stick_distance, 60);
    if (g_stick_step) g_walk_angle = walk_angle(g_stick_angle_rounded);
    g_walk_angle_fine = walk_angle(g_stick_angle_fine);
    g_walk_step = g_stick_step;
}

static uint32_t second_controller_read(void) {
    const struct pad_data *pad = &g_pads[1];
    int32_t state = PadGetState(1);
    int kind = pad->type >> 4;
    if (state != PAD_WITHOUT_SETTINGS && state != PAD_WITHOUT_ACTUATORS && state != PAD_READY) return 0;
    if (pad->failed || (kind != PAD_DIGITAL && kind != PAD_ANALOG)) return 0;
    return buttons_down(pad) << 16;
}

void controllers_read(void) {
    if (g_game_state == GAME_STOPPED) return;
    int32_t state = PadGetState(0);
    if (state == PAD_GONE) {
        if (g_game_state == GAME_PLAY && !g_demo && !g_pause) pause_game(PAUSE_MENU);
        g_buttons_read = 0;
    }
    if (state == PAD_GONE ? g_demo != 0 : state > 0 && state <= PAD_READY) {        /* The demo goes on without a controller. */
        first_controller_read();
        demo_go_on();
        walk_where_the_stick_points();
    } else if (state == PAD_GONE) {
        g_no_pad = 1;
        g_motors_unset = 1;
    }
    g_pad_connected = state != PAD_GONE;
    g_buttons_read &= 0xFFFF;
    g_buttons_read |= second_controller_read();

    uint32_t pressed = g_buttons_read & ~g_buttons;
    g_buttons = g_buttons_read;
    for (int32_t button = 0; pressed; button++, pressed >>= 1) {
        if (!(pressed & 1)) continue;
        g_presses[g_presses_end] = button;
        g_presses_end = (g_presses_end + 1) & 31;
    }
    g_pressed_this_tick = 0;
}

/* ---- what the buttons do ----------------------------------------------------------------------------------------- */

void button_actions_reset(void) {
    for (int i = 0; i < 8; i++) g_button_actions[i] = g_usual_button_actions[i];
}

uint32_t button_for_action(int32_t action) {
    for (int i = 0; i < 8; i++)
        if (g_button_actions[i] == action) return g_action_buttons[i];
    return 0;
}

void button_actions_use(void) {
    g_button_low_punch = g_button_hold = g_button_use = button_for_action(ACTION_LOW_PUNCH);
    g_button_high_punch = g_button_fire = button_for_action(ACTION_HIGH_PUNCH);
    g_button_high_kick = button_for_action(ACTION_HIGH_KICK);
    g_button_low_kick = button_for_action(ACTION_LOW_KICK);
    g_button_look = button_for_action(ACTION_LOOK);
    g_button_weapon = button_for_action(ACTION_WEAPON);
    g_button_block = button_for_action(ACTION_BLOCK);
    g_button_turbo = button_for_action(ACTION_TURBO);
    g_button_style = g_button_walk = g_button_walk_2 = 0;
}

/* ---- a process for each press ------------------------------------------------------------------------------------ */

/* They run in the order of the presses, before all others. What there is no room for waits for the next tick. */
void presses_start_processes(void) {
    if (g_game_state == GAME_STOPPED) return;
    g_running = ADDRESS(&g_processes);
    while (g_presses_first != g_presses_end) {
        int32_t button = g_presses[g_presses_first];
        if (g_press_processes[button]) {
            struct process *process = process_start_with(PRESS_PROCESS, g_press_processes[button], 124, button, 0, 0, 0);
            if (!process) return;
            g_running = ADDRESS(process);
        }
        g_presses_first = (g_presses_first + 1) & 31;
    }
}

void pressed_select(void) {
    int can_open = (!g_pause || g_pause == PAUSE_FOR_PAGE) && g_player && AT(struct character, g_player)->health > 0;
    if (g_game_state == GAME_PLAY && can_open) inventory_open();
    else if (g_game_state == GAME_MENU) inventory_close();
    process_end();
}

void pressed_start(void) {
    if (g_game_state != GAME_PLAY || g_leaving_level) process_end();            /* It does not come back from there. */
    if (!g_pause || g_pause == PAUSE_FOR_PAGE) pause_game(PAUSE_MENU);
    else process_end();
    process_end();
}

void pressed_select_2(void) {
    timing_page_next();
    process_end();
}

void pressed_l2(void) { process_end(); }
void pressed_r2(void) { process_end(); }
void pressed_l1(void) { process_end(); }
void pressed_r1(void) { process_end(); }
void pressed_triangle(void) { process_end(); }
void pressed_circle(void) { process_end(); }
void pressed_cross(void) { process_end(); }
void pressed_square(void) { process_end(); }
void pressed_l2_2(void) { process_end(); }
void pressed_r2_2(void) { process_end(); }
void pressed_l1_2(void) { process_end(); }
void pressed_r1_2(void) { process_end(); }
void pressed_triangle_2(void) { process_end(); }
void pressed_circle_2(void) { process_end(); }
void pressed_cross_2(void) { process_end(); }
void pressed_square_2(void) { process_end(); }
void pressed_start_2(void) { process_end(); }

/* ---- shaking ----------------------------------------------------------------------------------------------------- */

enum { WAVE_LAST = sizeof g_vibration_wave - 1 };

void vibration_back_to_wave(void) {
    g_large_next = ADDRESS(g_vibration_wave);
    g_small_next = 0;
    g_vibration_priority = 0;
}

static void wave_clear(void) {
    memset(g_vibration_wave, 0, WAVE_LAST);
    g_vibration_wave[WAVE_LAST] = VIBRATION_END;
}

void vibration_reset(void) {
    vibration_back_to_wave();
    wave_clear();
    g_wave_strength = 0;
    g_wave_step = 0;
    g_vibration_allowed = 1;
    g_motors_unset = 1;
}

/* g_wave_step stays. So the same wave does not come back until there was another one. */
void vibration_stop(void) {
    vibration_back_to_wave();
    wave_clear();
}

/* The library asks for the settings of the motors once a controller is there, and only then lets them turn. */
void vibration_tick(void) {
    if (!g_vibration_allowed || !g_vibration_on || g_demo) {
        vibration_back_to_wave();
        return;
    }
    if (g_no_pad || !PadChkVsync()) return;
    if (g_motors_unset) {
        g_motors[0] = g_motors[1] = 0;
        if (PadSetActAlign(0, ADDRESS(g_motor_settings))) g_motors_unset = 0;
        return;
    }
    int32_t state = PadGetState(0);
    int kind = g_pads[0].type >> 4, has_motors = !g_pads[0].failed && (kind == PAD_ANALOG_JOYSTICK || kind == PAD_ANALOG);
    if (state == PAD_READY || (state == PAD_WITHOUT_SETTINGS && has_motors)) vibration_next();
    else if (state == PAD_LOOKED_FOR) g_motors_unset = 1;
}

void vibration_on_vblank(void) { vibration_tick(); }

void vibration_next(void) {
    if (g_pause) {
        g_motors[0] = g_motors[1] = 0;
        return;
    }
    uint8_t large = *AT(uint8_t, g_large_next++), small = 0;
    if (large == VIBRATION_END) {
        vibration_back_to_wave();
        large = *AT(uint8_t, g_large_next++);
    }
    if (g_small_next) {
        small = *AT(uint8_t, g_small_next++);
        if (small == VIBRATION_END) {
            small = 0;
            g_small_next = 0;
        }
    }
    g_motors[0] = small;
    g_motors[1] = large;
}

void vibration_start(int32_t kind) {
    const struct vibration *vibration = &g_vibrations[kind];
    if (vibration->priority < g_vibration_priority) return;
    g_vibration_priority = vibration->priority;
    g_large_next = vibration->large;
    g_small_next = vibration->small;
}

/* They only shake for the player. */
void vibration_for_character(const struct character *character, int32_t kind) {
    if (ADDRESS(character) == g_player) vibration_start(kind);
}

void vibration_for_object(const struct object *object, int32_t kind) {
    if (ADDRESS(object) == AT(struct character, g_player)->object) vibration_start(kind);
}

void vibration_for_object_too(const struct object *object, int16_t kind) { vibration_for_object(object, kind); }

/* A turn of the wave, from the strongest on. It is played again and again. */
void vibration_wave_set(int32_t step, int32_t strength) {
    enum { SMALLEST_STEP = 75, TURN = 4096 };
    if (step && step < SMALLEST_STEP) step = SMALLEST_STEP;
    if (step == g_wave_step) return;
    g_wave_step = step;
    g_wave_strength = strength;
    if (!step) wave_clear();
    for (int i = 0, angle = 0; step && i < WAVE_LAST; i++, angle += step) {
        int32_t speed = ((rcos(angle) + 4096) * strength) >> 12;
        g_vibration_wave[i] = speed < VIBRATION_END ? speed : VIBRATION_END - 1;
        if (angle <= TURN) continue;
        g_vibration_wave[i + 1] = VIBRATION_END;
        break;
    }
    g_vibration_wave[WAVE_LAST] = VIBRATION_END;
    if (!g_vibration_priority) vibration_back_to_wave();
}

void vibration_by_speed(const struct character *character, int32_t on) {
    if (ADDRESS(character) != g_player) return;
    if (!on) {
        vibration_wave_set(0, 0);
        return;
    }
    int32_t x = character->speed.x >> 12, y = character->speed.y >> 12, z = character->speed.z >> 12;
    int32_t speed = SquareRoot12(x * x + z * z + y * y);        /* 64 for 1 */
    int row = speed < 100 ? 0 : speed < 400 ? 1 : speed < 700 ? 2 : speed < 1000 ? 3 : speed < 1200 ? 4 : 5;
    vibration_wave_set(g_waves_by_speed[row][0], g_waves_by_speed[row][1]);
}

/* Another try at the same, without a root: the larger part and half of the smaller one. It takes no backward speed. */
void vibration_by_speed_too(const struct character *character) {
    if (ADDRESS(character) != g_player) return;
    int32_t x = character->speed.x, z = character->speed.z, speed = z >= x ? z + (x >> 1) : x + (z >> 1);
    int row = !speed ? 0 : speed < 20000 ? 2 : speed < 38000 ? 4 : speed < 47000 ? 5 : speed < 53000 ? 6 : 8;
    vibration_wave_set(g_waves_by_speed_2[row][0], g_waves_by_speed_2[row][1]);
}
