/* Lists that can be walked both ways. Their head is a link that nothing comes before.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "lists.h"

void list_remove(void *it) {
    const struct link *link = it;
    if (link->next) AT(struct link, link->next)->previous = link->previous;
    if (link->previous) AT(struct link, link->previous)->next = link->next;
}

/* Puts something right behind `before`, unless it is there already. */
void list_insert(void *it, void *before) {
    struct link *link = it, *front = before;
    ref after = front->next;
    if (link->next && ADDRESS(link) == after) return;
    link->next = after;
    link->previous = ADDRESS(front);
    if (after) AT(struct link, after)->previous = ADDRESS(link);
    front->next = ADDRESS(link);
}

void list_append(void *it, void *list) {
    struct link *last = list;
    while (last->next) last = AT(struct link, last->next);
    list_insert(it, last);
}
