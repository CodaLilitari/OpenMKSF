/* Where the C may leave something else than the original does, for the check that compares the two (psyq-recomp's
 * docs/port.md). Nothing in the game reads any of it for what it is.
 *
 * One line for each thing in the lists, so that several people can add to them at the same time.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "animation_scripts.h"
#include "behaviors.h"
#include "attacks_and_deaths.h"
#include "character_making.h"
#include "character_movement.h"
#include "chip_voices.h"
#include "disc_files.h"
#include "enemy_posts.h"
#include "floor_plans.h"
#include "experience.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "heap.h"
#include "inventory.h"
#include "inventory_screen.h"
#include "level_geometry.h"
#include "library.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "no_face.h"
#include "particles.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "process.h"
#include "sequence_tracks.h"
#include "sound_driver.h"

struct stretch { uint32_t address, bytes; };
#define ALL_OF(data) {ADDRESS_##data, sizeof data}

static int is_in(const struct stretch *list, unsigned count, uint32_t address) {
    for (unsigned i = 0; i < count; i++) if (address - list[i].address < list[i].bytes) return 1;
    return 0;
}
#define IS_IN(list, address) is_in(list, sizeof list / sizeof list[0], address)

/* ---- what may differ ----------------------------------------------------------------------------------------------------- */

static const struct stretch may_differ[] = {
    ALL_OF(g_small_stack),
    {0x800AE760u, 4},                                       /* where InitGeom, of the library, was called from, */
    {0x8011C010u, 4},                                       /* and a function that it calls */
    {ADDRESS_g_quad_divider + sizeof g_quad_divider, 0x32C},        /* what DivideF4 works on, behind what it is given */
    {0x80010508u, 4},                                       /* where DecDCTvlc notes how far it has to fill up */
    {0x800AC134u, 4},                                       /* What SpuSetTransferMode and SpuInitMalloc note for others of the */
    {0x800AC188u, 4},                                       /* library's functions. Those are native and do not look. */
    {0x800AC1F8u, 12},
    {0x80121F28u, 0x110},                                   /* The functions of the sound driver kept their variables in fixed */
    {0x80122050u, 0xC0},                                    /* places: sequence_tracks.c and chip_voices.c. */
};

int port_may_differ(uint32_t address) {
    /* A process that sleeps keeps its place on its fiber, not in these. */
    uint32_t in_process = address - g_running;
    if (in_process >= offsetof(struct process, entry) && in_process < offsetof(struct process, began)) return 1;
    /* What a process has as its frame pointer when it begins is whatever lies in that register. */
    if (*(const uint32_t *)port_ram(address - offsetof(struct process, frame_pointer) + offsetof(struct process, guard)) == PROCESS_GUARD)
        return 1;
    /* Where in the game's code a block was asked for */
    if (address - ADDRESS_g_blocks < sizeof g_blocks) return (address - ADDRESS_g_blocks) & 4;
    if (address - ADDRESS_g_kept_blocks < sizeof g_kept_blocks) return (address - ADDRESS_g_kept_blocks) & 4;
    return IS_IN(may_differ, address);
}

/* The stack that processes with a small one take for a while; and the scratchpad. That is where the original has its stack while it
 * draws, and where quad_split and leaf_set_unpack do their work. Nothing is ever kept there. */
static const struct stretch stacks[] = {
    {0x801044F8u, 0x838},
    {0x1F800000u, 0x400},
};

int port_is_stack(uint32_t address) { return IS_IN(stacks, address); }

/* ---- what is always the same --------------------------------------------------------------------------------------------- */

