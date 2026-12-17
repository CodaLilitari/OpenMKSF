/* OpenMKSF: this game's data for psyq-recomp's native libetc VSync (Phase 4, first slice).
 *
 * The guest VSync at 0x80081F8C keeps its state in the library data area. From its code:
 * the word at 0x800AC8F8 holds the GPUSTAT address (1F801814h) and the word at 0x800AC8FC
 * the timer 1 value address (1F801110h) - both read out of the executable image; the word
 * at 0x800ADA30 is the vblank counter its interrupt handler increments; 0x800AC904 and
 * 0x800AC900 are the counter and timer values the last waiting call left behind. The
 * handler and every other library function stay recompiled; only VSync itself is native.
 */
#include "runtime.h"

void mksf_libetc_vsync(psx_cpu *c) {
    static const psx_libetc_vsync_layout layout = {
        0x800ADA30u,    /* counter */
        0x800AC904u,    /* last_counter */
        0x800AC900u,    /* last_timer */
        0x800AC8F8u,    /* gpustat_ptr */
        0x800AC8FCu,    /* timer_ptr */
    };
    psx_libetc_vsync(c, 0x80081F8Cu, &layout);
}

/* The mode swap at 0x80082318 (the entry every libgpu mode wrap runs
 * through) exchanges the halfword the word at 0x800AD9F8 points at. */
void mksf_libetc_swap_halfword(psx_cpu *c) {
    static const psx_libetc_swap_layout layout = {0x800AD9F8u};
    psx_libetc_swap_halfword(c, 0x80082318u, &layout);
}

/* The halfword getter at 0x800822F0 answers the halfword at
 * 0x800AC96A. */
void mksf_libetc_get_halfword(psx_cpu *c) {
    static const psx_libetc_halfword_layout layout = {0x800AC96Au};
    psx_libetc_get_halfword(c, 0x800822F0u, &layout);
}

/* The timer mark at 0x8008023C stores timer 2's value (1F801120h) at
 * 0x80119AC0 and its argument at 0x80119AC4. */
void mksf_libetc_store_timer_mark(psx_cpu *c) {
    static const psx_libetc_timer_mark_layout layout = {0x1F801120u, 0x80119AC0u};
    psx_libetc_store_timer_mark(c, 0x8008023Cu, &layout);
}

void mksf_libetc_check_state(psx_cpu *c) { psx_libetc_check_state(c, 0x8008020Cu); }

/* The control-bit setters at 0x80080E54 and 0x80080E7C work through
 * the pointer word at 0x800AC12C. */
void mksf_libetc_control_bits20(psx_cpu *c) {
    static const psx_libetc_control_layout layout = {0x800AC12Cu};
    psx_libetc_control_bits20(c, 0x80080E54u, &layout);
}
void mksf_libetc_control_bits22(psx_cpu *c) {
    static const psx_libetc_control_layout layout = {0x800AC12Cu};
    psx_libetc_control_bits22(c, 0x80080E7Cu, &layout);
}

/* The timer-mark check at 0x8008025C reads timer 2 (value 1F801120h,
 * mode +4, target +8) against the mark words at 0x80119AC0. */
void mksf_libetc_timer_elapsed(psx_cpu *c) {
    static const psx_libetc_timer_mark_layout layout = {0x1F801120u, 0x80119AC0u};
    psx_libetc_timer_elapsed(c, 0x8008025Cu, &layout);
}

/* The halfword table store at 0x80080CD8 works through the words at
 * 0x800AC118 (table) and 0x800AC140 (shift). */
void mksf_libetc_table_store_half(psx_cpu *c) {
    static const psx_libetc_table_half_layout layout = {0x800AC118u, 0x800AC140u};
    psx_libetc_table_store_half(c, 0x80080CD8u, &layout);
}

/* The change-only store at 0x80082920 indexes the table at
 * 0x800ADA10. */
void mksf_libetc_store_changed(psx_cpu *c) {
    static const psx_libetc_changed_layout layout = {0x800ADA10u};
    psx_libetc_store_changed(c, 0x80082920u, &layout);
}

/* The word clear (three identical bodies at 0x80082838, 0x8008294C
 * and 0x80082BF4). */
void mksf_libetc_clear_words_838(psx_cpu *c) { psx_libetc_clear_words(c, 0x80082838u); }
void mksf_libetc_clear_words_94c(psx_cpu *c) { psx_libetc_clear_words(c, 0x8008294Cu); }
void mksf_libetc_clear_words_bf4(psx_cpu *c) { psx_libetc_clear_words(c, 0x80082BF4u); }

/* The state tick at 0x80080130 runs the callback held in the word
 * at 0x800AC074. */
void mksf_libetc_state_tick(psx_cpu *c) {
    static const psx_libetc_tick_layout layout = {0x800AC074u};
    psx_libetc_state_tick(c, 0x80080130u, &layout);
}

/* The value adjust at 0x80080D1C works over the parameter block
 * whose first word (the table pointer) sits at 0x800AC118. */
void mksf_libetc_adjust_value(psx_cpu *c) {
    static const psx_libetc_adjust_layout layout = {0x800AC118u};
    psx_libetc_adjust_value(c, 0x80080D1Cu, &layout);
}

void mksf_libetc_busy_delay(psx_cpu *c) { psx_libetc_busy_delay(c, 0x80080EA4u); }

/* The entry at 0x80081F60 passes its arguments straight to the
 * body at 0x8008E338 and answers as it does. */
void mksf_libetc_forward_e338(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008E338u, 0x80081F70u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80081F60u, &layout);
}

/* The entry at 0x8008106C passes (4, its own a0) through the
 * table forwarder at 0x800821FC and answers as it does. */
void mksf_libetc_indexed_call4(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800821FCu, 0x80081080u, 4u, 0, 0};
    psx_libetc_call_shifted(c, 0x8008106Cu, &layout);
}

