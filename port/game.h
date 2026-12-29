/* OpenMKSF's port: what its files share. docs/port.md says how the port is written.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GAME_H
#define MKSF_GAME_H

#include "library.h"
#include "vector_math.h"                                /* struct quaternion */

/* ---- lists ----------------------------------------------------------------------------------------------------------- */

/* Processes, objects and parts begin with this. The head of a list is a link of its own that nothing comes before. */
struct link {
    union {
        SIZE(8)
        FIELD(0x00, ref next)
        FIELD(0x04, ref previous)
    };
};

/* ---- processes ------------------------------------------------------------------------------------------------------- */

/* Nearly everything that goes on for more than a frame is a process: a function that sleeps while the others run. The names of
 * such functions end with _process, and their identifiers have the same name in capitals. A function whose name ends with
 * _as_process is for a process to call: it does the same as the one without that, but on the big stack. */
struct process {
    union {
        SIZE(0x58)                                      /* its stack follows; `longest` is the last word of that */
        FIELD(0x00, REF(struct process) next)
        FIELD(0x04, REF(struct process) previous)
        FIELD(0x08, int32_t id)                         /* what it is for: a kind, and often whose it is */
        FIELD(0x0C, int32_t sleeps)                     /* frames until it goes on; -1 if it has not begun yet */
        FIELD(0x10, ref entry)                          /* the function it begins with */
        FIELD(0x14, uint32_t arguments[4])              /* and what that is given */
        FIELD(0x30, ref after)                          /* what it goes to when that function returns */
        FIELD(0x34, uint32_t frame_pointer)
        FIELD(0x38, uint32_t global_pointer)
        FIELD(0x3C, ref stack)
        FIELD(0x40, uint32_t began)                     /* the time at which it got the CPU this frame */
        FIELD(0x44, int32_t took)                       /* and how long it kept it, in lines of the picture */
        FIELD(0x48, uint32_t guard)                     /* PROCESS_GUARD */
        FIELD(0x50, int32_t stack_words)
        FIELD(0x54, int32_t longest)                    /* the most that `took` ever was */
    };
};
enum { PROCESS_GUARD = 0x67894321 };

/* What processes are for (process.id). Those with bit 80h go on while the game is paused. The scripts of the offices have 90 to 93 for
 * fires and smoke (patrols.h). */
enum {
    CAMERA_PROCESS = 33, CAMERA_SHAKE_PROCESS = 35, ENEMY_POSTS_PROCESS = 36, TEXTURE_FILMS_PROCESS = 37,
    SIGHT_CLOSE_PROCESS = 38, PLAYER_PROCESS = 49,
    MOVED_BY_CUE_PROCESS = 50,                          /* the player's body rises, sinks or steps ahead */
    KOMBO_MESSAGE_PROCESS = 53, CAMERA_NEARS_PROCESS = 54, FACE_TO_FACE_PROCESS = 56,
    ENEMY_PROCESS = 64,                                 /* one for each that is there */
    BLOW_PROCESS = 81, PUSH_APART_PROCESS = 83,
    FIGHT_EFFECT_PROCESS = 84,                          /* streaks, blood, glints, smoke; and what pushes a body that strikes */
    BOSS_EFFECT_PROCESS = 86,                           /* flames and swords */
    DEATH_PROCESS = 88,                                 /* takes away one who is dead or out of sight */
    ARMS_GLOW_PROCESS = 89,
    LEVEL_PROCESS = 96,                                 /* the title, fades, triggers and what they start */
    FLICKER_PROCESS = 97,
    DETONATOR_PROCESS = 104, BREAKING_PROCESS = 105, WAREHOUSE_AREA_PROCESS = 107, PARTICLES_PROCESS = 112,
    SHOTS_PROCESS = 113,                                /* rockets and grenades, and what follows a shot or a death: a wait, blood, the points */
    THROWN_THING_PROCESS = 114,                         /* a cigarette, dynamite, a weapon that somebody drops */
    ENEMIES_COME_OUT_PROCESS = 116, WAY_SEARCH_PROCESS = 117,
    PRESS_PROCESS = 144, PAUSE_PROCESS = 160,
    PLAYER_DEATH_PROCESS = 161,                         /* he loses a life */
    INVENTORY_PROCESS = 192, TOLD_TEXT_PROCESS = 193, HOLD_PROCESS = 202,
    TURN_PROCESS = 204, ARMED_BLOW_PROCESS = 205, ENEMIES_AGAIN_PROCESS = 206, COMPUTER_PROCESS = 208, SPEECH_PROCESS = 209
};

/* ---- objects --------------------------------------------------------------------------------------------------------------- */

/* A place in the world, or a way through it. x and z lie in the plane, and y grows downwards. `fixed` ones have 12 bits behind
 * the point. */
struct point { int32_t x, y, z; };

/* What moves the limbs of a character. Up to three of these go on at once, each with limbs of its own: all of the body, what is
 * above the hips, and the right arm, which holds the weapon. A script (animation_scripts.h) says which recorded motions a track
 * shows, and how fast. */