/* For as long as the game runs, so that no trial has another value there. */
static const struct stretch never_changes[] = {
    {0x800104E0u, 0x3C64},                                  /* what the compiler put between the first function and the others: */
                                                            /* texts, numbers and the tables of switches */
    {0x800B43E8u, 8},                                       /* "sf.cdf". Each source file of the original that asks for the */
    {0x800B4410u, 8},                                       /* archive had the name for itself. */
    {0x800B445Cu, 8},
    {0x800B446Cu, 8},
    {0x800B4534u, 8},
    {0x800B4638u, 8},
    {0x800B4AC0u, 8},
    {0x800B4630u, 8},                                       /* a backslash and ;1 for disc_path */
    {0x800B48C0u, 8},                                       /* a line feed and a sign for level_choice_draw */
    {0x800B4958u, 16},                                      /* "cyl_r" and "fxmaps" for arms_glow_find_textures */
    {0x800B49F8u, 0xB0},                                    /* short texts: of messages and pages, names of kombos and levels, */
    {0x800B4AB0u, 8},                                       /* and what is said about the memory card */
    ALL_OF(g_big_stack),
    ALL_OF(g_running),                                      /* while one process runs, and when it goes on after a sleep */
    ALL_OF(g_animation_commands),
    ALL_OF(g_animation_states),
    {0x800A0E70u, 0x12F8},                                  /* the scripts of the animations, */
    {0x800A2F5Cu, 0x5264},                                  /* and more of them */
    ALL_OF(g_behaviors),
    ALL_OF(g_behaviors_of),
    ALL_OF(g_way_out_chances),                              /* rows of a table with four of them */
    ALL_OF(g_sounds),                                       /* The way to play one is a row of the next table. */
    ALL_OF(g_sound_ways),
    ALL_OF(g_limbs_inward),
    ALL_OF(g_post_conditions),
    ALL_OF(g_post_actions),
    ALL_OF(g_order_commands),
    ALL_OF(g_shakes),
    ALL_OF(g_kombos),
    ALL_OF(g_experience_levels),
    ALL_OF(g_old_fight_specials),
    {0x800AC100u, 0x104},                                   /* The library's own: where the sound chip is, how large its memory */
                                                            /* is, and whether SpuInit has run (the native one never says so); */
    {0x800ADF50u, 0x6010},                                  /* its sines, arctangents and roots, and how it found the GPU */
    ALL_OF(g_quad_divider),                                 /* what DivideF4 is given: library.c says what to try */
    ALL_OF(g_pause_menu_steps),                             /* which menu follows which */
    ALL_OF(g_game_over_steps),
    ALL_OF(g_pause_menu),                                   /* and what is in them */
    ALL_OF(g_pause_2_menu),
    ALL_OF(g_sure_menu),
    ALL_OF(g_game_over_menu),
    ALL_OF(g_items_page),                                   /* what the pages of the inventory are made of */
    ALL_OF(g_kombos_page),
    ALL_OF(g_messages_page),
    ALL_OF(g_items_page_textures),
    ALL_OF(g_kombos_page_textures),
    ALL_OF(g_messages_page_textures),
    ALL_OF(g_old_inventory_layouts),
    ALL_OF(g_item_kinds),
    ALL_OF(g_cell_steps),
    ALL_OF(g_blow_animations),
    ALL_OF(g_sidestep_strides),
    ALL_OF(g_stance_sidestep_strides),
    ALL_OF(g_ledge_strides),
    {0x800ADF50u, 0x804},                                   /* The library's tables: sines, */
    {0x800AE770u, 0x4B24},                                  /* square roots, both together, angles */
    {0x800B3FE0u, 12},                                      /* constants of its sprintf; ours is that of C */
    {0x800B4744u, 3},                                       /* "%c", with a number behind it in the same word; */
    {0x800B4794u, 4},                                       /* the sign for Cross; */
    {0x800B49DCu, 8},                                       /* and that with " - %s". The check does not see that these are texts. */
    ALL_OF(g_skeleton_body),
    ALL_OF(g_skeleton_body_2),
    ALL_OF(g_skeleton_tasia),
    ALL_OF(g_skeleton_with_flaps),
    ALL_OF(g_skeleton_tremor),
    ALL_OF(g_skeleton_short_body),
    ALL_OF(g_skeleton_short_body_2),
    ALL_OF(g_skeleton_goro),
    {ADDRESS_g_motion_banks + 4 * 9, 4},                    /* always 0: there are only nine files */
    ALL_OF(g_outputs),                                      /* The tables of the sound driver, */
    ALL_OF(g_quiet_functions),
    ALL_OF(g_chip_functions),
    ALL_OF(g_sound_command_bytes),
    {ADDRESS_g_most_voices, 32},                            /* how many of everything it has room for, */
    {ADDRESS_g_tracks_to_look_at, 16},                      /* and where all of that is, as it was noted when the instruments */
    {ADDRESS_g_chip_state, 44},                             /* were loaded */
    {ADDRESS_g_the_sound_state, offsetof(struct sound_state, sequences)},
    {ADDRESS_g_the_sound_state + offsetof(struct sound_state, pad), sizeof(struct sound_state) - offsetof(struct sound_state, pad)},
    ALL_OF(g_picture),                                      /* Packets go into the picture that is made, where it has room for */
    {ADDRESS_g_pictures, offsetof(struct picture, order_table)},                        /* them: never over something else. */
    {ADDRESS_g_pictures + sizeof(struct picture), offsetof(struct picture, order_table)},
};

