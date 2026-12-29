/* OpenMKSF: what a fight leaves behind, in the retail game. --option bodies=stay keeps the dead where they fell,
 * --option blood=stay leaves blood on the floor. Without them the game does as it always did, to the cycle.
 *
 * Bodies. The game takes a body away after two to four seconds, or as soon as it is out of view: a process
 * (0x8004D30C) gives the points, returns the character to its pool and last of all frees the object that is drawn.
 * That last step does not happen here. The object stays on the list of things to draw, no longer a character to
 * anything that looks for one, and stands still. The oldest body goes when there are too many or the game needs the
 * memory. Where it has none to spare the dead go as they always did. (The prototype keeps its dead by itself, until
 * the player is eight areas further on.)
 *
 * Blood. Every wound starts a process (0x8004FFA0) that shows a short burst of blood at the limb that was hit. Some
 * of it now comes down on the floor below: one of the game's own pictures of blood, flat and turned at random,
 * darkening the floor with the colour the burst has.
 *
 * Both are gone with the level, as everything on it is.
 */
#include <string.h>

#include "devices.h"

enum { MOST_BODIES = 12, MOST_STAINS = 96, CROWDED = 44, SPARE_MEMORY = 24 * 1024 };

/* The game's functions. */
enum {
    ALLOCATE = 0x8001A1C4u, RELEASE = 0x8001A31Cu,              /* a block of the heap */
    FREE_OBJECT = 0x8001AD34u, REST = 0x8001A784u,              /* off every list and gone; off the list of what moves */
    BODY_IS_FREED = 0x8004D518u,                                /* where 0x8001AD00 returns to in the process above */
};

/* Its data. */
enum {
    OBJECT_COUNT = 0x800B4D44u,
    CAMERA = 0x800B54F0u,              /* world to view: a rotation of 9 halfwords, a translation of 3 words */
    FRAME = 0x800B4BBCu,               /* what is being drawn: the next free packet, the ordering table */
    PICTURES = 0x800FF478u, PALETTES = 0x800FE478u,             /* flat pictures, 16 bytes each, and 8 */
    PICTURE_BASE = 0x800B5340u, PALETTE_BASE = 0x800B533Eu, BLOOD = 33, BLOOD_PALETTE = 8,
};

/* Inside an object on the list of things to draw. */
enum {
    KIND = 12, WHEN = 0xFFFF,          /* what it is, and in the lower half when to draw it */
    PLACE = 36, CHARACTER = 140, LIMBS = 144, SHADOW = 388,
    LIMB_PLACE = 48,                   /* inside a limb */
    CHARACTER_SIZE = 576,
};

static int bodies_stay, blood_stays;
static uint32_t bodies[MOST_BODIES], body_count;
static uint32_t nobody;                /* a character that never minds being drawn, for all the bodies */
static struct stain { int16_t corner[4][3], middle[3]; uint8_t picture; uint64_t from; } stains[MOST_STAINS];
static unsigned stain_count, next_stain;
static uint32_t dice;

int mksf_is_prototype(void);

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
    body_count = nobody = stain_count = next_stain = 0;
    dice = 1999;
}

static uint32_t call(psx_cpu *c, uint32_t function, uint32_t argument) {
    c->r[4] = argument;
    psx_call(c, function, 0);
    return c->r[2];
}

static uint32_t word(psx_cpu *c, uint32_t address) { return psx_lw(c, address, 0); }

/* ---- bodies ------------------------------------------------------------------------------------------------- */
static int short_of_memory(psx_cpu *c) {
    uint32_t block = call(c, ALLOCATE, SPARE_MEMORY);
    if (block) call(c, RELEASE, block);
    return !block;
}

/* Around 0x8001AD00, which frees an object. */
void mksf_free_body(psx_cpu *c, psx_func original, uint32_t entry) {
    (void)entry;
    if (!bodies_stay || c->r[31] != BODY_IS_FREED) { original(c); return; }
    uint32_t body = c->r[4];
    int tight;
    c->r[29] -= 24;
    while ((tight = word(c, OBJECT_COUNT) > CROWDED || short_of_memory(c)) || body_count == MOST_BODIES) {
        if (!body_count) break;
        call(c, FREE_OBJECT, bodies[0]);
        memmove(bodies, bodies + 1, --body_count * sizeof bodies[0]);
    }
    if (!tight && !nobody && (nobody = call(c, ALLOCATE, CHARACTER_SIZE)) != 0)
        for (uint32_t i = 0; i < CHARACTER_SIZE; i += 4) psx_sw(c, nobody + i, 0, 0);
    if (!tight && nobody) {
        call(c, REST, body);
        psx_sw(c, body + KIND, word(c, body + KIND) & WHEN, 0);
        psx_sw(c, body + CHARACTER, nobody, 0);
        bodies[body_count++] = body;
    } else call(c, FREE_OBJECT, body);
    c->r[29] += 24;
    c->r[31] = BODY_IS_FREED;
}