struct animation_track {
    ref script;                                         /* where it begins; 0 if this track does nothing */
    ref at;                                             /* and where it goes on */
    REF(struct motion) motion;
    int16_t frame;                                      /* the one that is shown, in sixteenths */
    int16_t speed;                                      /* sixteenths of a frame each frame of the game, below 0 for backwards */
    int16_t state;                                      /* TRACK_READS and so on */
    int16_t until;                                      /* a frame, the step of a blend, or ticks: as the state has it */
    int16_t next;                                       /* the frame of the next tick, or how much of a blend is done */
    int16_t last;                                       /* the frame a script gets to, for who blends into it; -1: see `until` */
    uint16_t flags;                                     /* TRACK_MIRRORED and so on */
    int16_t from_frame;                                 /* where a blend began in the motion before; cue_reaction_begins keeps something here, too */
    REF(struct motion) from;                            /* and that motion */
    int16_t priority;                                   /* only a move with as much or more takes its place */
    int16_t heading;                                    /* TRACK_TURNED: the way the object faces from the blend on */
    struct quaternion hips;                             /* and how the hips lay before it */
};
enum { TRACK_BODY, TRACK_ABOVE_HIPS, TRACK_WEAPON_ARM };                        /* object.tracks and character.animations */
enum {                                                  /* animation_track.state */
    TRACK_READS,                                        /* the next command of its script */
    TRACK_GOES_FORWARD,
    TRACK_GOES_BACKWARD,
    TRACK_BLENDS,                                       /* from one motion into another */
    TRACK_WAITS,
    TRACK_CLIMBS                                        /* somebody else moves it on: object.climbed */
};
enum {                                                  /* animation_track.flags */
    TRACK_MIRRORED = 0x0001,                            /* left and right change places */
    TRACK_FROM_MIRRORED = 0x0002,                       /* the same for what it blends from */
    TRACK_TRAVELS = 0x0004,                             /* the way of the hips takes the object along */
    TRACK_TRAVELS_FLAT = 0x0008,                        /* but not up and down; and walls and floors stop it */
    TRACK_OTHER_SIDE_1 = 0x0010,                        /* what a motion was that is mirrored every other time */
    TRACK_TURNED = 0x0020,                              /* `heading` and `hips` count */
    TRACK_BLENDS_HEIGHT = 0x0080,                       /* a blend moves the hips only up and down */
    TRACK_SCALED = 0x0100,                              /* object.limb_scales count. In a blend that is for what it blends from, */
    TRACK_TO_SCALED = 0x0200,                           /* and this for what it blends into, but nobody sets it. */
    TRACK_OTHER_SIDE_2 = 0x0400,                        /* the same as TRACK_OTHER_SIDE_1, for other motions */
    TRACK_OTHER_SIDE_3 = 0x0800,
    TRACK_OTHER_SIDE_4 = 0x1000,
    TRACK_OTHER_SIDE_5 = 0x2000,
    TRACK_CAUGHT_UP = 0x4000,                           /* cue_catch_up has done its work */
    TRACK_HEIGHT_ONLY = 0x8000,                         /* the motion moves the hips only up and down */
    TRACK_KEPT = 0x7E53                                 /* what a new motion leaves as it was */
};

/* The limbs of a body: numbers in object.limbs, and from 1 on in a motion. The model files name most of them. Left is the body's
 * own left. On the root hangs the pelvis, on that the legs and the waist, on that the chest, and on that the arms and the head. The
 * place of a limb is that of its upper end: for the head it is the neck. */
enum {
    LIMB_ROOT,                                          /* the place of the body as a whole */
    LIMB_PELVIS, LIMB_HEAD, LIMB_WAIST, LIMB_LEFT_ARM, LIMB_RIGHT_ARM, LIMB_LEFT_FOREARM, LIMB_RIGHT_FOREARM,
    LIMB_LEFT_FIST, LIMB_RIGHT_FIST, LIMB_LEFT_THIGH, LIMB_RIGHT_THIGH, LIMB_LEFT_CALF, LIMB_RIGHT_CALF, LIMB_LEFT_FOOT,
    LIMB_RIGHT_FOOT, LIMB_CHEST,
    /* From here on it depends on whose they are. */
    LIMB_FLAP_1 = 17, LIMB_FLAP_2, LIMB_FLAP_3,         /* what hangs down in front of Tremor and some others */
    LIMB_BREASTS = 17, LIMB_SCABBARD = 19,              /* Tasia's */
    LIMB_LOWER_LEFT_ARM = 17, LIMB_LOWER_RIGHT_ARM, LIMB_LOWER_LEFT_FOREARM, LIMB_LOWER_RIGHT_FOREARM,      /* Goro's */
    LIMB_LOWER_LEFT_FIST, LIMB_LOWER_RIGHT_FIST, LIMB_PONYTAIL_1, LIMB_PONYTAIL_2,
    LIMB_LEFT_THING = 23, LIMB_RIGHT_THING,             /* what is in the hands of all others */
    LIMB_PIVOT,                                         /* a joint between the hips and what is above, to turn that alone */
    MOST_LIMBS = 30
};

/* An object is something that is drawn. What stands in the world has parts, which can have parts themselves. Most are of
 * 0x98 bytes; those of characters, of 0x244, have all of this. */
struct object {
    union {
        SIZE(0x244)
        FIELD(0x00, REF(struct object) next)
        FIELD(0x04, REF(struct object) previous)
        FIELD(0x08, REF(struct part) parts)
        FIELD(0x0C, uint32_t id)                        /* its kind, ..._OBJECT; bits say in which pictures it is drawn */
        FIELD(0x10, ref draw)                           /* the function that draws it */
        FIELD(0x14, ref draws_as)                       /* the same, for whoever hides it for a while */
        FIELD(0x18, REF(struct object) next_animated)
        FIELD(0x1C, REF(struct object) previous_animated)
        FIELD(0x20, ref animate)                        /* the function that moves it on each frame, if it is on g_animated's list */
        FIELD(0x24, struct point place)
        FIELD(0x30, uint32_t flags)                     /* OBJECT_... */
        FIELD(0x34, struct point fixed_place)
        FIELD(0x44, struct point drawn_place)           /* fixed as well: where the player is drawn, a little behind his place */
        FIELD(0x58, uint8_t color[3])                   /* of the light on it: red, green, blue. 128 shows its textures as they are. */
        FIELD(0x60, int32_t bytes)                      /* how big it is with all that its kind needs */
        FIELD(0x64, ref find_matrix)                    /* the function for where it stands: (the object, the view, a matrix to fill) */
        FIELD(0x68, struct point speed)
        FIELD(0x78, int16_t angles[3])                  /* pitch, yaw, roll */
        FIELD(0x80, int16_t turning[3])
        FIELD(0x88, int32_t sight_radius)               /* that of a ball around it: it is out of view if no part of that is in it */
        FIELD(0x8C, REF(struct character) character)
        FIELD(0x08C, REF(struct mesh) mesh)             /* the same place in a thing that has no more than one */
        FIELD(0x90, REF(struct part) limbs[30])         /* LIMB_... */
        FIELD(0x108, int32_t lowered)                   /* how much lower its body is than its motions have it */
        FIELD(0x10C, int16_t limb_tracks[30])           /* which of the tracks moves each limb */
        FIELD(0x148, int16_t limb_scales[30])           /* how fast each goes through a motion, 256 for as it is: TRACK_SCALED */
        FIELD(0x184, REF(struct object) shadow)
        FIELD(0x188, REF(struct skin) skin)
        FIELD(0x18C, struct point travel_place)         /* where it was as a motion that takes it along began */
        FIELD(0x198, int32_t travel_angle)              /* and the way it faced */
        FIELD(0x19C, int16_t travel_start[3])           /* and where the hips were in that motion */
        FIELD(0x1A4, int16_t hips_place[3])             /* where they stay while the object goes along, and when it stands */
        FIELD(0x1AC, int16_t floor_kind)                /* what it stands on, for the sound of its steps: FLOOR_KIND, 0 to 2 */
        FIELD(0x1AE, int16_t voice)                     /* VOICE_... */
        FIELD(0x1B0, int16_t radius)                    /* how near walls and others can come */
        FIELD(0x1B2, int16_t color_age)                 /* far from the camera its color is worked out only every seventh time */
        FIELD(0x1B4, int16_t track_count)
        FIELD(0x1B8, struct animation_track tracks[3])
        FIELD(0x23C, int16_t climbed)                   /* TRACK_CLIMBS: how far a ladder or a crate moves the motion on, in sixteenths */
        FIELD(0x240, int32_t distance)                  /* from the camera, when it was last drawn */
    };
};
enum {                                                  /* object.flags */
    OBJECT_HIDDEN = 1,                                  /* it is not drawn, nor its shadow */
    OBJECT_STANDS_STILL = 2,                            /* it is not animated */
    OBJECT_WAITS = 4                                    /* the process of an enemy sleeps for two seconds, once */
};
/* What objects are for (object.id). g_drawn_ids and g_animated_ids are masks for these bits. */
enum {
    COMPUTER_OBJECT = 0x10001, LIFT_PANEL_OBJECT = 0x10002, MENU_OBJECT = 0x10003, BIG_MESSAGE_OBJECT = 0x10006, MENU_BACKGROUND_OBJECT = 0x10007,
    QUESTION_OBJECT = 0x10008,
    NOTE_OBJECT = 0x10009,                              /* and "loading..." */
    SAVE_BACKDROP_OBJECT = 0x1000A,
    CAMERA_OBJECT = 0x20000,                            /* g_camera, which is on no list */
    CHARACTER_OBJECTS = 0x30000, PLAYER_OBJECT = 0x30001, ENEMY_OBJECT = 0x30021,           /* the first is what the other two share */
    ITEM_OBJECT = 0x40002,                              /* and all else that lies or flies about */
    SIGHT_OBJECT = 0x50002, SHADOW_OBJECT = 0x60011, EFFECT_OBJECT = 0x60012, PARTICLES_OBJECT = 0x70000, PAGE_OBJECT = 0x80000,
    LEVEL_OBJECT = 0x140002,
    SPARKS_OBJECT = 0x140008, POSITION_TEXT_OBJECT = 0x140008, PROCESS_LIST_OBJECT = 0x140008,              /* nothing makes any of these */
    CHUNKS_OBJECT = 0x140009,
    FADE_OBJECT = 0x140010,
    SCREEN_MESSAGE_OBJECT = 0x140011,                   /* a text over the game, like the points for an enemy */
    PAUSE_TEXT_OBJECT = 0xF005001, CONTROLLER_TEXT_OBJECT = 0xF005002,
    STATUS_OBJECT = 0x0FF00004                          /* the status display, the inventory and what can be done at a place */
};
enum { VOICE_JAX, VOICE_WOMAN, VOICE_MAN };             /* object.voice */