/* What is noted of a loaded model, and the head of its file: with another kind or more joints, parts would be made of things that
 * are none. */
static int is_of_a_model(uint32_t address) {
    for (int i = 0; i < MOST_MODELS; i++) {
        const struct model *model = AT(struct model, g_models[i]);
        if (!model) continue;
        if (address - g_models[i] < sizeof *model || address - model->file < sizeof(struct skin_file)) return 1;
    }
    return 0;
}

/* The library in movilib.ovr, with its table of codes. At other times motions lie there. */
static int is_of_the_movie_library(uint32_t address) {
    enum { LIBRARY_BYTES = 72624 };
    const uint32_t motions = 0xABCD0123u;
    return address - g_movie_region < LIBRARY_BYTES && *AT(const uint32_t, g_movie_region) != motions;
}

int port_never_changes(uint32_t address) {
    /* The tree of a level: which nodes follow a node, which leaf it is, and the ball around it. With other numbers it could lead
     * back to itself, where the original goes on until its stack is full, to no leaf at all, or to where no captured call was. */
    enum { MOST_NODES = 256 };                              /* The number that belongs to a captured call is not always there. */
    const uint32_t in_nodes = address - g_level_nodes, in_node = in_nodes % sizeof(struct level_node);
    if (in_nodes < MOST_NODES * sizeof(struct level_node) && in_node >= offsetof(struct level_node, negative) &&
        in_node < offsetof(struct level_node, plane) &&
        (in_node < offsetof(struct level_node, light_note) || in_node >= offsetof(struct level_node, center))) return 1;
    /* What belongs to a fixture: how many faces it has and which, its solid, and what it and its chunks look like when it breaks.
     * These are numbers in the level's file. With more faces than there are, a texture that slides would take along all that lies
     * behind them. */
    enum { MOST_FIXTURES = 64 };
    const uint32_t in_fixtures = address - g_fixtures, in_fixture = in_fixtures % sizeof(struct fixture);
    if (in_fixtures < MOST_FIXTURES * sizeof(struct fixture) &&
        (in_fixture < offsetof(struct fixture, angles) ||
         (in_fixture >= offsetof(struct fixture, solid) && in_fixture < offsetof(struct fixture, toughness)))) return 1;
    /* The posts of an area: the condition of one and its action are numbers of rows of small tables. */
    enum { MOST_POSTS = 34 };
    const uint32_t in_posts = address - g_area_posts, in_post = in_posts % sizeof(struct enemy_post);
    if (in_posts < MOST_POSTS * sizeof(struct enemy_post) &&
        (in_post == offsetof(struct enemy_post, wait) || in_post == offsetof(struct enemy_post, how))) return 1;
    /* The walls, floors and lights of each leaf: numbers again, and how many there are. The lists follow each other in the file. */
    enum { LISTS = 0x1800 };
    if (g_leaf_walls && address - g_leaf_walls < LISTS) return 1;
    /* A particle that is free has no kind, and no age either. */
    const uint32_t in_particles = address - ADDRESS_g_particles;
    if (in_particles < sizeof g_particles && in_particles % sizeof(struct particle) == offsetof(struct particle, kind) &&
        g_particles[in_particles / sizeof(struct particle)].kind == -1) return 1;
    /* The floor plans of a level: the numbers of each belong to its cells, which are 128 or 256 wide. */
    enum { MOST_FLOOR_PLANS = 3 };
    if (address - g_floor_plans < MOST_FLOOR_PLANS * sizeof(struct floor_plan)) return 1;
    return is_of_a_model(address) || is_of_the_movie_library(address) || IS_IN(never_changes, address);
}

