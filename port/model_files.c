/* Files with models: how those of things and the skins of characters are read and made ready.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "model_files.h"

#include "disc_files.h"
#include "heap.h"
#include "texture_files.h"

/* A file that belongs to the level lies in its archive, which is in memory. Any other one gets a block of its own. */
static void *file_get(const char *name, ref *file) {
    enum { SECTOR = 2048 };
    void *at = level_archive_find(name);
    *file = ADDRESS(at);
    if (at) return at;
    archive_open("sf.cdf");
    at = heap_allocate((archive_file_bytes(name) + SECTOR - 1) & -SECTOR);
    *file = ADDRESS(at);
    archive_read(name, at);
    return at;
}

/* ---- things ------------------------------------------------------------------------------------------------------------ */

void model_load(const char *name, int32_t *mesh_count, REF(struct mesh) *meshes, REF(struct model_file_head) *file) {
    model_prepare(ADDRESS(file_get(name, file)), mesh_count, meshes);
}

static struct mesh *mesh_at(REF(struct mesh) meshes, int32_t number) {
    return AT(struct mesh, meshes + (uint32_t)number * sizeof(struct mesh));
}

/* What begins at `from` is given out to the meshes: first the steps of their motions, then the faces, then the colors. */
static void meshes_find_parts(const struct model_file_head *head, REF(struct mesh) meshes) {
    enum { FACES_IN_FILE = -1 };                        /* else the number of a mesh that comes before and has the same faces */
    const uint32_t step_bytes = head->magic == MODEL_SHORT_MAGIC ? 18 : 32;
    ref from = meshes + (uint32_t)head->mesh_count * sizeof(struct mesh);
    for (int32_t i = 0; i < head->mesh_count; i++) {
        struct mesh *mesh = mesh_at(meshes, i);
        if (mesh->step_count <= 0) continue;
        mesh->steps = from;
        from += mesh->step_count * step_bytes;
    }
    ref colors = from + (uint32_t)head->face_count * sizeof(struct model_face);
    for (int32_t i = 0; i < head->mesh_count; i++) {
        struct mesh *mesh = mesh_at(meshes, i);
        const uint32_t faces = mesh->face_count;
        if (!faces) continue;
        if (mesh->faces == (ref)FACES_IN_FILE) {
            mesh->faces = from;
            from += faces * sizeof(struct model_face);
        } else {
            mesh->faces = mesh_at(meshes, mesh->faces)->faces;
        }
        if (mesh->colors_from) continue;
        mesh->colors = colors;
        colors += faces * 4 * sizeof(struct color);
    }
}

/* The faces that two meshes share are changed twice. No file has such, and in none does a mesh have the colors of another one. */
static void meshes_find_textures(const struct model_file_head *head, REF(struct mesh) meshes, int16_t texture, int16_t palette) {
    for (int32_t i = 0; i < head->mesh_count; i++) {
        const struct mesh *mesh = mesh_at(meshes, i);
        for (int32_t k = 0; k < mesh->face_count; k++) {
            struct model_face *face = AT(struct model_face, mesh->faces) + k;
            face->texture += texture;
            face->palette += palette;
        }
    }
}

static void meshes_find_shared_colors(const struct model_file_head *head, REF(struct mesh) meshes) {
    for (int32_t i = 0; i < head->mesh_count; i++) {
        struct mesh *mesh = mesh_at(meshes, i);
        if (!mesh->colors_from) continue;
        const struct mesh *from = mesh_at(meshes, mesh->colors_from - 1);
        /* If that one has them from another one as well, the original always takes those of number 16. */
        mesh->colors = from->colors_from ? mesh_at(meshes, 16)->colors : from->colors;
    }
}

void model_prepare(REF(struct model_file_head) file, int32_t *mesh_count, REF(struct mesh) *meshes) {
    const struct model_file_head *head = AT(struct model_file_head, file);
    ref first = file;                                   /* What is no model is taken for meshes as it is, head and all. */
    if (head->magic == MODEL_MAGIC || head->magic == MODEL_SHORT_MAGIC) {
        int16_t texture, palette;
        first += sizeof *head;
        texture_find(head->textures, &texture, &palette);
        *mesh_count = head->mesh_count;
        meshes_find_parts(head, first);
        meshes_find_textures(head, first, texture, palette);
        DrawSync(0);
    }
    meshes_find_shared_colors(head, first);
    *meshes = first;
}

/* ---- skins ------------------------------------------------------------------------------------------------------------- */

void skin_load(const char *name, int32_t *unused, ref *unused_too, REF(struct skin_file) *file) {
    (void)unused, (void)unused_too;
    struct skin_file *head = file_get(name, file);
    int16_t texture, palette;
    texture_find(head->textures, &texture, &palette);

    head->points = ADDRESS(head + 1);
    head->faces = head->points + (uint32_t)head->point_count * sizeof(struct short_vector);
    head->joints = head->faces + (uint32_t)head->face_count * sizeof(struct skin_face);
    head->joint_count_again = head->joint_count;
    const struct skin skin = {head->joint_count, head->joints, head->point_count, head->points, head->face_count, head->faces};
    memcpy(head, &skin, sizeof skin);
    g_last_skin_joints = skin.joints;

    for (int32_t i = 0; i < skin.face_count; i++) {
        struct skin_face *face = AT(struct skin_face, skin.faces) + i;
        face->texture += texture;
        face->palette += palette;
        for (int k = 0; k < 4; k++) face->uv[k] += g_textures[face->texture].uv;
    }
    g_last_skin_points = skin.points;
}

void models_nothing(void) {}
void models_nothing_again(void) {}

/* ---- the disc ---------------------------------------------------------------------------------------------------------- */

void disc_path(const char *name, char path[128]) {
    strcpy(path, "\\");
    strcat(path, name);
    strcat(path, ";1");
    for (char *at = path; *at; at++)
        if (*at >= 'a' && *at <= 'z') *at += 'A' - 'a';
}