struct part {
    union {
        SIZE(0x44)
        FIELD(0x00, REF(struct part) next)
        FIELD(0x04, REF(struct part) previous)
        FIELD(0x08, REF(struct part) parts)
        FIELD(0x0C, ref parent)                         /* the part it hangs on */
        FIELD(0x10, REF(struct object) object)          /* the one it belongs to */
        FIELD(0x14, ref find_matrix)                    /* the function for where it is: (the part, the matrix of what it hangs on, */
                                                        /* a matrix to fill) */
        FIELD(0x18, int16_t place[3])
        FIELD(0x018, struct matrix matrix)              /* instead of all from `place` on, for part_matrix_ready: as the world has it */
        FIELD(0x1E, int16_t limb)                       /* LIMB_..., which says what it takes from a motion; -1 for none */
        FIELD(0x20, int16_t angles[3])
        FIELD(0x020, struct quaternion turn)            /* instead of angles, for the limbs of a character */
        FIELD(0x28, int16_t spot[3])                    /* a point on it of which somebody wants to know the place */
        FIELD(0x2E, uint16_t spot_wanted)               /* SPOT_... */
        FIELD(0x30, struct point spot_found)            /* there it is */
        FIELD(0x3C, REF(struct mesh) mesh)              /* a thing of its own, like a weapon in a hand */
        FIELD(0x40, int16_t point_count)                /* else the points of the character's skin that go where it goes, */
        FIELD(0x42, int16_t first_point)                /* and which is the first. Both are -1 for a thing. */
    };
};
enum {                                                  /* part.spot_wanted: see limb_places.h */
    SPOT_IN_WORLD = 1,                                  /* its place in the world */
    SPOT_IN_OBJECT = 2,                                 /* its place as seen from the object's own */
    SPOT_BELOW_IN_WORLD = 4, SPOT_BELOW_IN_OBJECT = 8,  /* the same is wanted of this part or of one that hangs on it: spots_find sets these */
    SPOT_DIRECTION = 16                                 /* with the first: spot_found.x becomes the direction it faces */
};

/* ---- characters ------------------------------------------------------------------------------------------------------------ */

