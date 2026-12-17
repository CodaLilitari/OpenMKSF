/* OpenMKSF: this game's data for psyq-recomp's native libgpu entries (Phase 4).
 *
 * The attribute assemblers need no game data: the texture-page entry at 0x8008D29C
 * packs its four arguments into the texture-page bit layout, and the CLUT entry at
 * 0x8008D2DC packs a position into a CLUT identifier halfword.
 */
#include "runtime.h"

void mksf_libgpu_texture_page(psx_cpu *c) { psx_libgpu_texture_page(c, 0x8008D29Cu); }
void mksf_libgpu_clut_id(psx_cpu *c) { psx_libgpu_clut_id(c, 0x8008D2DCu); }

/* The image load at 0x8008A8B4 guards under the name at 0x80013C44 through the
 * guard at 0x8008A670, then dispatches through the queue table whose pointer
 * the word at 0x800B3E88 holds. */
static const psx_libgpu_queue_layout queue_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C44u,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_load_image(psx_cpu *c) { psx_libgpu_load_image(c, 0x8008A8B4u, &queue_layout); }

/* The guard at 0x8008A670 reads its debug level byte at 0x800B3E92 (limits at
 * +2/+4), prints through the pointer at 0x800B3E8C, and formats with the
 * strings at 0x80013C00 (warning), 0x80013C28 (info) and 0x80013C14 (rect). */
static const psx_libgpu_guard_layout guard_layout = {
    0x800B3E92u,    /* debug level byte, then the x/y limit halfwords */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013C00u,    /* warning format */
    0x80013C28u,    /* info format */
    0x80013C14u,    /* rect format */
};

void mksf_libgpu_rect_guard(psx_cpu *c) { psx_libgpu_rect_guard(c, 0x8008A670u, &guard_layout); }

/* The load wrappers run the image load at 0x8008A8B4 and then an attribute
 * assembler: the CLUT loads at 0x80089624 (256 wide) and 0x80089688 (16 wide)
 * answer through 0x8008D2DC, the texture load at 0x8008953C through 0x8008D29C. */
static const psx_libgpu_load_layout clut_load_layout = {
    0x8008A8B4u,    /* image load */
    0x8008D2DCu,    /* CLUT identifier */
};
static const psx_libgpu_load_layout texture_load_layout = {
    0x8008A8B4u,    /* image load */
    0x8008D29Cu,    /* texture-page identifier */
};

void mksf_libgpu_load_clut_256(psx_cpu *c) { psx_libgpu_load_clut_256(c, 0x80089624u, &clut_load_layout); }
void mksf_libgpu_load_clut_16(psx_cpu *c) { psx_libgpu_load_clut_16(c, 0x80089688u, &clut_load_layout); }
void mksf_libgpu_load_texture(psx_cpu *c) { psx_libgpu_load_texture(c, 0x8008953Cu, &texture_load_layout); }

void mksf_libgpu_set_prim20(psx_cpu *c) { psx_libgpu_set_prim20(c, 0x800897A0u); }

/* The getter at 0x800897F0 answers the word at 0x800B32A0. */
static const psx_libgpu_flag_layout flag_layout = {
    0x800B32A0u,    /* the flag word */
};

void mksf_libgpu_get_flag_word(psx_cpu *c) { psx_libgpu_get_flag_word(c, 0x800897F0u, &flag_layout); }

/* The setter at 0x800896EC runs the flag-word getter at 0x800897F0. */
static const psx_libgpu_prim28_layout prim28_layout = {
    0x800897F0u,    /* flag-word getter */
};

void mksf_libgpu_set_prim28(psx_cpu *c) { psx_libgpu_set_prim28(c, 0x800896ECu, &prim28_layout); }

/* The dispatch at 0x8008A608 prints (at debug level 2 and up, the byte at
 * 0x800B3E92 through the pointer at 0x800B3E8C, under the name at 0x80013BF4)
 * and calls the +60 worker of the queue table at 0x800B3E88. */
