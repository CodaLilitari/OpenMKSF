/* The tables in the programs of the levels (.ovr files), from the Sewers to the end. Those of the Warehouse are in warehouse.h.
 *
 * Each program has a `struct level` (game.h), to which g_level_files leads. All the rest hangs on that, but for the message with which
 * the level begins: g_level_messages leads to it. The tables have the same endings to their names in all levels:
 *
 *   _message                   what he is to do, or who the boss is (experience.h)
 *   _doors                     the places that the triggers are for, whether there is a door or not
 *   _triggers                  what can be done there; the last one only ends the list
 *   _items                     what lies about; the last one ends the list
 *   _drops                     what enemies could leave when they die: a small medipak nearly everywhere. No post has it.
 *   _posts _areas _enemy_posts who waits where. There is only one area.
 *   _orders _scripts           what each of them does until he notices the player; the scripts of all are one behind the other
 *   _floor_plans _geometry     names of files
 *   _models _motion_banks      numbers of what has to be loaded, -1 at the end
 *   _unread                    four times the address of the same empty list; in the levels of bosses once
 *
 * The types are in level_triggers.h, enemy_posts.h, level_start.h, floor_plans.h and inventory.h. What the levels' own functions do is
 * in codes_and_clues.h, sewers.h, towers_and_offices.h, sinkiang_to_gateway.h and outworld.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVEL_TABLES_H
#define MKSF_LEVEL_TABLES_H

#include "enemy_posts.h"
#include "experience.h"                                 /* struct message */
#include "floor_plans.h"                                /* struct floor_plan_file */
#include "game.h"
#include "inventory.h"                                  /* struct carried_item */
#include "level_start.h"                                /* struct placed_item */
#include "level_triggers.h"
#include "library.h"

/* ---- Sewers: level2.ovr ---------------------------------------------------------------------------------------------- */

DATA(level2:80124264, struct level g_sewers)
DATA(level2:80123430, struct message g_sewers_message)
DATA(level2:80123490, struct door g_sewers_doors[9])    /* three doors, three computers, the keypad, and the two g_sewer_gates (level_triggers.h) */
DATA(level2:801234fc, struct trigger g_sewers_triggers[8])
DATA(level2:80123370, struct placed_item g_sewers_items[8])
DATA(level2:8012348c, struct carried_item g_sewers_drops[1])
DATA(level2:801236e4, struct enemy_post g_sewers_posts[18])
DATA(level2:8012384c, struct enemy_area g_sewers_areas[1])
DATA(level2:80123858, struct enemy_posts g_sewers_enemy_posts)
DATA(level2:80123864, struct enemy_order g_sewers_orders[18])
DATA(level2:801238f4, uint16_t g_sewers_scripts[1190])
DATA(level2:801236dc, struct floor_plan_file g_sewers_floor_plans[1])
DATA(level2:80124240, REF(const char) g_sewers_geometry[2])
DATA(level2:8012333c, int16_t g_sewers_models[21])
DATA(level2:80123368, int16_t g_sewers_motion_banks[4])
DATA(level2:80124254, ref g_sewers_unread[4])

/* ---- Sewer 2: level3.ovr --------------------------------------------------------------------------------------------- */

DATA(level3:80123cb8, struct level g_sewer_2)
DATA(level3:80122a28, struct message g_sewer_2_message)
DATA(level3:8012276c, struct door g_sewer_2_doors[6])   /* the last one leads out */
DATA(level3:801227b4, struct trigger g_sewer_2_triggers[7])
DATA(level3:80122958, struct placed_item g_sewer_2_items[8])
DATA(level3:80122a34, struct carried_item g_sewer_2_drops[1])
DATA(level3:80122a40, struct enemy_post g_sewer_2_posts[17])
DATA(level3:80122b94, struct enemy_area g_sewer_2_areas[1])
DATA(level3:80122ba0, struct enemy_posts g_sewer_2_enemy_posts)
DATA(level3:80122bac, struct enemy_order g_sewer_2_orders[19])
DATA(level3:80122c44, uint16_t g_sewer_2_scripts[2088])
DATA(level3:80122a38, struct floor_plan_file g_sewer_2_floor_plans[1])
DATA(level3:80123c94, REF(const char) g_sewer_2_geometry[2])
DATA(level3:80122744, int16_t g_sewer_2_models[15])
DATA(level3:80122764, int16_t g_sewer_2_motion_banks[3])
DATA(level3:80123ca8, ref g_sewer_2_unread[4])

/* ---- Sewer 3: level4.ovr --------------------------------------------------------------------------------------------- */

