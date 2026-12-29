/* A light that turns around Jax's arms before the last blow of a kombo.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "arms_glow.h"

#include "character_making.h"
#include "game_sounds.h"
#include "level_drawing.h"
#include "objects.h"
#include "process.h"
#include "texture_files.h"

enum { SOUND_GLOWS = 176, SOUND_GLOWS_2 = 177 };

void arms_glow_find_textures(void) {
    texture_find("cyl_r", &g_ring_texture, &g_ring_palette);
    texture_find("fxmaps", &g_glow_first_texture, &g_glow_first_palette);
    g_glow_picture = 0;
}

void cue_arms_glow(struct object *object, int16_t frames) {
    if (process_find(ARMS_GLOW_PROCESS) || object->character != g_player) return;
    process_start_with(ARMS_GLOW_PROCESS, FUNCTION(arms_glow_process), 372, ADDRESS(object), 0, 0, frames);
}

/* Two on each arm. Limbs 26 to 29 are there for them. */
static const struct { int32_t model, limb, on; } rings[4] = {
    {RING_MODEL_RIGHT, 26, LIMB_RIGHT_FOREARM}, {RING_MODEL_RIGHT, 28, LIMB_RIGHT_ARM},
    {RING_MODEL_LEFT, 27, LIMB_LEFT_FOREARM}, {RING_MODEL_LEFT, 29, LIMB_LEFT_ARM}
};

void arms_glow_process(struct object *object, int32_t unused_1, int32_t unused_2, int32_t frames) {
    enum { REDDER = 3040, BLUER = 15810, FARTHER = 984 };       /* how much brighter the light gets, and how much farther it shines */
    (void)object, (void)unused_1, (void)unused_2;
    struct object *glow = object_new(364);
    if (!glow) process_end();
    glow->id = EFFECT_OBJECT;
    glow->draw = glow->draws_as = FUNCTION(arms_glow_draw);
    object_add(glow);
    struct moving_light *light = moving_light_new();
    if (light) {
        light->red = light->green = 96;
        light->blue = 510;
        light->reach = 140;
        light->flicker = 512;
        light->frames = 0;
    }
    for (int i = 0; i < 4; i++)
        body_hang(the_player(), rings[i].model, rings[i].limb, rings[i].on, &g_ring_place, &g_ring_angles);
    play_sound(SOUND_GLOWS, &object_of(the_player())->place);

    for (int32_t frame = 0; frame < frames; frame++) {
        if (++g_glow_picture >= ARMS_GLOW_PICTURES) g_glow_picture = 0;
        if (light && frame < frames - 2) {
            light->red += REDDER / frames;
            light->green += REDDER / frames;
            light->blue += BLUER / frames;
            light->reach += FARTHER / frames;
            const struct point *player = &object_of(the_player())->place;
            light->place.x = player->x;
            light->place.y = player->y - 200;
            light->place.z = player->z;
        }
        process_sleep(1);
    }

    if (light) light->frames = 1;
    for (int i = 0; i < 4; i++) body_take_off(the_player(), rings[i].limb);
    object_free(glow);
    stop_sound(SOUND_GLOWS);
    stop_sound(SOUND_GLOWS_2);
}

/* Copies the picture that is due over the texture of the rings. */
void arms_glow_draw(struct object *object) {
    (void)object;
    const struct texture *from = &g_textures[g_glow_first_texture + FIRST_ARMS_GLOW_PICTURE + g_glow_picture];
    const struct texture *to = &g_textures[g_ring_texture];
    struct rect where = {from->x, from->y, (int16_t)from->widths, from->height};        /* The GPU takes only the lower half. */
    MoveImage(&where, to->x, to->y);
}