static const psx_libgpu_dispatch_layout dispatch_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013BF4u,    /* the dispatch's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

/* The fill at 0x8008A78C guards under the name at 0x80013C3C; its queue
 * layout carries that name in the load_name field. */
static const psx_libgpu_queue_layout fill_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C3Cu,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_dispatch60(psx_cpu *c) { psx_libgpu_dispatch60(c, 0x8008A608u, &dispatch_layout); }
void mksf_libgpu_fill_rect(psx_cpu *c) { psx_libgpu_fill_rect(c, 0x8008A78Cu, &fill_layout); }

/* The setters at 0x8008A400 and 0x8008A510 work on the debug byte at
 * 0x800B3E92 (the state word is at 0x800B3E9C) and report through the print
 * pointer at 0x800B3E8C under the strings at 0x80013B84 and 0x80013BC4. */
static const psx_libgpu_debug_layout level_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013B84u,    /* the state report format */
};
static const psx_libgpu_debug_layout state_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013BC4u,    /* the setter's name string */
};

void mksf_libgpu_set_debug_level(psx_cpu *c) { psx_libgpu_set_debug_level(c, 0x8008A400u, &level_layout); }
void mksf_libgpu_set_state_word(psx_cpu *c) { psx_libgpu_set_state_word(c, 0x8008A510u, &state_layout); }

void mksf_libgpu_fill_bytes(psx_cpu *c) { psx_libgpu_fill_bytes(c, 0x8008D270u); }

/* The display setter at 0x8008A570 prints at debug level 2 and up (byte at
 * 0x800B3E92, pointer at 0x800B3E8C) under the name at 0x80013BE0, fills
 * twenty bytes at 0x800B3E92+106 with 0xFF through 0x8008D270 when switching
 * off, and calls the +16 worker of the queue table at 0x800B3E88 with the
 * display command word (0x03000000, plus 1 when switching off). */
static const psx_libgpu_display_layout display_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013BE0u,    /* the setter's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x8008D270u,    /* the byte fill */
};

void mksf_libgpu_set_display(psx_cpu *c) { psx_libgpu_set_display(c, 0x8008A570u, &display_layout); }

/* The dispatch at 0x8008A914 guards under the name at 0x80013C50; like the
 * fill it uses a queue layout carrying that name. */
static const psx_libgpu_queue_layout dispatch8_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C50u,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_dispatch8(psx_cpu *c) { psx_libgpu_dispatch8(c, 0x8008A914u, &dispatch8_layout); }

/* The mode-byte setter at 0x8008A45C works on the byte at 0x800B3E91 (the
 * debug level is the byte after it), prints at level 2 and up through the
 * pointer at 0x800B3E8C under the name at 0x80013BB0, and on a change runs
 * the sync entry at 0x800821FC with (2, 0) after storing. */
static const psx_libgpu_mode_layout mode_layout = {
    0x800B3E91u,    /* the mode byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013BB0u,    /* the setter's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x800821FCu,    /* the sync entry */
};

void mksf_libgpu_set_mode_byte(psx_cpu *c) { psx_libgpu_set_mode_byte(c, 0x8008A45Cu, &mode_layout); }

/* The flagged fill at 0x8008A81C guards under the name at 0x80013C38. */
static const psx_libgpu_queue_layout fill_flagged_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C38u,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_fill_rect_flagged(psx_cpu *c) { psx_libgpu_fill_rect_flagged(c, 0x8008A81Cu, &fill_flagged_layout); }

