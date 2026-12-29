/* Triggers: the places of a level where something happens when the player comes there, or where he can do something: doors,
 * computers, teleporters, altars.
 *
 * Each level has a list of them in its own data. For every frame triggers_process asks the test of each one that is still there, and
 * calls its action if that says yes. In nearly all of them the test is trigger_test_zone, which also shows what can be done, and
 * the action is trigger_act, which waits for Cross and starts a process: door_open_process, or one of the level's own.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVEL_TRIGGERS_H
#define MKSF_LEVEL_TRIGGERS_H

#include "game.h"
#include "level_drawing.h"                              /* struct moving_light */
#include "library.h"

/* ---- the list ------------------------------------------------------------------------------------------------------------------------- */

struct trigger {
    ref test;                                           /* gives 0 or 1. It gets the trigger and the next six, */
    uint32_t for_test[6];                               /* with trigger_test_zone: door, prompt, prompt_if_shut, how */
    ref action;                                         /* and this one the trigger and these */
    uint32_t for_action[6];                             /* with trigger_act: door, then, other_door, stays, with, process */
    REF(struct trigger) next;                           /* on g_triggers */
};
#define NO_TRIGGER 0xFFFFFFFFu                          /* for_test[0] at the end of a list */

/* What a trigger needs to know of a place, and of the door there if there is one */
struct door {
    uint16_t zone;                                      /* where he has to be: a number in g_level_zones */
    uint16_t fixture;                                   /* what opens: a number in g_fixtures */
    uint16_t axis;                                      /* of one that slides: 0 the way it faces, 1 up and down, 2 along z */
    uint16_t slides;                                    /* 0: it turns about its hinge, away from the player */
    int16_t step;                                       /* how far it slides in a frame, for 32 frames; or the frames that it turns */
    uint16_t marks;                                     /* it is shut unless g_level_marks has all of these */
};

DATA(800b49cc, REF(struct trigger) g_triggers)          /* those that can happen now */
DATA(80119688, uint32_t g_triggers_left)                /* a bit for each in the list of the level that is not used up; a part of g_kept */

/* 8006af84 */ void triggers_begin(void);               /* with a level: takes the list from its data */
/* 8006b048 */ void triggers_begin_in_area(struct trigger *triggers);           /* Warehouse has a list for each area, one behind the other */
/* 8006c7fc */ void triggers_process(void);
/* 8006c78c */ void triggers_clear(void);
/* 8006c798 */ void trigger_add(struct trigger *trigger);
/* 8006c7a8 */ void trigger_remove(struct trigger *trigger);
/* It is not to come back either when the level begins again: the one whose action has this process, or the one with this number */
/* 8006af0c */ void trigger_use_up(const struct trigger *triggers, ref process);
/* 8006af4c */ void trigger_use_up_number(const struct trigger *triggers, int32_t number);  // number: 0 to 31
/* 8006ca48 */ void level_marks_set(uint32_t marks);
/* 8006cd90 */ void level_marks_set_process(uint32_t marks);                    /* the same, as `then` of trigger_act */

/* ---- the usual test and action -------------------------------------------------------------------------------------------------------------- */

enum {
    TRIGGER_AT_ONCE = 4747,                             /* as `how`: asks only for the zone and shows nothing. As `with`: does not wait for Cross. */
    TRIGGER_STAYS = 5858,                               /* as `stays`: it can happen again and again */
    TRIGGER_STAYS_FOR_NOW = 3636                        /* the same, and the process gets the trigger in place of `then`, to remove it at the end */
};

/* 1 if he is in the zone and has the marks. The prompts are texts (screen_messages.h); the second one is shown if a mark is missing. */
/* 8006b7b0 */ int32_t trigger_test_zone(struct trigger *trigger, const struct door *door, ref prompt, ref prompt_if_shut, int32_t how);
/* Without `process`, both doors open and then a process begins at `then` with `with`. Else `process` gets `door`, which may be
 * something else then, and `then`. Gives 1, which nobody reads. */
/* 8006c21c */ int32_t trigger_act(struct trigger *trigger, ref door, ref then, ref other_door, int32_t stays, uint32_t with, ref process);

/* The press of Cross that opened something is not to become a punch: until he lets go, all four attacks count as seen already. He can
 * block meanwhile. */
enum {
    FLAGS_OF_PRESS_USED = FLAG_HIGH_PUNCH_SEEN | FLAG_LOW_PUNCH_SEEN | FLAG_LOW_KICK_SEEN | FLAG_HIGH_KICK_SEEN | FLAG_CAN_BLOCK
};
DATA(800b49a0, int32_t g_press_goes_on)
DATA(800b49a4, int32_t g_press_goes_on_frames)          /* at least so many: 2 */

/* ---- doors ------------------------------------------------------------------------------------------------------------------------------------- */

DATA(800b49d4, struct short_vector g_door_edge)         /* 100, 0, 0: a point on it, seen from its hinge, to tell which way is away from him */

