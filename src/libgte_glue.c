/* OpenMKSF: this game's data for psyq-recomp's native libgte entries (Phase 4).
 *
 * The matrix and geometry setters need no game data: the rotation setter at 0x80087C5C
 * copies a matrix's five packed words to GTE control registers 0..4, the translation
 * setter at 0x80087C8C copies the three words at matrix+20 to control registers 5..7,
 * the geometry-offset setter at 0x80087DBC shifts its two arguments up 16 bits into
 * OFX/OFY, and the projection-plane setter at 0x80087DDC writes H.
 *
 * The square root at 0x8008767C and the vector normalize entries at 0x8008746C (long)
 * and 0x8008749C (short), through their shared body at 0x800874CC, scale by two
 * halfword tables the guest code indexes from 0x800B0000: the square-root table whose
 * zero entry the -6288 displacement names (0x800AE770) and the reciprocal-root table
 * whose zero entry the -5884 displacement names (0x800AE904).
 */
#include "runtime.h"

void mksf_libgte_set_rot_matrix(psx_cpu *c) { psx_libgte_set_rot_matrix(c, 0x80087C5Cu); }
void mksf_libgte_set_trans_matrix(psx_cpu *c) { psx_libgte_set_trans_matrix(c, 0x80087C8Cu); }
void mksf_libgte_set_geom_offset(psx_cpu *c) { psx_libgte_set_geom_offset(c, 0x80087DBCu); }
void mksf_libgte_set_geom_screen(psx_cpu *c) { psx_libgte_set_geom_screen(c, 0x80087DDCu); }

static const psx_libgte_tables_layout tables_layout = {
    0x800AE770u,    /* square-root table */
    0x800AE904u,    /* reciprocal-root table */
};

void mksf_libgte_square_root0(psx_cpu *c) { psx_libgte_square_root0(c, 0x8008767Cu, &tables_layout); }
void mksf_libgte_normalize_long(psx_cpu *c) { psx_libgte_normalize_long(c, 0x8008746Cu, &tables_layout); }
void mksf_libgte_normalize_short(psx_cpu *c) { psx_libgte_normalize_short(c, 0x8008749Cu, &tables_layout); }
void mksf_libgte_normalize_regs(psx_cpu *c) { psx_libgte_normalize_regs(c, 0x800874CCu, &tables_layout); }

/* The one-vertex perspective entry at 0x80087DEC and the apply-matrix entry at
 * 0x80087E1C: branch-free wrappers that load V0 from a0, run one GTE command
 * (RTPS, or MVMVA with the rotation matrix and translation) and store the
 * results and flags through the other argument registers. No game data. */
void mksf_libgte_rot_trans_pers(psx_cpu *c) { psx_libgte_rot_trans_pers(c, 0x80087DECu); }
void mksf_libgte_apply_rot_trans(psx_cpu *c) { psx_libgte_apply_rot_trans(c, 0x80087E1Cu); }

/* The depth-queue setters at 0x80087DA4 (DQA) and 0x80087DB0 (DQB), the depth
 * FIFO reader at 0x80088D8C, and retail's long-in/short-out normalize at
 * 0x80087458, which loads three words and jumps into the short form's tail —
 * the same split of charges (17, 3, 9) as the 1999 copy. */
void mksf_libgte_set_depth_a(psx_cpu *c) { psx_libgte_set_depth_a(c, 0x80087DA4u); }
void mksf_libgte_set_depth_b(psx_cpu *c) { psx_libgte_set_depth_b(c, 0x80087DB0u); }
void mksf_libgte_store_depths(psx_cpu *c) { psx_libgte_store_depths(c, 0x80088D8Cu); }
void mksf_libgte_normalize_long_to_short(psx_cpu *c) {
    psx_libgte_normalize_long_to_short(c, 0x80087458u, &tables_layout);
}

/* The matrix getter at 0x8008798C (control registers 0..7 out to a0) and the
 * given-matrix apply at 0x80087BFC (a0's matrix installed, a1's vector
 * multiplied with no translation, halfword results to a2). */