/* The pair dispatch at 0x8008ABA0 needs only the queue-table word. */
static const psx_libgpu_table_layout table_layout = {
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_dispatch_pair(psx_cpu *c) { psx_libgpu_dispatch_pair(c, 0x8008ABA0u, &table_layout); }

/* The state copy at 0x8008AE04 copies 92 bytes from 0x800B3EA0 through the
 * BIOS-stub entry at 0x8008D57C. */
static const psx_libgpu_copy_layout copy_layout = {
    0x8008D57Cu,    /* the copy entry */
    0x800B3EA0u,    /* the fixed source */
    92,             /* the byte count */
};

/* GetDrawEnv at 0x8008B330 copies the cached 20 bytes at 0x800B3EFC
 * the other way. */
static const psx_libgpu_copy_layout copy20_layout = {
    0x8008D57Cu,    /* the copy entry */
    0x800B3EFCu,    /* the cached environment */
    20,             /* the byte count */
};

void mksf_libgpu_copy_state(psx_cpu *c) { psx_libgpu_copy_state(c, 0x8008AE04u, &copy_layout); }

/* The print dispatch at 0x8008ABFC prints at debug level 2 and up (byte at
 * 0x800B3E92, pointer at 0x800B3E8C) under the name at 0x80013C98. */
static const psx_libgpu_dispatch_layout print8_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013C98u,    /* the dispatch's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_print_dispatch8(psx_cpu *c) { psx_libgpu_print_dispatch8(c, 0x8008ABFCu, &print8_layout); }

/* The link dispatch at 0x8008AAF4 tags the word at 0x800B3F50 with the
 * address 0x800B3F3C under a count of 4. */
static const psx_libgpu_link_layout link_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013C80u,    /* the dispatch's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x800B3F50u,    /* the link word */
    0x800B3F3Cu,    /* the address the tag points to */
};

void mksf_libgpu_link_dispatch(psx_cpu *c) { psx_libgpu_link_dispatch(c, 0x8008AAF4u, &link_layout); }

/* The state store at 0x8008AC6C runs the set-up entry at 0x8008B728 and
 * copies the 92-byte state back to 0x800B3EA0 (14 past the debug byte at
 * 0x800B3E92) through the copy entry at 0x8008D57C. */
static const psx_libgpu_store_layout store_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013CACu,    /* the store's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x8008B728u,    /* the set-up entry */
    0x8008D57Cu,    /* the copy entry */
};

void mksf_libgpu_store_state(psx_cpu *c) { psx_libgpu_store_state(c, 0x8008AC6Cu, &store_layout); }

/* The linked store at 0x8008AD2C shares the store layout under its own
 * name string at 0x80013CC4. */
static const psx_libgpu_store_layout store_linked_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013CC4u,    /* the store's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x8008B728u,    /* the set-up entry */
    0x8008D57Cu,    /* the copy entry */
};

void mksf_libgpu_store_linked(psx_cpu *c) { psx_libgpu_store_linked(c, 0x8008AD2Cu, &store_linked_layout); }

/* ResetGraph at 0x8008A28C: the state base is 0x800B3E90 (its debug byte
 * two in); modes 0 and 3 first run 0x8008D5CC with (0x80013B50,
 * 0x800B3E48, the state base); the init path zeroes 128 bytes through
 * 0x8008D270, runs 0x8008219C, installs through 0x8008DF0C, takes the
 * mode byte from 0x8008C98C, and reads the dimension halfwords from the
 * tables at 0x800B3F10 and 0x800B3F1C. The light path prints under
 * 0x80013B70. */
static const psx_libgpu_reset_layout reset_layout = {
    0x800B3E90u,    /* the state base */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013B70u,    /* the light path's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x8008D270u,    /* the byte fill */
    0x8008D5CCu,    /* the register entry */
    0x80013B50u,    /* its string */
    0x800B3E48u,    /* its argument */
    0x8008219Cu,    /* the second reset entry */
    0x8008DF0Cu,    /* the install entry */
    0x8008C98Cu,    /* the mode entry */
    0x800B3F10u,    /* the width table */
    0x800B3F1Cu,    /* the height table */
};

void mksf_libgpu_reset_graph(psx_cpu *c) { psx_libgpu_reset_graph(c, 0x8008A28Cu, &reset_layout); }

/* The move dispatch at 0x8008A974 guards under the name at 0x80013C5C and
 * builds its packet at 0x800B3F30. */