DATA(level4:80123a78, struct level g_sewer_3)
DATA(level4:80123664, struct message g_sewer_3_message)
DATA(level4:80123140, struct door g_sewer_3_doors[18])  /* seven that turn, the leaves of four that slide apart, three bridges */
DATA(level4:80123218, struct trigger g_sewer_3_triggers[15])
DATA(level4:8012359c, struct placed_item g_sewer_3_items[8])
DATA(level4:80123670, struct enemy_post g_sewer_3_posts[9])
DATA(level4:80123724, struct enemy_area g_sewer_3_areas[1])
DATA(level4:80123730, struct enemy_posts g_sewer_3_enemy_posts)
DATA(level4:8012373c, struct enemy_order g_sewer_3_orders[9])
DATA(level4:80123784, uint16_t g_sewer_3_scripts[360])
DATA(level4:8012365c, struct floor_plan_file g_sewer_3_floor_plans[1])
DATA(level4:80123a54, REF(const char) g_sewer_3_geometry[2])
DATA(level4:80123118, int16_t g_sewer_3_models[16])
DATA(level4:80123138, int16_t g_sewer_3_motion_banks[3])
DATA(level4:80123a68, ref g_sewer_3_unread[4])

/* ---- Sewer Boss: level4b.ovr ----------------------------------------------------------------------------------------- */

DATA(level4b:80122bd8, struct level g_sewer_boss_level)
DATA(level4b:80122ae0, struct message g_sewer_boss_message)
DATA(level4b:80122aec, struct trigger g_sewer_boss_triggers[1])
DATA(level4b:80122b28, struct placed_item g_sewer_boss_items[2])
DATA(level4b:80122b60, struct enemy_post g_sewer_boss_posts[1])
DATA(level4b:80122b74, struct enemy_area g_sewer_boss_areas[1])
DATA(level4b:80122b80, struct enemy_posts g_sewer_boss_enemy_posts)
DATA(level4b:80122b8c, struct enemy_order g_sewer_boss_orders[1])
DATA(level4b:80122b94, uint16_t g_sewer_boss_scripts[28])
DATA(level4b:80122b58, struct floor_plan_file g_sewer_boss_floor_plans[1])
DATA(level4b:80122bcc, REF(const char) g_sewer_boss_geometry[2])
DATA(level4b:80122ab8, int16_t g_sewer_boss_models[13])
DATA(level4b:80122ad4, int16_t g_sewer_boss_motion_banks[5])
DATA(level4b:80122bd4, ref g_sewer_boss_unread[1])

/* ---- Towers: level11.ovr --------------------------------------------------------------------------------------------- */

DATA(level11:80124378, struct level g_towers)
DATA(level11:801234a4, struct message g_towers_message)
DATA(level11:801233cc, struct door g_towers_doors[18])  /* the garage's, the two g_towers_code_doors, four more (one that nobody uses), the button for the first, ten license plates */
DATA(level11:80123540, struct trigger g_towers_triggers[17])
DATA(level11:8012393c, struct placed_item g_towers_items[3])
DATA(level11:80123994, struct carried_item g_towers_drops[1])
DATA(level11:801239a0, struct enemy_post g_towers_posts[12])
DATA(level11:80123a90, struct enemy_area g_towers_areas[1])
DATA(level11:80123a9c, struct enemy_posts g_towers_enemy_posts)
DATA(level11:80123aa8, struct enemy_order g_towers_orders[12])
DATA(level11:80123b08, uint16_t g_towers_scripts[1062])
DATA(level11:80123998, struct floor_plan_file g_towers_floor_plans[1])
DATA(level11:80124354, REF(const char) g_towers_geometry[2])
DATA(level11:801233a4, int16_t g_towers_models[15])
DATA(level11:801233c4, int16_t g_towers_motion_banks[3])
DATA(level11:80124368, ref g_towers_unread[4])

/* ---- Office 1: level12.ovr ------------------------------------------------------------------------------------------- */

DATA(level12:80123bc4, struct level g_office_1)
DATA(level12:80122ed0, struct message g_office_1_message)
DATA(level12:80122e10, struct door g_office_1_doors[16])                        /* five doors, two for the lift, the locker (g_office_1_locker), and eight computers, of which only the third and the seventh work */
DATA(level12:80122ef0, struct trigger g_office_1_triggers[10])
DATA(level12:80123148, struct placed_item g_office_1_items[7])
DATA(level12:80123200, struct carried_item g_office_1_drops[1])
DATA(level12:8012320c, struct enemy_post g_office_1_posts[11])
DATA(level12:801232e8, struct enemy_area g_office_1_areas[1])
DATA(level12:801232f4, struct enemy_posts g_office_1_enemy_posts)
DATA(level12:80123b40, struct enemy_order g_office_1_orders[12])
DATA(level12:80123300, uint16_t g_office_1_scripts[1056])
DATA(level12:80123204, struct floor_plan_file g_office_1_floor_plans[1])
DATA(level12:80123ba0, REF(const char) g_office_1_geometry[2])
DATA(level12:80122ddc, int16_t g_office_1_models[21])
DATA(level12:80122e08, int16_t g_office_1_motion_banks[4])
DATA(level12:80123bb4, ref g_office_1_unread[4])

