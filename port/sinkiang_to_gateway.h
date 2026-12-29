/* Sinkiang, the Tunnels and the Gateway: what happens in level8.ovr to level10.ovr and with Tremor, level10b.ovr, beside the usual
 * (level_triggers.h).
 *
 * In the Tunnels he looks for three gems and lays them on the altars of the queens (there as well). A lift takes him up and down, with a
 * computer at either end, and two switches in the wall open doors. At the Gateway he needs a plank to get across.
 *
 * All that is called ..._process here is one. How a level ends is told in sewers.h, the tables of the levels are in level_tables.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SINKIANG_TO_GATEWAY_H
#define MKSF_SINKIANG_TO_GATEWAY_H

#include "level_tables.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------------- */

/* level8:80122688 */ void sinkiang_begin(void);        /* does nothing */
/* level8:80122690 */ void sinkiang_leave_process(void);
/* level9:80122c00 */ void tunnels_begin(void);         /* lights, the lift, the switches. Also hides the broken walls and the pieces of them: they are fixtures, too. */
/* level9:80122d50 */ void tunnels_leave_process(void);
/* level10:80122a04 */ void gateway_begin(void);
/* level10:8012269c */ void gateway_leave_process(void);                        /* The gate hums, the louder the nearer he is. When he has gone through it the level ends. */
/* level10b:801227f4 */ void gateway_boss_begin(void);
/* level10b:801226c4 */ void gateway_boss_process(void);                        /* When Tremor has come and is dead he has to go to the middle; then the level ends, with a movie. */

/* ---- in the Tunnels ------------------------------------------------------------------------------------------------------------ */

enum { LIFT_DOWN = 0, LIFT_UP = 1, LIFT_UP_AT_FIRST = 3 };                      /* The last is for the beginning: it goes up without a word. */
DATA(level9:80123938, int32_t g_tunnels_lift)           /* where it is, or goes to. Where it is already he cannot call it. */
DATA(level9:80122fac, ref g_tunnels_lift_up_text)       /* what the computers say */
DATA(level9:80122fb0, ref g_tunnels_lift_down_text)
/* level9:80122768 */ void tunnels_lift_process(int32_t to);                    /* the first fixture, 768 up or down in 96 frames */

/* Waits for as long as it takes until he pulls it, and only then moves the door out of the way: both are fixtures. */
/* level9:80122988 */ void tunnels_switch_process(int32_t handle, int32_t door);  // handle: 12 to 13, door: 11 to 23
DATA(level9:8012274c, char g_tunnels_switch_text[12])   /* PULL SWITCH */

/* ---- at the Gateway -------------------------------------------------------------------------------------------------------------- */

/* level10:8012281c */ void gateway_plank_process(void);                        /* moves it 512 on, with what one stands on */

/* ---- nothing calls these ---------------------------------------------------------------------------------------------------------- */

/* level9:80122dc0 */ int32_t tunnels_distance(const struct point *a, const struct point *b);

/* Jax says something, but only one time out of four that he could; eight sayings in turn. */
DATA(level9:80123934, int32_t g_tunnels_saying)
DATA(level9:80123930, int32_t g_tunnels_saying_unread)  /* set to 0 before each */
/* level9:80122e2c */ void tunnels_sayings_process(void);

#endif