void mksf_libgte_get_matrix(psx_cpu *c) { psx_libgte_get_matrix(c, 0x8008798Cu); }
void mksf_libgte_apply_matrix_short(psx_cpu *c) { psx_libgte_apply_matrix_short(c, 0x80087BFCu); }

/* The scaled square root at 0x8008733C (same table as the plain one) and the
 * geometry init at 0x800872B4, which parks its return address at 0x800AE760
 * while it runs the set-up helper at 0x8008945C. */
void mksf_libgte_square_root_scaled(psx_cpu *c) {
    psx_libgte_square_root_scaled(c, 0x8008733Cu, &tables_layout);
}

static const psx_libgte_init_layout init_layout = {
    0x800AE760u,    /* parked return address */
    0x8008945Cu,    /* set-up helper */
};

void mksf_libgte_init_geom(psx_cpu *c) { psx_libgte_init_geom(c, 0x800872B4u, &init_layout); }

/* The matrix composition at 0x800879DC: a0's rotation matrix times a1's,
 * packed back over a0's rotation words. */
void mksf_libgte_mul_matrix(psx_cpu *c) { psx_libgte_mul_matrix(c, 0x800879DCu); }
void mksf_libgte_mul_matrix_into_second(psx_cpu *c) {
    psx_libgte_mul_matrix_into_second(c, 0x80087AECu);
}
void mksf_libgte_mul_matrix_into_third(psx_cpu *c) {
    psx_libgte_mul_matrix_into_third(c, 0x8008771Cu);
}

/* The long-vector apply at 0x8008782C: a0's matrix over a1's three long
 * components (split 15/15 around two MVMVAs), long results to a2. */
void mksf_libgte_apply_matrix_long(psx_cpu *c) { psx_libgte_apply_matrix_long(c, 0x8008782Cu); }

/* The depth-range setup at 0x8008719C, installing through the DQA and DQB
 * setters at 0x80087DA4 and 0x80087DB0. */
static const psx_libgte_depth_range_layout depth_range_layout = {
    0x80087DA4u,    /* DQA setter */
    0x80087DB0u,    /* DQB setter */
};

void mksf_libgte_set_depth_range(psx_cpu *c) {
    psx_libgte_set_depth_range(c, 0x8008719Cu, &depth_range_layout);
}

/* The rotation-matrix builder at 0x80087E4C reads its packed sine/cosine
 * table at 0x800AEA90. */
static const psx_libgte_trig_layout trig_layout = {
    0x800AEA90u,    /* packed sine/cosine words */
};

void mksf_libgte_rot_matrix(psx_cpu *c) { psx_libgte_rot_matrix(c, 0x80087E4Cu, &trig_layout); }
void mksf_libgte_rot_matrix_first(psx_cpu *c) {
    psx_libgte_rot_matrix_first(c, 0x8008836Cu, &trig_layout);
}
void mksf_libgte_rot_matrix_first_neg(psx_cpu *c) {
    psx_libgte_rot_matrix_first_neg(c, 0x800880DCu, &trig_layout);
}
void mksf_libgte_rot_matrix_gte_second_neg(psx_cpu *c) {
    psx_libgte_rot_matrix_gte_second_neg(c, 0x800885FCu, &trig_layout);
}
void mksf_libgte_rot_matrix_gte_second(psx_cpu *c) {
    psx_libgte_rot_matrix_gte_second(c, 0x800887FCu, &trig_layout);
}
void mksf_libgte_rot_matrix_gte_first_neg(psx_cpu *c) {
    psx_libgte_rot_matrix_gte_first_neg(c, 0x80088A0Cu, &trig_layout);
}
void mksf_libgte_rot_trans_pers4(psx_cpu *c) { psx_libgte_rot_trans_pers4(c, 0x80088DACu); }

