/* OpenMKSF: this game's entries for psyq-recomp's native libcd replacements (Phase 4).
 *
 * The guest functions at 0x800834AC and 0x800833A8 are pure BCD position arithmetic
 * (named in config/slus_00824.json by their behaviour). They take their arguments the
 * usual way (a0 the bytes or the sector, a1 the output) and keep no state, so the
 * generic replacements in psyq-recomp's runtime/libcd.c answer them directly. CdMix
 * and the three completion waits work on this game's library state instead, named
 * below from the addresses the guest bodies themselves use.
 */
#include "runtime.h"

void mksf_libcd_pos_to_int(psx_cpu *c) { psx_libcd_pos_to_int(c, 0x800834ACu); }
void mksf_libcd_int_to_pos(psx_cpu *c) { psx_libcd_int_to_pos(c, 0x800833A8u); }

/* The May 1999 build's copies, matched by size, order and shape in its generated code
 * (the same magic-number divide and nibble math, the same 108/44 cycle charges). */
void mksf_p1999_libcd_pos_to_int(psx_cpu *c) { psx_libcd_pos_to_int(c, 0x8006530Cu); }
void mksf_p1999_libcd_int_to_pos(psx_cpu *c) { psx_libcd_int_to_pos(c, 0x80065208u); }

/* The May 1999 build's CD state, read from its generated bodies the same way: the
 * callback words at 0x8008F164 (sync) and 0x8008F168 (data), the debug word at
 * 0x8008F16C, the status byte at 0x8008F170, the saved Setloc bytes at 0x8008F17C
 * with the mode and last-command bytes right after them, the register-address
 * words at 0x8008F428.. (identified by the addresses they hold), the response
 * blocks at 0x800FE810 with the deadline block at 0x800FE828, the result-code
 * bytes at 0x8008F440 (the base CD_sync keeps in s2, the data code at +1), the
 * live-interrupts test at 0x80064150, CD_cw's per-command tables at 0x8008F3A8
 * (counts, known by the 3 for Setloc) and 0x8008F2A8 (second-response flags,
 * all 0/1), the control sends' Setloc-first words at 0x8008F0DC, and the name
 * strings the waits store. */
static const psx_libcd_wait_layout p1999_wait_layout = {
    0x8008F440u,    /* result-code bytes: command, data-ready, data-end */
    0x800FE810u,    /* response blocks */
    0x800FE828u,    /* {deadline, counter, reason} */
    0x8008F168u,    /* data callback word */
    0x8008F164u,    /* command callback word */
    0x8008F428u,    /* word holding 1F801800h */
    0x8008F46Cu,    /* word holding 1F8010B8h */
    0x80063DECu,    /* VSync */
    0x80064150u,    /* live-interrupts test */
    0x8006538Cu,    /* controller poll */
    0x800662C4u,    /* timeout interrupt clear */
    0x8001298Cu,    /* "CD_sync" */
    0x80012994u,    /* "CD_ready" */
    0x80012A10u,    /* "CD_datasync" */
};

static const psx_libcd_cw_layout p1999_cw_layout = {
    0x8008F16Cu,    /* debug level */
    0x8008F3A8u,    /* parameter counts */
    0x8008F2A8u,    /* second-response flags */
    0x8008F17Cu,    /* saved Setloc bytes */
    0x8008F180u,    /* saved mode byte */
    0x8008F181u,    /* last command */
    0x8008F42Cu,    /* word holding 1F801801h */
    0x8008F430u,    /* word holding 1F801802h */
    0x800658E8u,    /* CD_sync */
    0x800129B8u,    /* "CD_cw" */
};

static const psx_libcd_control_layout p1999_control_layout = {
    0x8008F170u,    /* status byte */
    0x8008F0DCu,    /* Setloc-first flag words */
    0x80065E30u,    /* CD_cw */
    0x800658E8u,    /* CD_sync */
};

void mksf_p1999_libcd_get_status(psx_cpu *c) {
    psx_libcd_get_status(c, 0x80064BFCu, &p1999_control_layout);
}
void mksf_p1999_libcd_get_mode(psx_cpu *c) { psx_libcd_get_mode(c, 0x80064C0Cu, &p1999_cw_layout); }
void mksf_p1999_libcd_get_setloc(psx_cpu *c) {
    psx_libcd_get_setloc(c, 0x80064C2Cu, &p1999_cw_layout);
}
void mksf_p1999_libcd_sync_callback(psx_cpu *c) {
    psx_libcd_sync_callback(c, 0x80064D80u, &p1999_wait_layout);
}
void mksf_p1999_libcd_data_callback(psx_cpu *c) {
    psx_libcd_data_callback(c, 0x80064D94u, &p1999_wait_layout);
}

static const psx_libcd_init_mode_layout p1999_init_mode_layout = {
    0x800664D4u,    /* CD_init */
    0x80066488u,    /* light init */
    0x80066398u,    /* volume tail */
};

void mksf_p1999_libcd_init_mode(psx_cpu *c) {
    psx_libcd_init_mode(c, 0x80064C38u, &p1999_init_mode_layout);
}

void mksf_p1999_libcd_mix(psx_cpu *c) {
    static const psx_libcd_mix_layout layout = {
        0x8008F428u,    /* holds 1F801800h */
        0x8008F42Cu,    /* holds 1F801801h */
        0x8008F430u,    /* holds 1F801802h */
        0x8008F434u,    /* holds 1F801803h */
    };
    psx_libcd_mix(c, 0x80065164u, &layout);
}

static const psx_libcd_dma_layout p1999_dma_layout = {
    0x8008F428u,    /* word holding 1F801800h */
    0x8008F434u,    /* word holding 1F801803h */
    0x8008F45Cu,    /* word holding 1F801018h */
    0x8008F438u,    /* word holding 1F801020h */
    0x8008F460u,    /* word holding 1F8010F0h */
    0x8008F464u,    /* word holding 1F8010B0h */
    0x8008F468u,    /* word holding 1F8010B4h */
    0x8008F46Cu,    /* word holding 1F8010B8h */
};

void mksf_p1999_libcd_dma_sync(psx_cpu *c) { psx_libcd_dma_sync(c, 0x80065184u, &p1999_dma_layout); }
void mksf_p1999_libcd_dma_async(psx_cpu *c) {
    psx_libcd_dma_async(c, 0x800651A4u, &p1999_dma_layout);
}

