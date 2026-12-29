/* The library functions the game calls that need no device, in C. What they do is in the toolkit (psyq-recomp's runtime/psyq.h),
 * where every game can use it. Here they get the names and the types that library.h has for them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "disc_streams.h"
#include "library.h"

#include "psyq.h"

/* The same structures under the toolkit's names, and the three numbers of a short vector */
#define VECTOR(p) ((psyq_vector *)(p))
#define MATRIX(p) ((psyq_matrix *)(p))
#define THREE(p) ((int16_t *)(p))
_Static_assert(sizeof(struct vector) == sizeof(psyq_vector) && sizeof(struct matrix) == sizeof(psyq_matrix), "vectors and matrices");
_Static_assert(sizeof(struct draw_env) == sizeof(psyq_draw_env) && sizeof(struct disp_env) == sizeof(psyq_disp_env), "settings");

/* ---- numbers and points ------------------------------------------------------------------------------------------------ */

int32_t rsin(int32_t angle) { return psyq_rsin(angle); }
int32_t rcos(int32_t angle) { return psyq_rcos(angle); }
int32_t ratan2(int32_t y, int32_t x) { return psyq_ratan2(y, x); }
int32_t SquareRoot0(int32_t of) { return psyq_square_root0(of); }
int32_t SquareRoot12(int32_t of) { return psyq_square_root12(of); }

int32_t VectorNormal(const struct vector *v, struct vector *result) { return psyq_vector_normal(VECTOR(v), VECTOR(result)); }
int32_t VectorNormalS(const struct vector *v, struct short_vector *result) { return psyq_vector_normal_s(VECTOR(v), THREE(result)); }
int32_t VectorNormalSS(const struct short_vector *v, struct short_vector *result) { return psyq_vector_normal_ss(THREE(v), THREE(result)); }

void RotMatrix(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix(THREE(angles), MATRIX(result)); }
void RotMatrixYXZ(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix_yxz(THREE(angles), MATRIX(result)); }
void RotMatrixZXY(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix_zxy(THREE(angles), MATRIX(result)); }
void RotMatrix_gte(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix_gte(THREE(angles), MATRIX(result)); }
void RotMatrixYXZ_gte(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix_yxz_gte(THREE(angles), MATRIX(result)); }
void RotMatrixZYX_gte(const struct short_vector *angles, struct matrix *result) { psyq_rot_matrix_zyx_gte(THREE(angles), MATRIX(result)); }

void MulMatrix(struct matrix *a, const struct matrix *b) { psyq_mul_matrix(MATRIX(a), MATRIX(b)); }
void MulMatrix2(const struct matrix *a, struct matrix *b) { psyq_mul_matrix2(MATRIX(a), MATRIX(b)); }
void MulMatrix0(const struct matrix *a, const struct matrix *b, struct matrix *result) { psyq_mul_matrix0(MATRIX(a), MATRIX(b), MATRIX(result)); }
void ApplyMatrixSV(const struct matrix *m, const struct short_vector *v, struct short_vector *result) { psyq_apply_matrix_sv(MATRIX(m), THREE(v), THREE(result)); }
void ApplyMatrixLV(const struct matrix *m, const struct vector *v, struct vector *result) { psyq_apply_matrix_lv(MATRIX(m), VECTOR(v), VECTOR(result)); }

/* ---- the GTE ----------------------------------------------------------------------------------------------------------- */

void InitGeom(void) { psyq_init_geom(); }
void SetFogNearFar(int32_t near, int32_t far, int32_t distance) { psyq_set_fog_near_far(near, far, distance); }
void SetRotMatrix(const struct matrix *m) { psyq_set_rot_matrix(MATRIX(m)); }
void SetTransMatrix(const struct matrix *m) { psyq_set_trans_matrix(MATRIX(m)); }
void ReadRotMatrix(struct matrix *result) { psyq_read_rot_matrix(MATRIX(result)); }
void SetGeomOffset(int32_t x, int32_t y) { psyq_set_geom_offset(x, y); }
void SetGeomScreen(int32_t distance) { psyq_set_geom_screen(distance); }
int32_t RotTransPers(const struct short_vector *v, uint32_t *place, int32_t *depth_cue, int32_t *flags) { return psyq_rot_trans_pers(THREE(v), place, depth_cue, flags); }
void RotTrans(const struct short_vector *v, struct vector *result, int32_t *flags) { psyq_rot_trans(THREE(v), VECTOR(result), flags); }

/* What the library keeps in the room while it works, behind the three numbers that it is given, C has in variables. The game asks
 * for 1 or 3 times. With 0, or with more than 5, the library writes behind its room. */
