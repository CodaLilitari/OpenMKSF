/* Where OpenMKSF adds something of its own to the game. The game's C asks at these places, and src/added answers. Where that is
 * not linked in, as for the comparison with the original, nothing is added (extras.c).
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_EXTRAS_H
#define MKSF_EXTRAS_H

#include "game.h"

int32_t extra_first_level(int32_t level);               /* the one that a new game begins with */
void extra_level_ends(void);                            /* all that belongs to the level is still there, and goes now */
int extra_keeps_body(struct object *body);              /* a dead one's body would be freed now: 1 if it stays */
void extra_bleeds(struct object *object, int32_t limb); /* a wound: some of the blood may come down on the floor */
void extra_draws(void);                                 /* the objects of a picture are drawn next */
int32_t extra_half_width(int32_t half_width);           /* of what the camera sees: a wide picture has more */

#endif
