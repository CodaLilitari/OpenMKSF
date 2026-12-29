/* Models by number: what characters and things look like. Each is read from the disc when somebody first asks for it, and
 * stays until the level ends.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "numbered_models.h"

#include "disc_files.h"
#include "heap.h"
#include "model_files.h"
#include "process.h"

void numbered_models_reset(void) { memset(g_models, 0, sizeof g_models); }

struct model *numbered_model(int32_t number) {
    if (!g_models[number]) {
        g_models[number] = ADDRESS(numbered_model_load(number));
        if (!g_models[number]) fault(34);
    }
    return AT(struct model, g_models[number]);
}

/* All others have a skin that bends. */
static int is_thing(int32_t kind) {
    switch (kind) {
    case MODEL_THING:
    case MODEL_ITEM:
    case MODEL_SKY:
    case 12:                                            /* No model is of these two kinds. */
    case 13: return 1;
    default: return 0;
    }
}

struct model *numbered_model_load(int32_t number) {
    const struct model_file *file = &g_model_files[number];
    g_from_the_top = 1;
    struct model *model = heap_allocate(sizeof *model);
    g_from_the_top = 0;
    if (!model) return NULL;
    model->file = 0;
    model->meshes = 0;
    model->kind = file->kind;
    const char *name = AT(const char, file->name);
    if (is_thing(file->kind)) model_load(name, &model->mesh_count, &model->meshes, &model->file);
    else skin_load(name, &model->mesh_count, &model->meshes, &model->file);
    return model;
}

void numbered_model_drop(int32_t number) {
    if (!g_models[number]) return;
    numbered_model_free(AT(struct model, g_models[number]));
    g_models[number] = 0;
}

void numbered_model_free(struct model *model) {
    if (!level_archive_has(AT(const void, model->file))) heap_free(AT(void, model->file));
    heap_free(model);
}
