/* Models by number: what characters and things look like. Each is read from the disc when somebody first asks for it, and
 * stays until the level ends.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_NUMBERED_MODELS_H
#define MKSF_NUMBERED_MODELS_H

#include "game.h"
#include "model_files.h"

enum { MOST_MODELS = 95 };

struct model_file {
    ref name;                                           /* on the disc. The same file can be loaded under two numbers. */
    int16_t kind;                                       /* MODEL_... */
    int16_t lowered;                                    /* object.lowered */
    REF(struct script_set) scripts;                     /* the animations of a character */
    REF(struct gait) gait;                              /* how fast it walks, runs and turns */
    int16_t voice, unread;                              /* object.voice */
    int16_t hips, radius;                               /* object.hips_place[1] and object.radius */
};

DATA(8009d930, struct model_file g_model_files[95])
DATA(80112188, REF(struct model) g_models[95])          /* 0 for those that nobody has asked for yet */

/* 80024564 */ void numbered_models_reset(void);
/* 8002458c */ struct model *numbered_model(int32_t number);  // number: 0 to 94
/* 8002462c */ struct model *numbered_model_load(int32_t number);  // number: 0 to 94
/* 800245e4 */ void numbered_model_drop(int32_t number);  // number: 0 to 94
/* 80024708 */ void numbered_model_free(struct model *model);

#endif
