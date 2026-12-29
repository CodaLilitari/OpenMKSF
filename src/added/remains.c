/* OpenMKSF: what a fight leaves behind. --option bodies=stay keeps the dead where they fell, --option blood=stay leaves blood on
 * the floor. Without them the game does as it always did.
 *
 * Bodies. The game takes a body away after two to four seconds, or as soon as it is out of view: dead_body_process gives the
 * points, returns the character to its pool and last of all frees the object that is drawn. That last step does not happen here.
 * The object stays on the list of things to draw, no longer a character to anything that looks for one, and stands still. The
 * oldest body goes when there are too many or the game needs the memory. Where it has none to spare the dead go as they always did.
 * (The prototype keeps its dead by itself, until the player is eight areas further on.)
 *
 * Blood. Every wound starts a process (blood_burst_process) that shows a short burst of blood at the limb that was hit. Some of it
 * now comes down on the floor below: one of the game's own pictures of blood, flat and turned at random, darkening the floor with
 * the color the burst has.
 *
 * Both are gone with the level, as everything on it is.
 */
#include <string.h>

#include "devices.h"
#include "extras.h"
#include "gte_matrices.h"
#include "heap.h"
#include "objects.h"
#include "packets.h"
#include "particles.h"
#include "texture_files.h"

enum { MOST_BODIES = 12, MOST_STAINS = 96, CROWDED = 44, SPARE_MEMORY = 24 * 1024 };

static int bodies_stay, blood_stays;
static ref bodies[MOST_BODIES], nobody;                 /* nobody: a character that never minds being drawn, for all the bodies */
static unsigned body_count;
static struct stain { struct short_vector corner[4], middle; uint8_t picture; uint64_t from; } stains[MOST_STAINS];
static unsigned stain_count, next_stain;
static uint32_t dice;                                   /* not the game's own, which decide other things */

int mksf_is_prototype(void);
void mksf_remains_reset(void);

static int stays(const char *name) {
    const char *value = psx_game_option(name);
    if (!value) return 0;
    if (!mksf_is_prototype() && !strcmp(value, "stay")) return 1;
    psx_game_option_reject(name);
    return 0;
}

void mksf_remains_reset(void) {
    bodies_stay = stays("bodies");
    blood_stays = stays("blood");
    body_count = stain_count = next_stain = 0;
    nobody = 0;
    dice = 1999;
}

/* ---- bodies ------------------------------------------------------------------------------------------------------------- */

static int is_short_of_memory(void) { return g_object_count > CROWDED || !heap_has_room(SPARE_MEMORY); }

int extra_keeps_body(struct object *body) {
    if (!bodies_stay) return 0;
    while (body_count && (body_count == MOST_BODIES || is_short_of_memory())) {
        object_free(AT(struct object, bodies[0]));
        memmove(bodies, bodies + 1, --body_count * sizeof bodies[0]);
    }
    if (is_short_of_memory()) return 0;
    if (!nobody) {
        struct character *character = heap_allocate(sizeof *character);
        if (!character) return 0;
        memset(character, 0, sizeof *character);
        nobody = ADDRESS(character);
    }
    enum { DRAWN_IN = 0xFFFF };                         /* the bits of an object's id that say in which pictures it is drawn */
    object_stop_animating(body);
    body->id &= DRAWN_IN;
    body->character = nobody;
    bodies[body_count++] = ADDRESS(body);
    return 1;
}

/* ---- blood -------------------------------------------------------------------------------------------------------------- */

static int roll(int sides) {
    dice = dice * 1664525u + 1013904223u;
    return (int)((dice >> 16) % (uint32_t)sides);
}

/* The sine of an angle in 32nds of a turn, in 4096ths. */
static int sine(int angle) {
    static const int16_t quarter[] = {0, 799, 1567, 2276, 2896, 3406, 3784, 4017, 4096};
    int part = angle & 7, up = angle & 8 ? 8 - part : part;
    return angle & 16 ? -quarter[up] : quarter[up];
}

