/* What the places in extras.h do if nobody adds anything: the game stays as it is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "extras.h"

#define UNLESS_ADDED __attribute__((weak))

UNLESS_ADDED int32_t extra_first_level(int32_t level) { return level; }
UNLESS_ADDED void extra_level_ends(void) {}
UNLESS_ADDED int extra_keeps_body(struct object *body) { (void)body; return 0; }
UNLESS_ADDED void extra_bleeds(struct object *object, int32_t limb) { (void)object; (void)limb; }
UNLESS_ADDED void extra_draws(void) {}
UNLESS_ADDED int32_t extra_half_width(int32_t half_width) { return half_width; }