/* The entry at 0x80081F38 runs the service stub at 0x8008DFBC,
 * then answers the inverted word at 0x80119AE0. */
void mksf_libetc_invert_word(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008DFBCu, 0x80081F48u, 0, 0, 0x80119AE0u};
    psx_libetc_call_invert_word(c, 0x80081F38u, &layout);
}

/* The table forwarders run one entry of the table the word at
 * 0x800AD9F0 names, with the caller's arguments; the entry at
 * 0x8008222C also passes (4, its own a0) to the +20 entry. */
void mksf_libetc_table4(psx_cpu *c) {
    static const psx_libetc_table_call_layout layout = {0x800AD9F0u, 4u, 0x8008221Cu, 0};
    psx_libetc_call_table(c, 0x800821FCu, &layout);
}

void mksf_libetc_table8(psx_cpu *c) {
    static const psx_libetc_table_call_layout layout = {0x800AD9F0u, 8u, 0x800821ECu, 0};
    psx_libetc_call_table(c, 0x800821CCu, &layout);
}

void mksf_libetc_table12(psx_cpu *c) {
    static const psx_libetc_table_call_layout layout = {0x800AD9F0u, 12u, 0x800821BCu, 0};
    psx_libetc_call_table(c, 0x8008219Cu, &layout);
}

void mksf_libetc_table20(psx_cpu *c) {
    static const psx_libetc_table_call_layout layout = {0x800AD9F0u, 20u, 0x80082280u, 0};
    psx_libetc_call_table(c, 0x80082260u, &layout);
}

void mksf_libetc_table20_call4(psx_cpu *c) {
    static const psx_libetc_table_call_layout layout = {0x800AD9F0u, 20u, 0x80082250u, 4u};
    psx_libetc_call_table_shifted(c, 0x8008222Cu, &layout);
}

/* The entry at 0x80087008 passes (3, its own a0) through the
 * table forwarder at 0x800821FC and answers as it does. */
void mksf_libetc_indexed_call3(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800821FCu, 0x8008701Cu, 3u, 0, 0};
    psx_libetc_call_shifted(c, 0x80087008u, &layout);
}

/* The callback store at 0x80086FE0 swaps the word at
 * 0x8011C004 with its argument. */
void mksf_libetc_swap_word(psx_cpu *c) {
    static const psx_libetc_word_layout layout = {0x8011C004u};
    psx_libetc_swap_word(c, 0x80086FE0u, &layout);
}

/* The getter at 0x8008E1D8 answers the word at 0x800B4010. */
void mksf_libetc_get_word(psx_cpu *c) {
    static const psx_libetc_word_layout layout = {0x800B4010u};
    psx_libetc_get_word(c, 0x8008E1D8u, &layout);
}

/* The mask pair at 0x8008E130/0x8008E160 sets and clears bits in
 * the word at block+4 by the table at 0x800B3FF8; the block
 * pointer sits at 0x800B3FF0. */
void mksf_libetc_mask_set(psx_cpu *c) {
    static const psx_libetc_mask_layout layout = {0x800B3FF0u, 0x800B3FF8u};
    psx_libetc_mask_set(c, 0x8008E130u, &layout);
}

void mksf_libetc_mask_clear(psx_cpu *c) {
    static const psx_libetc_mask_layout layout = {0x800B3FF0u, 0x800B3FF8u};
    psx_libetc_mask_clear(c, 0x8008E160u, &layout);
}

/* The entry at 0x8008E61C clears the words at 0x80121DC4 and
 * 0x80121E08, then runs the body at 0x800904EC. */
void mksf_libetc_reset_call(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800904ECu, 0x8008E638u, 0, 0, 0x80121DC4u, 0, 0x80121E08u};
    psx_libetc_call_zero_pair(c, 0x8008E61Cu, &layout);
}

/* Three-call sequences in the 0x8008E3xx range: each runs three
 * small service bodies in order. */
void mksf_libetc_call3_zero(psx_cpu *c) {
    static const psx_libetc_call3_layout layout = {
        0x8008E4DCu, 0x8008E01Cu, 0x8008E50Cu, 0x8008E318u, 0x8008E320u, 0x8008E328u, 0, 0};
    psx_libetc_call3_zero(c, 0x8008E308u, &layout);
}

void mksf_libetc_call3_args(psx_cpu *c) {
    static const psx_libetc_call3_layout layout = {
        0x8008DFFCu, 0x8008E03Cu, 0x8008E00Cu, 0x8008E3F8u, 0x8008E408u, 0x8008E410u, 0x80121D80u, 1u};
    psx_libetc_call3_args(c, 0x8008E3E8u, &layout);
}

void mksf_libetc_call3_clear(psx_cpu *c) {
    static const psx_libetc_call3_layout layout = {
        0x8008E520u, 0x8008E4ECu, 0x8008E3E8u, 0x8008E348u, 0x8008E350u, 0x8008E358u, 0x800B4010u, 0};
    psx_libetc_call3_clear(c, 0x8008E338u, &layout);
}

/* The swap at 0x8008F824 exchanges the word at 0x80121E08 with
 * its argument. */
void mksf_libetc_swap_word_e08(psx_cpu *c) {
    static const psx_libetc_word_layout layout = {0x80121E08u};
    psx_libetc_swap_word(c, 0x8008F824u, &layout);
}

/* The entry at 0x8008E648 passes its arguments straight to the
 * body at 0x800906F8 and answers as it does. */
void mksf_libetc_forward_906f8(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800906F8u, 0x8008E658u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x8008E648u, &layout);
}

/* The ranged adjust at 0x80081DDC: in [0x1010, 0x7FFF8] it runs
 * the value adjust at 0x80080D1C with (-1, a0), keeps the answer
 * in the halfword at 0x800AC130 and shifts it back up by the
 * word at 0x800AC140. */
