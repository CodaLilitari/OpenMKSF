/* What the player carries, and the menu in which he looks at that, at the kombos he knows and at his messages.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_INVENTORY_H
#define MKSF_INVENTORY_H

#include "experience.h"
#include "game.h"

/* ---- items ------------------------------------------------------------------------------------------------------------ */

enum {
    ITEM_POWER_ROOM_KEY, ITEM_SECURITY_KEYCARD,
    ITEM_MACHINE_GUN, ITEM_SHOTGUN, ITEM_ROCKET_LAUNCHER, ITEM_SNIPER_RIFLE,    /* one more than a character's `weapon` */
    ITEM_GRENADE_LAUNCHER, ITEM_DYNAMITE, ITEM_KANOS_BLADE, ITEM_JAREKS_BLADE, ITEM_ORB, ITEM_BROWNING, ITEM_JAXHAMMER,
    ITEM_9MM_CLIP, ITEM_SHELLS, ITEM_ROCKETS, ITEM_GRENADES, ITEM_SNIPER_CARTRIDGE, ITEM_DETONATOR, /* as in g_ammunition */
    ITEM_SMALL_MEDIPAK, ITEM_MEDIUM_MEDIPAK, ITEM_LARGE_MEDIPAK, ITEM_FREE_LIFE,                    /* as in g_medipaks */
    ITEM_SPECIAL_FORCES_KEY, ITEM_BOILER_ROOM_KEY, ITEM_CELLAR_KEY, ITEM_CONTROL_ROOM_KEY, ITEM_KEYCARD_1, ITEM_KEYCARD_2,
    ITEM_KEYCARD_3, ITEM_GOLD_KEY, ITEM_BRONZE_KEY, ITEM_BLUE_KEY, ITEM_RED_KEY,
    ITEM_EMERALD, ITEM_AMETHYST, ITEM_RUBY, ITEM_RED_DRAGON_EYE, ITEM_PURPLE_DRAGON_EYE,
    ITEM_KINDS
};

/* What is lower comes first in the menu. */
enum { RANK_SMALL_MEDIPAK, RANK_MEDIUM_MEDIPAK, RANK_LARGE_MEDIPAK, RANK_WEAPON = 5, RANK_KEY = 8, RANK_AMMUNITION = 10,
       RANK_NOT_KEPT = 11 };                            /* a free life: it works and is gone */

/* In the menu, the chosen item looks `far` off: 4096 is as it is, and more is smaller. The weapon in the hand and its
 * ammunition are at x, y: the ammunition `far_in_hand` off, the weapon by a quarter of that. */
struct item_kind {
    ref use;                                            /* the function for when it is chosen: with its place, its kind */
    ref take;                                           /* the one for when it is picked up: with its kind */
    ref name, description;
    uint16_t model;                                     /* its row in g_model_files */
    uint16_t far_in_hand, far;
    uint16_t x, y, zero;
    int32_t rank;
};

/* One that is carried, or lies about, or that somebody has who is beaten */
struct carried_item {
    uint16_t item;
    uint16_t marks;                                     /* a key also sets these in g_level_marks: that is what opens doors */
};

DATA(8009f000, struct item_kind g_item_kinds[40])       /* the last one is empty */
enum { MOST_CARRIED = 32 };
DATA(80114840, struct carried_item g_carried[32])       /* by rank. Of several of a kind only one is here. */
DATA(800b470a, int16_t g_carried_count)
DATA(80118378, int16_t g_ammunition[6])                 /* how much there is, -1 for no end; weapon_kind.ammunition says for what */
DATA(800b5380, int16_t g_medipaks[4])                   /* how many of each, and free lives */
DATA(800b4970, int16_t g_last_item)                     /* nothing reads it */
DATA(800b51b0, int16_t g_took_ammunition_instead)       /* a weapon that he had already */

/* What lies or flies about: an item, a rocket, a piece of somebody, the ring of a shock wave, the sky. It begins as every object
 * and has these where a character has its limbs. Its model is a MODEL_ITEM or MODEL_SKY. item_draw gives an item to the player
 * when he comes near. */