void mksf_p1999_libcd_sync(psx_cpu *c) { psx_libcd_sync(c, 0x800658E8u, &p1999_wait_layout); }
void mksf_p1999_libcd_ready(psx_cpu *c) { psx_libcd_ready(c, 0x80065B68u, &p1999_wait_layout); }
void mksf_p1999_libcd_datasync(psx_cpu *c) {
    psx_libcd_datasync(c, 0x800666B4u, &p1999_wait_layout);
}
void mksf_p1999_libcd_cw(psx_cpu *c) {
    psx_libcd_cw(c, 0x80065E30u, &p1999_wait_layout, &p1999_cw_layout);
}
void mksf_p1999_libcd_control(psx_cpu *c) {
    psx_libcd_control(c, 0x80064DA8u, &p1999_wait_layout, &p1999_control_layout);
}
void mksf_p1999_libcd_control_no_result(psx_cpu *c) {
    psx_libcd_control_no_result(c, 0x80064EE4u, &p1999_wait_layout, &p1999_control_layout);
}
void mksf_p1999_libcd_control_blocking(psx_cpu *c) {
    psx_libcd_control_blocking(c, 0x80065018u, &p1999_wait_layout, &p1999_control_layout);
}

/* CD_init (0x800664D4) for the 1999 build: clears the word at 0x8008F174 beside
 * the status byte, installs the handler at 0x80066A14 through the helpers at
 * 0x80063FFC and 0x8006402C, and primes COM_DELAY through the word at
 * 0x8008F438. CdInit (0x80064AAC) retries the combiner at 0x80064B3C and
 * installs the internal callbacks at 0x80064B78, 0x80064BA0 and 0x80064BC8,
 * the third into 0x8008F0CC with 0x8008F0D0 cleared beside it. */
static const psx_libcd_init_layout p1999_init_layout = {
    0x8008F170u,    /* status byte */
    0x8008F174u,    /* word cleared beside it */
    0x8008F434u,    /* word holding 1F801803h */
    0x8008F438u,    /* word holding 1F801020h */
    0x80063FFCu,    /* helper called before installing */
    0x8006402Cu,    /* install helper */
    0x80066A14u,    /* the CD interrupt handler */
    0x80065E30u,    /* CD_cw */
};

void mksf_p1999_libcd_cd_init(psx_cpu *c) {
    psx_libcd_cd_init(c, 0x800664D4u, &p1999_wait_layout, &p1999_cw_layout, &p1999_init_layout);
}

static const psx_libcd_cdinit_layout p1999_cdinit_layout = {
    0x80064B3Cu,    /* the combiner */
    0x8008F0CCu,    /* third callback word */
    0x8008F0D0u,    /* word cleared beside it */
    0x80064B78u,    /* internal sync callback */
    0x80064BA0u,    /* internal data callback */
    0x80064BC8u,    /* internal third callback */
};

void mksf_p1999_libcd_cdinit(psx_cpu *c) {
    psx_libcd_cdinit(c, 0x80064AACu, &p1999_wait_layout, &p1999_cdinit_layout);
}

/* The 1999 build's search and read group, read from its generated bodies the same
 * way: CdSearchFile (0x80066AEC) keys its cached root by the word at 0x8008F480
 * against the disc id at 0x8008F178, scans the 24-byte records whose name field
 * starts at 0x800FE850, and works over the root loader at 0x80066DE4, the descent
 * at 0x800670A8, the entry loader at 0x8006714C and the name equality at
 * 0x80066DC4. CdReadFile (0x80067CBC) keeps its static file record at 0x80100C48
 * and its ";1" suffix at 0x80012C68. The read state is at 0x8008F48C; the word at
 * 0x8008F0D0 gates the third callback, registered through 0x800651C4, and the
 * completion callback word is at 0x8008F0CC. The read set-up (0x800677A8) installs
 * the data callback at 0x8006745C and the sector-count callback at 0x800676D4. */
static const psx_libcd_search_layout p1999_search_layout = {
    0x8008F16Cu,    /* debug level */
    0x8008F480u,    /* cached disc id */
    0x8008F178u,    /* current disc id */
    0x800FE850u,    /* record name field */
    0x80066DE4u,    /* root loader */
    0x800670A8u,    /* directory descent */
    0x8006714Cu,    /* entry loader */
    0x80066DC4u,    /* 12-character name equality */
};

void mksf_p1999_libcd_search_file(psx_cpu *c) {
    psx_libcd_search_file(c, 0x80066AECu, &p1999_search_layout);
}

static const psx_libcd_read_layout p1999_read_layout = {
    0x80100C48u,    /* static file record */
    0x80012C68u,    /* ";1" */
    0x8006F90Cu,    /* string copy */
    0x8006F8DCu,    /* string append */
    0x80066AECu,    /* CdSearchFile */
    0x80064DA8u,    /* plain command send */
    0x80067A1Cu,    /* sector reader */
    0x8006530Cu,    /* position to sector */
    0x80065208u,    /* sector to position */
};

void mksf_p1999_libcd_read_file(psx_cpu *c) {
    psx_libcd_read_file(c, 0x80067CBCu, &p1999_read_layout);
}

static const psx_libcd_read_start_layout p1999_read_start_layout = {
    0x8008F48Cu,    /* read state */
    0x8008F0D0u,    /* third-callback enable word */
    0x80064D80u,    /* sync-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x800651C4u,    /* third-callback registration */
    0x80063DECu,    /* VSync */
    0x80064BFCu,    /* status getter */
    0x80065018u,    /* blocking command send */
    0x800677A8u,    /* read set-up */
};

void mksf_p1999_libcd_read_start(psx_cpu *c) {
    psx_libcd_read_start(c, 0x80067A1Cu, &p1999_read_start_layout);
}

static const psx_libcd_read_wait_layout p1999_read_wait_layout = {
    0x8008F48Cu,    /* read state */
    0x80063DECu,    /* VSync */
    0x800677A8u,    /* read set-up */
    0x80064D60u,    /* CdReady */
};

void mksf_p1999_libcd_read_wait(psx_cpu *c) {
    psx_libcd_read_wait(c, 0x80067B1Cu, &p1999_read_wait_layout);
}

static const psx_libcd_read_setup_layout p1999_read_setup_layout = {
    0x8008F48Cu,    /* read state */
    0x8008F0D0u,    /* third-callback enable word */
    0x80064D80u,    /* sync-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x800651C4u,    /* third-callback registration */
    0x80063DECu,    /* VSync */
    0x80064BFCu,    /* status getter */
    0x80064C0Cu,    /* saved-mode getter */
    0x80064C2Cu,    /* saved-Setloc address */
    0x80064DA8u,    /* plain command send */
    0x80064EE4u,    /* command send without a result */
    0x8006530Cu,    /* position to sector */
    0x80064CA4u,    /* interrupt-clear wrapper */
    0x8006745Cu,    /* read data callback */
    0x800676D4u,    /* sector-count callback */
};