/* ---- Office 2: level13.ovr ------------------------------------------------------------------------------------------- */

DATA(level13:80123180, struct level g_office_2)
DATA(level13:80122840, struct message g_office_2_message)
DATA(level13:80122850, struct door g_office_2_doors[15])                        /* nine that nobody uses, two of the lift, the g_office_gate, the boss's door, one more, the computer */
DATA(level13:80122904, struct trigger g_office_2_triggers[6])
DATA(level13:80122a74, struct placed_item g_office_2_items[8])
DATA(level13:80122b44, struct carried_item g_office_2_drops[1])
DATA(level13:80122b50, struct enemy_post g_office_2_posts[15])
DATA(level13:80122c7c, struct enemy_area g_office_2_areas[1])
DATA(level13:80122c88, struct enemy_posts g_office_2_enemy_posts)
DATA(level13:801230e4, struct enemy_order g_office_2_orders[15])
DATA(level13:80122c94, uint16_t g_office_2_scripts[552])
DATA(level13:80122b48, struct floor_plan_file g_office_2_floor_plans[1])
DATA(level13:8012315c, REF(const char) g_office_2_geometry[2])
DATA(level13:80122814, int16_t g_office_2_models[18])
DATA(level13:80122838, int16_t g_office_2_motion_banks[3])
DATA(level13:80123170, ref g_office_2_unread[4])

/* ---- Office Boss: level13b.ovr --------------------------------------------------------------------------------------- */

DATA(level13b:8012292c, struct level g_office_boss_level)
DATA(level13b:80122850, struct message g_office_boss_message)
DATA(level13b:8012285c, struct trigger g_office_boss_triggers[1])
DATA(level13b:80122898, struct placed_item g_office_boss_items[2])
DATA(level13b:801228d0, struct enemy_post g_office_boss_posts[1])
DATA(level13b:801228e4, struct enemy_area g_office_boss_areas[1])
DATA(level13b:801228f0, struct enemy_posts g_office_boss_enemy_posts)
DATA(level13b:80122918, struct enemy_order g_office_boss_orders[1])
DATA(level13b:801228fc, uint16_t g_office_boss_scripts[14])
DATA(level13b:801228c8, struct floor_plan_file g_office_boss_floor_plans[1])
DATA(level13b:80122920, REF(const char) g_office_boss_geometry[2])
DATA(level13b:80122828, int16_t g_office_boss_models[15])
DATA(level13b:80122848, int16_t g_office_boss_motion_banks[3])
DATA(level13b:80122928, ref g_office_boss_unread[1])

/* ---- Sinkiang: level8.ovr -------------------------------------------------------------------------------------------- */

DATA(level8:80122b60, struct level g_sinkiang)
DATA(level8:8012292c, struct message g_sinkiang_message)
DATA(level8:80122728, struct door g_sinkiang_doors[1])  /* the way out */
DATA(level8:80122734, struct trigger g_sinkiang_triggers[2])
DATA(level8:801227ac, struct placed_item g_sinkiang_items[16])
DATA(level8:80122948, struct carried_item g_sinkiang_drops[2])
DATA(level8:80122958, struct enemy_post g_sinkiang_posts[17])
DATA(level8:80122aac, struct enemy_area g_sinkiang_areas[1])
DATA(level8:80122ab8, struct enemy_posts g_sinkiang_enemy_posts)
DATA(level8:80122ac4, struct enemy_order g_sinkiang_orders[2])
DATA(level8:80122ad4, uint16_t g_sinkiang_scripts[52])
DATA(level8:80122950, struct floor_plan_file g_sinkiang_floor_plans[1])
DATA(level8:80122b3c, REF(const char) g_sinkiang_geometry[2])
DATA(level8:80122700, int16_t g_sinkiang_models[15])
DATA(level8:80122720, int16_t g_sinkiang_motion_banks[3])
DATA(level8:80122b50, ref g_sinkiang_unread[4])

/* ---- Tunnels: level9.ovr --------------------------------------------------------------------------------------------- */

