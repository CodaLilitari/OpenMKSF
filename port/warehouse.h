/* The Warehouse, the first level (level1.ovr), and the hall of its boss (level1b.ovr).
 *
 * It is the only level with more than one area: four files of geometry take turns in memory. Area 0 has the two lowest storeys, which
 * the lift calls B and 1, and areas 1, 2 and 3 have storeys 2, 3 and 4. The lift only goes once the power is on: the switch is behind
 * a door that needs a key. On storey 3 there is a key card for two security doors, and a fire alarm that opens the fire escape of
 * storey 2. He goes out there and comes in again on storey 3, where the door to the boss is. (All of that behind the lift is read from
 * the level's data: no recorded run has got there.)
 *
 * Nearly all functions here are processes. They are started by the level's triggers (level_triggers.h), with the door that the
 * trigger is for, or by warehouse_begin.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_WAREHOUSE_H
#define MKSF_WAREHOUSE_H

#include "enemy_posts.h"
#include "experience.h"                                 /* struct message */
#include "floor_plans.h"                                /* struct floor_plan_file */
#include "game.h"
#include "inventory.h"                                  /* struct carried_item */
#include "level_start.h"                                /* struct placed_item */
#include "level_triggers.h"
#include "library.h"

/* ---- what is done and what is there ---------------------------------------------------------------------------------------------- */

enum {                                                  /* g_level_marks, here */
    WAREHOUSE_HAS_BEGUN = 0x01,
    WAREHOUSE_HAS_KEY = 0x08,                           /* that of the power room */
    WAREHOUSE_HAS_KEY_CARD = 0x10,
    WAREHOUSE_ALARM_RINGS = 0x20,
    WAREHOUSE_HAS_POWER = 0x40
};
/* Fixtures of the level that stand for something that has two looks: the other one is hidden. They are counted anew in each area. */
enum {
    POWER_SWITCH_OFF = 9, POWER_SWITCH_ON = 10,         /* in area 0 */
    SECURITY_DOOR = 9, OTHER_SECURITY_DOOR = 10,        /* in area 2, as are the next two */
    ALARM_RINGING = 13, ALARM_SILENT = 14
};
/* The processes here are LEVEL_PROCESS, as all that triggers start, but for WAREHOUSE_AREA_PROCESS and FLICKER_PROCESS. */

/* The names of these tables have the same endings as in level_tables.h. */
DATA(level1:801275d4, struct level g_warehouse)
DATA(level1:801261f0, struct message g_warehouse_message)                       /* what he is to do */
DATA(level1:80126178, struct door g_warehouse_doors[10])
enum {                                                  /* its rows: not all of them are doors */
    DOOR_OF_ENTRANCE, DOOR_OF_POWER_ROOM, PLACE_OF_POWER_SWITCH, DOOR_OF_FIRE_ESCAPE, DOOR_OF_FIRE_ESCAPE_UNLOCKED /* nobody uses it */,
    DOOR_OF_BOSS, DOOR_UNUSED, DOOR_OF_SECURITY, OTHER_DOOR_OF_SECURITY, PLACE_OF_ALARM
};
DATA(level1:801261fc, struct trigger g_warehouse_triggers[12])                  /* a list for each area, one behind the other */
enum { TRIGGER_OF_ENTRANCE = 0, TRIGGER_OF_ALARM = 8 };                         /* their places in it */
DATA(level1:80125b90, struct placed_item g_warehouse_items[16])                 /* the last one ends the list */
DATA(level1:80125d10, struct carried_item g_warehouse_drops[1])                 /* what enemies could leave: a small medipak. No post here has it. */
DATA(level1:80125d34, struct enemy_post g_warehouse_posts[34])                  /* 12, 4, 10 and 8 of them */
DATA(level1:80125fdc, struct enemy_area g_warehouse_areas[4])
DATA(level1:8012600c, struct enemy_posts g_warehouse_enemy_posts)
DATA(level1:80126018, struct level_event g_warehouse_events[1])                 /* empty */
DATA(level1:80126058, struct enemy_order g_warehouse_orders[36])
DATA(level1:801264cc, uint16_t g_warehouse_scripts[2150])                       /* those of the orders, one after the other */
DATA(level1:80125d14, struct floor_plan_file g_warehouse_floor_plans[4])
DATA(level1:80127598, REF(const char) g_warehouse_geometry[5])                  /* four and 0 */
DATA(level1:80125aec, int16_t g_warehouse_models[18])   /* their numbers, -1 at the end */
DATA(level1:80125b10, int16_t g_warehouse_motion_banks[4])                      /* the same */
DATA(level1:801275c4, ref g_warehouse_unread[4])        /* perhaps a list of .map files for each area: all four are the same, which is empty, but five names stand behind its end */