/* Jax, and all who are against him. Those have a mind as well, which wants things as the player does with his controller. */
struct character {
    union {
        SIZE(0x248)
        FIELD(0x00, REF(struct character) next)
        FIELD(0x04, REF(struct character) previous)
        FIELD(0x08, REF(struct object) object)
        FIELD(0x0C, uint8_t model)                      /* the number of what it looks like, in g_model_files */
        FIELD(0x0D, uint8_t played_by)                  /* 0 the player, 16 the computer. Those of the computer do not hit each other. */
        FIELD(0x0E, int16_t health)
        FIELD(0x10, REF(struct process) process)
        FIELD(0x14, int16_t heading)                    /* where the stick or its mind wants it to go, as a direction in the world */
        FIELD(0x16, int16_t pace)                       /* and how: PACE_... */
        FIELD(0x18, uint32_t flags)                     /* FLAG_...: what it can do and wants to do */
        FIELD(0x1C, int32_t mode)                       /* MODE_... */
        FIELD(0x20, int32_t wants_way)                  /* WAY_... and SIDE_...: where it wants to go, */
        FIELD(0x24, int32_t wants_side)
        FIELD(0x28, int32_t way)                        /* and where it goes */
        FIELD(0x2C, int32_t side)
        FIELD(0x30, int32_t state)                      /* STATE_...: what it does */
        FIELD(0x34, int32_t turns_to)                   /* the direction it is turning to */
        FIELD(0x38, struct point fixed_place)           /* worked out here first, then given to its object */
        FIELD(0x48, struct point speed)                 /* for a frame, fixed as well */
        FIELD(0x58, struct point shove)                 /* added to its place once: what a blow or a special move does */
        FIELD(0x68, int16_t angles[3])
        FIELD(0x70, int16_t turning[3])
        FIELD(0x78, int16_t animations[5])              /* ANIMATION_...: the number of the script on each track. There are only three. */
        FIELD(0x82, int16_t special)                    /* which of the special moves, for STATE_SPECIAL */
        FIELD(0x84, int32_t thrown_from)                /* the height it fell or was thrown up from */
        FIELD(0x88, int32_t frames_run)                 /* how long it has been running */
        FIELD(0x8C, int32_t frames_walked)
        FIELD(0x90, int32_t last_state)                 /* its state a frame ago */
        FIELD(0x94, int32_t landing_speed)              /* nobody reads it */
        FIELD(0xA0, uint32_t move_options)              /* OPTION_... of the move it makes */
        FIELD(0xA4, int8_t reaction)                    /* REACTION_...: what has hit it or caught it, and with that what it does */
        FIELD(0xA5, uint8_t unused_A5)                  /* only ever cleared, */
        FIELD(0xA6, uint16_t blow)                      /* BLOW_...: the one it strikes, plus 1 for the other side */
        FIELD(0xA8, int32_t unused_A8)                  /* as this is */
        FIELD(0xAC, REF(struct character) hit_by)       /* the last one who hit it, or holds it */
        FIELD(0xB0, struct point hit_direction)
        FIELD(0xC0, REF(struct script_set) scripts)     /* its animations by number */
        FIELD(0xC4, REF(struct gait) gait)              /* how fast its kind goes */
        FIELD(0xC8, REF(struct object) struck[7])       /* whom its blow has hit already: it does not hit them twice */
        FIELD(0xCC, int32_t late_frames)                /* or, if the first of those is not the one it was meant for: the blow lands */
        FIELD(0xD0, int32_t late_limb)                  /* after so many frames, with this limb, */
        FIELD(0xD4, struct point late_from)             /* which was there */
        FIELD(0xE4, REF(struct object) late_victim)     /* who that is. It gets the blow if that misses its target. */
        FIELD(0xE8, REF(struct object) target)          /* whom its blow is meant for */
        FIELD(0xEC, int16_t blow_turn_frames)           /* in so many frames it turns as it strikes, */
        FIELD(0xEE, int16_t blow_heading)               /* to this direction */
        FIELD(0xF0, ref on_death)                       /* a function: (character, what has killed it: a REACTION_...) */
        FIELD(0x108, REF(struct object) last_target)
        FIELD(0x10C, int32_t blows_at_target)           /* how many in a row were meant for the same one */
        FIELD(0x114, int16_t unused_114)                /* only ever cleared, as the two bytes at 18Ah are */
        FIELD(0x116, int16_t blocks)                    /* how many blows of the player's it blocks, of 100 */
        FIELD(0x118, int16_t has_note)                  /* 1: `enemy` counts, as for all but the player. Nobody reads it. */
        FIELD(0x11A, int16_t behavior)                  /* BEHAVIOR_...: what its mind is at. This and the next four are for the computer's. */
        FIELD(0x11C, int16_t behavior_frames)           /* how long already, or how long in a part of it */
        FIELD(0x11E, int16_t alert)                     /* 1: it knows that there is somebody to fight */
        FIELD(0x120, int16_t tries)                     /* a counter that means something else in every behavior */
        FIELD(0x122, int16_t decision_frames)           /* it stays so long with what it has decided on. One who is calm counts up with it. */
        FIELD(0x124, REF(struct enemy) enemy)           /* what stays of it when it is out of sight (enemy_posts.h) */
        FIELD(0x128, int16_t presence)                  /* PRESENCE_... */
        FIELD(0x12C, uint32_t weapons)                  /* a bit for each that it has; the first is always set */
        FIELD(0x130, struct point aim)                  /* where its shot would hit */
        FIELD(0x140, int16_t aim_from_hand[3])          /* the same, seen from its hand */
        FIELD(0x146, int16_t waits_to_act)
        FIELD(0x148, int16_t shot_meets)                /* SHOT_MEETS_...: what is at `aim` */
        FIELD(0x14A, uint16_t weapon)                   /* the one it uses, a row of g_weapon_kinds; 0 for its fists */
        FIELD(0x14C, int16_t unused_14C)                /* only ever cleared, after the shotgun has thrown it back */
        FIELD(0x14E, uint8_t shot_frames)               /* between two shots with it */
        FIELD(0x14F, uint8_t who)                       /* WHO_...: a row of g_character_kinds. `model` is only what it looks like. */
        FIELD(0x150, int32_t frames_shooting)           /* counted while the computer shoots; nobody reads it */
        FIELD(0x154, int16_t stance_frames)             /* so long it goes on standing ready to fight */
        FIELD(0x156, uint8_t turn)                      /* 0 to 3 in turn, so that not all think in the same frame (a guess) */
        FIELD(0x157, uint8_t hit_turns)                 /* how a blow that knocks it down turns it: 0 as the other faces, */
                                                        /* 1 not at all, 2 to him */
        FIELD(0x158, int16_t hit_turns_by)              /* and by how much more */
        FIELD(0x15A, int16_t frames_down)               /* until it gets up; below 0 it counts up and gets up another way */
        FIELD(0x15C, int16_t pose)                      /* which one it takes while it has nothing to do: 0 to 10, or a POSE_... */
        FIELD(0x15E, int16_t left_weapon_spot)          /* where what is in its hands meets others: a row of g_weapon_spots */
        FIELD(0x160, int16_t right_weapon_spot)
        FIELD(0x162, int16_t fire)                      /* FIRE_...: how far it burns, 0 if not at all */
        FIELD(0x164, int16_t fire_frames)               /* since that */
        FIELD(0x168, int32_t blow_known)                /* the player's last blow that it has seen, to tell when he does the same again and again */
        FIELD(0x16C, uint8_t blows_taken)               /* one after the other that only made it stagger: from the fifth on it blocks */
        FIELD(0x16D, uint8_t grabbed)                   /* the player has thrown or held it just now: the next time it strikes back at once */
        FIELD(0x16E, uint8_t swept)                     /* a low kick has turned it round just now: it blocks the next one */
        FIELD(0x16F, uint8_t death)                     /* DEATH_...: how it dies */
        FIELD(0x170, REF(struct mind) mind)
        FIELD(0x174, int16_t weapon_wait)               /* frames until it can aim again */
        FIELD(0x176, int16_t shot_only)                 /* 1: the weapon goes away after the shot. Nobody sets it. */
        FIELD(0x178, uint8_t weapon_in_hand)
        FIELD(0x179, uint8_t weapon_wanted)             /* the one that shall be there: its arm sees to that */
        FIELD(0x17A, int16_t drops)                     /* which of level.drops it leaves when it dies, 255 for none */
        FIELD(0x180, uint32_t flags2)                   /* FLAG2_...: what goes on with it */
        FIELD(0x184, int32_t hurt_by)                   /* HURT_BY_..., or 0 to 4 for how hard the last blow was */
        FIELD(0x188, int16_t fight_choice)              /* its mind's: which of g_fight_choices it does */
        FIELD(0x18A, uint8_t unused_18A[2])
        FIELD(0x18C, ref on_hit)                        /* a function: (who is hit, by whom, as hurt_by, health lost). First that of the */
                                                        /* one who hits is called, then that of the one who is hit. */
        FIELD(0x190, struct point goal)                 /* where its mind goes, or the level walks the player: FLAG_GOES_TO_GOAL */
        FIELD(0x1A0, int32_t goal_distance)             /* one who is calm gives up when it gets farther away than this */
        FIELD(0x1A4, uint16_t shots)                    /* one after the other, since it last had a break */
        FIELD(0x1A6, uint16_t break_frames)             /* until it goes on shooting */
        FIELD(0x1A8, int32_t kombo_step)                /* how far his kombo is, by the numbers in g_move_rules; 0 at the start */
        FIELD(0x1AC, uint32_t presses[16])              /* the buttons for blows pressed in it, as flags */
        FIELD(0x1EC, int32_t press_count)               /* 15 at most */
        FIELD(0x1F0, int32_t enemy_near)                /* somebody is so close that a kombo can begin */
        FIELD(0x1F4, int32_t kombo_frames)              /* left for the next button */
        FIELD(0x1F8, int32_t in_kombo)
        FIELD(0x1FC, int32_t kombo_hits)
        FIELD(0x200, int32_t kombo_ends)                /* this is the last blow of one */
        FIELD(0x204, int32_t buttons_up)                /* no button for a blow is down: the next one counts */
        FIELD(0x208, int32_t presses_made)              /* since the last blow of it */
        FIELD(0x20C, uint32_t last_press)
        FIELD(0x210, int32_t held)                      /* a boss holds him with its power: he cannot do anything */
        FIELD(0x214, int32_t stunned_frames)            /* so long it can do nothing: in a kombo, or as the player makes a special move */
        FIELD(0x218, int32_t dies_after_kombo)
        FIELD(0x21C, int32_t outlived_kombo)            /* nobody reads it */
        FIELD(0x220, REF(struct character) kombo_victim)
        FIELD(0x224, int32_t spared)                    /* fire or a wave has struck it down: they do not touch it again before it is */
        FIELD(0x228, int32_t spared_frames)             /* up, and for so many frames more, and nobody strikes it */
        FIELD(0x22C, int32_t goes)                      /* what takes it away has begun, since it is dead or out of sight */
        FIELD(0x230, int32_t small_charge)              /* his charge is the one that takes 15 of his energy, not 40 */
        FIELD(0x238, uint16_t down)                     /* it lies on the floor */
        FIELD(0x23C, int32_t unseen)                    /* it has made itself invisible */
        FIELD(0x240, uint16_t times_down)
        FIELD(0x244, int32_t passes_others)             /* others do not stop it in this frame */
    };
};