void mksf_p1999_libcd_read_setup(psx_cpu *c) {
    psx_libcd_read_setup(c, 0x800677A8u, &p1999_read_setup_layout);
}

static const psx_libcd_sector_count_layout p1999_sector_count_layout = {
    0x8008F48Cu,    /* read state */
    0x8008F0D0u,    /* third-callback enable word */
    0x8008F0CCu,    /* completion callback word */
    0x80064D80u,    /* sync-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x800651C4u,    /* third-callback registration */
    0x80065018u,    /* blocking command send */
};

void mksf_p1999_libcd_sector_count(psx_cpu *c) {
    psx_libcd_sector_count(c, 0x800676D4u, &p1999_sector_count_layout);
}

static const psx_libcd_read_data_layout p1999_read_data_layout = {
    0x8008F48Cu,    /* read state */
    0x8008F0D0u,    /* third-callback enable word */
    0x8008F0CCu,    /* completion callback word */
    0x80064D80u,    /* sync-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x800651C4u,    /* third-callback registration */
    0x80063DECu,    /* VSync */
    0x80065018u,    /* blocking command send */
    0x800677A8u,    /* read set-up */
    0x8006530Cu,    /* position to sector */
    0x80065184u,    /* synchronous sector DMA */
    0x800651A4u,    /* asynchronous sector DMA */
    0x800651E8u,    /* CdDataSync */
    0x800676D4u,    /* sector-count callback */
};

void mksf_p1999_libcd_read_data(psx_cpu *c) {
    psx_libcd_read_data(c, 0x8006745Cu, &p1999_read_data_layout);
}

/* The 1999 build's streaming family, read the same way: the ring state is at
 * 0x800FE7C8 (the search records sit at its +0x88), the start's mode flag word
 * at 0x800FE840, and the caller's callback block at 0x80100CA8 beside the static
 * file record. The start (0x80067C0C) installs the sector-count callback at
 * 0x80067FEC and the data wrapper at 0x80067C90, which calls the handler at
 * 0x8006833C. The stop (0x80067F6C) selects its callback pair by the word at
 * 0x8008F184. The handler's status word is at 0x8008F594, its CD and DMA
 * port-address words are the table at 0x8008F54C.., and its DMA start helper
 * stays guest code at 0x80068C84. */
static const psx_libcd_stream_start_layout p1999_stream_start_layout = {
    0x800FE840u,    /* mode flag word */
    0x80064DA8u,    /* plain command send */
    0x800651C4u,    /* third-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x80067FECu,    /* streaming sector-count callback */
    0x80067C90u,    /* streaming data wrapper */
};

void mksf_p1999_libcd_stream_start(psx_cpu *c) {
    psx_libcd_stream_start(c, 0x80067C0Cu, &p1999_stream_start_layout);
}

static const psx_libcd_stream_setup_layout p1999_stream_setup_layout = {
    0x800FE7C8u,    /* streaming state */
    0x80100CA8u,    /* user callback and fifth argument */
    0x8006831Cu,    /* three-argument store helper */
};

void mksf_p1999_libcd_stream_setup(psx_cpu *c) {
    psx_libcd_stream_setup(c, 0x800680DCu, &p1999_stream_setup_layout);
}

static const psx_libcd_stream_ring_layout p1999_stream_ring_layout = {
    0x800FE7C8u,    /* streaming state */
};

void mksf_p1999_libcd_stream_release(psx_cpu *c) {
    psx_libcd_stream_release(c, 0x8006816Cu, &p1999_stream_ring_layout);
}
void mksf_p1999_libcd_stream_read(psx_cpu *c) {
    psx_libcd_stream_read(c, 0x8006825Cu, &p1999_stream_ring_layout);
}

static const psx_libcd_stream_stop_layout p1999_stream_stop_layout = {
    0x8008F184u,    /* callback-pair mode word */
    0x8008F4DCu,    /* word holding 1F801800h */
    0x8008F4E8u,    /* word holding 1F801803h */
    0x800703DCu,    /* EnterCriticalSection */
    0x800703ECu,    /* ExitCriticalSection */
    0x800651C4u,    /* third-callback registration */
    0x80064D94u,    /* data-callback registration */
    0x80068E68u,    /* mode-selected third-callback registration */
    0x80068E40u,    /* mode-selected data-callback store */
};

void mksf_p1999_libcd_stream_stop(psx_cpu *c) {
    psx_libcd_stream_stop(c, 0x80067F6Cu, &p1999_stream_stop_layout);
}

static const psx_libcd_stream_sector_count_layout p1999_stream_sector_count_layout = {
    0x800FE7C8u,    /* streaming state */
    0x80100CA8u,    /* copied fields and user callback */
};

void mksf_p1999_libcd_stream_sector_count(psx_cpu *c) {
    psx_libcd_stream_sector_count(c, 0x80067FECu, &p1999_stream_sector_count_layout);
}

static const psx_libcd_stream_reset_layout p1999_stream_reset_layout = {
    0x800FE7C8u,    /* streaming state */
    0x8006821Cu,    /* ring-entry clear helper */
};

void mksf_p1999_libcd_stream_reset(psx_cpu *c) {
    psx_libcd_stream_reset(c, 0x80067F0Cu, &p1999_stream_reset_layout);
}

static const psx_libcd_stream_handler_layout p1999_stream_handler_layout = {
    0x800FE7C8u,    /* streaming state */
    0x800FE840u,    /* streaming start flag word */
    0x80100CC0u,    /* current ring entry pointer word */
    0x80100CBCu,    /* user callback word */
    0x8008F594u,    /* status word */
    0x8008F54Cu,    /* word holding 1F801800h */
    0x8008F554u,    /* word holding 1F801802h */
    0x8008F558u,    /* word holding 1F801803h */
    0x8008F55Cu,    /* first delay register word */
    0x8008F560u,    /* second delay register word */
    0x8008F56Cu,    /* CD DMA channel control word */
    0x8008F57Cu,    /* DMA completion poll word */
    0x80064D60u,    /* CdReady */
    0x80068C84u,    /* DMA start helper */
    0x80067FECu,    /* streaming sector-count callback */
};

void mksf_p1999_libcd_stream_handler(psx_cpu *c) {
    psx_libcd_stream_handler(c, 0x8006833Cu, &p1999_stream_handler_layout);
}

/* The May 1999 build's DMA interrupt installer (startIntrDMA at 0x800647DC, retail
 * 0x8008297C's twin): clears eight words at 0x8008F090 through 0x80064A54, zeroes
 * DICR through the pointer word at 0x8008F08C (skipped when DMA is disabled),
 * registers (3, 0x80064828) through 0x8006402C, and answers 0x800649A8. */