static const psx_libgpu_move_layout move_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C5Cu,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x800B3F30u,    /* the packet address */
};

void mksf_libgpu_move_dispatch(psx_cpu *c) { psx_libgpu_move_dispatch(c, 0x8008A974u, &move_layout); }

/* The font flush at 0x80089BA4 renders the 48-byte streams at 0x800B32B0
 * (count at 0x800B3430, current index at 0x800B3434), sets packets up
 * through 0x8008D33C and 0x8008D2FC, and flushes through 0x8008ABFC. */
static const psx_libgpu_font_layout font_layout = {
    0x800B32B0u,    /* the stream array */
    0x800B3430u,    /* the stream-count word */
    0x800B3434u,    /* the current-index word */
    0x8008D33Cu,    /* the prim set-up entry */
    0x8008D2FCu,    /* the prim entry */
    0x8008ABFCu,    /* the flush entry */
};

void mksf_libgpu_font_flush(psx_cpu *c) { psx_libgpu_font_flush(c, 0x80089BA4u, &font_layout); }

/* The formatted print at 0x80089EC0 appends to the same streams, with
 * its conversion jump table at 0x80013A90, the hex-digit string pointer
 * at 0x800B3E3C, and the string-length entry at 0x8008D54C. */
static const psx_libgpu_print_layout print_layout = {
    0x800B32B0u,    /* the stream array */
    0x800B3430u,    /* the stream-count word */
    0x800B3434u,    /* the current-index word */
    0x80013A90u,    /* the conversion jump table */
    0x800B3E3Cu,    /* word holding the hex-digit string */
    0x8008D54Cu,    /* the string-length entry */
};

void mksf_libgpu_font_print(psx_cpu *c) { psx_libgpu_font_print(c, 0x80089EC0u, &print_layout); }

/* PutDrawEnv at 0x8008AE38: the cached copy is 106 bytes past the debug
 * byte at 0x800B3E92, the name string at 0x80013CE0, the flag getter at
 * 0x800897F0, and the final copy through 0x8008D57C. */
static const psx_libgpu_draw_env_layout draw_env_layout = {
    0x800B3E92u,    /* debug level byte */
    0x800B3E8Cu,    /* word holding the print routine */
    0x80013CE0u,    /* the setter's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
    0x800897F0u,    /* the flag getter */
    0x8008D57Cu,    /* the copy entry */
};

void mksf_libgpu_set_draw_env(psx_cpu *c) { psx_libgpu_set_draw_env(c, 0x8008AE38u, &draw_env_layout); }

/* The font load at 0x8008984C: font-info block at 0x800B3438, the
 * identifier halfwords at 0x80120420, the streams at 0x800B32B0 with
 * their count at 0x800B3430, the loads at 0x80089688 and 0x8008953C,
 * and the clear through the BIOS stub at 0x8008D58C. */
static const psx_libgpu_font_load_layout font_load_layout = {
    0x800B3438u,    /* the font-info block */
    0x80120420u,    /* the identifier word */
    0x800B32B0u,    /* the stream array */
    0x800B3430u,    /* the stream-count word */
    0x80089688u,    /* the CLUT load */
    0x8008953Cu,    /* the texture load */
    0x8008D58Cu,    /* the clear entry */
};

void mksf_libgpu_font_load(psx_cpu *c) { psx_libgpu_font_load(c, 0x8008984Cu, &font_load_layout); }

/* The packet leaves: the tag swap at 0x8008D2FC, the terminator at
 * 0x8008D33C, the semi-transparency setter at 0x8008D35C, the packet
 * headers (0x8008D38C (7,36), 0x8008D3AC (5,40), 0x8008D3CC (9,44),
 * 0x8008D3EC (8,56), 0x8008D44C (3,64)), and the draw-mode and
 * offset words at 0x8008B998 and 0x8008BAE8. */