void mksf_libetc_adjust_range(psx_cpu *c) {
    static const psx_libetc_range_layout layout = {
        0x80080D1Cu, 0x80081E04u, 0x800AC130u, 0x800AC140u, 0x1010u, 0x7EFE8u};
    psx_libetc_adjust_range(c, 0x80081DDCu, &layout);
}

/* The flag test at 0x8008E488 reads its block pointer from the
 * word at 0x800B4018. */
void mksf_libetc_flag_pair(psx_cpu *c) {
    static const psx_libetc_flag_layout layout = {0x800B4018u};
    psx_libetc_flag_pair(c, 0x8008E488u, &layout);
}

/* The entry at 0x8008E6B8 waits for the word at 0x80121DC8 to
 * clear, then runs the +20 table entry with (7, 0) and the
 * body at 0x80090718. */
void mksf_libetc_wait_call2(psx_cpu *c) {
    static const psx_libetc_wait_layout layout = {
        0x80121DC8u, 0x80082260u, 0x8008E6E0u, 0x80090718u, 0x8008E6E8u, 7u};
    psx_libetc_wait_call2(c, 0x8008E6B8u, &layout);
}

/* The flush at 0x8008ED58: a non-negative word at 0x80121DD8
 * goes to the stub at 0x8008FFCC once and becomes -1. */
void mksf_libetc_flush_word(psx_cpu *c) {
    static const psx_libetc_flush_layout layout = {0x80121DD8u, 0x8008FFCCu, 0x8008ED84u};
    psx_libetc_flush_word(c, 0x8008ED58u, &layout);
}

/* The clamped call at 0x80081D7C: a1 clamped at 0x7EFF0 into
 * the body at 0x80080BF0; the word at 0x800AC14C clears when
 * the word at 0x800AC150 reads zero. */
void mksf_libetc_clamp_call(psx_cpu *c) {
    static const psx_libetc_clamp_layout layout = {
        0x80080BF0u, 0x80081DACu, 0x800AC150u, 0x800AC14Cu, 0x7EFF0u};
    psx_libetc_clamp_call(c, 0x80081D7Cu, &layout);
}

/* The delay at 0x8008E420 clears the halfword at block+10 (the
 * block from the word at 0x800B4014) before counting down. */
void mksf_libetc_clear_half_delay(psx_cpu *c) {
    static const psx_libetc_flag_layout layout = {0x800B4014u};
    psx_libetc_clear_half_delay(c, 0x8008E420u, &layout);
}

/* The reset chain at 0x8008E668: two service bodies around a
 * state clear at 0x80121DC8, then the +20 table entry with
 * (7, 0x8008FEAC). */
void mksf_libetc_reset_chain(psx_cpu *c) {
    static const psx_libetc_chain3_layout layout = {
        0x8009033Cu, 0x8008E678u, 0x80121DC8u,
        0x8009051Cu, 0x8008E698u, 0x80082260u, 0x8008E6A8u, 7u, 0x8008FEACu};
    psx_libetc_reset_chain(c, 0x8008E668u, &layout);
}

/* The formatter at 0x8008FF30 copies the six template bytes at
 * 0x80013F88 to a1 and writes a0's nibbles into it. */
void mksf_libetc_format_code(psx_cpu *c) {
    static const psx_libetc_format_layout layout = {0x80013F88u};
    psx_libetc_format_code(c, 0x8008FF30u, &layout);
}

void mksf_libetc_map_code(psx_cpu *c) { psx_libetc_map_code(c, 0x8008FE58u); }

/* The triple call at 0x80080C74 runs the body at 0x80080970 on
 * (2, s), (0, s) and (3, a0, a1), s the halfword at 0x800AC130
 * shifted by the word at 0x800AC140. */
void mksf_libetc_triple_call(psx_cpu *c) {
    static const psx_libetc_triple_layout layout = {
        0x80080970u, 0x80080CA8u, 0x80080CB0u, 0x80080CC0u, 0x800AC130u, 0x800AC140u};
    psx_libetc_triple_call(c, 0x80080C74u, &layout);
}

/* The claim twins at 0x8008E6F8 (mark 1) and 0x8008E934
 * (mark 2) work the state block at 0x80121DC8; a busy block
 * runs the stub at 0x8008D5CC on the text at 0x80013E18. */
void mksf_libetc_claim1(psx_cpu *c) {
    static const psx_libetc_claim_layout layout = {
        0x80121DC8u, 0x8008D5CCu, 0x80013E18u, 0x8008E74Cu,
        0x8009034Cu, 0x8008E760u, 0x8008E738u, 1u};
    psx_libetc_claim_state(c, 0x8008E6F8u, &layout);
}

void mksf_libetc_claim2(psx_cpu *c) {
    static const psx_libetc_claim_layout layout = {
        0x80121DC8u, 0x8008D5CCu, 0x80013E18u, 0x8008E988u,
        0x8009034Cu, 0x8008E99Cu, 0x8008E974u, 2u};
    psx_libetc_claim_state(c, 0x8008E934u, &layout);
}

/* The field copy at 0x80081B5C works off the table pointer at
 * 0x800AC118 into the cells at 0x800AC1A0. */
void mksf_libetc_copy_fields(psx_cpu *c) {
    static const psx_libetc_fields_layout layout = {0x800AC118u, 0x800AC1A0u};
    psx_libetc_copy_fields(c, 0x80081B5Cu, &layout);
}

void mksf_libetc_move_bytes(psx_cpu *c) { psx_libetc_move_bytes(c, 0x8008DE7Cu); }

/* The guarded block at 0x800AC968 and its three entries; the
 * register-address words sit at 0x800AD9F4/F8/FC beside the
 * dispatch table word at 0x800AD9F0. */
