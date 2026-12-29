/* Lists that can be walked both ways.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LISTS_H
#define MKSF_LISTS_H

#include "game.h"

/* 8001a6e0 */ void list_remove(void *it);
/* 8001a708 */ void list_insert(void *it, void *before);
/* 8001a73c */ void list_append(void *it, void *list);

#endif