void mksf_p1999_libcd_install_handler(psx_cpu *c) {
    static const psx_libcd_install_layout layout = {
        0x80064A54u, 0x8008F090u, 8u, 0x800647F4u,
        0x8008F08Cu, 0x8006402Cu, 3u, 0x80064828u, 0x80064810u, 0x800649A8u};
    psx_libcd_install_handler(c, 0x800647DCu, &layout);
}

void mksf_libcd_mix(psx_cpu *c) {
    /* The four words at 0x800ADDDC.. hold 1F801800h..03h in this game's library data,
     * in the helper's read order: index port, command port, then the two data ports. */
    static const psx_libcd_mix_layout layout = {
        0x800ADDDCu,    /* holds 1F801800h */
        0x800ADDE0u,    /* holds 1F801801h */
        0x800ADDE4u,    /* holds 1F801802h */
        0x800ADDE8u,    /* holds 1F801803h */
    };
    psx_libcd_mix(c, 0x80083304u, &layout);
}

/* The volume write CdMix runs, at 0x800843DC, on its own. */
void mksf_libcd_volume_write(psx_cpu *c) {
    static const psx_libcd_mix_layout layout = {
        0x800ADDDCu, 0x800ADDE0u, 0x800ADDE4u, 0x800ADDE8u};
    psx_libcd_volume_write(c, 0x800843DCu, &layout);
}

/* CD_sync (0x80083A88), CD_ready (0x80083D08) and CD_datasync (0x80084854) share one
 * wait over the state the game's CD interrupt handler maintains: three result-code
 * bytes at 0x800ADDF4, three 8-byte response blocks at 0x80119B40 with the deadline
 * block right after them. The callbacks they dispatch by hand while interrupts are
 * not delivering are the words at 0x800ADB18 (command) and 0x800ADB1C (data); the
 * helpers are the game's own VSync, its live-interrupts test at 0x800822F0, its
 * controller poll at 0x8008352C, and the interrupt clear at 0x80084464 that a timeout
 * runs. The name strings are what each body stores into the deadline block. */
static const psx_libcd_wait_layout wait_layout = {
    0x800ADDF4u,    /* result-code bytes: command, data-ready, data-end */
    0x80119B40u,    /* response blocks, same order */
    0x80119B58u,    /* {deadline, counter, reason} */
    0x800ADB1Cu,    /* data callback word */
    0x800ADB18u,    /* command callback word */
    0x800ADDDCu,    /* word holding 1F801800h */
    0x800ADE20u,    /* word holding the DMA-busy register address */
    0x80081F8Cu,    /* VSync */
    0x800822F0u,    /* live-interrupts test */
    0x8008352Cu,    /* controller poll */
    0x80084464u,    /* timeout interrupt clear */
    0x8001376Cu,    /* "CD_sync" */
    0x80013774u,    /* "CD_ready" */
    0x800137F0u,    /* "CD_datasync" */
};

void mksf_libcd_sync(psx_cpu *c) { psx_libcd_sync(c, 0x80083A88u, &wait_layout); }
void mksf_libcd_ready(psx_cpu *c) { psx_libcd_ready(c, 0x80083D08u, &wait_layout); }
void mksf_libcd_datasync(psx_cpu *c) { psx_libcd_datasync(c, 0x80084854u, &wait_layout); }

/* CD_cw (0x80083FD0) sends through the same state, plus its own: the debug level at
 * 0x800ADB20, per-command parameter counts at 0x800ADD5C and second-response flags
 * at 0x800ADC5C, the saved Setloc bytes at 0x800ADB30, mode byte at 0x800ADB34 and
 * last command at 0x800ADB35. Its name string is what it stores in the deadline. */
static const psx_libcd_cw_layout cw_layout = {
    0x800ADB20u,    /* debug level */
    0x800ADD5Cu,    /* parameter counts */
    0x800ADC5Cu,    /* second-response flags */
    0x800ADB30u,    /* saved Setloc bytes */
    0x800ADB34u,    /* saved mode byte */
    0x800ADB35u,    /* last command */
    0x800ADDE0u,    /* word holding 1F801801h */
    0x800ADDE4u,    /* word holding 1F801802h */
    0x80083A88u,    /* CD_sync */
    0x80013798u,    /* "CD_cw" */
};

void mksf_libcd_cw(psx_cpu *c) { psx_libcd_cw(c, 0x80083FD0u, &wait_layout, &cw_layout); }

/* The CdControl sends over CD_cw (0x80082F48 plain, 0x80083084 without a result,
 * 0x800831B8 blocking): the status byte whose 0x10 bit asks for a Getstat first is
 * at 0x800ADB24, and the per-command "Setloc first" words are at 0x800ADA90. */
static const psx_libcd_control_layout control_layout = {
    0x800ADB24u,    /* status byte */
    0x800ADA90u,    /* Setloc-first flag words */
    0x80083FD0u,    /* CD_cw */
    0x80083A88u,    /* CD_sync */
};

void mksf_libcd_control(psx_cpu *c) { psx_libcd_control(c, 0x80082F48u, &wait_layout, &control_layout); }
void mksf_libcd_control_no_result(psx_cpu *c) {
    psx_libcd_control_no_result(c, 0x80083084u, &wait_layout, &control_layout);
}
void mksf_libcd_control_blocking(psx_cpu *c) {
    psx_libcd_control_blocking(c, 0x800831B8u, &wait_layout, &control_layout);
}

/* CD_init (0x80084674), the reset under CdInit: it clears the word at 0x800ADB28
 * beside the status byte, installs the handler at 0x80084BBC through the library's
 * own helpers at 0x8008219C and 0x800821CC, and primes COM_DELAY through the word
 * at 0x800ADDEC (which holds 1F801020h). */
static const psx_libcd_init_layout init_layout = {
    0x800ADB24u,    /* status byte */
    0x800ADB28u,    /* word cleared beside it */
    0x800ADDD8u,    /* word holding 1F801803h */
    0x800ADDECu,    /* word holding 1F801020h */
    0x8008219Cu,    /* helper called before installing */
    0x800821CCu,    /* install helper */
    0x80084BBCu,    /* the CD interrupt handler */
    0x80083FD0u,    /* CD_cw */
};

void mksf_libcd_cd_init(psx_cpu *c) {
    psx_libcd_cd_init(c, 0x80084674u, &wait_layout, &cw_layout, &init_layout);
}