void mksf_libetc_block_init(psx_cpu *c) {
    static const psx_libetc_blockinit_layout layout = {
        0x800AC968u, 0x800AD9F4u, 0x800AD9F8u, 0x800AD9FCu,
        0x80082838u, 0x41Au, 0x80082390u, 0x8008D4FCu, 0x80082398u, 0x80082398u};
    psx_libetc_block_init(c, 0x80082330u, &layout);
}

void mksf_libetc_block_open(psx_cpu *c) {
    static const psx_libetc_blockopen_layout layout = {
        0x800AC968u, 0x8008DFECu, 0x800827ECu, 0x800AD9F8u, 0x800AD9FCu,
        0x8008E00Cu, 0x8008281Cu};
    psx_libetc_block_open(c, 0x800827C0u, &layout);
}

/* The one-shot init at 0x80080FF4 behind the guard word at
 * 0x800AC1E8; the open stub's answer is kept at 0x800AC180. */
void mksf_libetc_once_init(psx_cpu *c) {
    static const psx_libetc_once_layout layout = {
        0x800AC1E8u, 0x8008DFFCu, 0x80081018u,
        0x8008106Cu, 0x8008080Cu, 0x80081024u,
        0x8008DF5Cu, 0xF0000009u, 0x20u, 0x2000u, 0x8008103Cu,
        0x800AC180u, 0x8008DF9Cu, 0x8008104Cu, 0x8008E00Cu, 0x80081054u};
    psx_libetc_once_init(c, 0x80080FF4u, &layout);
}

/* The set-up at 0x8008E370 plants the delay and flag bodies
 * in the block at 0x80121D80 and registers it twice. */
/* The mode-selected call at 0x80080BF0: at mode word
 * 0x800AC134 zero, the triple through 0x80080970 with (1, s)
 * in the middle; otherwise the alternate at 0x8008064C. */
void mksf_libetc_mode_call(psx_cpu *c) {
    static const psx_libetc_mode_layout layout = {
        0x800AC134u, 0x80080970u, 0x80080C30u, 0x80080C38u, 0x80080C48u,
        0x8008064Cu, 0x80080C5Cu, 0x800AC130u, 0x800AC140u};
    psx_libetc_mode_call(c, 0x80080BF0u, &layout);
}

/* The polling dispatch at 0x8008FEAC over the state block at
 * 0x80121DC8, moving its pair to 0x80121E10. */
void mksf_libetc_poll_state(psx_cpu *c) {
    static const psx_libetc_poll_layout layout = {
        0x80090434u, 0x8008FEBCu, 0x800903C8u, 0x8008FECCu, 0x8008FED4u,
        0x80121DC8u, 0x80121E10u, 0x8008FF20u};
    psx_libetc_poll_state(c, 0x8008FEACu, &layout);
}

void mksf_libetc_block_setup(psx_cpu *c) {
    static const psx_libetc_bsetup_layout layout = {
        0x80121D80u, 0x8008DFFCu, 0x8008E380u, 0x8008E420u, 0x8008E488u,
        0x8008E03Cu, 0x8008E3C0u, 0x8008E02Cu, 0x8008E3CCu, 0x8008E00Cu, 0x8008E3D4u};
    psx_libetc_block_setup(c, 0x8008E370u, &layout);
}

void mksf_libetc_block_start(psx_cpu *c) {
    static const psx_libetc_blockstart_layout layout = {
        0x800AC9A4u, 0x80082408u, 0x800823A8u, 0x8008DFECu, 0x800823C0u,
        0x8008285Cu, 0x800823CCu, 0x800AD9F0u, 0x8008297Cu, 0x800823DCu,
        0x8008DF24u, 0x800823ECu, 0x8008E00Cu, 0x800823F4u};
    psx_libetc_block_start(c, 0x80082398u, &layout);
}

/* The range search at 0x8008111C: the list word at
 * 0x800AC200, the shift word at 0x800AC140. */
void mksf_libetc_range_search(psx_cpu *c) {
    static const psx_libetc_ranges_layout layout = {0x800AC200u, 0x800AC140u};
    psx_libetc_range_search(c, 0x8008111Cu, &layout);
}

/* The guarded close at 0x80082720: with the guard halfword at
 * the block 0x800AC968 set, it runs the stub at 0x8008DFFC,
 * saves through the pointer words at 0x800AD9F4..FC and closes
 * through the stub at 0x8008DFDC, then clears the guard. */
void mksf_libetc_block_close(psx_cpu *c) {
    static const psx_libetc_blockclose_layout layout = {
        0x800AC968u, 0x800AD9F4u, 0x800AD9F8u, 0x800AD9FCu,
        0x8008DFFCu, 0x8008274Cu, 0x8008DFDCu, 0x800827A8u};
    psx_libetc_block_close(c, 0x80082720u, &layout);
}

/* The verify-and-patch at 0x8008945C: the return address is
 * kept at scratchpad 0x8011C010 across the stub at 0x8008DFFC
 * and the B0 call number 0x56; the check set is the six words
 * at 0x80089508, the patch set the six at 0x80089520. */
void mksf_libetc_check_patch(psx_cpu *c) {
    static const psx_libetc_patchcheck_layout layout = {
        0x8011C010u, 0x8008DFFCu, 0x8008946Cu, 0xB0u, 0x56u, 0x8008947Cu,
        0x80089508u, 0x80089520u, 0x8008DEFCu, 0x800894ECu, 0x8008E00Cu, 0x800894F4u};
    psx_libetc_check_patch(c, 0x8008945Cu, &layout);
}

/* The state confirm at 0x80081E3C over the words at
 * 0x800AC188, 0x800AC14C and 0x800AC180, through 0x8008DF8C. */
void mksf_libetc_state_confirm(psx_cpu *c) {
    static const psx_libetc_confirm_layout layout = {
        0x800AC188u, 0x800AC14Cu, 0x800AC180u, 0x8008DF8Cu, 0x80081E8Cu, 0x80081EACu};
    psx_libetc_state_confirm(c, 0x80081E3Cu, &layout);
}