enum { PLAYED_BY_PLAYER = 0, PLAYED_BY_COMPUTER = 16 }; /* character.played_by */

/* character.who, named after the files with their models. Some have the same model and other weapons or minds. */
enum {
    WHO_JAX, WHO_NEW_THUG_2, WHO_THUG, WHO_THUG_2,
    WHO_THUG_WHO_COMES_AGAIN,                           /* another one comes from his post when he is dead */
    WHO_THUG_IN_VEST,
    WHO_BIKINI, WHO_BIKINI_YELLOW, WHO_BIKINI_SILVER,   /* three women in the first level of the offices */
    WHO_BEAST, WHO_BEAST_2, WHO_BEAST_3, WHO_DJ, WHO_DOCK_WORKER, WHO_BAD_WORKER, WHO_SOLDIER, WHO_SOLDIER_2, WHO_SPECIAL_FORCES,
    WHO_SMALL_LOOTER, WHO_BIG_LOOTER, WHO_MYSTERY_MAN, WHO_NO_NECK, WHO_GUARD, WHO_GUARD_2, WHO_GUARD_B, WHO_GUARD_B_2,
    WHO_PRISONER, WHO_PRISONER_BK, WHO_PRISONER_BL, WHO_DR_MALCOLM, WHO_GENSOO, WHO_GORO, WHO_JAGATAI, WHO_JONAS, WHO_NEW_THUG,
    WHO_KABAL, WHO_QUIN, WHO_SKELETON, WHO_SURGEON, WHO_WARRIOR, WHO_XIAN, WHO_JAREK, WHO_KANO, WHO_NO_FACE, WHO_TASIA, WHO_TREMOR,
    WHO_COUNT,
    WHO_FIRST_WOMAN = WHO_BIKINI, WHO_LAST_WOMAN = WHO_BIKINI_SILVER, WHO_FIRST_BOSS = WHO_JAREK
};

/* character.mode. Nothing sets another one, but a fire goes out at once in 4 and 5: in water, perhaps. */
enum { MODE_GROUND = 1, MODE_AIR = 2, MODE_HOLDS = 3 };

enum {                                                  /* character.state */
    STATE_STANDS = 1,
    STATE_WALKS = 2,
    STATE_RUNS = 3,
    STATE_LANDS = 4,                                    /* has just come down */
    STATE_SIDESTEPS = 6,
    STATE_FALLS = 8,                                    /* MODE_AIR */
    STATE_GRABS = 9,                                    /* MODE_HOLDS from here on: has caught a ledge */
    STATE_HANGS = 10,                                   /* from it, or moves along it */
    STATE_JUMPS_UP = 11,                                /* to a ledge above */
    STATE_PULLS_UP = 12,
    STATE_CLIMBS = 13,                                  /* a ladder */
    STATE_TURNS_ROUND = 14,                             /* on the ground: until it looks the other way */
    STATE_TURNS = 15,                                   /* on the ground: on the spot, to `side` */
    STATE_THROWN = 16,                                  /* its animation moves it, on the ground and in the air */
    STATE_PUSHES = 17,                                  /* MODE_HOLDS: a crate */
    STATE_SPECIAL = 18                                  /* on the ground: a move of the kind that only the computer has */
};