void mksf_libgpu_tag_swap(psx_cpu *c) { psx_libgpu_tag_swap(c, 0x8008D2FCu); }
void mksf_libgpu_tag_terminate(psx_cpu *c) { psx_libgpu_tag_terminate(c, 0x8008D33Cu); }
void mksf_libgpu_prim_semi_trans(psx_cpu *c) { psx_libgpu_prim_semi_trans(c, 0x8008D35Cu); }
void mksf_libgpu_prim_header7(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D38Cu, 7, 36); }
void mksf_libgpu_prim_header5(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D3ACu, 5, 40); }
void mksf_libgpu_prim_header9(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D3CCu, 9, 44); }
void mksf_libgpu_prim_header8(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D3ECu, 8, 56); }
void mksf_libgpu_prim_header3(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D44Cu, 3, 64); }
void mksf_libgpu_prim_header4(psx_cpu *c) { psx_libgpu_set_prim_header(c, 0x8008D46Cu, 4, 80); }
void mksf_libgpu_prim_header_word(psx_cpu *c) { psx_libgpu_set_prim_header_word(c, 0x8008D48Cu, 5, 72, 0x55555555u); }
void mksf_libgpu_draw_mode_prim(psx_cpu *c) { psx_libgpu_draw_mode_prim(c, 0x8008D4ACu); }
void mksf_libgpu_draw_mode_word(psx_cpu *c) { psx_libgpu_draw_mode_word(c, 0x8008B998u); }
void mksf_libgpu_offset_word(psx_cpu *c) { psx_libgpu_offset_word(c, 0x8008BAE8u); }

/* The direct port layer: the five port-pointer words at 0x800B3F94
 * and the byte mirror at 0x80120478 (index by top byte). */
static const psx_libgpu_port_layout port_layout = {
    0x800B3F94u,    /* the port-pointer words */
    0x80120478u,    /* the byte mirror base */
};

void mksf_libgpu_gpu_status(psx_cpu *c) { psx_libgpu_gpu_status(c, 0x8008BB84u, &port_layout); }
void mksf_libgpu_send_word(psx_cpu *c) { psx_libgpu_send_word(c, 0x8008C368u, &port_layout); }
void mksf_libgpu_read_byte(psx_cpu *c) { psx_libgpu_read_byte(c, 0x8008C38Cu, &port_layout); }
void mksf_libgpu_send_list(psx_cpu *c) { psx_libgpu_send_list(c, 0x8008C3A0u, &port_layout); }
void mksf_libgpu_setup_transfer(psx_cpu *c) { psx_libgpu_setup_transfer(c, 0x8008C3E0u, &port_layout); }
void mksf_libgpu_read_start(psx_cpu *c) { psx_libgpu_read_start(c, 0x8008C428u, &port_layout); }
void mksf_libgpu_get_gpu_mode(psx_cpu *c) { psx_libgpu_get_gpu_mode(c, 0x8008CD90u, &port_layout); }

/* The forwarder at 0x8008C458 calls into 0x8008C47C; the deadline arm
 * at 0x8008CC18 takes its clock from the sync entry at 0x80081F8C and
 * writes to 0x800B3FCC. */
static const psx_libgpu_entry_layout forward3_layout = {
    0x8008C47Cu,    /* the entry forwarded to */
};
static const psx_libgpu_deadline_layout deadline_layout = {
    0x80081F8Cu,    /* the sync entry */
    0x800B3FCCu,    /* the deadline word */
};

void mksf_libgpu_forward3(psx_cpu *c) { psx_libgpu_forward3(c, 0x8008C458u, &forward3_layout); }
void mksf_libgpu_arm_deadline(psx_cpu *c) { psx_libgpu_arm_deadline(c, 0x8008CC18u, &deadline_layout); }

void mksf_libgpu_get_draw_env(psx_cpu *c) { psx_libgpu_copy_state(c, 0x8008B330u, &copy20_layout); }