/* The drain-and-finish at 0x8008080C: the busy delay at
 * 0x80080EA4 behind the gate word 0x800AC168, the status
 * halfword through the base at 0x800AC118, the callback word
 * at 0x800AC150 or the fallback stub at 0x8008DF4C. */
void mksf_libetc_drain_finish(psx_cpu *c) {
    static const psx_libetc_drain_layout layout = {
        0x800AC168u, 0x80080EA4u, 0x80080828u, 0x800AC118u,
        0x800AC150u, 0x800808A4u, 0x8008DF4Cu, 0x800808B8u};
    psx_libetc_drain_finish(c, 0x8008080Cu, &layout);
}

/* The plant-and-clear at 0x8008E534: the return address at
 * scratchpad 0x80121D90, the pointers planted at 0x80121D98
 * and 0x80121D9C across the stub at 0x8008DFFC and the B0
 * call number 0x57, closing through 0x8008DEFC. */
void mksf_libetc_plant_and_clear(psx_cpu *c) {
    static const psx_libetc_plantclear_layout layout = {
        0x80121D90u, 0x8008DFFCu, 0x8008E544u, 0xB0u, 0x57u, 0x8008E554u,
        0x80121D98u, 0x80121D9Cu, 0x8008DEFCu, 0x8008E590u};
    psx_libetc_plant_and_clear(c, 0x8008E534u, &layout);
}

/* The table clear at 0x8008E5AC: the return address at
 * scratchpad 0x80121DA0, closing through 0x8008DEFC and
 * 0x8008E00C. */
void mksf_libetc_table_clear(psx_cpu *c) {
    static const psx_libetc_tableclear_layout layout = {
        0x80121DA0u, 0x8008DFFCu, 0x8008E5BCu, 0xB0u, 0x57u, 0x8008E5CCu,
        0x8008DEFCu, 0x8008E5F8u, 0x8008E00Cu, 0x8008E600u};
    psx_libetc_table_clear(c, 0x8008E5ACu, &layout);
}

/* The init sequences at 0x8008E1E8 and 0x8008E278: the table
 * clear, the stub at 0x8008DFFC, the plant-and-clear, the
 * stubs at 0x8008E00C and 0x8008E01C (on 0), the block set-up
 * at 0x8008E370, then 0x8008E4FC or 0x8008E4CC on the kept
 * arguments, marking 0x800B4010. */
void mksf_libetc_init_sequence_a(psx_cpu *c) {
    static const psx_libetc_initseq_layout layout = {
        0x8008E5ACu, 0x8008E214u, 0x8008DFFCu, 0x8008E21Cu, 0x8008E534u, 0x8008E224u,
        0x8008E00Cu, 0x8008E22Cu, 0x8008E01Cu, 0x8008E234u, 0x8008E370u, 0x8008E23Cu,
        0x8008E4FCu, 0x8008E250u, 0x800B4010u};
    psx_libetc_init_sequence(c, 0x8008E1E8u, &layout);
}

void mksf_libetc_init_sequence_b(psx_cpu *c) {
    static const psx_libetc_initseq_layout layout = {
        0x8008E5ACu, 0x8008E2A4u, 0x8008DFFCu, 0x8008E2ACu, 0x8008E534u, 0x8008E2B4u,
        0x8008E00Cu, 0x8008E2BCu, 0x8008E01Cu, 0x8008E2C4u, 0x8008E370u, 0x8008E2CCu,
        0x8008E4CCu, 0x8008E2E0u, 0x800B4010u};
    psx_libetc_init_sequence(c, 0x8008E278u, &layout);
}

/* The entry mode builder at 0x8008E05C over the table word
 * at 0x800B3FF4. */
void mksf_libetc_entry_mode(psx_cpu *c) {
    static const psx_libetc_entrymode_layout layout = {0x800B3FF4u};
    psx_libetc_entry_mode(c, 0x8008E05Cu, &layout);
}

/* The code claim at 0x8008FD18 over the state at 0x80121DC8
 * and its mask at 0x80121DC4: the formatter at 0x8008FF30,
 * the chain through 0x800907CC, 0x8008FFDC and 0x800909AC,
 * the mapper at 0x8008FE58, and the busy report through
 * 0x8008D5CC on the text at 0x80013F68. */
void mksf_libetc_code_claim(psx_cpu *c) {
    static const psx_libetc_codeclaim_layout layout = {
        0x80121DC8u, 0x80121DC4u, 0x8008FF30u, 0x8008FD5Cu, 0x800907CCu, 0x8008FD64u,
        0x8008FFDCu, 0x8008FD6Cu, 0x800909ACu, 0x8008FD74u, 0x8008FE58u, 0x8008FD7Cu,
        0x8008D5CCu, 0x80013F68u, 0x8008FD90u};
    psx_libetc_code_claim(c, 0x8008FD18u, &layout);
}

/* The marked claims at 0x8008ED9C (mark 5, its name at
 * 0x8008EE54) and 0x8008EF90 (mark 6, name at 0x8008F048)
 * over the state at 0x80121DC8, claiming through 0x8009034C
 * and refusing through 0x8008D5CC. */
void mksf_libetc_marked_claim_a(psx_cpu *c) {
    static const psx_libetc_markclaim_layout layout = {
        0x80121DC8u, 5u, 0x8008EE54u, 0x8009034Cu, 0x8008EE28u, 0x8008D5CCu, 0x8008EE40u,
        0x80013EE8u, 0x80013E18u, 0x80013F0Cu, 0x80013F38u};
    psx_libetc_marked_claim(c, 0x8008ED9Cu, &layout);
}

