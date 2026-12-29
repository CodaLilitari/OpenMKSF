/* OpenMKSF's port: what its files share. docs/port.md says how the port is written.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GAME_H
#define MKSF_GAME_H

#include "port.h"
#include "port_names.h"

/* ---- lists ----------------------------------------------------------------------------------------------------------- */

/* Processes, objects and parts begin with this. The head of a list is a link of its own that nothing comes before. */
struct link {
    union {
        SIZE(8)
        FIELD(0x00, ref next)
        FIELD(0x04, ref previous)
    };
};

/* ---- processes ------------------------------------------------------------------------------------------------------- */

/* Nearly everything that goes on for more than a frame is a process: a function that sleeps while the others run. */
struct process {
    union {
        SIZE(0x58)                                      /* its stack follows; `longest` is the last word of that */
        FIELD(0x00, REF(struct process) next)
        FIELD(0x04, REF(struct process) previous)
        FIELD(0x08, int32_t id)                         /* what it is for: a kind, and often whose it is */
        FIELD(0x0C, int32_t sleeps)                     /* frames until it goes on; -1 if it has not begun yet */
        FIELD(0x10, ref entry)                          /* the function it begins with */
        FIELD(0x14, uint32_t arguments[4])              /* and what that is given */
        FIELD(0x30, ref after)                          /* what it goes to when that function returns */
        FIELD(0x34, uint32_t frame_pointer)
        FIELD(0x38, uint32_t global_pointer)
        FIELD(0x3C, ref stack)
        FIELD(0x40, uint32_t began)                     /* the time at which it got the CPU this frame */
        FIELD(0x44, int32_t took)                       /* and how long it kept it, in lines of the picture */
        FIELD(0x48, uint32_t guard)                     /* PROCESS_GUARD */
        FIELD(0x50, int32_t stack_words)
        FIELD(0x54, int32_t longest)                    /* the most that `took` ever was */
    };
};
enum { PROCESS_GUARD = 0x67894321 };

/* ---- objects --------------------------------------------------------------------------------------------------------------- */

/* A place in the world, or a way through it. `fixed` ones have 12 bits behind the point. */
struct point { int32_t x, y, z; };

/* An object is something that is drawn. What stands in the world has parts, which can have parts themselves. */
struct object {
    union {
        FIELD(0x00, REF(struct object) next)
        FIELD(0x04, REF(struct object) previous)
        FIELD(0x08, REF(struct part) parts)
        FIELD(0x0C, uint32_t id)                        /* its kind; bits say in which pictures it is drawn */
        FIELD(0x10, ref draw)                           /* the function that draws it */
        FIELD(0x14, ref draws_as)                       /* the same, for whoever hides it for a while */
        FIELD(0x18, REF(struct object) next_animated)
        FIELD(0x1C, REF(struct object) previous_animated)
        FIELD(0x24, struct point place)
        FIELD(0x30, uint32_t flags)
        FIELD(0x34, struct point fixed_place)
        FIELD(0x44, struct point fixed_other)
        FIELD(0x60, int32_t bytes)                      /* how big it is with all that its kind needs */
    };
};

struct part {
    union {
        SIZE(0x44)
        FIELD(0x00, REF(struct part) next)
        FIELD(0x04, REF(struct part) previous)
        FIELD(0x08, REF(struct part) parts)
        FIELD(0x0C, ref parent)                         /* the part it hangs on */
        FIELD(0x10, REF(struct object) object)          /* the one it belongs to */
    };
};

#endif