struct item_object {
    union {
        SIZE(0xC8)
        FIELD(0x0C, uint32_t id)                        /* these first ones as in struct object */
        FIELD(0x10, ref draw)
        FIELD(0x24, struct point place)
        FIELD(0x58, uint8_t color[3])
        FIELD(0x64, ref find_matrix)
        FIELD(0x68, struct point speed)
        FIELD(0x78, int16_t angles[3])
        FIELD(0x80, int16_t turning[3])
        FIELD(0x88, int32_t sight_radius)
        FIELD(0x8C, int32_t mesh_count)
        FIELD(0x90, REF(struct mesh) meshes)            /* model_files.h */
        FIELD(0x94, REF(struct object) companion)       /* would be freed with it, but there never is one */
        FIELD(0x98, uint16_t item)                      /* what he gets, */
        FIELD(0x9A, uint16_t marks)                     /* and what comes with it, as in struct carried_item */
        FIELD(0x9C, uint16_t frames_left)               /* 150 at first; counts only with LYING_VANISHES */
        FIELD(0x9E, uint16_t flags)
        FIELD(0xA0, uint16_t frames)                    /* since it is there */
        FIELD(0xA2, int16_t near)                       /* how near the player has to be to take it */
        FIELD(0xA8, struct color sky_color)             /* of the sky as a whole */
        FIELD(0xB8, int16_t stretch[3])                 /* counts only with object_matrix_stretched: 4096 for as it is */
        FIELD(0xC0, int32_t translucent)                /* if debris_draw draws it */
        FIELD(0xC4, int32_t shines)                     /* how far the light reaches that goes with something thrown, 0 for none */
    };
};
enum { LYING_BLINKS = 1, LYING_VANISHES = 2, LYING_CAN_BE_TAKEN = 4, LYING_STILL = 8, LYING_TRANSLUCENT = 0x20 }; /* item_object.flags */

/* 80031eb0 */ void inventory_reset(void);
/* 80031ee8 */ void inventory_drop_keys(void);          /* as a level ends */
/* 80031f74 */ struct object *item_place(int32_t item, int32_t marks, int32_t x, int32_t y, int32_t z);     // item: 0 to 38
/* 80032204 */ int32_t inventory_take(int16_t item, int16_t marks);     // item: 0 to 38; gives 0 if there is no room
GONE(80032334, "takes an item, but no medipak that would be wasted. Nothing calls it, and it has two mistakes.")
/* 800320fc */ void inventory_sort_in(void);            /* what was put behind the last one gets its place, but is not counted yet */
/* 8003242c */ void inventory_remove(int32_t place);    // place: 0 to 31
/* 800324bc */ struct carried_item *inventory_find(int16_t item, int16_t marks);    /* nothing calls it */
/* 80036320 */ void item_take_key(int32_t item);        /* does nothing: that it is in a line of g_item_kinds makes that a key */
/* 80036328 */ void item_use_nothing(int32_t place, int32_t item);

/* ---- the menu ---------------------------------------------------------------------------------------------------------- */

enum { PAGE_ITEMS, PAGE_KOMBOS, PAGE_MESSAGES };        /* the three signs of the menu, and the pages behind them */
enum { INVENTORY_ITEMS, INVENTORY_KOMBOS, INVENTORY_MESSAGES, INVENTORY_SIGNS, INVENTORY_TO_PAGE = 5, INVENTORY_BACK };
enum { LINES_OF_ITEMS = 9, LINES_OF_KOMBOS = 9, LINES_OF_MESSAGES = 6 };        /* so many have room on their pages */
enum { SOUND_NO_USE = 170, SOUND_MENU_SLIDES = 187 };

/* With PAUSE_FOR_PAGE it can be opened too, and puts back what ran and was drawn before. */
DATA(800b51c4, int32_t g_inventory_state)               // 0 to 3: INVENTORY_... The other two only follow in the process itself.
DATA(800b51ac, int32_t g_inventory_page)                /* PAGE_...: the sign that is chosen */
DATA(800b51a0, int32_t g_inventory_closes)
/* All of the menu moves behind the screen. This is where its signs are, and the pages lie around them: 16, 0 at first,
 * 16, 240 for the items, 512, 0 for the kombos, 16, -240 for the messages. */
DATA(800b4706, int16_t g_inventory_x)
DATA(800b4708, int16_t g_inventory_y)
DATA(800b46ec, int16_t g_chosen_item)                   /* its place in g_carried */
DATA(800b51ba, int16_t g_first_shown_item)
DATA(800b51bc, int16_t g_chosen_kombo)
DATA(800b51be, int16_t g_first_shown_kombo)
DATA(800b51c0, ref g_message_shown_from)                /* the text of the chosen one, five lines at a time, letter by letter */
DATA(800b51a8, ref g_message_shown_to)
DATA(800b51b8, int16_t g_message_lines)
DATA(800b4704, char g_no_message[2])                    /* a space, shown until one is chosen */
DATA(800a0bb0, char g_no_items[12])
DATA(800b4730, int32_t g_times_inventory_opened)        /* nothing reads this one and the next two */
DATA(800b46f8, int32_t g_inventory_zero)
DATA(800b51a4, int32_t g_inventory_128)

/* 80032528 */ void inventory_open(void);
/* 8003255c */ void inventory_close(void);
/* 80032c78 */ void inventory_process(void);
/* 80032a4c */ void inventory_describe(void);
/* 80032aac */ void inventory_use(void);
/* 80032b74 */ void inventory_scroll(void);             /* keeps what is chosen on the list, and what is shown around it */
/* 80032be8 */ void kombos_scroll(void);

#endif