void mksf_libetc_marked_claim_b(psx_cpu *c) {
    static const psx_libetc_markclaim_layout layout = {
        0x80121DC8u, 6u, 0x8008F048u, 0x8009034Cu, 0x8008F01Cu, 0x8008D5CCu, 0x8008F034u,
        0x80013EE8u, 0x80013E18u, 0x80013F0Cu, 0x80013F38u};
    psx_libetc_marked_claim(c, 0x8008EF90u, &layout);
}

/* The mode bit at 0x800802FC: the base through 0x800AC118,
 * the mode word at 0x800AC18C, the flag and value words at
 * 0x800AC190 and 0x800AC194, checked through the range
 * search at 0x8008111C. */
void mksf_libetc_mode_bit(psx_cpu *c) {
    static const psx_libetc_modebit_layout layout = {
        0x800AC118u, 0x800AC18Cu, 0x800AC190u, 0x800AC194u, 0x8008111Cu, 0x80080368u};
    psx_libetc_mode_bit(c, 0x800802FCu, &layout);
}

/* The buffer retry at 0x8008FDA4 over the state at
 * 0x80121DC8, its attempts through 0x800907CC, 0x800902EC,
 * 0x800902DC and 0x800909AC. */
void mksf_libetc_buffer_retry(psx_cpu *c) {
    static const psx_libetc_retry_layout layout = {
        0x80121DC8u, 0x8008D5CCu, 0x80013F68u, 0x8008FDD8u, 0x800907CCu, 0x8008FE10u,
        0x800902ECu, 0x8008FE18u, 0x800902DCu, 0x8008FE28u, 0x800909ACu, 0x8008FE30u};
    psx_libetc_buffer_retry(c, 0x8008FDA4u, &layout);
}

/* The state reset at 0x80080F0C over the base at 0x800AC100,
 * through 0x8008219C, 0x800803CC, the one-shot at 0x80080FF4
 * and 0x80080CD8, keeping the word at 0x800AC608. */
void mksf_libetc_state_reset(psx_cpu *c) {
    static const psx_libetc_reset_layout layout = {
        0x8008219Cu, 0x80080F20u, 0x800803CCu, 0x80080F28u, 0x80080FF4u, 0x80080F54u,
        0x800AC100u, 0x800AC608u, 0x80080CD8u, 0x80080F9Cu};
    psx_libetc_state_reset(c, 0x80080F0Cu, &layout);
}

/* The slot state machines at 0x8008F29C and 0x8008F4BC over
 * the state at 0x80121DCC and its slot at 0x80121DD8,
 * claiming through 0x8009034C, opening through 0x8008FF8C
 * and closing through 0x8008FFCC; the first clears
 * 0x800B4030 under the open name at 0x8008EE54, the second
 * 0x800B4034 under 0x8008F048. */
void mksf_libetc_slot_state_a(psx_cpu *c) {
    static const psx_libetc_slotstate_layout layout = {
        0x80121DCCu, 0x80121DD8u, 0x800B4030u, 0x8008E760u, 0x8008EE54u,
        0x8009034Cu, 0x8008F304u, 0x8008F360u, 0x8008FF8Cu, 0x8008F330u,
        0x8008FFCCu, 0x8008F37Cu};
    psx_libetc_slot_state(c, 0x8008F29Cu, &layout);
}

void mksf_libetc_slot_state_b(psx_cpu *c) {
    static const psx_libetc_slotstate_layout layout = {
        0x80121DCCu, 0x80121DD8u, 0x800B4034u, 0x8008E760u, 0x8008F048u,
        0x8009034Cu, 0x8008F524u, 0x8008F580u, 0x8008FF8Cu, 0x8008F550u,
        0x8008FFCCu, 0x8008F59Cu};
    psx_libetc_slot_state(c, 0x8008F4BCu, &layout);
}

/* The argument claims at 0x8008F184 (mark 3, its name at
 * 0x8008F29C) and 0x8008F3A4 (mark 4, name at 0x8008F4BC)
 * over the state at 0x80121DCC, formatting through
 * 0x8008FF30, copying through 0x8008D50C and claiming
 * through 0x8009034C. */
void mksf_libetc_args_claim_a(psx_cpu *c) {
    static const psx_libetc_argsclaim_layout layout = {
        0x80121DCCu, 3u, 0x8008F29Cu, 0x8009034Cu, 0x8008F258u, 0x8008FF30u, 0x8008F220u,
        0x8008D50Cu, 0x8008F22Cu, 0x8008D5CCu, 0x8008F270u,
        0x80013F68u, 0x80013EC0u, 0x80013F0Cu, 0x80013F38u};
    psx_libetc_args_claim(c, 0x8008F184u, &layout);
}

void mksf_libetc_args_claim_b(psx_cpu *c) {
    static const psx_libetc_argsclaim_layout layout = {
        0x80121DCCu, 4u, 0x8008F4BCu, 0x8009034Cu, 0x8008F478u, 0x8008FF30u, 0x8008F440u,
        0x8008D50Cu, 0x8008F44Cu, 0x8008D5CCu, 0x8008F490u,
        0x80013F68u, 0x80013EC0u, 0x80013F0Cu, 0x80013F38u};
    psx_libetc_args_claim(c, 0x8008F3A4u, &layout);
}

/* The state-block sync at 0x8008F838 over the block at
 * 0x80121DC8: a pending pair at +0/+4, the done word at
 * +8 and the result pair at +0x48/+0x4c. */
void mksf_libetc_state_sync(psx_cpu *c) {
    static const psx_libetc_statesync_layout layout = {0x80121DC8u};
    psx_libetc_state_sync(c, 0x8008F838u, &layout);
}

/* The twin code-word drivers at 0x8008EE54 (counter at
 * 0x800B4028, chains from code 0, wait callee 0x8008FFAC)
 * and 0x8008F048 (counter at 0x800B402C, no chain, wait
 * callee 0x8008FFBC), over the slot at 0x80121DD8 with
 * the finish answer landing at 0x80121DCC. */
