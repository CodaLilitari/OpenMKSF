/* The keypads in the Sewers and in Towers, and where the player finds out what to type.
 *
 * In the Sewers three computers have the digits hidden in what they say, and unlock the doors on the way. In Towers he looks at the
 * license plates of the cars in the garage.
 *
 * On a keypad he goes from key to key and types with Cross. EXIT is a key as well, the one below the nine others. Once all digits are
 * there it says whether they are right; if not he can try again. The game waits meanwhile, as for a computer, with which it shares the
 * text and more (level_triggers.h: g_typed_code, g_keypad_there, g_page_busy, g_computer_text). The two keypads do the same but for
 * where they are in the picture, how many digits they want, and what they open.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CODES_AND_CLUES_H
#define MKSF_CODES_AND_CLUES_H

#include "level_tables.h"                               /* struct trigger, struct message */

/* ---- keypads ------------------------------------------------------------------------------------------------------------ */

enum { KEYPAD_EXIT = 0 };                               /* a key; the others are 1 to 9 */
enum { CODE_NOT_COMPLETE = -1, CODE_IS_WRONG = 0, CODE_IS_RIGHT = 1 };

DATA(800b5418, int16_t g_keypad_key)                    /* the one that is chosen: 5 at first */
DATA(800b53e4, int16_t g_keypad_answer)                 /* CODE_... */
DATA(800b53f4, int32_t g_keypad_in_use)                 /* 1 from when he comes to it until it is gone: no second one begins meanwhile */

/* A keypad is a COMPUTER_PROCESS with a COMPUTER_OBJECT. ..._use is what trigger_act starts. */
enum { PAGE_IS_BUSY = 1, PAGE_HAS_KEYPAD = 3 };         /* g_page_busy. A computer whose text is complete ends only the first. */

/* level2:80123214 */ void sewers_keypad_use(uint32_t unused, REF(struct trigger) trigger);
/* level2:80122c78 */ void sewers_keypad_process(struct trigger *trigger);      /* opens both g_sewer_gates, and sewers_leave_process begins to wait for him */
/* level2:8012285c */ void sewers_keypad_draw(const struct object *keypad);     /* over the picture of a computer */
DATA(level2:8012344c, int16_t g_sewers_code[5])         /* 3129, a digit each, -1 at the end */
DATA(level2:80123488, ref g_sewers_keypad_text)         /* Enter Access Code */
DATA(level2:801242f4, int16_t g_sewers_keypad_first_texture)                    /* the first ones of "keypad", as texture_find gives them */
DATA(level2:801242f6, int16_t g_sewers_keypad_first_palette)

/* level11:801230c4 */ void towers_keypad_use(REF(int16_t) code, REF(struct trigger) trigger);
/* level11:80122be4 */ void towers_keypad_process(const int16_t *code, struct trigger *trigger);  /* opens one of g_towers_code_doors: the code says which */
/* level11:801227e4 */ void towers_keypad_draw(const struct object *keypad);
DATA(level11:801234b0, int16_t g_towers_codes[2][6])    /* 82931 and 97482 */
DATA(level11:801243f8, int16_t g_towers_keypad_first_texture)
DATA(level11:801243fa, int16_t g_towers_keypad_first_palette)

/* ---- the computers in the Sewers ---------------------------------------------------------------------------------------- */

/* Each has its text in g_sewer_code_texts (level_triggers.h), leaves a message with the same riddle, and gives its mark: 1, 2, 4. The
 * first two marks together open one door, the third another. The later one of the first two also says Door Unlocked. */
/* level2:801230d8 */ void sewers_computer_1_use(void);
/* level2:8012314c */ void sewers_computer_2_use(void);
/* level2:801231c0 */ void sewers_computer_3_use(void);
DATA(level2:80123458, struct message g_sewers_code_messages[3])
DATA(level2:801242e4, char g_sewers_door_unlocked_text[14])

/* ---- the license plates in Towers --------------------------------------------------------------------------------------- */

/* There are ten. The first code is on the first five as they come: 82, 9, 3 and 1; the sixth has a 0 that does not belong to it. The
 * second code is on the other four, from the last to the first and each read backwards: 9-OROG, 47ANATIK, ONA-K8, 2ELITPER. */
/* level11:80123088 */ void license_plate_use(REF(struct message) plate, int32_t tells);  /* `tells` is for message_add: 1 with the first three */
/* level11:80123288 */ void license_plate_process(REF(struct message) plate, int32_t tells);
DATA(level11:801234c8, struct message g_towers_plates[10])
DATA(level11:801227d0, char g_towers_plate_exit_text[9])                        /* Cross - EXIT */

struct license_plate {                                  /* the object: its color is that of the box around the text, white */
    union {
        SIZE(0x80)
        FIELD(0x6C, int32_t red)
        FIELD(0x70, int32_t green)
        FIELD(0x74, int32_t blue)
    };
};
/* level11:80123184 */ void license_plate_draw(const struct license_plate *plate);

#endif
