/* The controllers: their sticks and buttons, what each button is for, and how they shake.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CONTROLLERS_H
#define MKSF_CONTROLLERS_H

#include "game.h"

/* ---- buttons and sticks ------------------------------------------------------------------------------------------------------------- */

/* Buttons are bits, those of the second controller 16 higher. */
enum {
    BUTTON_L2 = 0x1, BUTTON_R2 = 0x2, BUTTON_L1 = 0x4, BUTTON_R1 = 0x8,
    BUTTON_TRIANGLE = 0x10, BUTTON_CIRCLE = 0x20, BUTTON_CROSS = 0x40, BUTTON_SQUARE = 0x80,
    BUTTON_SELECT = 0x100, BUTTON_L3 = 0x200, BUTTON_R3 = 0x400, BUTTON_START = 0x800,
    BUTTON_UP = 0x1000, BUTTON_RIGHT = 0x2000, BUTTON_DOWN = 0x4000, BUTTON_LEFT = 0x8000,
    BUTTONS_DIRECTIONS = 0xF000
};

/* What the library writes for each controller. Sticks go from 0 to 255, right and down. */
struct pad_data {
    uint8_t failed;                                     /* 0 if the rest is good */
    uint8_t type;                                       /* PAD_... in its upper half */
    uint8_t buttons_high, buttons_low;                  /* bits that are 0 where a button is down */
    uint8_t right_x, right_y, left_x, left_y;
    uint8_t more[26];
};
enum { PAD_DIGITAL = 4, PAD_ANALOG_JOYSTICK = 5, PAD_ANALOG = 7 };
enum { PAD_GONE = 0, PAD_LOOKED_FOR = 1, PAD_WITHOUT_SETTINGS = 2, PAD_WITHOUT_ACTUATORS = 4, PAD_READY = 6 };     /* what PadGetState gives */

DATA(80104db0, struct pad_data g_pads[2])
DATA(800b4c54, uint32_t g_buttons)                      /* those that are down, on both controllers */
DATA(800b4c68, uint32_t g_buttons_read)                 /* the same while it is being worked out */
DATA(800b4448, uint32_t g_buttons_before)               /* those that were down in the last frame */
DATA(800b4444, uint32_t g_pressed)                      /* those that were pressed since */
DATA(800b4c30, uint32_t g_pressed_this_tick)            /* used up while they are queued */
DATA(800b4c48, int32_t g_no_pad)                        /* the first controller gives nothing to use */
DATA(800b4c50, int32_t g_pad_connected)                 /* there is a controller at all */
DATA(8009b278, int16_t g_directions[16])                /* for the four direction buttons as bits: an angle, or -1 */

/* Angles have 4096 to a turn. 0 is right, 1024 up, -1024 down. The direction buttons count as the left stick at 255. */
DATA(800b4c9c, int32_t g_stick_angle)
DATA(800b4c88, int32_t g_stick_distance)
DATA(800b4cd0, int32_t g_stick_step)                    /* how far that is: 0 not worth it, 1 to walk, 2 to run */
DATA(800b4cdc, int32_t g_stick_angle_rounded)           /* to 16 directions, or to 32 at step 2 */
DATA(800b4c38, int32_t g_stick_angle_fine)              /* always to 32 */
DATA(800b4cb4, int32_t g_right_stick_angle)
DATA(800b4ca8, int32_t g_right_stick_distance)
DATA(800b4ce8, int32_t g_right_stick_step)
DATA(800b4c84, int32_t g_right_stick_step_again)
/* Where the player's character is to go: the stick as a direction in the world, as the camera stands */
DATA(800b4c7c, int32_t g_walk_angle)                    /* -2048 to 2047 */
DATA(800b4c6c, int32_t g_walk_step)
DATA(800b4c94, int32_t g_walk_angle_fine)               /* Nobody reads it. */

/* 800174f4 */ void controllers_start(void);
/* 800176bc */ void controllers_stop(void);             /* nothing calls it */
/* 800176dc */ void controllers_read(void);             /* once a tick. Pauses the game if there is no controller. */