/* The arctangent at 0x800892DC reads its halfword table at 0x800B2A90. */
static const psx_libgte_atan_layout atan_layout = {
    0x800B2A90u,    /* first-quadrant angles by scaled ratio */
};

void mksf_libgte_arctan(psx_cpu *c) { psx_libgte_arctan(c, 0x800892DCu, &atan_layout); }
void mksf_libgte_subdiv_packet(psx_cpu *c) { psx_libgte_subdiv_packet(c, 0x80089284u); }
void mksf_libgte_subdiv_quad(psx_cpu *c) { psx_libgte_subdiv_quad(c, 0x80088E64u); }

/* The wrapper at 0x80088C0C runs the four-vertex transform, the depth FIFO
 * reader and the subdivision at their own addresses. */
static const psx_libgte_subdiv_layout subdiv_layout = {
    0x80088DACu,    /* four-vertex transform */
    0x80088D8Cu,    /* depth FIFO reader */
    0x80088E64u,    /* quad subdivision */
};

void mksf_libgte_subdiv_transform(psx_cpu *c) {
    psx_libgte_subdiv_transform(c, 0x80088C0Cu, &subdiv_layout);
}

/* The May 1999 build's copies of the same entries, matched by their shapes in its
 * generated code: the geometry setters at 0x80069B2C and 0x80069B4C are retail's six-
 * and three-cycle bodies, the square root at 0x800694DC scales by the table its -580
 * displacement names (0x8008FDBC), and the normalize entries at 0x800692CC (long),
 * 0x800692FC (short) and the extra long-in/short-out at 0x800692B8 share the body at
 * 0x8006932C with its table at 0x8008FF50 (the -176 displacement). This build has no
 * plain rotation/translation setters as separate entries: the functions that write
 * control registers 0..4 all do further work. */
void mksf_p1999_libgte_set_geom_offset(psx_cpu *c) { psx_libgte_set_geom_offset(c, 0x80069B2Cu); }
void mksf_p1999_libgte_set_geom_screen(psx_cpu *c) { psx_libgte_set_geom_screen(c, 0x80069B4Cu); }

static const psx_libgte_tables_layout p1999_tables_layout = {
    0x8008FDBCu,    /* square-root table */
    0x8008FF50u,    /* reciprocal-root table */
};

void mksf_p1999_libgte_square_root0(psx_cpu *c) {
    psx_libgte_square_root0(c, 0x800694DCu, &p1999_tables_layout);
}
void mksf_p1999_libgte_normalize_long(psx_cpu *c) {
    psx_libgte_normalize_long(c, 0x800692CCu, &p1999_tables_layout);
}
void mksf_p1999_libgte_normalize_short(psx_cpu *c) {
    psx_libgte_normalize_short(c, 0x800692FCu, &p1999_tables_layout);
}
void mksf_p1999_libgte_normalize_long_to_short(psx_cpu *c) {
    psx_libgte_normalize_long_to_short(c, 0x800692B8u, &p1999_tables_layout);
}

/* The signed-angle wrapper at 0x8008702C: the magnitude body at
 * 0x80087068 over a0 to 12 bits, the answer negated for a
 * negative angle. */
void mksf_libgte_sine_abs(psx_cpu *c) {
    static const psx_libetc_abs_layout layout = {0x80087068u, 0x80087040u, 0x80087054u};
    psx_libetc_call_abs12(c, 0x8008702Cu, &layout);
}

/* The quadrant sine at 0x80087068 over its quarter-wave table
 * at 0x800ADF50 (signed halfwords by index). */
void mksf_libgte_sine_quadrant(psx_cpu *c) {
    static const psx_libgte_sine_layout layout = {0x800ADF50u};
    psx_libgte_sine_quadrant(c, 0x80087068u, &layout);
}

/* The quadrant cosine at 0x800870FC over the same table. */
void mksf_libgte_cosine_quadrant(psx_cpu *c) {
    static const psx_libgte_sine_layout layout = {0x800ADF50u};
    psx_libgte_cosine_quadrant(c, 0x800870FCu, &layout);
}