/* The clip words clamp against the halfwords at 0x800B3E94; the clip,
 * offset, window and mode packets compose the small entries. */
static const psx_libgpu_limits_layout limits_layout = {
    0x800B3E94u,    /* the two limit halfwords */
};
static const psx_libgpu_clip_layout clip_layout = {
    0x8008B9B8u,    /* the E3 entry */
    0x8008BA50u,    /* the E4 entry */
};
static const psx_libgpu_entry_layout offset_layout = {
    0x8008BAE8u,    /* the offset word */
};
static const psx_libgpu_entry_layout window_layout = {
    0x8008BB04u,    /* the window word */
};
static const psx_libgpu_mode_packet_layout mode_packet_layout = {
    0x8008B998u,    /* the draw-mode word */
    0x8008BB04u,    /* the window word */
};
static const psx_libgpu_deadline_layout register_layout = {
    0x800821FCu,    /* the sync entry */
    0x8008C72Cu,    /* the callback */
};

void mksf_libgpu_clip_word_e3(psx_cpu *c) { psx_libgpu_clip_word_e3(c, 0x8008B9B8u, &limits_layout); }
void mksf_libgpu_clip_word_e4(psx_cpu *c) { psx_libgpu_clip_word_e4(c, 0x8008BA50u, &limits_layout); }
void mksf_libgpu_window_word(psx_cpu *c) { psx_libgpu_window_word(c, 0x8008BB04u); }
void mksf_libgpu_set_clip(psx_cpu *c) { psx_libgpu_set_clip(c, 0x8008B3CCu, &clip_layout); }
void mksf_libgpu_set_offset(psx_cpu *c) { psx_libgpu_set_offset(c, 0x8008B44Cu, &offset_layout); }
void mksf_libgpu_set_window(psx_cpu *c) { psx_libgpu_set_window(c, 0x8008B394u, &window_layout); }
void mksf_libgpu_set_mode_packet(psx_cpu *c) { psx_libgpu_set_mode_packet(c, 0x8008B4DCu, &mode_packet_layout); }
void mksf_libgpu_register_callback(psx_cpu *c) { psx_libgpu_register_callback(c, 0x8008D248u, &register_layout); }

/* The image load worker at 0x8008BEAC (the queue table's +32 word,
 * passed to the +8 runner by the image loads) clamps against the
 * halfwords at 0x800B3E94, arms through 0x8008CC18, waits through
 * 0x8008CC4C and drives the port pointers at 0x800B3F94. */
static const psx_libgpu_transfer_layout transfer_layout = {
    0x800B3E94u,    /* the two limit halfwords */
    0x800B3F94u,    /* the five port-pointer words */
    0x8008CC18u,    /* the deadline arm */
    0x8008CC4Cu,    /* the wait entry */
};

void mksf_libgpu_load_worker(psx_cpu *c) { psx_libgpu_load_image_worker(c, 0x8008BEACu, &transfer_layout); }

/* The store worker at 0x8008C0E8 (the queue table's +28 word) is the
 * load worker's mirror over the same layout. */
void mksf_libgpu_store_worker(psx_cpu *c) { psx_libgpu_store_image_worker(c, 0x8008C0E8u, &transfer_layout); }

/* The queue submission at 0x8008C47C (the table's +8 word): the state
 * base is 0x800B3E90, the ring words sit at 0x800B3FB8, the 64 slots
 * at 0x80120580, and it runs the arm 0x8008CC18, the wait 0x8008CC4C,
 * the drain 0x8008C72C, the mode entry 0x80082318 and the sync entry
 * 0x800821FC. */
static const psx_libgpu_submit_layout submit_layout = {
    0x800B3E90u,    /* the state base */
    0x800B3FB8u,    /* in, out, saved mode */
    0x800B3F94u,    /* the five port-pointer words */
    0x80120580u,    /* the queue slots */
    0x8008CC18u,    /* the deadline arm */
    0x8008CC4Cu,    /* the wait entry */
    0x8008C72Cu,    /* the drain */
    0x80082318u,    /* the mode entry */
    0x800821FCu,    /* the sync entry */
};

