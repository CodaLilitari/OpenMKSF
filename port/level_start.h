/* How levels begin and end, and what is kept of the game meanwhile.
 *
 * A level has a program of its own (an .ovr file) with a `struct level` in it that says which files it needs. When it is done,
 * the player's state is kept in g_kept, saved if he wants (saved_games.h), and the next level begins with it. A level can have
 * checkpoints. They keep the state as well, and with it what is broken and who is dead: a lost life begins from there again,
 * with all health and energy.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVEL_START_H
#define MKSF_LEVEL_START_H

#include "experience.h"
#include "game.h"

/* ---- what is kept of the game ------------------------------------------------------------------------------------------ */

struct kept_game {
    union {
        SIZE(0xDC)
        FIELD(0x00, struct point start)                 /* where the first level begins; nobody reads it */
        FIELD(0x10, int16_t level)                      /* LEVEL_... */
        FIELD(0x12, int16_t difficulty)                 /* DIFFICULTY_... */
        FIELD(0x14, int16_t health)
        FIELD(0x16, int16_t ammunition[6])              /* g_ammunition, */
        FIELD(0x22, int16_t medipaks[4])                /* g_medipaks, */
        FIELD(0x2A, int16_t items[32])                  /* and g_carried: -1 after the last one */
        FIELD(0x6A, int16_t item_marks[32])             /* carried_item.marks of each */
        FIELD(0xAA, int16_t area)
        FIELD(0xAC, uint32_t weapons)
        FIELD(0xB0, uint32_t level_marks)
        FIELD(0xB4, uint32_t items_left)                /* a bit for each that lies about in the level and has not been taken */
        FIELD(0xB8, uint32_t enemies_left[4])           /* by area: a bit for each post whose enemy is not dead */
        FIELD(0xC8, uint32_t triggers_left)             /* a bit for each of the level's triggers that is not used up */
        FIELD(0xCC, int16_t experience_level)
        FIELD(0xD0, uint32_t experience)
        FIELD(0xD4, int32_t vibration)                  /* whether the controller shakes */
        FIELD(0xD8, int16_t energy)
        FIELD(0xDA, int16_t lives)                      /* only in a saved game */
    };
};
/* Five of its members are used all the time, and have names of their own as well: g_level_number and g_difficulty (game.h),
 * g_enemies_left (enemy_posts.h), g_triggers_left (level_triggers.h) and g_vibration_on (controllers.h). */
DATA(801195c0, struct kept_game g_kept)
DATA(801195b0, uint32_t g_enemies_left_elsewhere[4])    /* the same as enemies_left, for areas that the player has left */
DATA(800b5488, int16_t g_health_at_end)                 /* each level sets these two at its end: they go into g_kept */
DATA(800b548c, uint32_t g_weapons_at_end)
DATA(800b5494, uint32_t g_items_left)                   /* items_left as it is now */
DATA(800b5492, int16_t g_area_is_loaded)                /* so the function for a new area leaves the geometry as it is */

/* 8006f02c */ void game_new(void);                     /* src/mksf_level.c has a hook on it, for the level a game begins with */
/* 8006ed28 */ void game_keep(int32_t x, int32_t y, int32_t z, int16_t checkpoint);  /* `checkpoint` is 0 at the end of a level. The player begins again at that place. */
/* 8006eb84 */ void game_keep_for_next_level(void);
/* 8006e9a4 */ void player_take_kept(void);             /* gives him what g_kept has, and all there is with the cheats on */
/* 8006eaf8 */ void level_begin_at_checkpoint(void);
/* 8006ec44 */ void checkpoint_text_process(void);
/* 8006ebe8 */ void checkpoint_text_draw(const struct text_object *text);

/* Windows, crates and other fixtures (level_geometry.h) that are broken: a bit for each, by area. A checkpoint keeps a copy. */
DATA(801196c0, uint8_t g_broken_fixtures[5][33])
DATA(80119768, uint8_t g_broken_fixtures_kept[5][33])
/* 800716ec */ void broken_fixtures_keep(void);
/* 800717a8 */ void broken_fixtures_take_kept(void);
/* 80071864 */ void broken_fixtures_apply(void);        /* to the fixtures of the area, which come whole from the disc */

/* ---- a level begins ------------------------------------------------------------------------------------------------------ */

/* Where the items of a level lie */
struct placed_item {
    uint16_t item;                                      /* ITEM_..., NO_MORE_ITEMS behind the last one */
    uint16_t marks;                                     /* as in struct carried_item */
    struct point place;
    int32_t zero;
    uint16_t only_for;                                  /* 0, or the model of the player for whom it is there */
    uint16_t pad;
};
enum { NO_MORE_ITEMS = 6969 };

DATA(800abca0, int16_t g_models_always[29])             /* numbers of models that every level needs, -1 at the end */
DATA(800b45f0, int16_t g_level_numbers_unread[3])       /* 0, 1024 and 400, in the Warehouse 512 and 250. Nobody reads these, nor the next three. */
DATA(800b4628, int32_t g_level_zero_unread)
DATA(800b4cf0, int32_t g_level_zero_unread_2)
DATA(800b4cf4, int16_t g_level_zero_unread_3)

/* 800719d8 */ void level_load(void);
/* 800714d8 */ void level_set_defaults(void);           /* light, fog and the like, before the level changes them; and loads its samples */
/* 800713dc */ void level_load_files(void);             /* textures, geometry, the archive; and makes the player */
/* 800715e4 */ void level_load_models(void);
/* 80071684 */ void level_load_motions(void);           /* level.motion_banks */
/* 80071254 */ void level_items_place(void);
/* 80071348 */ void level_item_taken(const struct object *item);                /* by its place: so it is not there again after a checkpoint */
/* 800719a8 */ void area_begin_again_process(void);     /* at a checkpoint in another area than the first; only the Warehouse has any */

/* The demo: the Warehouse, which plays by itself when nobody does anything at the title */
/* 80071d8c */ void demo_process(void);                 /* leaves the level when it is over */
/* 80071cf4 */ void demo_text_draw(void);

/* ---- and ends ------------------------------------------------------------------------------------------------------------ */

/* Every level calls the first at its end, but the last one, which calls the second. */
/* 8007112c */ void level_finish(void);
/* 800711b4 */ void game_finish(void);                  /* saving unlocks the cheats then */

/* ---- cheats -------------------------------------------------------------------------------------------------------------- */

DATA(800abcdc, int16_t g_cheat_items[7])                /* five weapons and the detonator, -1 at the end */

/* The first two are what the player gets with the cheats on. Nobody calls the others. */
/* 800721e0 */ void cheat_weapons(void);                /* and 999 of all ammunition */
/* 80072180 */ void cheat_experience(void);             /* the last level */
/* 80072274 */ void cheat_lives(void);                  /* 99 */
/* 800721cc */ void cheat_invisible(void);
/* 8007216c */ void cheat_level_marks(void);            /* all doors and switches of the first eight bits */

#endif