/* The demo: the title plays recorded buttons back, a word for each tick. */
enum { DEMO_OFF = 0, DEMO_PLAYS = 1, DEMO_RECORDS = 2, DEMO_ENDS = 3, DEMO_TICKS = 1280 };
DATA(800b4450, int32_t g_demo)
DATA(800b4454, int32_t g_demo_asked_for)                /* the next level that begins is the demo */
DATA(800b4c34, REF(uint32_t) g_demo_buttons)
DATA(800b4c98, int32_t g_demo_tick)
DATA(800b4c44, int32_t g_demo_over)

/* ---- what the buttons do -------------------------------------------------------------------------------------------------------------- */

/* The options have eight buttons to choose from: Cross, Square, Triangle, Circle, L1, L2, R1, R2. Each does one of these. */
enum {
    ACTION_LOW_PUNCH, ACTION_HIGH_PUNCH, ACTION_HIGH_KICK, ACTION_LOW_KICK, ACTION_LOOK, ACTION_WEAPON, ACTION_BLOCK, ACTION_TURBO,
    ACTIONS
};
DATA(8009b248, int16_t g_button_actions[8])             /* the action of each of the eight */
DATA(8009b238, int16_t g_usual_button_actions[8])
DATA(8009b258, uint32_t g_action_buttons[8])            /* the bits of the eight */

/* The button for each thing that can be done, with the one that it usually is. Some share one. */
DATA(800b4ce4, uint32_t g_button_low_punch)             /* Cross; brings things farther away again as he looks */
DATA(800b4ccc, uint32_t g_button_high_punch)            /* Square */
DATA(800b4cac, uint32_t g_button_high_kick)             /* Triangle; brings things nearer as he looks */
DATA(800b4c8c, uint32_t g_button_low_kick)              /* Circle */
DATA(800b4ca0, uint32_t g_button_look)                  /* L1: through his own eyes, to aim (gun_sight.h) */
DATA(800b4c3c, uint32_t g_button_weapon)                /* L2: takes the weapon out, or puts it away */
DATA(800b4cc8, uint32_t g_button_block)                 /* R1 */
DATA(800b4c70, uint32_t g_button_turbo)                 /* R2 */
DATA(800b4cd4, uint32_t g_button_fire)                  /* with a weapon out. The same as a high punch, */
DATA(800b4cc0, uint32_t g_button_hold)                  /* to hold on to a ledge, and to push and pull things. The same as a low punch, */
DATA(800b4c74, uint32_t g_button_use)                   /* for switches and doors. And so is this. */
DATA(800b4c5c, uint32_t g_button_style)                 /* 0, as the next two: no button does these. This one was for other punches and kicks */
DATA(800b4c60, uint32_t g_button_walk)                  /* (FLAG_STYLE), and these to walk rather than run (FLAG_WALKS). */
DATA(800b4cb0, uint32_t g_button_walk_2)

/* 800174bc */ void button_actions_reset(void);         /* as they usually are */
/* 80017618 */ void button_actions_use(void);           /* after they were changed */
/* 800175d0 */ uint32_t button_for_action(int32_t action);      // action: 0 to 7

/* ---- a process for each press ----------------------------------------------------------------------------------------------------------- */

DATA(80104d30, int32_t g_presses[32])                   /* which buttons were pressed, by the number of their bit: a ring */
DATA(800b4ce0, int32_t g_presses_first)
DATA(800b4cd8, int32_t g_presses_end)
DATA(8009b1b8, ref g_press_processes[32])               /* the function that a process begins with for each button, or 0 */

enum { PRESS_PROCESS = 144 };                           /* it runs while the game is paused as well */

/* 80017ef4 */ void presses_start_processes(void);