/* CdInit (0x80082C4C) retries the combiner at 0x80082CDC (CD_init plus its volume
 * tail) and, on success, installs the library's internal callbacks at 0x80082D18,
 * 0x80082D40 and 0x80082D68; the third goes into the word at 0x800ADA80, with
 * 0x800ADA84 cleared beside it. */
static const psx_libcd_cdinit_layout cdinit_layout = {
    0x80082CDCu,    /* the combiner */
    0x800ADA80u,    /* third callback word */
    0x800ADA84u,    /* word cleared beside it */
    0x80082D18u,    /* internal sync callback */
    0x80082D40u,    /* internal data callback */
    0x80082D68u,    /* internal third callback */
};

void mksf_libcd_cdinit(psx_cpu *c) { psx_libcd_cdinit(c, 0x80082C4Cu, &wait_layout, &cdinit_layout); }

/* The small entries: status getter (0x80082D9C), saved-mode getter (0x80082DAC),
 * saved-Setloc address (0x80082DCC), callback registration (0x80082F20 sync,
 * 0x80082F34 data), and the mode-selected init (0x80082DD8) over CD_init, the light
 * init at 0x80084628 and the volume tail at 0x80084538. */
void mksf_libcd_get_status(psx_cpu *c) { psx_libcd_get_status(c, 0x80082D9Cu, &control_layout); }
void mksf_libcd_get_mode(psx_cpu *c) { psx_libcd_get_mode(c, 0x80082DACu, &cw_layout); }
void mksf_libcd_get_setloc(psx_cpu *c) { psx_libcd_get_setloc(c, 0x80082DCCu, &cw_layout); }
void mksf_libcd_sync_callback(psx_cpu *c) { psx_libcd_sync_callback(c, 0x80082F20u, &wait_layout); }
void mksf_libcd_data_callback(psx_cpu *c) { psx_libcd_data_callback(c, 0x80082F34u, &wait_layout); }

static const psx_libcd_init_mode_layout init_mode_layout = {
    0x80084674u,    /* CD_init */
    0x80084628u,    /* light init */
    0x80084538u,    /* volume tail */
};

void mksf_libcd_init_mode(psx_cpu *c) { psx_libcd_init_mode(c, 0x80082DD8u, &init_mode_layout); }

/* CdSearchFile (0x80084C8C): its cached root is keyed by the word at 0x800ADE34
 * against the disc id at 0x800ADB2C, and its parsed 24-byte directory records have
 * their name field at 0x80119B80. The directory machinery stays guest code. */
static const psx_libcd_search_layout search_layout = {
    0x800ADB20u,    /* debug level */
    0x800ADE34u,    /* cached disc id */
    0x800ADB2Cu,    /* current disc id */
    0x80119B80u,    /* record name field */
    0x80084F84u,    /* root loader */
    0x80085248u,    /* directory descent */
    0x800852ECu,    /* entry loader */
    0x80084F64u,    /* 12-character name equality */
};

void mksf_libcd_search_file(psx_cpu *c) { psx_libcd_search_file(c, 0x80084C8Cu, &search_layout); }

/* CdReadFile (0x80085E5C): its static file record is at 0x8011BF78, and the ";1"
 * suffix it appends is at 0x80013A48. It works over the guest string routines,
 * CdSearchFile, the plain command send, the sector reader at 0x80085BBC and the
 * two position conversions. */
static const psx_libcd_read_layout read_layout = {
    0x8011BF78u,    /* static file record */
    0x80013A48u,    /* ";1" */
    0x8008D53Cu,    /* string copy */
    0x8008D50Cu,    /* string append */
    0x80084C8Cu,    /* CdSearchFile */
    0x80082F48u,    /* plain command send */
    0x80085BBCu,    /* sector reader */
    0x800834ACu,    /* position to sector */
    0x800833A8u,    /* sector to position */
};

void mksf_libcd_read_file(psx_cpu *c) { psx_libcd_read_file(c, 0x80085E5Cu, &read_layout); }

/* The sector-read start (0x80085BBC): its read state is at 0x800ADE40, and the
 * word at 0x800ADA84 gates the third callback it clears through 0x80083364. */
static const psx_libcd_read_start_layout read_start_layout = {
    0x800ADE40u,    /* read state */
    0x800ADA84u,    /* third-callback enable word */
    0x80082F20u,    /* sync-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x80083364u,    /* third-callback registration */
    0x80081F8Cu,    /* VSync */
    0x80082D9Cu,    /* status getter */
    0x800831B8u,    /* blocking command send */
    0x80085948u,    /* read set-up */
};

void mksf_libcd_read_start(psx_cpu *c) { psx_libcd_read_start(c, 0x80085BBCu, &read_start_layout); }

/* The read-completion wait (0x80085CBC) over the same read state: it reruns
 * the read set-up at 0x80085948 on a stalled read and finishes through
 * CdReady at 0x80082F00. */
static const psx_libcd_read_wait_layout read_wait_layout = {
    0x800ADE40u,    /* read state */
    0x80081F8Cu,    /* VSync */
    0x80085948u,    /* read set-up */
    0x80082F00u,    /* CdReady */
};

void mksf_libcd_read_wait(psx_cpu *c) { psx_libcd_read_wait(c, 0x80085CBCu, &read_wait_layout); }

/* The read set-up (0x80085948) over the same read state. It installs the data
 * callback at 0x800855FC and the sector-count callback at 0x80085874. */
static const psx_libcd_read_setup_layout read_setup_layout = {
    0x800ADE40u,    /* read state */
    0x800ADA84u,    /* third-callback enable word */
    0x80082F20u,    /* sync-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x80083364u,    /* third-callback registration */
    0x80081F8Cu,    /* VSync */
    0x80082D9Cu,    /* status getter */
    0x80082DACu,    /* saved-mode getter */
    0x80082DCCu,    /* saved-Setloc address */
    0x80082F48u,    /* plain command send */
    0x80083084u,    /* command send without a result */
    0x800834ACu,    /* position to sector */
    0x80082E44u,    /* interrupt-clear wrapper */
    0x800855FCu,    /* read data callback */
    0x80085874u,    /* sector-count callback */
};

void mksf_libcd_read_setup(psx_cpu *c) { psx_libcd_read_setup(c, 0x80085948u, &read_setup_layout); }

/* The sector-count callback (0x80085874) over the same read state. The
 * completion callback it calls at the last sector is the word at 0x800ADA80. */
static const psx_libcd_sector_count_layout sector_count_layout = {
    0x800ADE40u,    /* read state */
    0x800ADA84u,    /* third-callback enable word */
    0x800ADA80u,    /* completion callback word */
    0x80082F20u,    /* sync-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x80083364u,    /* third-callback registration */
    0x800831B8u,    /* blocking command send */
};