/* ---- blood -------------------------------------------------------------------------------------------------- */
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

/* On entry to 0x8004FFA0: a0 is the wounded one, a1 the limb. */
void mksf_on_blood(psx_cpu *c) {
    if (!blood_stays) return;
    uint32_t body = c->r[4], limb = word(c, body + LIMBS + 4 * (c->r[5] & 0xFFFF)), shadow = word(c, body + SHADOW);
    if (!limb) return;
    int16_t floor = (int16_t)word(c, (shadow ? shadow : body) + PLACE + 4);
    for (int drops = 1 + roll(2); drops > 0; drops--) {
        static const int around[] = {0, 8, 24, 16};             /* a quad's corners go row by row */
        struct stain *s = &stains[next_stain];
        int x = (int)word(c, limb + LIMB_PLACE) + roll(120) - 60, z = (int)word(c, limb + LIMB_PLACE + 8) + roll(120) - 60;
        int size = 26 + roll(34), angle = roll(32);
        for (int i = 0; i < 4; i++) {
            s->corner[i][0] = (int16_t)(x + size * sine(angle + around[i] + 8) / 4096);
            s->corner[i][1] = floor;
            s->corner[i][2] = (int16_t)(z + size * sine(angle + around[i]) / 4096);
        }
        s->middle[0] = (int16_t)x;
        s->middle[1] = (int16_t)(floor - 90);                   /* the game sorts its shadows by this height */
        s->middle[2] = (int16_t)z;
        s->picture = (uint8_t)(3 + roll(4));                    /* the burst as it falls apart */
        s->from = psx_frames + 14 + (uint64_t)roll(12);         /* it has to come down first */
        next_stain = (next_stain + 1) % MOST_STAINS;
        if (stain_count < MOST_STAINS) stain_count++;
    }
}

/* Where a point is on the screen. Answers how far away it is. */
static uint32_t project(psx_cpu *c, const int16_t at[3], uint32_t *screen) {
    gte_write_data(c, 0, (uint16_t)at[0] | (uint32_t)(uint16_t)at[1] << 16);
    gte_write_data(c, 1, (uint32_t)(int32_t)at[2]);
    gte_command(c, 0x0180001, 0);                               /* RTPS */
    *screen = gte_read_data(c, 14);
    return gte_read_data(c, 19);
}

static void draw_stain(psx_cpu *c, const struct stain *s) {
    uint32_t at[4], middle, far = project(c, s->middle, &middle);
    if (far < 64 || far > 4000) return;
    for (int i = 0; i < 4; i++) if (project(c, s->corner[i], &at[i]) < 64) return;
    uint32_t picture = PICTURES + 16 * (psx_lh(c, PICTURE_BASE, 0) + BLOOD + s->picture);
    uint32_t palette = PALETTES + 8 * (psx_lh(c, PALETTE_BASE, 0) + BLOOD_PALETTE);
    uint32_t page = (psx_lhu(c, picture, 0) & ~0x60u) | 0x40;   /* taken away from what is there */
    uint32_t corner = psx_lhu(c, picture + 2, 0), right = (psx_lhu(c, picture + 8, 0) >> 8) - 1;
    uint32_t down = (psx_lhu(c, picture + 10, 0) - 1) << 8;
    uint32_t packet = word(c, FRAME), next = word(c, packet), order = word(c, packet + 4) + 4 * ((far & ~3u) + 4);
    const uint32_t quad[10] = {
        9u << 24 | (word(c, order) & 0xFFFFFF), 0x2E222204,     /* textured, translucent; blue, green, red */
        at[0], corner | psx_lhu(c, palette + 2, 0) << 16, at[1], (corner + right) | page << 16,
        at[2], corner + down, at[3], corner + right + down};
    for (uint32_t i = 0; i < 10; i++) psx_sw(c, next + 4 * i, quad[i], 0);
    psx_sw(c, order, (word(c, order) & 0xFF000000) | (next & 0xFFFFFF), 0);
    psx_sw(c, packet, next + 40, 0);
}

/* On entry to 0x8001A814: everything on the list of objects is about to be drawn. */
void mksf_draw_blood(psx_cpu *c) {
    if (!stain_count) return;
    for (uint32_t i = 0; i < 8; i++) gte_write_ctrl(c, (int)i, word(c, CAMERA + 4 * i));
    for (unsigned i = 0; i < stain_count; i++) if (stains[i].from <= psx_frames) draw_stain(c, &stains[i]);
}

/* ------------------------------------------------------------------------------------------------------------- */
/* On entry to 0x8001A510: the level is being taken down, and all objects with it. */
void mksf_on_level_end(psx_cpu *c) {
    if (nobody) call(c, RELEASE, nobody);
    body_count = nobody = stain_count = next_stain = 0;
}