enum { WAY_FORWARDS = 1, WAY_BACKWARDS = 2 };           /* character.way and wants_way. On a ladder they are up and down. */
enum { SIDE_RIGHT = 1, SIDE_LEFT = 2 };                 /* character.side and wants_side */
enum { PACE_NONE, PACE_SLOW, PACE_FAST };                /* character.pace */

/* character.flags. Those with a button are set in the frame in which it is pressed; ..._SEEN says that this press is dealt with.
 * The buttons are the usual ones. */
enum {
    FLAG_CAN_ACT = 0x1,                                 /* its animation is at a point where it can begin something else */
    FLAG_HOLDS_ON = 0x2,                                /* the button to hold on, push and climb is down: Cross */
    FLAG_STICK_AHEAD = 0x10,                            /* the stick points the way it looks, or up while it holds on */
    FLAG_WATCHES_STICK = 0x20,                          /* that counts although it cannot act. Nobody sets this. */
    FLAG_HIGH_PUNCH = 0x4, FLAG_HIGH_PUNCH_SEEN = 0x80, /* it wants to do this, and the others of these: Square */
    FLAG_LOW_PUNCH = 0x40, FLAG_LOW_PUNCH_SEEN = 0x8,   /* Cross */
    FLAG_LOW_KICK = 0x100, FLAG_LOW_KICK_SEEN = 0x200,  /* Circle */
    FLAG_HIGH_KICK = 0x2000, FLAG_HIGH_KICK_SEEN = 0x1000,          /* Triangle */
    FLAG_BLOW_SEEN = 0x10000,                           /* any of them */
    FLAG_MET_SOMEBODY = 0x400,                          /* another character was in its way */
    FLAG_SIDESTEPS = 0x800,                             /* it goes without turning. Only the computer sets this. */
    FLAG_WALKS = 0x4000,                                /* rather than run */
    FLAG_SMASH = 0x8000, FLAG_BIG_SMASH = 0x20000000,   /* on the ground: a punch with the turbo button */
    FLAG_BLOCKS = 0x40000,
    FLAG_CAN_BLOCK = 0x80000,                           /* the button for that counts although it cannot act */
    FLAG_UNUSED = 0x100000,                             /* only ever cleared */
    FLAG_IS_HELD = 0x200000,                            /* somebody holds it: it must not move by itself */
    FLAG_LIES = 0x400000,
    FLAG_ON_BACK = 0x800000,                            /* and not on its face */
    FLAG_STYLE = 0x7000000,                             /* three bits that say which punch or kick: rows of g_punches and g_kicks */
    FLAG_IN_STANCE = 0x8000000,                         /* ready to fight, while stance_frames last */
    FLAG_GOES_TO_GOAL = 0x10000000,                     /* the player walks to character.goal by himself */
    FLAG_HAS_SHOT = 0x40000000,                         /* its weapon has gone off: it holds it in the weapon's own way */
    FLAGS_OF_BLOWS = FLAG_HIGH_PUNCH | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_HIGH_KICK,
    FLAGS_OF_BLOW_BUTTONS = FLAGS_OF_BLOWS | FLAG_HIGH_PUNCH_SEEN | FLAG_LOW_PUNCH_SEEN | FLAG_LOW_KICK_SEEN | FLAG_HIGH_KICK_SEEN |
                            FLAG_WATCHES_STICK
};

enum {                                                  /* character.flags2 */
    FLAG2_MAY_LOOK = 0x1,                               /* through its own eyes (gun_sight.h) */
    FLAG2_WANTS_LOOK = 0x2,
    FLAG2_LOOKS = 0x4,
    FLAG2_LED = 0x10,                                   /* the level moves him, not the player */
    FLAG2_STRUCK = 0x20,                                /* somebody else's blow has landed: its own comes to nothing */
    FLAG2_ARMED = 0x40,                                 /* there is a weapon in its hand */
    FLAG2_PUSHES = 0x80,                                /* the crate goes away from him */
    FLAG2_PULLS = 0x100,
    FLAG2_AIMS = 0x200,
    FLAG2_SHORT_GUN = 0x400,                            /* what is in its hand is held out in front with both hands. No weapon is. */
    FLAG2_LONG_GUN = 0x800,                             /* or at the hip */
    FLAG2_HAND_RETURNS = 0x1000,                        /* the arm that drew the weapon, or put it away, comes back */
    FLAG2_ARM_BUSY = 0x2000,                            /* the move it makes needs the weapon's arm */
    FLAG2_FIRES = 0x4000,
    FLAG2_FIRED = 0x8000,                               /* a frame ago */
    FLAG2_UNUSED_1 = 0x10000, FLAG2_UNUSED_2 = 0x20000, /* nobody sets these; the second one would show the aim after a shot */
    FLAG2_FLUNG = 0x40000,                              /* something else moves its object */
    FLAG2_CHARGE = 0x80000, FLAG2_BIG_CHARGE = 0x100000,            /* on the ground: a kick with the turbo button */
    FLAG2_MET_WALL = 0x400000,
    FLAG2_UNTOUCHABLE = 0x800000,                       /* no blow can hit it, until its next animation begins */
    FLAG2_BURNS = 0x2000000,
    FLAG2_CAUGHT_FIRE = 0x4000000,                      /* in this frame */
    FLAG2_STANDS_ABOUT = 0x8000000,                     /* it waits, in animation 137: POSE_STANDS_ABOUT */
    FLAG2_POSES = 0x10000000,                           /* it has nothing to do and takes `pose` */
    FLAG2_KEEPS_HEIGHT = 0x20000000,                    /* no floor is looked for */
    FLAG2_PASSES_WALLS = 0x40000000
};
#define FLAG2_IN_STANCE 0x80000000u                     /* one of the computer's is, with FLAG_IN_STANCE */

/* What has hit a character or caught it (character.reaction), and with that which move it makes. g_blow_effects has more. */
enum {
    REACTION_IN_FRONT = 1, REACTION_IN_FRONT_2 = 2, REACTION_BEHIND = 3,                    /* it staggers */
    REACTION_FALLS_FORWARD = 7,
    REACTION_BLOCKED = 10, REACTION_BLOCKED_2 = 11,
    REACTION_SPUN = 12, REACTION_SPUN_2 = 13,           /* a kick turns it by a quarter */
    REACTION_FALLS_BACK = 20,
    REACTION_FINISHED = 21, REACTION_FINISHED_2 = 22,   /* by the end of a kombo */
    REACTION_THROWN_1 = 40, REACTION_THROWN_2 = 42, REACTION_THROWN_3 = 43,
    REACTION_CAUGHT_BY_LEGS = 44, REACTION_CAUGHT_BY_LEFT_HAND = 45, REACTION_CAUGHT_BY_RIGHT_HAND = 46,
    REACTION_PUSHED = 51,
    REACTION_DIES = 100, REACTION_DIES_IN_FRONT = 101
};