CHECK_ONLY_WITH(DivideF4, "g_quad_divider.times=1", "g_quad_divider.width=512", "g_quad_divider.height=240")
CHECK_ONLY_WITH(DivideF4, "g_quad_divider.times=3", "g_quad_divider.width=512", "g_quad_divider.height=240")
CHECK_ONLY_WITH(DivideF4, "g_quad_divider.times=5", "g_quad_divider.width=320", "g_quad_divider.height=200")
ref DivideF4(const struct short_vector *a, const struct short_vector *b, const struct short_vector *c, const struct short_vector *d, const uint32_t *color, ref packets, ref order, ref room) {
    const int16_t *const corners[4] = {THREE(a), THREE(b), THREE(c), THREE(d)};
    const int32_t *how = AT(const int32_t, room);
    return ADDRESS(psyq_divide_f4(corners, *color, AT(uint32_t, packets), AT(uint32_t, order), how[0], how[1], how[2]));
}

/* ---- pictures ------------------------------------------------------------------------------------------------------------ */

/* The game never calls SetVideoMode, so its picture is one for American televisions. */
void SetDefDrawEnv(struct draw_env *env, int32_t x, int32_t y, int32_t w, int32_t h) { psyq_set_def_draw_env((psyq_draw_env *)env, x, y, w, h, 0); }
void SetDefDispEnv(struct disp_env *env, int32_t x, int32_t y, int32_t w, int32_t h) { psyq_set_def_disp_env((psyq_disp_env *)env, x, y, w, h); }

/* The library goes by what its ResetGraph has written down: 1024 by 512 points of video memory. The native one did not always. */
CHECK_ONLY_WITH(SetDrawArea, "0x800b3e90=0x102", "0x800b3e94=0x2000400")
void SetDrawArea(struct draw_mode *packet, const struct rect *area) { psyq_set_draw_area(packet, (const psyq_rect *)area); }
void SetDrawOffset(struct draw_mode *packet, const int16_t offset[2]) { psyq_set_draw_offset(packet, offset); }
void SetDrawTPage(struct draw_mode *packet, int32_t draw_shown, int32_t dither, uint32_t texture_page) { psyq_set_draw_tpage(packet, draw_shown, dither, texture_page); }
uint32_t GetTPage(int32_t colors, int32_t blending, int32_t x, int32_t y) { return psyq_get_tpage(colors, blending, x, y); }
uint32_t GetClut(int32_t x, int32_t y) { return psyq_get_clut(x, y); }

void SetSemiTrans(struct poly_f3 *packet, int32_t on) { psyq_set_semi_trans(packet, on); }
void SetPolyFT3(struct poly_ft3 *packet) { psyq_set_poly_ft3(packet); }
void SetPolyF4(struct poly_f4 *packet) { psyq_set_poly_f4(packet); }
void SetPolyFT4(struct poly_ft4 *packet) { psyq_set_poly_ft4(packet); }
void SetPolyG4(struct poly_g4 *packet) { psyq_set_poly_g4(packet); }
void SetLineF2(struct line_f2 *packet) { psyq_set_line_f2(packet); }
void SetLineG2(struct line_g2 *packet) { psyq_set_line_g2(packet); }
void SetLineF3(struct line_f3 *packet) { psyq_set_line_f3(packet); }

/* Text for the makers of a game, which these write into the picture once a font has been loaded and a place for it opened. This
 * game does neither (nothing calls the library's FntLoad and FntOpen), so nothing of it ever shows: the first answers that there
 * is no such place, and the other has nothing to draw. */
int32_t FntPrint(const char *format, uint32_t a, uint32_t b, uint32_t c) { (void)format, (void)a, (void)b, (void)c; return -1; }
void FntFlush(int32_t stream) { (void)stream; }

/* ---- movies -------------------------------------------------------------------------------------------------------------- */

void DecDCTvlc(ref frame, REF(uint32_t) codes) { psyq_dec_dct_vlc(AT(const uint16_t, frame), AT(uint16_t, codes)); }

/* ---- the BIOS ------------------------------------------------------------------------------------------------------------ */

int32_t EnterCriticalSection(void) { return psyq_enter_critical_section(); }
void ExitCriticalSection(void) { psyq_exit_critical_section(); }

/* ---- sound --------------------------------------------------------------------------------------------------------------- */

void SpuInit(void) { _SpuInit(0); }
int32_t SpuInitMalloc(int32_t blocks, ref list) { return psyq_spu_init_malloc(blocks, AT(uint32_t, list)); }
int32_t SpuSetTransferMode(int32_t mode) { return psyq_spu_set_transfer_mode(mode); }

/* The library closes the event that its SpuInit has opened for the end of a transfer, and forgets the functions that wait for it.
 * The runtime's SpuInit opens none: a transfer is over as soon as it is asked for. */
void SpuQuit(void) {}