void mksf_libetc_code_state_a(psx_cpu *c) {
    static const psx_libetc_codestate_layout layout = {
        0x80121DD8u, 0x80121DCCu, 0x800B4028u,
        0x8008FF9Cu, 0x8008EEC4u, 0x800907CCu, 0x8008EEDCu,
        0x8008FFACu, 0x8008EEF8u, 0x80090A84u, 0x8008EF10u,
        0x800908D4u, 0x8008EF20u, 0x8008FE58u, 0x8008EF64u, 1u};
    psx_libetc_code_state(c, 0x8008EE54u, &layout);
}

void mksf_libetc_code_state_b(psx_cpu *c) {
    static const psx_libetc_codestate_layout layout = {
        0x80121DD8u, 0x80121DCCu, 0x800B402Cu,
        0x8008FF9Cu, 0x8008F12Cu, 0x800907CCu, 0x8008F144u,
        0x8008FFBCu, 0x8008F160u, 0x80090A84u, 0x8008F0ACu,
        0x800908D4u, 0x8008F0BCu, 0x8008FE58u, 0x8008F100u, 0u};
    psx_libetc_code_state(c, 0x8008F048u, &layout);
}

/* The guarded indexed toggle at 0x800825D8 over the
 * block at 0x800AC968, with the mask pointer word at
 * 0x800AD9F8 and the service stubs at 0x8008E01C and
 * 0x8008E04C. */
void mksf_libetc_index_toggle(psx_cpu *c) {
    static const psx_libetc_idxtoggle_layout layout = {
        0x800AC968u, 0x800AD9F8u,
        0x8008E01Cu, 0x8008269Cu, 0x8008E04Cu,
        0x800826A8u, 0x800826C0u, 0x800826D8u, 0x800826ECu};
    psx_libetc_index_toggle(c, 0x800825D8u, &layout);
}

/* The pending-bit dispatcher at 0x800829C8: control
 * pointer word at 0x800ADA40, handler table at
 * 0x800ADA44, report list pointer word at 0x800ADA64,
 * reporting through 0x8008D5CC with the texts at
 * 0x80013548 and 0x80013564. */
void mksf_libetc_pending_dispatch(psx_cpu *c) {
    static const psx_libetc_dispatch_layout layout = {
        0x800ADA40u, 0x800ADA44u, 0x800ADA64u, 0x80082A70u,
        0x8008D5CCu, 0x80082AF0u, 0x80082B18u,
        0x80013548u, 0x80013564u};
    psx_libetc_pending_dispatch(c, 0x800829C8u, &layout);
}

/* The DMA channel start at 0x80086E24: pointer words at
 * 0x800ADF1C (flags byte at +2), 0x800ADF18 (enable
 * word) and 0x800ADF00 (status byte), reporting a busy
 * timeout through 0x8008D5CC with the text at
 * 0x80013A58. */
void mksf_libetc_dma_start(psx_cpu *c) {
    static const psx_libetc_dmastart_layout layout = {
        0x800ADF1Cu, 0x800ADF18u, 0x800ADF00u,
        0x8008D5CCu, 0x80086EDCu, 0x80013A58u};
    psx_libetc_dma_start(c, 0x80086E24u, &layout);
}

/* The slot claim driver at 0x8008EBD0 over the slot at
 * 0x80121DD8, claiming under the handler address
 * 0x8008E99C and syncing through 0x8008F838. */
void mksf_libetc_slot_claim(psx_cpu *c) {
    static const psx_libetc_slotclaim_layout layout = {
        0x80121DD8u, 0x8008E99Cu,
        0x8008D5CCu, 0x8008EC28u, 0x8008ECA0u,
        0x8008FF30u, 0x8008EC40u, 0x8008D50Cu, 0x8008EC4Cu,
        0x800907CCu, 0x8008EC68u, 0x8008FF8Cu, 0x8008EC74u,
        0x8008F824u, 0x8008EC84u, 0x8008ECE8u,
        0x8009034Cu, 0x8008ECC8u, 0x8008F838u, 0x8008ECD8u,
        0x80013EC0u, 0x80013E18u};
    psx_libetc_slot_claim(c, 0x8008EBD0u, &layout);
}

/* The chunked range walk at 0x80081BDC over the table at
 * 0x800AC608 with the shift word at 0x800AC140, checking
 * entries through 0x8008111C and walking through
 * 0x80080970 and 0x8008DF7C. */
void mksf_libetc_range_walk(psx_cpu *c) {
    static const psx_libetc_rangewalk_layout layout = {
        0x800AC608u, 0x800AC140u, 0x800AC134u, 0x800AC150u, 0x800AC208u, 0x800AC180u,
        0x8008111Cu, 0x80081C2Cu, 0x80080970u, 0x80081CE4u, 0x80081CECu, 0x80081D00u,
        0x8008DF7Cu, 0x80081D14u};
    psx_libetc_range_walk(c, 0x80081BDCu, &layout);
}

/* The halfword data write at 0x8008064C over the register
 * block behind the pointer word at 0x800AC118, waiting
 * through 0x80080EA4 and reporting timeouts through
 * 0x8008D5CC. */
void mksf_libetc_data_write(psx_cpu *c) {
    static const psx_libetc_datawrite_layout layout = {
        0x800AC118u, 0x800AC130u,
        0x80080EA4u, 0x8008068Cu, 0x800806F0u, 0x80080764u, 0x8008076Cu,
        0x8008D5CCu, 0x80080734u, 0x800807C8u,
        0x80013478u, 0x80013498u, 0x800134ACu};
    psx_libetc_data_write(c, 0x8008064Cu, &layout);
}