void mksf_libgpu_queue_submit(psx_cpu *c) { psx_libgpu_queue_submit(c, 0x8008C47Cu, &submit_layout); }

/* The queue drain at 0x8008C72C (the table's +36 word): the
 * completion flag word is 0x800B3E98 (its callback at 0x800B3E9C),
 * its saved mode sits at 0x800B3FC4, and it runs the mode entry
 * 0x80082318 and the sync entry 0x800821FC. */
static const psx_libgpu_drain_layout drain_layout = {
    0x800B3E98u,    /* the completion flag and callback */
    0x800B3FB8u,    /* in, out (saved mode at +12) */
    0x800B3F94u,    /* the five port-pointer words */
    0x80120580u,    /* the queue slots */
    0x80082318u,    /* the mode entry */
    0x800821FCu,    /* the sync entry */
};

void mksf_libgpu_queue_drain(psx_cpu *c) { psx_libgpu_queue_drain(c, 0x8008C72Cu, &drain_layout); }

/* The mode worker at 0x8008C98C (the table's +52 word): its saved
 * mode sits at 0x800B3FC8, the extra control pointer word is the one
 * at 0x800B3FB4, and it runs the mode entry 0x80082318, the byte fill
 * 0x8008D270 and the get-mode entry 0x8008CD90. */
static const psx_libgpu_reset_mode_layout mode_worker_layout = {
    0x800B3FB8u,    /* in, out (saved mode at +16) */
    0x800B3F94u,    /* the five port-pointer words */
    0x800B3FB4u,    /* the extra control pointer word */
    0x80120478u,    /* the byte mirror */
    0x80120580u,    /* the queue slots */
    0x80082318u,    /* the mode entry */
    0x8008D270u,    /* the byte fill */
    0x8008CD90u,    /* the get-mode entry */
};

void mksf_libgpu_mode_worker(psx_cpu *c) { psx_libgpu_mode_worker(c, 0x8008C98Cu, &mode_worker_layout); }

/* The deadline check at 0x8008CC4C reads the deadline at 0x800B3FCC,
 * counts polls at 0x800B3FD0, asks the time of 0x80081F8C and on
 * timeout prints under 0x80013CF8 through 0x8008D5CC. */
static const psx_libgpu_deadline_check_layout deadline_check_layout = {
    0x800B3FB8u,    /* in, out (deadline at +20, counter at +24) */
    0x800B3F94u,    /* the five port-pointer words */
    0x800B3FB4u,    /* the extra control pointer word */
    0x80013CF8u,    /* the timeout message */
    0x80081F8Cu,    /* the tick entry */
    0x8008D5CCu,    /* the print entry */
    0x80082318u,    /* the mode entry */
};

void mksf_libgpu_deadline_check(psx_cpu *c) { psx_libgpu_deadline_check(c, 0x8008CC4Cu, &deadline_check_layout); }

/* The list DMA start at 0x8008BB9C (the table's +44 word) drives the
 * second channel's pointers past the port base and polls the
 * deadline check. */
static const psx_libgpu_list_dma_layout list_dma_layout = {
    0x800B3F94u,    /* the port-pointer words (channel at +20..+32) */
    0x8008CC18u,    /* the deadline arm */
    0x8008CC4Cu,    /* the deadline check */
};

void mksf_libgpu_list_dma(psx_cpu *c) { psx_libgpu_list_dma_start(c, 0x8008BB9Cu, &list_dma_layout); }

/* The direct transfer fronts at 0x8008CE30 (load), 0x8008CF1C
 * (store) and 0x8008D008 (move) guard under their names, register
 * 0x8008D248 through the sync entry, and run the table's +32, +28
 * and +24 workers directly; the move builds its packet at
 * 0x800B3F30. */
