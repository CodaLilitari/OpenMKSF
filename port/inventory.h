/* What the player carries: items and weapons, the kombos he knows, his messages. And the menu in which he looks at them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_INVENTORY_H
#define MKSF_INVENTORY_H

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
DATA(80114840, struct carried_item g_carried[32])       /* by rank. Of several of a kind only one is here. */
DATA(800b470a, int16_t g_carried_count)
DATA(80118378, int16_t g_ammunition[6])                 /* how much there is, -1 for no end; weapon_kind.ammunition says for what */
DATA(800b5380, int16_t g_medipaks[4])                   /* how many of each, and free lives */
DATA(800b4970, int16_t g_last_item)                     /* nothing reads it */
DATA(800b51b0, int16_t g_took_ammunition_instead)       /* a weapon that he had already */

/* An item that lies somewhere (80056F10 draws it, and gives it to the player when he comes near). It begins as every object,
 * and is one of MODEL_ITEM. */
struct item_object {
    union {
        SIZE(0xC8)
        FIELD(0x24, struct point place)
        FIELD(0x58, uint8_t color[3])
        FIELD(0x80, int16_t turning[3])
        FIELD(0x8C, int32_t mesh_count)
        FIELD(0x90, REF(struct mesh) meshes)            /* model_files.h */
        FIELD(0x94, REF(struct object) companion)       /* would be freed with it, but there never is one */
        FIELD(0x98, uint16_t item)
        FIELD(0x9A, uint16_t marks)
        FIELD(0x9C, uint16_t frames_left)               /* 150 at first; counts only with LYING_VANISHES */
        FIELD(0x9E, uint16_t flags)
        FIELD(0xA0, uint16_t frames)                    /* since it is there */
        FIELD(0xA2, int16_t near)                       /* how near the player has to be to take it */
        FIELD(0xB8, int16_t stretch[3])                 /* counts only with object_matrix_stretched: 4096 for as it is */
        FIELD(0xC0, int32_t translucent)                /* if 800574E4 draws it */
    };
};
enum { LYING_BLINKS = 1, LYING_VANISHES = 2, LYING_CAN_BE_TAKEN = 4, LYING_STILL = 8, LYING_TRANSLUCENT = 0x20 }; /* item_object.flags */

/* 80031eb0 */ void inventory_reset(void);
/* 80031ee8 */ void inventory_drop_keys(void);          /* as a level ends */
/* 80031f74 */ struct object *item_place(int32_t item, int32_t marks, int32_t x, int32_t y, int32_t z);     // item: 0 to 38
/* 80032204 */ int32_t inventory_take(int16_t item, int16_t marks);     // item: 0 to 38; gives 0 if there is no room
/* 80032334 */ int32_t inventory_take_if_useful(int16_t item, int16_t marks);   // item: 0 to 38; nothing calls it
/* 800320fc */ void inventory_sort_in(void);            /* what was put behind the last one gets its place, but is not counted yet */
/* 8003242c */ void inventory_remove(int32_t place);    // place: 0 to 31
/* 800324bc */ struct carried_item *inventory_find(int16_t item, int16_t marks);    /* nothing calls it */
/* 80036320 */ void item_take_key(int32_t item);        /* does nothing: that it is in a line of g_item_kinds makes that a key */
/* 80036328 */ void item_use_nothing(int32_t place, int32_t item);

/* ---- kombos, experience and messages ----------------------------------------------------------------------------------- */

struct kombo {
    ref name;
    int16_t energy;                                     /* what he gets for it */
    int16_t presses[13];                                /* the buttons in turn as they are set at first, 0 at the end */
};
struct experience_level {
    int32_t next;                                       /* the experience that leads on to the next level */
    int16_t health, zero_1;                             /* the most he can have */
    int16_t last_kombo, zero_2;                         /* he knows all up to this one; -1 for none */
};
struct message { ref title, text; };                    /* In the text, 1 to 6 stand for the buttons for a low punch, a high punch, a low kick, */
                                                        /* a high kick, to look, and for the weapon. */

DATA(800ab7e4, struct kombo g_kombos[16])               /* 11 have a name */
DATA(800ab9f0, struct experience_level g_experience_levels[11])
DATA(800b5438, uint16_t g_experience_level)             /* 0 to 10; shown as 1 to 11 */
DATA(800b543c, uint32_t g_experience)
DATA(80118770, REF(struct message) g_messages[48])
DATA(800b542c, int16_t g_message_count)
DATA(800b49f0, int16_t g_message_is_new)                /* 1 until the inventory is opened or some time is over, else -1 */

/* ---- the menu ---------------------------------------------------------------------------------------------------------- */

enum { INVENTORY_PROCESS = 192, INVENTORY_OBJECT = 0x0FF00004 };                /* the status display has that id too */
enum { PAGE_ITEMS, PAGE_KOMBOS, PAGE_MESSAGES };        /* the three signs of the menu, and the pages behind them */
enum { INVENTORY_ITEMS, INVENTORY_KOMBOS, INVENTORY_MESSAGES, INVENTORY_SIGNS, INVENTORY_TO_PAGE = 5, INVENTORY_BACK };

/* With PAUSE_FOR_PAGE it can be opened too, and puts back what ran and was drawn before. */
DATA(800b51c4, int32_t g_inventory_state)               /* INVENTORY_... */
DATA(800b51ac, int32_t g_inventory_page)                /* PAGE_...: the sign that is chosen */
DATA(800b51a0, int32_t g_inventory_closes)
/* All of the menu moves behind the screen. This is where its signs are, and the pages lie around them: 16, 0 at first,
 * 16, 240 for the items, 512, 0 for the kombos, 16, -240 for the messages. */
DATA(800b4706, int16_t g_inventory_x)
DATA(800b4708, int16_t g_inventory_y)
DATA(800b46ec, int16_t g_chosen_item)                   /* its place in g_carried */
DATA(800b51ba, int16_t g_first_shown_item)              /* 9 have room, as on the page of kombos; 6 of messages */
DATA(800b51bc, int16_t g_chosen_kombo)
DATA(800b51be, int16_t g_first_shown_kombo)
DATA(800b49ee, int16_t g_chosen_message)
DATA(800b49ec, int16_t g_first_shown_message)
DATA(800b51c0, ref g_message_shown_from)                /* the text of the chosen one, five lines at a time, letter by letter */
DATA(800b51a8, ref g_message_shown_to)
DATA(800b51b8, int16_t g_message_lines)
DATA(800b4704, char g_no_message[2])                    /* a space, shown until one is chosen */
DATA(800b53ac, ref g_told_text)                         /* what 800684D8 has written letter by letter: here, what the item is */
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