/* The halfword pending dispatcher at 0x80082408 over the
 * handler block at 0x800AC968, with the halfword pointer
 * words at 0x800AD9F4 and 0x800AD9F8 and the stuck
 * counter at 0x800ADA00. */
void mksf_libetc_half_dispatch(psx_cpu *c) {
    static const psx_libetc_halfdispatch_layout layout = {
        0x800AC968u, 0x800AD9F4u, 0x800AD9F8u, 0x800ADA00u, 0x800824E4u,
        0x8008DFCCu, 0x80082460u, 0x800825B8u,
        0x8008D5CCu, 0x80082458u, 0x8008258Cu,
        0x8001350Cu, 0x80013528u};
    psx_libetc_half_dispatch(c, 0x80082408u, &layout);
}

/* The state claim driver at 0x8008FB5C over the block at
 * 0x80121DC8, claiming under the handler address
 * 0x8008E99C with an open-coded sync on the done word. */
void mksf_libetc_state_claim(psx_cpu *c) {
    static const psx_libetc_stateclaim_layout layout = {
        0x80121DC8u, 0x8008E99Cu,
        0x8008D5CCu, 0x8008FBA0u, 0x8008FC1Cu,
        0x8008FF30u, 0x8008FBB4u, 0x8008D50Cu, 0x8008FBC0u,
        0x8008FFFCu, 0x8008FBF0u,
        0x8008F824u, 0x8008FC00u, 0x8008FCB8u,
        0x8009034Cu, 0x8008FC44u,
        0x80013F68u, 0x80013E18u};
    psx_libetc_state_claim(c, 0x8008FB5Cu, &layout);
}

/* The code-word stepper at 0x8008E760 over the kept word
 * at 0x80121DB4, the counter at 0x80121DB0, the field at
 * 0x80121DD4, the mask at 0x80121DC4 and the result at
 * 0x80121DCC. */
void mksf_libetc_code_step(psx_cpu *c) {
    static const psx_libetc_codestep_layout layout = {
        0x80121DB4u, 0x80121DB0u, 0x80121DD4u, 0x80121DC4u, 0x80121DCCu,
        0x800907CCu, 0x8008E7C0u, 0x800902BCu, 0x8008E7D0u,
        0x80090A84u, 0x8008E7ECu, 0x800908D4u, 0x8008E7FCu,
        0x8008FE58u, 0x8008E840u, 0x8008E890u, 0x8008E90Cu};
    psx_libetc_code_step(c, 0x8008E760u, &layout);
}

/* The state drive driver at 0x8008F954 over the block at
 * 0x80121DC8, claiming under the handler address
 * 0x8008E99C with leading and loop opens through
 * 0x8008FF8C. */
void mksf_libetc_state_drive(psx_cpu *c) {
    static const psx_libetc_statedrive_layout layout = {
        0x80121DC8u, 0x8008E99Cu,
        0x8008D5CCu, 0x8008F9A0u, 0x8008FA4Cu,
        0x8008FF30u, 0x8008F9B4u, 0x8008D50Cu, 0x8008F9C0u,
        0x8008FF8Cu, 0x8008F9ECu, 0x8008FA20u,
        0x8008FFCCu, 0x8008F9FCu, 0x8008FB38u,
        0x8008F824u, 0x8008FA30u, 0x8008FAE8u,
        0x8009034Cu, 0x8008FA74u,
        0x80013F68u, 0x80013E18u};
    psx_libetc_state_drive(c, 0x8008F954u, &layout);
}

/* The May 1999 build's VSync at 0x80063DEC, matched by its shape and by the
 * "VSync: timeout" its wait helper at 0x80063F64 prints: the counter lives at
 * 0x8008F07C; the last counter and last timer at 0x8008DF50 and 0x8008DF4C;
 * and the words at 0x8008DF44 and 0x8008DF48 hold the GPUSTAT and timer 1
 * addresses. Its handler stays guest code, as retail's does. */
void mksf_p1999_libetc_vsync(psx_cpu *c) {
    static const psx_libetc_vsync_layout layout = {
        0x8008F07Cu,    /* counter */
        0x8008DF50u,    /* last_counter */
        0x8008DF4Cu,    /* last_timer */
        0x8008DF44u,    /* gpustat_ptr */
        0x8008DF48u,    /* timer_ptr */
    };
    psx_libetc_vsync(c, 0x80063DECu, &layout);
}

/* The May 1999 build's callback block init/close/open (ResetCallback, StopCallback,
 * RestartCallback) over the block at 0x8008DFB4 and register pointer words at
 * 0x8008F040/44/48 (I_STAT, I_MASK, DPCR). Overriding them lets psyq-recomp skip
 * the one-time DPCR write when the DMA hardware model is switched off. */
void mksf_p1999_libetc_block_init(psx_cpu *c) {
    static const psx_libetc_blockinit_layout layout = {
        0x8008DFB4u, 0x8008F040u, 0x8008F044u, 0x8008F048u,
        0x80064698u, 0x41Au, 0x800641F0u, 0x8006F8CCu, 0x800641F8u, 0x800641F8u};
    psx_libetc_block_init(c, 0x80064190u, &layout);
}

void mksf_p1999_libetc_block_close(psx_cpu *c) {
    static const psx_libetc_blockclose_layout layout = {
        0x8008DFB4u, 0x8008F040u, 0x8008F044u, 0x8008F048u,
        0x800703DCu, 0x800645ACu, 0x800703BCu, 0x80064608u};
    psx_libetc_block_close(c, 0x80064580u, &layout);
}

void mksf_p1999_libetc_block_open(psx_cpu *c) {
    static const psx_libetc_blockopen_layout layout = {
        0x8008DFB4u, 0x800703CCu, 0x8006464Cu, 0x8008F044u, 0x8008F048u,
        0x800703ECu, 0x8006467Cu};
    psx_libetc_block_open(c, 0x80064620u, &layout);
}