void mksf_libcd_sector_count(psx_cpu *c) { psx_libcd_sector_count(c, 0x80085874u, &sector_count_layout); }

/* The read data callback (0x800855FC) over the same read state and callback
 * words. It works over the DMA entries at 0x80083324 (synchronous) and
 * 0x80083344 (asynchronous), CdDataSync at 0x80083388 and the read set-up. */
static const psx_libcd_read_data_layout read_data_layout = {
    0x800ADE40u,    /* read state */
    0x800ADA84u,    /* third-callback enable word */
    0x800ADA80u,    /* completion callback word */
    0x80082F20u,    /* sync-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x80083364u,    /* third-callback registration */
    0x80081F8Cu,    /* VSync */
    0x800831B8u,    /* blocking command send */
    0x80085948u,    /* read set-up */
    0x800834ACu,    /* position to sector */
    0x80083324u,    /* synchronous sector DMA */
    0x80083344u,    /* asynchronous sector DMA */
    0x80083388u,    /* CdDataSync */
    0x80085874u,    /* sector-count callback */
};

void mksf_libcd_read_data(psx_cpu *c) { psx_libcd_read_data(c, 0x800855FCu, &read_data_layout); }

/* The sector DMA entries (0x80083324 synchronous, 0x80083344 asynchronous)
 * over the game's register-address words: the CD ports at 0x800ADDDC and
 * 0x800ADDE8, CDROM_DELAY at 0x800ADE10, COM_DELAY at 0x800ADDEC, DPCR at
 * 0x800ADE14, and DMA3's MADR, BCR and CHCR at 0x800ADE18.. */
static const psx_libcd_dma_layout dma_layout = {
    0x800ADDDCu,    /* word holding 1F801800h */
    0x800ADDE8u,    /* word holding 1F801803h */
    0x800ADE10u,    /* word holding 1F801018h */
    0x800ADDECu,    /* word holding 1F801020h */
    0x800ADE14u,    /* word holding 1F8010F0h */
    0x800ADE18u,    /* word holding 1F8010B0h */
    0x800ADE1Cu,    /* word holding 1F8010B4h */
    0x800ADE20u,    /* word holding 1F8010B8h */
};

void mksf_libcd_dma_sync(psx_cpu *c) { psx_libcd_dma_sync(c, 0x80083324u, &dma_layout); }
void mksf_libcd_dma_async(psx_cpu *c) { psx_libcd_dma_async(c, 0x80083344u, &dma_layout); }

/* The streaming start (0x80085DAC): its mode flag word is at 0x80119B70. For a
 * streaming mode it installs the sector-count callback at 0x8008618C and the
 * data wrapper at 0x80085E30, which calls the streaming handler. */
static const psx_libcd_stream_start_layout stream_start_layout = {
    0x80119B70u,    /* mode flag word */
    0x80082F48u,    /* plain command send */
    0x80083364u,    /* third-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x8008618Cu,    /* streaming sector-count callback */
    0x80085E30u,    /* streaming data wrapper */
};

void mksf_libcd_stream_start(psx_cpu *c) { psx_libcd_stream_start(c, 0x80085DACu, &stream_start_layout); }

/* The streaming set-up (0x8008627C): the ring state starts at 0x80119AF8,
 * and the caller's callback and fifth argument go at 0x8011BFE8 and
 * 0x8011BFEC. Its first arguments are stored by the helper at 0x800864BC. */
static const psx_libcd_stream_setup_layout stream_setup_layout = {
    0x80119AF8u,    /* streaming state */
    0x8011BFD8u,    /* user callback and fifth argument */
    0x800864BCu,    /* three-argument store helper */
};

void mksf_libcd_stream_setup(psx_cpu *c) { psx_libcd_stream_setup(c, 0x8008627Cu, &stream_setup_layout); }

/* The streaming ring entries (release at 0x8008630C, read at 0x800863FC)
 * over the same streaming state: its read index, flag word, ring base and
 * base index are the words at 0x80119B24.. */
static const psx_libcd_stream_ring_layout stream_ring_layout = {
    0x80119AF8u,    /* streaming state */
};

void mksf_libcd_stream_release(psx_cpu *c) { psx_libcd_stream_release(c, 0x8008630Cu, &stream_ring_layout); }
void mksf_libcd_stream_read(psx_cpu *c) { psx_libcd_stream_read(c, 0x800863FCu, &stream_ring_layout); }

/* The streaming stop (0x8008610C): the word at 0x800ADB38 selects between the
 * callback pair at 0x80087008 and 0x80086FE0 and the usual registrations.
 * Its CD port-address words are at 0x800ADE90 and 0x800ADE9C. */
static const psx_libcd_stream_stop_layout stream_stop_layout = {
    0x800ADB38u,    /* callback-pair mode word */
    0x800ADE90u,    /* word holding 1F801800h */
    0x800ADE9Cu,    /* word holding 1F801803h */
    0x8008DFFCu,    /* EnterCriticalSection */
    0x8008E00Cu,    /* ExitCriticalSection */
    0x80083364u,    /* third-callback registration */
    0x80082F34u,    /* data-callback registration */
    0x80087008u,    /* mode-selected third-callback registration */
    0x80086FE0u,    /* mode-selected data-callback store */
};

void mksf_libcd_stream_stop(psx_cpu *c) { psx_libcd_stream_stop(c, 0x8008610Cu, &stream_stop_layout); }

/* The streaming sector-count callback (0x8008618C) over the streaming state
 * at 0x80119AF8 and the copied fields and user callback at 0x8011BFD8. */
static const psx_libcd_stream_sector_count_layout stream_sector_count_layout = {
    0x80119AF8u,    /* streaming state */
    0x8011BFD8u,    /* copied fields and user callback */
};

void mksf_libcd_stream_sector_count(psx_cpu *c) {
    psx_libcd_stream_sector_count(c, 0x8008618Cu, &stream_sector_count_layout);
}

/* The streaming reset (0x800860AC) over the same streaming state. Its ring
 * entries are cleared by the helper at 0x800863BC with the saved count. */
static const psx_libcd_stream_reset_layout stream_reset_layout = {
    0x80119AF8u,    /* streaming state */
    0x800863BCu,    /* ring-entry clear helper */
};

void mksf_libcd_stream_reset(psx_cpu *c) { psx_libcd_stream_reset(c, 0x800860ACu, &stream_reset_layout); }

