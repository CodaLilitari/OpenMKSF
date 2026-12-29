/* Towers and the Office: what happens in level11.ovr to level13.ovr and with Jarek, level13b.ovr, beside the usual (level_triggers.h).
 *
 * Towers is the garage below the office building. Its doors open with codes: codes_and_clues.h. In Office 1 a computer tells him to
 * meet Sophia of the Special Forces, and unlocks a locker with a key in it. In Office 2 it is another computer that opens the gate on
 * the roof.
 *
 * All that is called ..._process here is one. How a level ends is told in sewers.h, the tables of the levels are in level_tables.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TOWERS_AND_OFFICES_H
#define MKSF_TOWERS_AND_OFFICES_H

#include "level_tables.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------------- */

/* level11:80122fe4 */ void towers_begin(void);
/* level11:80123018 */ void towers_leave_process(void);
/* level12:80122ce4 */ void office_1_begin(void);
/* level12:80122d18 */ void office_1_leave_process(void);
/* level13:80122748 */ void office_2_begin(void);       /* hides the pieces that windows break into: they are fixtures, too */
/* level13:801227a4 */ void office_2_leave_process(void);
/* level13b:801227fc */ void office_boss_begin(void);
/* level13b:801226d8 */ void office_boss_process(void); /* When Jarek has come and is dead the level ends, with a movie. */

/* ---- Towers -------------------------------------------------------------------------------------------------------------------- */

/* The button that opens the garage is there twice, one of the two is hidden. */
enum { TOWERS_BUTTON_LIT = 7, TOWERS_BUTTON_DARK = 8 }; /* fixtures */
/* level11:80123114 */ void towers_button_process(void);                        /* lights it up when he has pressed it. The door is the first of g_towers_doors. */

/* ---- Office 1 ------------------------------------------------------------------------------------------------------------------ */

DATA(level12:80122edc, ref g_office_1_lift_text)        /* of the computer that lets him use the lift; it needs no function of its own */
DATA(level12:80122ee0, ref g_office_1_locker_text)      /* and of the one that unlocks the locker */
DATA(level12:80122ee4, struct message g_office_1_locker_message)                /* MEET SOPHIA */
/* level12:80122d88 */ void office_1_locker_computer_use(void);

DATA(level12:80122e64, struct door g_office_1_locker)   /* the eighth of g_office_1_doors */
DATA(level12:801227ec, struct short_vector g_office_1_locker_edge)              /* 100, 0, 0: as g_door_edge, but what is worked out from it does not count */
/* level12:801227f8 */ void office_1_locker_process(int32_t opens);             /* gives him the key of the Special Forces, and turns the door; 0 would shut it */

/* ---- Office 2 ------------------------------------------------------------------------------------------------------------------ */

DATA(level13:8012284c, ref g_office_2_gate_text)        /* of the computer that unlocks g_office_gate: Gate Unlocked */

#endif