void extra_bleeds(struct object *object, int32_t limb) {
    const struct part *wound = AT(struct part, object->limbs[limb]);
    if (!blood_stays || !wound) return;
    const struct point *from = &wound->spot_found;      /* where the blow has met it */
    const struct object *shadow = AT(struct object, object->shadow);
    const int floor = (shadow ? shadow : object)->place.y;
    for (int drops = 1 + roll(2); drops > 0; drops--) {
        static const int around[] = {0, 8, 24, 16};     /* the corners of a packet go row by row */
        struct stain *s = &stains[next_stain];
        int x = from->x + roll(120) - 60, z = from->z + roll(120) - 60, size = 26 + roll(34), angle = roll(32);
        for (int i = 0; i < 4; i++) {
            s->corner[i].x = (int16_t)(x + size * sine(angle + around[i] + 8) / 4096);
            s->corner[i].y = (int16_t)floor;
            s->corner[i].z = (int16_t)(z + size * sine(angle + around[i]) / 4096);
        }
        s->middle = (struct short_vector){(int16_t)x, (int16_t)(floor - 90), (int16_t)z, 0};   /* the game sorts its shadows by this height */
        s->picture = (uint8_t)(3 + roll(4));            /* the burst as it falls apart */
        s->from = psx_frames + 14 + (uint64_t)roll(12); /* it has to come down first */
        next_stain = (next_stain + 1) % MOST_STAINS;
        if (stain_count < MOST_STAINS) stain_count++;
    }
}

/* Where a point is on the screen. Answers how far away it is. */
static int32_t project(const struct short_vector *point, uint32_t *screen) {
    gte_load_vector(0, point);
    gte_do(GTE_RTPS);
    *screen = gte_get(GTE_SXY2);
    return (int32_t)gte_get(GTE_SZ3);
}

static void draw_stain(const struct stain *s) {
    enum { NEAREST = 64, FARTHEST = 4000, BLOOD = 33, BLOOD_PALETTE = 8, TAKES_AWAY = 0x40, BLENDINGS = 0x60 };
    uint32_t at[4], middle;
    int32_t far = project(&s->middle, &middle);
    if (far < NEAREST || far > FARTHEST) return;
    for (int i = 0; i < 4; i++) if (project(&s->corner[i], &at[i]) < NEAREST) return;

    const struct texture *texture = &g_textures[g_particle_first_texture + BLOOD + s->picture];
    const uint8_t left = texture->u, right = left + texture->width - 1, top = texture->v, bottom = top + texture->height - 1;
    struct poly_ft4 *packet = packet_new();
    PACKET_BEGIN(packet, POLY_FT4 | TRANSLUCENT);
    packet->r = 4;
    packet->g = packet->b = 34;                         /* this is taken away from what is there, and red is left */
    memcpy(&packet->x0, &at[0], 4);
    memcpy(&packet->x1, &at[1], 4);
    memcpy(&packet->x2, &at[2], 4);
    memcpy(&packet->x3, &at[3], 4);
    packet->u0 = packet->u2 = left;
    packet->u1 = packet->u3 = right;
    packet->v0 = packet->v1 = top;
    packet->v2 = packet->v3 = bottom;
    packet->palette = g_palettes[g_particle_first_palette + BLOOD_PALETTE].id;
    packet->texture_page = (texture->texture_page & ~BLENDINGS) | TAKES_AWAY;
    packet_hang(packet, order_entry((far & ~3) + 4));
}

void extra_draws(void) {
    if (!stain_count) return;
    gte_load_matrix(&g_view);
    for (unsigned i = 0; i < stain_count; i++) if (stains[i].from <= psx_frames) draw_stain(&stains[i]);
}

/* ------------------------------------------------------------------------------------------------------------------------- */

void extra_level_ends(void) {
    if (nobody) heap_free(AT(void, nobody));
    nobody = 0;
    body_count = stain_count = next_stain = 0;
}