/* The streaming data handler (0x800864DC), reached through the data
 * wrapper at 0x80085E30: the ring state is at 0x80119AF8, the streaming
 * start's flag word at 0x80119B70, and the current entry pointer and user
 * callback words at 0x8011BFF0 and 0x8011BFEC. Its status codes land in
 * the word at 0x800ADF48, its CD and DMA port-address words are the table
 * at 0x800ADF00.., and its DMA start helper stays guest code at
 * 0x80086E24. */
static const psx_libcd_stream_handler_layout stream_handler_layout = {
    0x80119AF8u,    /* streaming state */
    0x80119B70u,    /* streaming start flag word */
    0x8011BFF0u,    /* current ring entry pointer word */
    0x8011BFECu,    /* user callback word */
    0x800ADF48u,    /* status word */
    0x800ADF00u,    /* word holding 1F801800h */
    0x800ADF08u,    /* word holding 1F801802h */
    0x800ADF0Cu,    /* word holding 1F801803h */
    0x800ADF10u,    /* first delay register word */
    0x800ADF14u,    /* second delay register word */
    0x800ADF20u,    /* CD DMA channel control word */
    0x800ADF30u,    /* DMA completion poll word */
    0x80082F00u,    /* CdReady */
    0x80086E24u,    /* DMA start helper */
    0x8008618Cu,    /* streaming sector-count callback */
};

void mksf_libcd_stream_handler(psx_cpu *c) {
    psx_libcd_stream_handler(c, 0x800864DCu, &stream_handler_layout);
}

/* The public waits at 0x80082EE0/0x80082F00/0x80083388 pass
 * (mode, result) straight to the internal bodies above them and
 * answer as they do; the entry at 0x80082E44 does the same for
 * the guest interrupt clear. */
void mksf_libcd_cd_sync(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x80083A88u, 0x80082EF0u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80082EE0u, &layout);
}

void mksf_libcd_cd_ready(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x80083D08u, 0x80082F10u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80082F00u, &layout);
}

void mksf_libcd_cd_data_sync(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x80084854u, 0x80083398u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80083388u, &layout);
}

void mksf_libcd_int_clear(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x80084464u, 0x80082E54u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80082E44u, &layout);
}

/* The internal callbacks CdInit installs at 0x80082D18/40/68 each
 * run the service stub at 0x8008DF4C with (0xF0000003, a flag). */
void mksf_libcd_cb_sync(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008DF4Cu, 0x80082D30u, 0xF0000003u, 0x20u, 0};
    psx_libetc_call_fixed(c, 0x80082D18u, &layout);
}

void mksf_libcd_cb_data(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008DF4Cu, 0x80082D58u, 0xF0000003u, 0x40u, 0};
    psx_libetc_call_fixed(c, 0x80082D40u, &layout);
}

void mksf_libcd_cb_third(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008DF4Cu, 0x80082D80u, 0xF0000003u, 0x40u, 0};
    psx_libetc_call_fixed(c, 0x80082D68u, &layout);
}

/* The third-callback registration at 0x80083364 passes
 * (3, callback) through the table forwarder at 0x800821FC. */
void mksf_libcd_third_callback(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800821FCu, 0x80083378u, 3u, 0, 0};
    psx_libetc_call_shifted(c, 0x80083364u, &layout);
}

/* The entry at 0x80082C1C records its two arguments in the
 * streaming state at 0x80119B38 and 0x80119B3C, then runs the
 * streaming reset at 0x800860AC. */
void mksf_libcd_stream_ring(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800860ACu, 0x80082C38u, 0, 0, 0x80119B38u};
    psx_libetc_call_store_pair(c, 0x80082C1Cu, &layout);
}

/* The streaming data wrapper at 0x80085E30 the streaming start
 * installs: the streaming handler, with the arguments unchanged. */
void mksf_libcd_stream_data(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x800864DCu, 0x80085E40u, 0, 0, 0};
    psx_libetc_call_plain(c, 0x80085E30u, &layout);
}

/* The name equality at 0x80084F64: the compare at 0x8008D52C
 * over 12 characters, answering whether its answer was under 1. */
void mksf_libcd_name_match(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x8008D52Cu, 0x80084F74u, 0, 0, 0, 12u};
    psx_libetc_call_arg2_bool(c, 0x80084F64u, &layout);
}

/* The streaming argument store at 0x800864BC keeps its three
 * arguments in the streaming state. */
void mksf_libcd_store_args3(psx_cpu *c) {
    static const psx_libcd_store3_layout layout = {0x80119B30u, 0x80119B0Cu, 0x80119B2Cu};
    psx_libcd_store_args3(c, 0x800864BCu, &layout);
}

void mksf_libcd_copy_words(psx_cpu *c) { psx_libcd_copy_words(c, 0x80086DF8u); }

/* The ring-entry clear at 0x800863BC works off the ring base
 * word at 0x80119B38 in the streaming state. */
void mksf_libcd_clear_entries(psx_cpu *c) {
    static const psx_libcd_entries_layout layout = {0x80119B38u};
    psx_libcd_clear_entries(c, 0x800863BCu, &layout);
}

/* The init combiner at 0x80082CDC: CD_init at 0x80084674, then
 * the volume tail at 0x80084538 when CD_init answers zero. */
void mksf_libcd_init_chain(psx_cpu *c) {
    static const psx_libcd_chain_layout layout = {0x80084674u, 0x80084538u, 0x80082CECu, 0x80082CFCu};
    psx_libcd_init_chain(c, 0x80082CDCu, &layout);
}

/* The entry at 0x8008297C: clear eight words at 0x800ADA44
 * through 0x80082BF4, zero the word the pointer at 0x800ADA40
 * names, register (3, 0x800829C8) through 0x800821CC and
 * answer 0x80082B48. */
void mksf_libcd_install_handler(psx_cpu *c) {
    static const psx_libcd_install_layout layout = {
        0x80082BF4u, 0x800ADA44u, 8u, 0x80082994u,
        0x800ADA40u, 0x800821CCu, 3u, 0x800829C8u, 0x800829B0u, 0x80082B48u};
    psx_libcd_install_handler(c, 0x8008297Cu, &layout);
}

/* The light init at 0x80084628 clears the callback and status
 * words, runs the +12 table entry, then registers the CD
 * interrupt handler (2, 0x80084BB4) through 0x800821CC. */
void mksf_libcd_init_light(psx_cpu *c) {
    static const psx_libcd_light_layout layout = {
        {0x800ADB1Cu, 0x800ADB18u, 0x800ADB28u, 0x800ADB24u},
        0x8008219Cu, 0x80084654u, 0x800821CCu, 2u, 0x80084BB4u, 0x80084664u};
    psx_libcd_init_light(c, 0x80084628u, &layout);
}

/* The CD interrupt handler's entry at 0x80084BB4 loads the word
 * at 0x800ADDDC into v0 and falls into the handler body. */