/* These are the processes. Only three do anything: the others were for the makers of the game, and are empty now. */
/* 800187fc */ void pressed_select(void);               /* opens the menu of items, kombos and messages, or closes it */
/* 80018898 */ void pressed_start(void);                /* pauses the game */
/* 80018a18 */ void pressed_select_2(void);             /* the second controller's: timing_page_next */
/* 800186fc */ void pressed_l2(void);
/* 8001871c */ void pressed_r2(void);
/* 8001873c */ void pressed_l1(void);
/* 8001875c */ void pressed_r1(void);
/* 8001877c */ void pressed_triangle(void);
/* 8001879c */ void pressed_circle(void);
/* 800187bc */ void pressed_cross(void);
/* 800187dc */ void pressed_square(void);
/* 80018918 */ void pressed_l2_2(void);
/* 80018938 */ void pressed_r2_2(void);
/* 80018958 */ void pressed_l1_2(void);
/* 80018978 */ void pressed_r1_2(void);
/* 80018998 */ void pressed_triangle_2(void);
/* 800189b8 */ void pressed_circle_2(void);
/* 800189d8 */ void pressed_cross_2(void);
/* 800189f8 */ void pressed_square_2(void);
/* 80018a40 */ void pressed_start_2(void);

/* ---- shaking ---------------------------------------------------------------------------------------------------------------------------- */

/* The large motor has speeds from 0 to 254, the small one is on or off. For each there is a row of bytes, one for each vblank,
 * with VIBRATION_END behind the last. */
struct vibration { ref large, small; int32_t priority; };
enum { VIBRATION_END = 255 };

DATA(8009b42c, struct vibration g_vibrations[14])
DATA(8009b1a8, uint8_t g_motor_settings[6])             /* which byte goes to which motor, for the library */
DATA(800b4c40, uint8_t g_motors[2])                     /* the small one, then the large one: the library reads this every vblank */
DATA(800b4c80, int32_t g_motors_unset)                  /* the controller has not got the settings yet */
DATA(800b4ca4, int32_t g_vibration_allowed)             /* 1 since the start */
DATA(80119694, int32_t g_vibration_on)                  /* as the player set it in the options */
DATA(800b4cb8, REF(uint8_t) g_large_next)               /* the next byte for each motor */
DATA(800b4cbc, REF(uint8_t) g_small_next)               /* 0 if it has none */
DATA(800b4c64, int32_t g_vibration_priority)            /* of the one that runs. Only one that has as much replaces it. */
/* What the large motor does when there is no other: a wave, up and down for as long as somebody asks for it */
DATA(80104df8, uint8_t g_vibration_wave[80])
DATA(800b4cc4, int32_t g_wave_step)                     /* how much of a turn from one byte to the next, 0 for no wave */
DATA(800b4c90, int32_t g_wave_strength)
DATA(80010544, int16_t g_waves_by_speed[6][2])          /* a step and a strength for each speed */
DATA(8001055c, int16_t g_waves_by_speed_2[9][2])

/* 800184c8 */ void vibration_reset(void);
/* 80018480 */ void vibration_stop(void);
/* 80018540 */ void vibration_tick(void);
/* 80017ed4 */ void vibration_on_vblank(void);          /* the same, for the interrupt */
/* 8001865c */ void vibration_next(void);               /* the next byte for each motor */
/* 80018524 */ void vibration_back_to_wave(void);
/* 80018284 */ void vibration_wave_set(int32_t step, int32_t strength);         /* A step below 75 counts as 75. */
/* 800183ac */ void vibration_start(int32_t kind);      // kind: 0 to 13
/* 800183f8 */ void vibration_for_character(const struct character *character, int32_t kind);           // kind: 0 to 13
/* 80018424 */ void vibration_for_object(const struct object *object, int32_t kind);                    // kind: 0 to 13
/* 80017fc4 */ void vibration_by_speed(const struct character *character, int32_t on);                  /* a wave while the player moves fast */
/* Nothing calls these two. */
/* 8001845c */ void vibration_for_object_too(const struct object *object, int16_t kind);                // kind: 0 to 13
/* 80018118 */ void vibration_by_speed_too(const struct character *character);

#endif