#define MKSF_DIRECT_FIELDS(name, offset) { \
    0x800B3E88u,    /* word holding the queue-table pointer */ \
    0x800B3FB8u,    /* ring words (deadline at +20, counter at +24) */ \
    0x800B3F94u,    /* the five port-pointer words */ \
    name,           /* the guard's name string */ \
    0x8008A670u,    /* the rect guard */ \
    0x80081F8Cu,    /* the tick entry */ \
    0x8008CC4Cu,    /* the deadline check */ \
    0x800821FCu,    /* the sync entry */ \
    0x8008D248u,    /* the registered callback */ \
    offset,         /* the worker's table offset */ \
    0x800B3F30u,    /* the move packet */ \
}
static const psx_libgpu_direct_layout load_direct_layout = MKSF_DIRECT_FIELDS(0x80013D2Cu, 32);
static const psx_libgpu_direct_layout store_direct_layout = MKSF_DIRECT_FIELDS(0x80013C50u, 28);
static const psx_libgpu_direct_layout move_direct_layout = MKSF_DIRECT_FIELDS(0x80013C5Cu, 24);

void mksf_libgpu_load_direct(psx_cpu *c) { psx_libgpu_transfer_direct(c, 0x8008CE30u, &load_direct_layout); }
void mksf_libgpu_store_direct(psx_cpu *c) { psx_libgpu_transfer_direct(c, 0x8008CF1Cu, &store_direct_layout); }
void mksf_libgpu_move_direct(psx_cpu *c) { psx_libgpu_move_direct(c, 0x8008D008u, &move_direct_layout); }

/* The draw sync at 0x8008CADC (the table's +60 word). */
static const psx_libgpu_draw_sync_layout draw_sync_layout = {
    0x800B3FB8u,    /* in, out */
    0x800B3F94u,    /* the five port-pointer words */
    0x8008CC18u,    /* the deadline arm */
    0x8008C72Cu,    /* the drain */
    0x8008CC4Cu,    /* the deadline check */
};

void mksf_libgpu_draw_sync(psx_cpu *c) { psx_libgpu_draw_sync(c, 0x8008CADCu, &draw_sync_layout); }

/* The direct draw-environment writer at 0x8008BC7C (the table's +12
 * word) builds its packets at 0x80120430 and 0x80120458 and runs the
 * read-start 0x8008C428 and the set-up 0x8008C3E0. */
static const psx_libgpu_draw_env_direct_layout draw_env_direct_layout = {
    0x800B3E94u,    /* the two limit halfwords */
    0x800B3F94u,    /* the five port-pointer words */
    0x80120430u,    /* packet buffer A */
    0x80120458u,    /* packet buffer B */
    0x8008C428u,    /* the read-start entry */
    0x8008C3E0u,    /* the set-up entry */
};

void mksf_libgpu_put_draw_env_direct(psx_cpu *c) { psx_libgpu_put_draw_env_direct(c, 0x8008BC7Cu, &draw_env_direct_layout); }

/* The draw-environment packet builder at 0x8008B530 composes the
 * clip words 0x8008B9B8 and 0x8008BA50, the offset word 0x8008BAE8,
 * the draw-mode word 0x8008B998 and the window word 0x8008BB04. */
static const psx_libgpu_draw_env_packet_layout draw_env_packet_layout = {
    0x800B3E94u,    /* the two limit halfwords */
    0x8008B9B8u,    /* the E3 entry */
    0x8008BA50u,    /* the E4 entry */
    0x8008BAE8u,    /* the offset word */
    0x8008B998u,    /* the draw-mode word */
    0x8008BB04u,    /* the window word */
};

void mksf_libgpu_set_draw_env_packet(psx_cpu *c) { psx_libgpu_set_draw_env_packet(c, 0x8008B530u, &draw_env_packet_layout); }
void mksf_libgpu_set_draw_env_packet_fill(psx_cpu *c) { psx_libgpu_set_draw_env_packet_fill(c, 0x8008B728u, &draw_env_packet_layout); }