/* ---- what never comes back ------------------------------------------------------------------------------------------------ */

int port_never_returns(uint32_t function) { return function == 0x80017394u; }           /* process_end */

/* ---- how much counts ----------------------------------------------------------------------------------------------------- */

/* What a command for the drive has with it. For those that have nothing it is one byte and not none, since then the check would
 * compare the pointers themselves. */
uint32_t port_looks_at(uint32_t function, unsigned argument, uint32_t first, uint32_t bytes) {
    int is_command = function == FUNCTION(CdControl) || function == FUNCTION(CdControlF) || function == FUNCTION(CdControlB);
    if (!is_command || argument != 1) return bytes;
    switch (first) {
    case 2: case 3: case 6: case 21: case 22: case 27: return 3;                /* a place on the disc: to go there, play or read */
    case 13: return 2;                                                          /* a file and a channel */
    default: return 1;                                                          /* a mode, or nothing */
    }
}

/* The settings for the sound chip have a word `what` with a bit for every part that is meant; if it is 0, all are. The others
 * are often never set. */
struct setting { uint32_t bit; uint8_t at, bytes; };

static uint64_t not_meant(uint32_t what, const struct setting *parts, unsigned count) {
    uint64_t left_alone = 0;
    for (unsigned i = 0; what && i < count; i++)
        if (!(what & parts[i].bit)) left_alone |= ((1ull << parts[i].bytes) - 1) << parts[i].at;
    return left_alone;
}

uint64_t port_ignores(uint32_t function, unsigned argument, const void *what) {
    static const struct setting common[] = {
        {0x1, 4, 2}, {0x2, 6, 2}, {0x4, 8, 2}, {0x8, 10, 2}, {0x10, 12, 2}, {0x20, 14, 2}, {0x40, 16, 2}, {0x80, 18, 2},
        {0x100, 20, 4}, {0x200, 24, 4}, {0x400, 28, 2}, {0x800, 30, 2}, {0x1000, 32, 4}, {0x2000, 36, 4}
    };
    static const struct setting voice[] = {
        {0x1, 8, 2}, {0x2, 10, 2}, {0x4, 12, 2}, {0x8, 14, 2}, {0x10, 20, 2}, {0x20, 22, 2}, {0x40, 24, 2}, {0x80, 28, 4},
        {0x10000, 32, 4}, {0x100, 36, 4}, {0x200, 40, 4}, {0x400, 44, 4}, {0x800, 48, 2}, {0x1000, 50, 2}, {0x2000, 52, 2},
        {0x4000, 54, 2}, {0x8000, 56, 2}, {0x20000, 58, 2}, {0x40000, 60, 2}
    };
    static const struct setting reverb[] = {{0x1, 4, 4}, {0x2, 8, 2}, {0x4, 10, 2}, {0x8, 12, 4}, {0x10, 16, 4}};
    const uint64_t what_is_now = 0xFull << 16 | 3ull << 26; /* parts of a voice's that are only there for answers */
    if (argument) return 0;
    if (function == FUNCTION(SpuSetCommonAttr))
        return not_meant(((const struct spu_common *)what)->what, common, sizeof common / sizeof common[0]);
    if (function == FUNCTION(SpuSetReverbModeParam) || function == FUNCTION(SpuSetReverbDepth))
        return not_meant(((const struct spu_reverb *)what)->what, reverb, sizeof reverb / sizeof reverb[0]);
    if (function == FUNCTION(SpuSetVoiceAttr) || function == FUNCTION(SpuSetKeyOnWithAttr))
        return not_meant(((const struct spu_voice *)what)->what, voice, sizeof voice / sizeof voice[0]) | what_is_now;
    return 0;
}
