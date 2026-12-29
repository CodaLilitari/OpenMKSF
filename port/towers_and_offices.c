/* Towers and the Office: what happens in level11.ovr to level13.ovr and with Jarek, beside the usual.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "towers_and_offices.h"

#include "blood_and_debris.h"
#include "codes_and_clues.h"
#include "controllers.h"
#include "experience.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "inventory.h"
#include "level_triggers.h"
#include "levels_in_common.h"
#include "process.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------- */

void towers_begin(void) {
    fixture_numbered(TOWERS_BUTTON_LIT)->flags |= FIXTURE_HIDDEN;
    fixture_numbered(TOWERS_BUTTON_DARK)->flags &= ~FIXTURE_HIDDEN;
    g_keypad_in_use = 0;
}

void towers_leave_process(void) { leave_level(); }

void office_1_begin(void) { computer_textures_find(); }
void office_1_leave_process(void) { leave_level(); }

void office_2_begin(void) {
    computer_textures_find();
    fixture_numbered(20)->flags = FIXTURE_HIDDEN;
    fixture_numbered(21)->flags = FIXTURE_HIDDEN;
    process_start(LEVEL_PROCESS, FUNCTION(chunks_process), SMALL_STACK);
}

void office_2_leave_process(void) { leave_level(); }

void office_boss_begin(void) { process_start(LEVEL_PROCESS, FUNCTION(office_boss_process), LARGE_STACK); }

void office_boss_process(void) {
    wait_for_boss_fight(15);
    picture_goes_dark();
    keep_for_next_level();
    leave_level_with_movie("trans3.str", 928);
}

/* ---- Towers -------------------------------------------------------------------------------------------------------- */

void towers_button_process(void) {
    enum { SOUND_OF_BUTTON = 209, SOUND_OF_LOCK = 208, WHERE_LOCK_IS = 3, GARAGE_DOOR_MARK = 2 };
    play_sound(SOUND_OF_BUTTON, &object_of(the_player())->place);
    level_marks_set(GARAGE_DOOR_MARK);
    play_sound(SOUND_OF_LOCK, &fixture_numbered(WHERE_LOCK_IS)->place);
    fixture_numbered(TOWERS_BUTTON_LIT)->flags &= ~FIXTURE_HIDDEN;
    fixture_numbered(TOWERS_BUTTON_DARK)->flags |= FIXTURE_HIDDEN;
}

/* ---- Office 1 ------------------------------------------------------------------------------------------------------ */

void office_1_locker_computer_use(void) {
    enum { LOCKER_MARK = 16 };
    process_start_with(LEVEL_PROCESS, FUNCTION(computer_begin), LARGE_STACK, ADDRESS(&g_office_1_locker_text), LOCKER_MARK, 0, 0);
    message_add(ADDRESS(&g_office_1_locker_message), 1);
}

/* Turns the locker's door to these angles. */
static struct fixture *locker_turn(const struct short_vector *angles) {
    struct fixture *locker = fixture_numbered(g_office_1_locker.fixture);
    RotMatrix(angles, &locker->placed);
    gte_load_matrix(&locker->placed);
    return locker;
}

void office_1_locker_process(int32_t opens) {
    enum { SOUND = 211, STEP = 32 };
    inventory_take(ITEM_SPECIAL_FORCES_KEY, 1);
    g_press_goes_on = 1;
    g_press_goes_on_frames = 2;
    the_player()->flags |= FLAGS_OF_PRESS_USED;

    /* Other doors turn it a little to either side, to see where g_office_1_locker_edge gets, and which way is away from him. That is
     * done here, too, but `opens` says it. */
    const int32_t frames = g_office_1_locker.step;
    struct short_vector angles = {0, fixture_numbered(g_office_1_locker.fixture)->angles[1] - STEP, 0, 0};
    locker_turn(&angles);

    angles = angles_of(fixture_numbered(g_office_1_locker.fixture));
    const struct zone *zone = AT(struct zone, g_level_zones) + g_office_1_locker.zone;
    const struct point place = {zone->x, zone->y, zone->z};
    play_sound(SOUND, &place);
    for (int32_t i = 0; i < frames; i++) {
        if (g_press_goes_on) the_player()->flags |= FLAGS_OF_PRESS_USED;
        angles.y += opens ? STEP : -STEP;
        const struct fixture *locker = locker_turn(&angles);
        wall_numbered(locker->solid)->placed = locker->placed;
        process_sleep(1);
        if (!g_press_goes_on) continue;
        g_press_goes_on = g_buttons & g_button_use;
        if (!g_press_goes_on_frames) continue;
        g_press_goes_on_frames--;
        g_press_goes_on = 1;
    }
}