/* level1:80125464 */ void warehouse_begin(void);       /* level.begin */
/* The program calls this one when he starts again at a checkpoint in another area than the first: at its address, which is the same
 * for all levels, since no other one has a second area. */
/* level1:80123c5c */ void warehouse_area_enter(int32_t area);                  /* the geometry of that area, unless g_area_is_loaded, and all that belongs to it */  // area: 0 to 3
/* level1:801257a8 */ void warehouse_area_1_process(void);                      /* these two are empty */
/* level1:801257b0 */ void warehouse_area_2_process(void);
/* level1:801256d8 */ void warehouse_leave_process(void);                       /* through the door to the boss */

/* ---- doors and switches -------------------------------------------------------------------------------------------------------------- */

/* Beside door_open_process, which opens the others */
/* level1:80125750 */ void power_room_door_process(void);                       /* starts door_open_process for it */
/* level1:8012338c */ void power_switch_process(void);  /* a checkpoint. After it the sound of the power fades away. */
/* level1:801235b8 */ void fire_alarm_process(void);    /* another one */
/* level1:80122ae4 */ void fire_escape_process(const struct door *door);        /* It shuts behind him when he has gone through, and he is in area 2. */
/* level1:80122844 */ int32_t fire_escape_open(const struct door *door, int32_t by);  /* turns it by that much in each frame. Gives its angle at the end. */
/* level1:801230b8 */ void fire_escape_shut(const struct door *door, int32_t angle, int32_t by);  /* the same, for 16 frames */
/* level1:801252c8 */ void door_put_open_process(const struct door *door, int32_t way);  /* at once: a quarter turn, to the one side if `way` is above 0, else to the other. For a checkpoint. */

/* ---- the lift ------------------------------------------------------------------------------------------------------------------------- */

struct lift_stop {
    REF(const char) name;                               /* B, 1, 2, 3 or 4; nobody reads it */
    int16_t left, right;                                /* the fixtures that are the halves of its door */
    int16_t inside, button;                             /* spots of the level (g_level_spots): in the cabin, and in front of the door */
    int16_t unread[2];
    uint32_t marks;                                     /* what g_level_marks must have for the button to work: nothing */
    uint32_t in_area;                                   /* a bit for each stop that is in the same area as this one */
};
DATA(level1:80125b18, struct lift_stop g_lift_stops[5])
enum { LIFT_STOPS = 5 };
DATA(800b53f8, int16_t g_lift_stop_count)               /* these five */
DATA(level1:80127660, REF(struct lift_stop) g_lift_stop_table)
DATA(level1:80127654, int32_t g_lift_stop)              /* the number of the one where the cabin is, */
DATA(level1:80127658, REF(struct lift_stop) g_lift_at)  /* and the stop itself. warehouse_area_enter sets only this. */
DATA(level1:8012766c, uint32_t g_lift_goes_to)          /* a bit for each stop: 1Fh */
DATA(level1:801227c8, char g_lift_no_power_text[14])    /* NO ELEV POWER */
DATA(level1:801227d8, char g_lift_key_card_text[14])

/* level1:80123740 */ void lift_process(void);          /* goes on for as long as the level */
/* level1:80125200 */ int32_t lift_holds(const struct character *character, const struct lift_stop *stop);  /* he stands in the cabin there */
/* level1:80124ce4 */ void lift_door_move(int32_t left, int32_t right, int32_t by);  /* for 32 frames: 4 opens it, -4 shuts it */  // left: 0 to 7, right: 0 to 7, by: -4 to 4

/* The panel in the cabin: he chooses with up and down, and Cross. */
DATA(level1:80127664, uint32_t g_lift_panel_goes_to)    /* as it was given to lift_panel_ask; nobody reads it */
DATA(level1:80127668, int16_t g_lift_lamp)              /* the number that is lit: where the cabin is */
DATA(level1:8012766a, int16_t g_lift_chosen)            // 0 to 4: where the arrow is
DATA(level1:80127670, int16_t g_lift_panel_first_palette)                       /* of "elev" */
DATA(level1:80127672, int16_t g_lift_panel_first_texture)
/* level1:80124a04 */ int32_t lift_panel_ask(uint32_t goes_to, int32_t now);    /* the number of a stop */  // now: 0 to 4
/* level1:80124720 */ void lift_panel_draw(struct object *object);

