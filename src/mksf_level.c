/* OpenMKSF: start a new game at any level of the game's own list, with --option level=NAME (docs/levels.md).
 *
 * Retail. "Start game" resets the player, sets the level to 0, plays the intro and then loads whatever level that
 * number names. The game's C asks for the level to set (extra_first_level). The demo at an idle title and a loaded
 * save keep their own levels. With the game all recompiled, to compare, nobody asks: then a hook on the reset
 * (0x8006F02C) notes the moment, and with the intro under way the chosen number goes in at 0x801195D0.
 *
 * Prototype. The developers' SELECT LEVEL menu is still in the build (0x80052B6C draws it), but nothing opens it
 * and nothing writes its choice (0x80095C6E) any more; the first level is always the first entry of the table that
 * turns a choice into a level (0x8007A904). The option makes the choice the menu would have made, and puts that
 * level first. One more level is in the build but not in the menu: a second part of Kashgar, number 9.
 * Six levels, the resort and Kashgar among them, hold triggers whose action was never written. The PlayStation would
 * jump to address 0 on the first one the player sets off. Here those never fire.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "devices.h"

enum {
    US_LEVEL = 0x801195D0u,            /* halfword: index into the level table at 0x800ABBB8 */
    US_START_GAME_RA = 0x8005B43Cu,    /* where 0x8006F02C returns to when the player chose "start game" */
    P1999_CHOICE = 0x80095C6Eu,        /* halfword: index into the menu */
    P1999_NUMBERS = 0x8007A904u,       /* 14 words: the level number of each menu entry */
    P1999_LEVELS = 0x8007A944u,        /* 17 words: each level's description, by number from 1 */
    P1999_LAST_LEVEL = 16,
    LEVEL_TRIGGERS = 36, LEVEL_TRIGGER_COUNT = 48,             /* in a description: a pointer, a halfword */
    TRIGGER_SIZE = 68, TRIGGER_TIMES = 4, TRIGGER_ACTION = 40  /* how often it may fire, what it calls */
};

static const char *const us_names[] = {
    "warehouse", "warehouse-boss", "sewers", "sewer-2", "sewer-3", "sewer-boss", "towers", "office-1", "office-2",
    "office-boss", "sinkiang", "tunnels", "gateway", "gateway-boss", "outworld", "outworld-2", "outworld-3",
    "outworld-boss"};
static const char *const p1999_names[] = {
    "warehouse", "sewer", "resort", "dock", "cavern", "hotel", "kashgar", "skiang", "tunnels", "gateway",
    "techno-club", "hk-sewers", "shokan-sewers", "shokan-garage", "kashgar-2"};

static int us_choice;                  /* 0: as the game has it */
static uint64_t us_when;               /* the frame it goes in, once a new game has begun */

static uint32_t ram_word(uint32_t address) {
    uint32_t value;
    memcpy(&value, psx_ram + (address & (PSX_RAM_SIZE - 1)), 4);
    return value;
}

static void ram_half(uint32_t address, int value) {
    uint16_t half = (uint16_t)value;
    memcpy(psx_ram + (address & (PSX_RAM_SIZE - 1)), &half, 2);
}

static void p1999_silence_empty_triggers(void) {
    for (uint32_t number = 1; number <= P1999_LAST_LEVEL; number++) {
        uint32_t level = ram_word(P1999_LEVELS + 4 * number);
        uint32_t trigger = ram_word(level + LEVEL_TRIGGERS);
        for (int left = (int16_t)ram_word(level + LEVEL_TRIGGER_COUNT); left > 0; left--, trigger += TRIGGER_SIZE)
            if (!ram_word(trigger + TRIGGER_ACTION)) ram_half(trigger + TRIGGER_TIMES, 0);
    }
}

/* A name, or its place in the list counted from 1. */
static int find(const char *value, const char *const *names, int count) {
    char *end;
    long number = strtol(value, &end, 10);
    if (end != value && !*end && number >= 1 && number <= count) return (int)number - 1;
    for (int i = 0; i < count; i++)
        if (!strcmp(value, names[i])) return i;
    fputs("levels:", stderr);
    for (int i = 0; i < count; i++) fprintf(stderr, " %s", names[i]);
    fputc('\n', stderr);
    return -1;
}

/* Which executable is in RAM: the prototype's table counts 1, 2, 3... */
int mksf_is_prototype(void) {
    return ram_word(P1999_NUMBERS) == 1 && ram_word(P1999_NUMBERS + 4) == 2 && ram_word(P1999_NUMBERS + 8) == 3;
}

void mksf_level_reset(void) {
    const char *value = psx_game_option("level");
    us_choice = 0;
    us_when = 0;
    if (!value) return;
    int prototype = mksf_is_prototype();
    int choice = prototype ? find(value, p1999_names, sizeof p1999_names / sizeof p1999_names[0])
                           : find(value, us_names, sizeof us_names / sizeof us_names[0]);
    if (choice < 0) { psx_game_option_reject("level"); return; }
    if (!prototype) { us_choice = choice; return; }
    int entry = choice == 14 ? 6 : choice;                /* Kashgar's second part goes by the first one's entry */
    int number = choice == 14 ? 9 : (int)ram_word(P1999_NUMBERS + 4u * (uint32_t)entry);
    ram_half(P1999_CHOICE, entry);                        /* "restart level" goes by this one */
    ram_half(P1999_NUMBERS + 4u * (uint32_t)entry, number);
    ram_half(P1999_NUMBERS, number);
    p1999_silence_empty_triggers();
}

/* Retail's own C asks (port/extras.h). */
int32_t extra_first_level(int32_t level);
int32_t extra_first_level(int32_t level) { return us_choice ? us_choice : level; }

/* Hook on entry to 0x8006F02C, for retail all recompiled. The way back to the title runs the same reset. */
void mksf_on_new_game(psx_cpu *c) {
    if (us_choice && c->r[31] == US_START_GAME_RA) us_when = psx_frames + 2;
}

void mksf_level_on_frame(uint64_t frame) {
    if (!us_when || frame < us_when) return;
    us_when = 0;
    ram_half(US_LEVEL, us_choice);
}