DATA(level9:801238b0, struct level g_tunnels)
DATA(level9:80122f90, struct message g_tunnels_message)
DATA(level9:80122fb8, struct door g_tunnels_doors[12])  /* three doors, the way out and one like it that nobody uses, the lift's two computers, two doors, the three altars (level_triggers.h) */
DATA(level9:80123048, struct trigger g_tunnels_triggers[12])
DATA(level9:80122eb8, struct placed_item g_tunnels_items[9])
DATA(level9:80122fb4, struct carried_item g_tunnels_drops[1])
DATA(level9:80123320, struct enemy_post g_tunnels_posts[9])
DATA(level9:801233d4, struct enemy_area g_tunnels_areas[1])
DATA(level9:801233e0, struct enemy_posts g_tunnels_enemy_posts)
DATA(level9:801233ec, struct enemy_order g_tunnels_orders[9])
DATA(level9:80123434, uint16_t g_tunnels_scripts[556])
DATA(level9:80123318, struct floor_plan_file g_tunnels_floor_plans[1])
DATA(level9:8012388c, REF(const char) g_tunnels_geometry[2])
DATA(level9:80122e94, int16_t g_tunnels_models[13])
DATA(level9:80122eb0, int16_t g_tunnels_motion_banks[3])
DATA(level9:801238a0, ref g_tunnels_unread[4])

/* ---- Gateway: level10.ovr -------------------------------------------------------------------------------------------- */

DATA(level10:801233c4, struct level g_gateway)
DATA(level10:80122c00, struct message g_gateway_message)
DATA(level10:80122a5c, struct door g_gateway_doors[5])  /* four that nobody uses, and the plank */
DATA(level10:80122a98, struct trigger g_gateway_triggers[2])
DATA(level10:80122b10, struct placed_item g_gateway_items[10])
DATA(level10:80122c1c, struct carried_item g_gateway_drops[1])
DATA(level10:80122c28, struct enemy_post g_gateway_posts[9])
DATA(level10:80122cdc, struct enemy_area g_gateway_areas[1])
DATA(level10:80122ce8, struct enemy_posts g_gateway_enemy_posts)
DATA(level10:80122cf4, struct enemy_order g_gateway_orders[9])
DATA(level10:80122d3c, uint16_t g_gateway_scripts[818])
DATA(level10:80122c20, struct floor_plan_file g_gateway_floor_plans[1])
DATA(level10:801233a0, REF(const char) g_gateway_geometry[2])
DATA(level10:80122a30, int16_t g_gateway_models[18])
DATA(level10:80122a54, int16_t g_gateway_motion_banks[4])
DATA(level10:801233b4, ref g_gateway_unread[4])

/* ---- Gateway Boss: level10b.ovr -------------------------------------------------------------------------------------- */

DATA(level10b:80122928, struct level g_gateway_boss_level)
DATA(level10b:80122844, struct message g_gateway_boss_message)
DATA(level10b:80122850, struct trigger g_gateway_boss_triggers[1])
DATA(level10b:8012288c, struct placed_item g_gateway_boss_items[2])
DATA(level10b:801228bc, struct carried_item g_gateway_boss_drops[1])
DATA(level10b:801228c8, struct enemy_post g_gateway_boss_posts[1])
DATA(level10b:801228dc, struct enemy_area g_gateway_boss_areas[1])
DATA(level10b:801228e8, struct enemy_posts g_gateway_boss_enemy_posts)
DATA(level10b:801228f4, struct enemy_order g_gateway_boss_orders[1])
DATA(level10b:801228fc, uint16_t g_gateway_boss_scripts[16])
DATA(level10b:801228c0, struct floor_plan_file g_gateway_boss_floor_plans[1])
DATA(level10b:8012291c, REF(const char) g_gateway_boss_geometry[2])
DATA(level10b:80122820, int16_t g_gateway_boss_models[13])
DATA(level10b:8012283c, int16_t g_gateway_boss_motion_banks[4])
DATA(level10b:80122924, ref g_gateway_boss_unread[1])

/* ---- Outworld: level5.ovr -------------------------------------------------------------------------------------------- */