void mksf_libcd_handler_entry(psx_cpu *c) {
    static const psx_libetc_call_layout layout = {0x80084BBCu, 0, 0, 0, 0x800ADDDCu};
    psx_libetc_tail_call_loaded(c, 0x80084BB4u, &layout);
}

/* The entry at 0x8008285C: 0x100 through the pointer at
 * 0x800ADA34, a zero at 0x800ADA30, eight words cleared at
 * 0x800ADA10, (0, 0x800828B4) registered, answering 0x80082920. */
void mksf_libcd_install_set(psx_cpu *c) {
    static const psx_libcd_install_set_layout layout = {
        0x800ADA34u, 0x100u, 0x800ADA30u,
        0x8008294Cu, 0x800ADA10u, 8u, 0x8008288Cu,
        0x800821CCu, 0u, 0x800828B4u, 0x8008289Cu, 0x80082920u};
    psx_libcd_install_set(c, 0x8008285Cu, &layout);
}

/* The composed read at 0x80085588: a1 to a BCD position through
 * 0x800833A8, Setloc (command 2) through 0x80082F48, the read
 * start at 0x80085BBC in mode 0x80, and the wait at 0x80085CBC. */
/* The dispatcher at 0x800828B4 bumps the counter at
 * 0x800ADA30 and runs the eight slots at 0x800ADA10. */
void mksf_libcd_dispatch8(psx_cpu *c) {
    static const psx_libcd_dispatch_layout layout = {0x800ADA30u, 0x800ADA10u, 0x800828FCu};
    psx_libcd_dispatch8(c, 0x800828B4u, &layout);
}

void mksf_libcd_read_at(psx_cpu *c) {
    static const psx_libcd_readat_layout layout = {
        0x800833A8u, 0x800855ACu, 0x80082F48u, 0x800855BCu,
        0x80085BBCu, 0x800855CCu, 0x80085CBCu, 0x800855D8u};
    psx_libcd_read_at(c, 0x80085588u, &layout);
}

/* The counter wait at 0x80082104: spins while the dispatcher's
 * counter at 0x800ADA30 reads below a0, counting a1<<15 laps;
 * on timeout it reports the text at 0x800134C8 through
 * 0x8008D4E4, then runs the stubs at 0x8008E01C and 0x8008E04C. */
void mksf_libcd_wait_count(psx_cpu *c) {
    static const psx_libcd_waitcount_layout layout = {
        0x800ADA30u, 0x800134C8u, 0x8008D4E4u, 0x80082158u,
        0x8008E01Cu, 0x80082160u, 0x8008E04Cu, 0x8008216Cu};
    psx_libcd_wait_count(c, 0x80082104u, &layout);
}

/* The indexed swap at 0x80082B48 over the table at 0x800ADA44,
 * its control pointer at 0x800ADA40. */
void mksf_libcd_indexed_swap(psx_cpu *c) {
    static const psx_libcd_swap_layout layout = {0x800ADA44u, 0x800ADA40u};
    psx_libcd_indexed_swap(c, 0x80082B48u, &layout);
}

/* The entry search at 0x80085248 over the table at 0x8011A17C,
 * matching through 0x8008D51C. */
void mksf_libcd_entry_search(psx_cpu *c) {
    static const psx_libcd_entrysearch_layout layout = {0x8011A17Cu, 0x8008D51Cu, 0x800852A4u};
    psx_libcd_entry_search(c, 0x80085248u, &layout);
}

/* The port cycle at 0x80084464 through the port pointer words
 * at 0x800ADDDC..EC, its state at 0x800ADDF4. */
void mksf_libcd_port_cycle(psx_cpu *c) {
    static const psx_libcd_portcycle_layout layout = {
        0x800ADDDCu, 0x800ADDE8u, 0x800ADDE4u, 0x800ADDECu, 0x800ADDF4u};
    psx_libcd_port_cycle(c, 0x80084464u, &layout);
}

/* The asynchronous DMA set-up at 0x80084ABC through the
 * register-address words at 0x800ADDDC..0x800ADE20. */
void mksf_libcd_channel_kick(psx_cpu *c) {
    static const psx_libcd_kick_layout layout = {{
        0x800ADDDCu, 0x800ADDE8u, 0x800ADE10u, 0x800ADDECu,
        0x800ADE14u, 0x800ADE18u, 0x800ADE1Cu, 0x800ADE20u}};
    psx_libcd_channel_kick(c, 0x80084ABCu, &layout);
}

/* The CD interrupt handler body at 0x80084BBC: the status
 * body at 0x8008352C, the callback words at 0x800ADB1C and
 * 0x800ADB18 over the state bytes at 0x800ADDF4. */
void mksf_libcd_handler_body(psx_cpu *c) {
    static const psx_libcd_handler_layout layout = {
        0x800ADDDCu, 0x800ADDF4u, 0x8008352Cu, 0x80084BF0u,
        0x800ADB1Cu, 0x80119B48u, 0x80084C28u, 0x800ADB18u, 0x80119B40u, 0x80084C58u};
    psx_libcd_handler_body(c, 0x80084BBCu, &layout);
}

/* The synchronous DMA set-up at 0x800849BC through the same
 * register-address words. */
void mksf_libcd_channel_kick_wait(psx_cpu *c) {
    static const psx_libcd_kick_layout layout = {{
        0x800ADDDCu, 0x800ADDE8u, 0x800ADE10u, 0x800ADDECu,
        0x800ADE14u, 0x800ADE18u, 0x800ADE1Cu, 0x800ADE20u}};
    psx_libcd_channel_kick_wait(c, 0x800849BCu, &layout);
}

/* The volume init tail at 0x80084538 over the SPU base
 * through 0x800ADDF0 and the CD ports. */
void mksf_libcd_volume_tail(psx_cpu *c) {
    static const psx_libcd_voltail_layout layout = {
        0x800ADDF0u, 0x800ADDDCu, 0x800ADDE4u, 0x800ADDE8u, 0x800ADDE0u};
    psx_libcd_volume_tail(c, 0x80084538u, &layout);
}

/* The double read at 0x80085FD4 through the read start at
 * 0x80085E5C and the wait at 0x80085CBC, copying out to
 * 0x8011C090. */
void mksf_libcd_double_read(psx_cpu *c) {
    static const psx_libcd_dread_layout layout = {
        0x80085E5Cu, 0x80085FF0u, 0x80086018u, 0x80085CBCu, 0x80086000u, 0x80086028u,
        0x8011C090u};
    psx_libcd_double_read(c, 0x80085FD4u, &layout);
}