/* What a character strikes (character.blow). Punches and kicks have even numbers; the other hand or foot is 1 more. */
enum {
    BLOW_LOW_PUNCH = 2,
    BLOW_FROM_KNEE = 6,                                 /* of somebody who holds the other */
    BLOW_HIGH_PUNCH = 8,
    BLOW_BACK_PUNCH = 10,                               /* somebody is behind him */
    BLOW_KICK = 0x100,
    BLOW_RUSH = 0x1100,                                 /* a boss runs into the player */
    BLOW_SHOT = 0x2000,                                 /* any of the next */
    BLOW_BY_AMMUNITION = 0x2002,                        /* and AMMUNITION_...: a shot or a blast; but for the sniper rifle, which has one of its own */
    BLOW_BY_SNIPER = 0x2009,
    BLOW_MEETS_SEVERAL = 0x4000,                        /* it does not end with the first one it meets */
    BLOW_QUAKE = 0x4016,
    BLOW_SWEEP = 0x4106,
    BLOW_BACK_KICK = 0x410A
};

/* An enemy is there; is to wait, so that another one can come; waits, and can be put away; or is being taken away. */
enum { PRESENCE_ACTS = 1, PRESENCE_SHOULD_WAIT = 2, PRESENCE_WAITS = 4, PRESENCE_ENDS = 8 }; /* character.presence */

enum { DEATH_BURNING = 1, DEATH_BY_KOMBO = 2, DEATH_OTHER = 3 };                /* character.death; 0 for most. No script asks for the last two. */

/* character.fire. It costs health in every frame, and lasts longer if one runs. Nothing sets the last one. */
enum { FIRE_CATCHES = 1, FIRE_BURNS = 2, FIRE_GOES_OUT = 3, FIRE_CONSUMES = 4 };

enum { HURT_BY_SHOT = 5, HURT_BY_BLAST = 6 };           /* character.hurt_by, besides 0 to 4 */

/* character.behavior, and enemy.behavior for the first four. These mean something else to those who are alert. Bosses have numbers
 * of their own. behaviors.h has the functions. */
enum {
    BEHAVIOR_ORDERS,                                    /* does what its orders say; alert: goes back to them */
    BEHAVIOR_GOES,                                      /* walks to its goal; alert: follows the player */
    BEHAVIOR_WAITS,                                     /* for some frames; alert: goes back to where it is to be */
    BEHAVIOR_TURNS,                                     /* to look somewhere; alert: searches for the player */
    BEHAVIOR_APPROACHES,                                /* sees the player and comes nearer */
    BEHAVIOR_FIGHTS,                                    /* with fists and feet */
    BEHAVIOR_KEEPS_OFF,                                 /* waits for its turn: the player is busy with somebody else, or lies */
    BEHAVIOR_SHOOTS,                                    /* or takes cover, if it has no gun and somebody shoots at it */
    BEHAVIOR_COUNT
};

enum {                                                  /* character.shot_meets */
    SHOT_MEETS_WALL,                                    /* or a floor */
    SHOT_MEETS_TARGET,                                  /* g_shot_target if the player shoots, else the player */
    SHOT_MEETS_NOTHING,
    SHOT_MEETS_WALL_IN_SIGHT                            /* a wall too, but the player has looked through his own eyes */
};

/* What a character that the computer plays knows and wants */
struct mind {
    union {
        SIZE(0x70)
        FIELD(0x00, uint16_t column)                    /* the cell of the floor plan (floor_plans.h) that it is in, or steps into */
        FIELD(0x02, uint16_t unused_2)                  /* only ever cleared */
        FIELD(0x04, uint16_t row)
        FIELD(0x06, uint16_t lost_frames)               /* there was no way: so long until it may look for one again */
        FIELD(0x08, int16_t direction)                  /* of its last step: a row of g_cell_steps */
        FIELD(0x0A, uint16_t goal)                      /* the cell to look for a way to, NO_CELL if there is nothing to look for */
        FIELD(0x0C, uint16_t way[40])                   /* the cells that it goes through, its own first */
        FIELD(0x5C, uint16_t way_length)                /* 0 if it has no way */
        FIELD(0x5E, uint16_t way_at)                    /* which of them comes next */
        FIELD(0x60, uint16_t spot_distance)             /* the nearest that it has been to the middle of the cell it steps into */
        FIELD(0x62, uint16_t way_goal)                  /* the cell its way leads to */
        FIELD(0x64, uint16_t wanted_goal)               /* and the one it was sent to, which can be on another storey */
        FIELD(0x66, uint8_t wanted_storey)
        FIELD(0x67, uint8_t storey)                     /* which of the level's floor plans it is on */
        FIELD(0x68, REF(struct process) process)        /* the one that looks for a way for it */
        FIELD(0x6C, ref memory)                         /* 16 KB */
    };
};

/* The kinds of characters there are: Jax, then all of his enemies */
struct character_kind {
    uint16_t model;                                     /* its row in g_model_files */
    uint8_t bar_shift;                                  /* its bar is as long as its health, shifted right by this */
    uint8_t blocks;                                     /* character.blocks */
    int16_t health;                                     /* the most it can have. That of Jax goes up with his experience. */
    uint16_t weapon;                                    /* what it has at first */
    uint16_t patience;                                  /* how long it waits between blows, among other things */
    uint16_t armor;                                     /* shots and special moves are shifted right by this */
    uint8_t punches, kicks;                             /* its column in g_punches and g_kicks */
    uint8_t bar_color[3], pad;
    uint16_t damage[6];                                 /* what its blows take: blow_effect.damage says which */
};
DATA(800ab258, struct character_kind g_character_kinds[46])