DATA(level5:80123ac8, struct level g_outworld)
DATA(level5:80122e4c, struct message g_outworld_message)
DATA(level5:80122b40, struct door g_outworld_doors[10]) /* six teleporters, the way out, the two altars (level_triggers.h), the bridge */
DATA(level5:80122bb8, struct trigger g_outworld_triggers[11])
DATA(level5:80122e58, struct placed_item g_outworld_items[7])
DATA(level5:80122f10, struct carried_item g_outworld_drops[1])
DATA(level5:80122f1c, struct enemy_post g_outworld_posts[20])
DATA(level5:801230ac, struct enemy_area g_outworld_areas[1])
DATA(level5:801230b8, struct enemy_posts g_outworld_enemy_posts)
DATA(level5:801230c4, struct enemy_order g_outworld_orders[21])
DATA(level5:8012316c, uint16_t g_outworld_scripts[1180])
DATA(level5:80122f14, struct floor_plan_file g_outworld_floor_plans[1])
DATA(level5:80123aa4, REF(const char) g_outworld_geometry[2])
DATA(level5:80122b1c, int16_t g_outworld_models[14])
DATA(level5:80122b38, int16_t g_outworld_motion_banks[4])
DATA(level5:80123ab8, ref g_outworld_unread[4])

/* ---- Outworld 2: level6.ovr ------------------------------------------------------------------------------------------ */

DATA(level6:80123520, struct level g_outworld_2)
DATA(level6:80122814, struct message g_outworld_2_message)
DATA(level6:80122748, struct door g_outworld_2_doors[2])                        /* a teleporter and the way out */
DATA(level6:80122760, struct trigger g_outworld_2_triggers[3])
DATA(level6:80122820, struct placed_item g_outworld_2_items[7])
DATA(level6:801228d8, struct carried_item g_outworld_2_drops[1])
DATA(level6:801228e4, struct enemy_post g_outworld_2_posts[12])
DATA(level6:801229d4, struct enemy_area g_outworld_2_areas[1])
DATA(level6:801229e0, struct enemy_posts g_outworld_2_enemy_posts)
DATA(level6:801229ec, struct enemy_order g_outworld_2_orders[21])
DATA(level6:80122a94, uint16_t g_outworld_2_scripts[1332])
DATA(level6:801228dc, struct floor_plan_file g_outworld_2_floor_plans[1])
DATA(level6:801234fc, REF(const char) g_outworld_2_geometry[2])
DATA(level6:80122728, int16_t g_outworld_2_models[12])
DATA(level6:80122740, int16_t g_outworld_2_motion_banks[4])
DATA(level6:80123510, ref g_outworld_2_unread[4])

/* ---- Outworld 3: level7.ovr ------------------------------------------------------------------------------------------ */

DATA(level7:801230b4, struct level g_outworld_3)
DATA(level7:801227d8, struct message g_outworld_3_message)
DATA(level7:80122900, struct door g_outworld_3_doors[7])                        /* the last one leads out */
DATA(level7:80122954, struct trigger g_outworld_3_triggers[8])
DATA(level7:801227e4, struct placed_item g_outworld_3_items[11])
DATA(level7:801228fc, struct carried_item g_outworld_3_drops[1])
DATA(level7:80122b3c, struct enemy_post g_outworld_3_posts[9])
DATA(level7:80122bf0, struct enemy_area g_outworld_3_areas[1])
DATA(level7:80122bfc, struct enemy_posts g_outworld_3_enemy_posts)
DATA(level7:80122c08, struct enemy_order g_outworld_3_orders[9])
DATA(level7:80122c50, uint16_t g_outworld_3_scripts[544])
DATA(level7:80122b34, struct floor_plan_file g_outworld_3_floor_plans[1])
DATA(level7:80123090, REF(const char) g_outworld_3_geometry[2])
DATA(level7:801227b4, int16_t g_outworld_3_models[14])
DATA(level7:801227d0, int16_t g_outworld_3_motion_banks[3])
DATA(level7:801230a4, ref g_outworld_3_unread[4])

/* ---- Outworld Boss: level7b.ovr -------------------------------------------------------------------------------------- */

DATA(level7b:801229cc, struct level g_outworld_boss_level)
DATA(level7b:80122950, struct message g_outworld_boss_message)
DATA(level7b:80122918, struct placed_item g_outworld_boss_items[2])
DATA(level7b:8012295c, struct enemy_post g_outworld_boss_posts[1])
DATA(level7b:80122970, struct enemy_area g_outworld_boss_areas[1])
DATA(level7b:8012297c, struct enemy_posts g_outworld_boss_enemy_posts)
DATA(level7b:80122988, struct enemy_order g_outworld_boss_orders[1])
DATA(level7b:80122990, uint16_t g_outworld_boss_scripts[28])
DATA(level7b:80122948, struct floor_plan_file g_outworld_boss_floor_plans[1])
DATA(level7b:801229c8, REF(const char) g_outworld_boss_geometry[1])
DATA(level7b:801228f0, int16_t g_outworld_boss_models[15])
DATA(level7b:80122910, int16_t g_outworld_boss_motion_banks[4])

#endif
