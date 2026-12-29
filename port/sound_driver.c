/* The sound driver: its beginning and its end, its clock, and the files it reads.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sound_driver.h"

#include "chip_voices.h"
#include "chip_volumes.h"
#include "library.h"
#include "sequence_tracks.h"
#include "sound_banks.h"
#include "sound_files.h"

/* ---- beginning and end ----------------------------------------------------------------------------------------------- */

void driver_set_up(const struct driver_setup *setup) {
    g_driver_files = (struct driver_files){setup->open, setup->read, setup->seek, setup->size, setup->close, setup->transfer};
    if (setup->volume_curve) chip_set_volume_curve(AT(const uint8_t, setup->volume_curve));
    if (setup->pan_curve) chip_set_pan_curve(AT(const int16_t, setup->pan_curve));
    g_driver_has_timer = setup->own_timer;
    g_driver_watches_voices = setup->watches_voices;
    driver_set_ticks(setup->ticks);
    driver_work_out_tick_length();
    driver_begin();
}

int32_t driver_begin(void) {
    if (g_driver_has_begun) return 0;
    sequences_rest();
    if (!g_driver_timer_runs) driver_timer_begin();
    driver_output_begin();
    g_driver_has_begun = 1;
    return 1;
}

int32_t driver_has_begun(void) { return g_driver_has_begun != 0; }

void driver_end(void) { driver_finish(1); }

void driver_finish(int32_t stops_timer) {
    if (!driver_has_begun()) return;
    if (g_instruments_are_loaded) instruments_drop();
    driver_output_end();
    g_driver_has_begun = 0;
    if (stops_timer || g_driver_timer_runs) driver_timer_end();
}

void driver_output_begin(void) { chip_start(); }
void driver_output_end(void) {}

ref driver_memory_ask(int32_t bytes) {
    (void)bytes;
    return 0;
}

void driver_memory_return(ref memory) { (void)memory; }

/* ---- the clock ------------------------------------------------------------------------------------------------------- */

int32_t driver_on_timer(void) {
    g_driver_tick_count++;
    g_driver_time_fraction += driver_tick_length();
    g_driver_time += g_driver_time_fraction >> 16;
    g_driver_time_fraction &= 0xFFFF;
    chip_volumes_tick();
    if (g_sequences_run) tracks_tick();
    return 0;
}

void driver_set_ticks(uint16_t ticks) {
    g_driver_ticks = ticks;
    driver_work_out_tick_length();
}

uint16_t driver_ticks(void) { return g_driver_ticks; }

void driver_work_out_tick_length(void) { g_driver_tick_length = (1000 << 16) / driver_ticks(); }
uint32_t driver_tick_length(void) { return g_driver_tick_length; }

/* With 16 bits behind the point */
uint32_t steps_a_tick(int16_t ticks, int16_t beat, int16_t tempo) {
    uint64_t steps_a_minute = (uint64_t)((int64_t)tempo * beat * 65536);
    return steps_a_minute / 60 / (uint64_t)(int64_t)ticks;
}

void sequences_rest(void) { g_sequences_run = 0; }
void sequences_run(void) { g_sequences_run = 1; }

/* ---- the driver's own timer ------------------------------------------------------------------------------------------ */

#define DRIVER_TIMER 0xF2000002u                        /* the console's third counter, as the BIOS calls it */

/* As sound_timer_length has it */
uint32_t driver_timer_length(uint32_t ticks) { return 100000000 / (24 * ticks); }

void driver_timer_start(void) {
    enum { AT_ITS_END = 2, CALLS_FUNCTION = 0x1000, INTERRUPTS = 0x1000 };
    g_sequences_run = 0;
    if (!g_driver_has_timer) return;
    EnterCriticalSection();
    g_driver_timer_event = OpenEvent(DRIVER_TIMER, AT_ITS_END, CALLS_FUNCTION, FUNCTION(driver_on_timer));
    EnableEvent(g_driver_timer_event);
    SetRCnt(DRIVER_TIMER, (uint16_t)driver_timer_length(driver_ticks()), INTERRUPTS);
    StartRCnt(DRIVER_TIMER);
    g_driver_timer_runs = 1;
    ExitCriticalSection();
}

void driver_timer_start_and_run(void) {
    driver_timer_start();
    g_sequences_run = 1;
}

void driver_timer_stop(void) {
    main_volume_set(main_volume());
    disc_volume_set(disc_volume());
    g_sequences_run = 0;
    if (!g_driver_has_timer) return;
    EnterCriticalSection();
    StopRCnt(DRIVER_TIMER);
    g_driver_timer_runs = 0;
    DisableEvent(g_driver_timer_event);
    CloseEvent(g_driver_timer_event);
    ExitCriticalSection();
}

void driver_timer_begin(void) { driver_timer_start(); }
void driver_timer_end(void) { driver_timer_stop(); }

/* ---- the lock -------------------------------------------------------------------------------------------------------- */

void driver_lock(void) {
    if (++g_driver_locks == 1) EnterCriticalSection();
}

void driver_unlock(void) {
    if (--g_driver_locks == 0) ExitCriticalSection();
}

/* ---- files ----------------------------------------------------------------------------------------------------------- */

/* The game's own functions of sound_files.h are behind all of these. */
int32_t driver_file_open(const char *name) {
    return CALL_AS(sound_file_open, g_driver_files.open, name, ADDRESS(g_driver_file_mode));
}

int32_t driver_file_read(void *to, int32_t bytes, int32_t file) {
    return CALL_AS(sound_file_read, g_driver_files.read, to, bytes, 1, file);
}

int32_t driver_file_seek(int32_t file, int32_t bytes, int32_t from) { return CALL(g_driver_files.seek, file, bytes, from); }
int32_t driver_file_size(int32_t file) { return CALL(g_driver_files.size, file); }
void driver_file_close(int32_t file) { CALL(g_driver_files.close, file); }

int32_t sample_bank_file_open(const char *name) { return driver_file_open(name); }

int32_t sample_bank_file_transfer(int32_t file, uint32_t to, int32_t bytes, int32_t at) {
    CALL(g_driver_files.seek, file, at, 0);
    return CALL(g_driver_files.transfer, file, to, bytes);
}

void sample_bank_file_close(int32_t file) { driver_file_close(file); }

void driver_set_unpacker(ref function) { g_unpacker = function; }

CHECK_WITH(driver_unpack, "g_unpacker=g_driver_files.size")
int32_t driver_unpack(uint8_t way, const char *name, int32_t at, void *to, int32_t bytes) {
    return g_unpacker ? CALL_AS(driver_unpack, g_unpacker, way, name, at, to, bytes) : -1;
}

/* ---- what is left over ----------------------------------------------------------------------------------------------- */

void driver_set_printer(ref function) { g_driver_printer = function; }

CHECK_WITH(driver_print, "g_driver_printer=g_driver_files.size")
void driver_print(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    if (g_driver_printer) CALL(g_driver_printer, a, b, c, d);
}

void driver_set_unread(void) {
    if (!g_driver_unread) g_driver_unread = 1;
}