/* ---- the boss ---------------------------------------------------------------------------------------------------------------------------- */

/* No Face. g_warehouse_boss (enemy_lives.h) says how it stands: 0 he is not there yet, 1 he fights, else he is dead. */
DATA(level1b:80122a74, struct level g_warehouse_boss_level)
DATA(level1b:80122934, struct message g_warehouse_boss_message)
DATA(level1b:80122904, struct placed_item g_warehouse_boss_items[2])
DATA(level1b:80122a34, struct enemy_post g_warehouse_boss_posts[1])
DATA(level1b:80122a48, struct enemy_area g_warehouse_boss_areas[1])
DATA(level1b:80122a54, struct enemy_posts g_warehouse_boss_enemy_posts)
DATA(level1b:801229f4, struct level_event g_warehouse_boss_events[1])           /* empty */
DATA(level1b:80122a60, struct enemy_order g_warehouse_boss_orders[1])
DATA(level1b:8012299c, uint16_t g_warehouse_boss_scripts[44])
DATA(level1b:80122960, struct trigger g_warehouse_boss_triggers[1])             /* only the end of the list */
DATA(level1b:80122940, struct floor_plan_file g_warehouse_boss_floor_plans[4])  /* four times the same */
DATA(level1b:80122a68, REF(const char) g_warehouse_boss_geometry[2])            /* that of area 2, and 0 */
DATA(level1b:80122a70, ref g_warehouse_boss_unread[1])
DATA(level1b:801228d8, int16_t g_warehouse_boss_models[18])
DATA(level1b:801228fc, int16_t g_warehouse_boss_motion_banks[4])

/* level1b:80122898 */ void warehouse_boss_begin(void);
/* level1b:801226fc */ void warehouse_boss_process(void);                       /* When he is dead the player has to walk to the way out. Then comes a movie, and the next level. */

/* ---- nothing calls these --------------------------------------------------------------------------------------------------------------------- */

/* For the makers of the game: trying things out */
GONE(level1:80122dd8, "nothing calls it; it would open a door and wait until he has gone through")
GONE(level1:80122fcc, "nothing calls it; it would put a door open at once")
GONE(level1:80124100, "nothing calls it; it would have chunks of an arm and rockets fall out of the player")
/* level1:80125818 */ void go_to_area_2_process(void);
/* level1:80125790 */ void key_card_mark(void);         /* as if he had it */
/* level1:80125800 */ void sleep_for_ever_process(void);
/* level1:801257b8 */ void process_list_add(void);      /* an object that shows all processes, and how long each had the CPU */
/* level1:80124330 */ void process_list_draw(struct object *object);

/* Textures that change. The first two are processes and work on the texture itself. */
/* level1:8012445c */ void cylinder_texture_process(void);                      /* eight textures of "fxmaps" in turn on "cyl_r", as arms_glow.h does it */
/* level1:80124554 */ void fire_texture_process(int32_t unused, int32_t texture);  /* a fire that is worked out dot by dot, for 64 frames, on 32 by 32 dots */
/* level1:8012595c */ void fixture_slide_texture(int32_t fixture, int32_t by);  /* to the side, on all of its faces. lift_door_move has it in itself. */  // fixture: 0 to 20
/* level1:80125894 */ int32_t fixture_texture(int32_t fixture);                 /* the number of the one on its first face, but only before level_faces_find_textures */  // fixture: 0 to 20

/* lift_panel_ask has these two in itself: the next stop above or below, or the same one if there is none. */
/* level1:801258cc */ int32_t lift_stop_above(int32_t now, uint32_t goes_to);   // now: 0 to 31
/* level1:80125918 */ int32_t lift_stop_below(int32_t now, uint32_t goes_to);   // now: 0 to 31

/* The picture is black in some frames, by chance. */
/* level1:80125ab0 */ void flicker_start(int32_t percent, int32_t frames);      // percent: 0 to 100, frames: 0 to 600
/* level1:80125a18 */ void flicker_process(int32_t percent, int32_t frames);    // percent: 0 to 100, frames: 0 to 600

#endif