/* The weapons. The computer's characters have two kinds of minds, which shoot at a different pace: so many shots, then a break. */
struct weapon_kind {
    int8_t ammunition;                                  /* AMMUNITION_... */
    uint8_t pad;
    int16_t experience;                                 /* what the player gets for beating one whose kind has it, besides the rest */
    uint16_t flags;                                     /* WEAPON_IS_LONG, WEAPON_HAS_SCOPE */
    uint16_t range;                                     /* from how far off the computer uses it */
    uint16_t model;                                     /* as it lies about; nobody reads this one */
    uint16_t model_in_hand;                             /* both are rows of g_model_files */
    int16_t shot_frames;                                /* between two shots */
    uint16_t animation;                                 /* once it has gone off: FLAG_HAS_SHOT */
    uint16_t sound;
    uint16_t vibration;                                 /* of the controller, when the player shoots */
    uint16_t burst, burst_of_others;                    /* how many shots one after the other */
    uint16_t break_of_others, break_frames;             /* and for how many frames none, by turns */
};
enum {                                                  /* rows of it, character.weapon: one less than the item */
    WEAPON_NONE, WEAPON_MACHINE_GUN, WEAPON_SHOTGUN, WEAPON_ROCKET_LAUNCHER, WEAPON_SNIPER_RIFLE, WEAPON_GRENADE_LAUNCHER,
    WEAPON_KINDS
};
enum {                                                  /* weapon_kind.flags */
    WEAPON_IS_LONG = 0x1,                               /* it is held at the hip. All of them are. */
    WEAPON_HAS_SCOPE = 0x2                              /* he can see things nearer through its sight */
};
DATA(800ab16c, struct weapon_kind g_weapon_kinds[6])
enum {                                                  /* places in g_ammunition and rows of g_ammunition_kinds, in the order of the items */
    AMMUNITION_9MM, AMMUNITION_SHELLS, AMMUNITION_ROCKETS, AMMUNITION_GRENADES, AMMUNITION_SNIPER_CARTRIDGES,
    AMMUNITION_DETONATORS, AMMUNITION_KINDS
};

DATA(800b5248, REF(struct character) g_player)
DATA(80114a68, REF(struct character) g_characters)      /* the first of all. The word is the `next` of a whole struct character, the head of */
                                                        /* the list, whose health is 0: some loops begin with that, and it does not matter. */
DATA(800b47c8, REF(struct character) g_free_characters_list)
DATA(800b4924, REF(struct character) g_boss)            /* the last one of WHO_FIRST_BOSS or above that was made */

/* What the player has, besides what he carries (inventory.h) */
DATA(800b547c, int16_t g_lives)                         /* the one that is being lived included */
DATA(800b4718, int32_t g_energy)                        /* smashes and charges cost 15 or 40, kombos give some back. 163 fill the bar. */
enum { FULL_ENERGY = 180 };                             /* as a level or a life begins */

/* ---- levels ---------------------------------------------------------------------------------------------------------------- */

/* Which files have the sounds of a level */
struct level_sounds {
    REF(ref) samples;                                   /* names of .lcd files: one is loaded as the level begins */
    REF(ref) sequences;                                 /* names of two .lsd files */
    int16_t samples_in, samples_out;                    /* 1 for the first: what level_samples_change brings and takes away */
};

/* What the program of a level (an .ovr file) says about it */
struct level {
    union {
        SIZE(0x80)
        FIELD(0x00, REF(const char) name)
        FIELD(0x04, REF(const char) textures)           /* its .txd file */
        FIELD(0x08, int32_t areas)                      /* 4 in the Warehouse, 1 everywhere else */
        FIELD(0x0C, REF(ref) geometry)                  /* the names of the .bsp files, one for each area */
        FIELD(0x10, REF(const char) texture_films)      /* its .tsq file; 0 if it has none */
        FIELD(0x14, ref unread_14)                      /* a list of empty lists, 0 in the last level */
        FIELD(0x18, ref begin)                          /* the function called when all is loaded */
        FIELD(0x20, REF(struct enemy_posts) posts)      /* 0 if nobody waits here */
        FIELD(0x24, REF(struct level_event) events)
        FIELD(0x28, REF(struct enemy_order) orders)     /* what each enemy does until it sees the player */
        FIELD(0x2C, int16_t event_count)                /* 0 in every level */
        FIELD(0x30, REF(int16_t) models)                /* numbers of models that it needs from the beginning, -1 at the end */
        FIELD(0x34, int16_t music)
        FIELD(0x38, struct level_sounds sounds)
        FIELD(0x48, struct point start)                 /* where the player begins */
        FIELD(0x58, struct point start_angles)
        FIELD(0x68, REF(struct floor_plan_file) floor_plans)                    /* one for each area */
        FIELD(0x6C, REF(int16_t) motion_banks)          /* numbers, -1 at the end */
        FIELD(0x70, REF(struct carried_item) drops)     /* what enemies leave when they die: character.drops is a row of it */
        FIELD(0x74, REF(struct placed_item) items)      /* what lies about as the level begins */
        FIELD(0x78, REF(struct trigger) triggers)       /* the places where something happens, or can be done */
        FIELD(0x7C, REF(const char) archive)            /* the file with nearly everything else, kept in memory */
    };
};
struct level_file { REF(struct level) level; ref program; };                    /* the name of its .ovr file */

enum {                                                  /* g_level_number, in the order of play */
    LEVEL_WAREHOUSE, LEVEL_WAREHOUSE_BOSS, LEVEL_SEWERS, LEVEL_SEWER_2, LEVEL_SEWER_3, LEVEL_SEWER_BOSS, LEVEL_TOWERS,
    LEVEL_OFFICE_1, LEVEL_OFFICE_2, LEVEL_OFFICE_BOSS, LEVEL_SINKIANG, LEVEL_TUNNELS, LEVEL_GATEWAY, LEVEL_GATEWAY_BOSS,
    LEVEL_OUTWORLD, LEVEL_OUTWORLD_2, LEVEL_OUTWORLD_3, LEVEL_OUTWORLD_BOSS,
    LEVEL_COUNT
};

DATA(800abbb8, struct level_file g_level_files[20])
DATA(800b4aa8, REF(struct level_file) g_level)
DATA(801195d0, int16_t g_level_number)
DATA(800b5490, int16_t g_area)                          /* which of the level's areas the player is in */
DATA(800b4700, uint32_t g_level_marks)                  /* what is done or found: a bit for each door, key and switch. Each level has its own. */
DATA(801195d2, int16_t g_difficulty)                    /* DIFFICULTY_... */
enum { DIFFICULTY_EASY, DIFFICULTY_NORMAL, DIFFICULTY_HARD };

/* ---- what every other line would have to say ----------------------------------------------------------------------------------- */

static inline struct character *the_player(void) { return AT(struct character, g_player); }
static inline int is_player(const struct character *character) { return ADDRESS(character) == g_player; }
static inline struct object *object_of(const struct character *character) { return AT(struct object, character->object); }
static inline struct character *character_of(const struct object *object) { return AT(struct character, object->character); }

#endif