/* 8006b8d8 */ void door_open_process(const struct door *door);
/* An earlier one: only for doors that slide the way they face. Nothing calls these three. */
/* 8006c3cc */ void door_slide_process(const struct door *door, int32_t unused);
/* 8006c38c */ void door_slide_minus_2_process(const struct door *door);
/* 8006c3ac */ void door_slide_2_process(const struct door *door);

/* These have sounds of their own: the two that the codes open in Towers, the roof's gate in Office 2, the sewer gate in Sewers. */
DATA(level11:801233d8, struct door g_towers_code_doors[2])
DATA(level13:801228d4, struct door g_office_gate)
DATA(level2:801234e4, struct door g_sewer_gates[2])

/* ---- computers and codes ------------------------------------------------------------------------------------------------------------------------- */

/* A computer writes a text on its screen, letter by letter. The game waits meanwhile, until he presses Cross. */
DATA(800b540c, ref g_computer_text)
DATA(800b5424, ref g_computer_notice)                   /* one more line below it, 0 for none: Door Unlocked */
DATA(800b53ec, uint32_t g_computer_letters)             /* how many show */
DATA(800b5416, int16_t g_computer_texture)              /* its screen, two textures side by side: "hud" */
DATA(800b5414, int16_t g_computer_palette)

/* 8006b774 */ void computer_begin(const ref *text, uint32_t marks);            /* as `process` of trigger_act */
/* 8006b670 */ void computer_process(const ref *text, uint32_t marks);          /* he gets the marks for it */
/* 8006b160 */ void computer_draw(struct object *object);

/* The three computers of Sewers hide the digits of the code in what they say. Once all of a text shows, the letters of the digit
 * are written over it in green: THREE, TWELVE, NINE. */
DATA(level2:8012347c, ref g_sewer_code_texts[3])
DATA(800b49a8, char g_code_letters[9][4])               /* a text of one letter each: N I E T H R V L W */

DATA(800b5400, char g_typed_code[8])                    /* the digits that he has typed on a keypad */
DATA(800b53e6, int16_t g_keypad_there)                  /* it is shown together with a computer's text */
/* 8006d520 */ int32_t typed_code_is_right(const int16_t *code);                /* the digits one by one, with -1 behind the last */

/* ---- places ------------------------------------------------------------------------------------------------------------------------------------------- */

/* 8006cad4 */ void player_teleport(int32_t spot);      /* 512 above one of g_level_spots */  // spot: 0 to 30

/* Nothing calls these two. */
/* 80067d5c */ struct object *model_place(int32_t model, int32_t x, int32_t y, int32_t z);  /* as item_place, but not to be taken */  // model: 0 to 94
/* 8006b120 */ void level_leave_process(void);          /* ends the level, and the next one begins (a guess) */

/* ---- gems and altars ------------------------------------------------------------------------------------------------------------------------------------- */

/* In Tunnels the emerald, the amethyst and the ruby, and in Outworld 1 the two dragon eyes, have to be laid on the altars of the
 * queens and kings. Each shines in its color where it lies. While he carries some, a light goes with him, in the color of the last
 * of these that he has: green, red, purple. */
enum {                                                  /* in g_level_marks */
    CARRIES_GREEN_GEM = 0x04, GREEN_GEM_LAID = 0x08,
    CARRIES_PURPLE_GEM = 0x10, PURPLE_GEM_LAID = 0x20,
    CARRIES_RED_GEM = 0x40, RED_GEM_LAID = 0x80
};
DATA(level9:80123024, struct door g_altar_of_adrina)    /* for the amethyst */
DATA(level9:80123030, struct door g_altar_of_eliza)     /* the emerald */
DATA(level9:8012303c, struct door g_altar_of_rhiana)    /* the ruby */
DATA(level5:80122b94, struct door g_altar_of_tsung)     /* the eye of the red dragon */
DATA(level5:80122ba0, struct door g_altar_of_kang)      /* and that of the purple one */

DATA(800b53f0, REF(struct moving_light) g_carried_gem_light)
DATA(800b5410, REF(struct moving_light) g_green_gem_light)
DATA(800b53e8, REF(struct moving_light) g_red_gem_light)
DATA(800b5420, REF(struct moving_light) g_purple_gem_light)

/* 8006d3f8 */ void gem_take(int32_t item);             /* `take` of its item kind */  // item: 34 to 38
/* 8006cfa8 */ void gem_use(int32_t place, int32_t item);                       /* `use` of it: lays it on its altar if he is there */  // place: 0 to 31, item: 34 to 38
/* 8006cdb0 */ void carried_gem_light_process(void);    /* takes the light along */
/* 8006ce10 */ void green_gem_light_place(int16_t x, int16_t y, int16_t z);
/* 8006ce98 */ void red_gem_light_place(int16_t x, int16_t y, int16_t z);
/* 8006cf20 */ void purple_gem_light_place(int16_t x, int16_t y, int16_t z);

#endif
