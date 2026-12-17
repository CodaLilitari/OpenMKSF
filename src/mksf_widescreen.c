/* OpenMKSF: clean-room 16:9 widescreen frustum widening for US retail and p1999 (Phase 4).
 *
 * When psyq-recomp's GTE widescreen projection is enabled (--widescreen / F3 -> 16:9-wide),
 * RTPS/RTPT scales projected X around OFX by num/den (3/4 for 16:9), expanding horizontal FOV
 * by +33.3%. Without widening the game's own sphere-frustum cullers and portal limits, BSP nodes
 * and characters near the new outer 16:9 edges would pop out early.
 *
 * When widescreen is OFF (num == den), every override executes the exact original 4:3 thresholds
 * and exact cycle charges, keeping all 7 pinned regression runs bit-exact.
 */
#include <stdint.h>

#include "devices.h"

/* Exact US retail .sdata portal/object frustum limits (gp = 0x800B43CC, offsets 524/528/540/544). */
#define US_GP         0x800B43CCu
#define US_FRUSTUM_R  0x800B45D8u   /* +262144 (+256 * 1024) */
#define US_FRUSTUM_L  0x800B45DCu   /* -262144 (-256 * 1024) */
#define US_FRUSTUM_IR 0x800B45E8u   /* inner +262144 */
#define US_FRUSTUM_IL 0x800B45ECu   /* inner -262144 */
#define US_FRUSTUM_43 262144

static int last_ws_num = 1;
static int last_ws_den = 1;

void mksf_widescreen_reset(void) {
    last_ws_num = 1;
    last_ws_den = 1;
}

/* Sync US .sdata portal frustum bounds whenever widescreen ratio changes (including live F3 toggles). */
void mksf_widescreen_on_frame(psx_cpu *c) {
    int num = 1, den = 1;
    psx_gte_get_widescreen(&num, &den);
    if (num == last_ws_num && den == last_ws_den) return;
    if (c->r[28] != US_GP) return; /* only US retail has this .sdata portal frustum block */
    int32_t lim = (num != den) ? (int32_t)(((int64_t)US_FRUSTUM_43 * den + num - 1) / num)
                               : (int32_t)US_FRUSTUM_43;
    psx_sw(c, US_FRUSTUM_R,  (uint32_t)lim,  0);
    psx_sw(c, US_FRUSTUM_L,  (uint32_t)-lim, 0);
    psx_sw(c, US_FRUSTUM_IR, (uint32_t)lim,  0);
    psx_sw(c, US_FRUSTUM_IL, (uint32_t)-lim, 0);
    last_ws_num = num;
    last_ws_den = den;
}

static int32_t scale_limit(int32_t base) {
    int num = 1, den = 1;
    psx_gte_get_widescreen(&num, &den);
    if (num == den) return base;
    int64_t mag = base < 0 ? -(int64_t)base : (int64_t)base;
    int64_t widened = (mag * den + num - 1) / num;
    return base < 0 ? (int32_t)-widened : (int32_t)widened;
}

/* Shared sphere-outside-frustum test: US 0x800196E8 and p1999 0x80017CD8.
 * Returns 1 if sphere (vx, vy, vz, r) is completely outside the view frustum, 0 otherwise. */
static uint32_t cull_view_body(psx_cpu *c, int32_t vx, int32_t vy, int32_t vz, int32_t r,
                               int32_t far_limit, int32_t base_x_hi, int32_t base_x_lo) {
    c->cycles += 9;
    int32_t z_near = vz + r;
    if (z_near <= 0) {
        c->cycles += 2;
        return 1u;
    }
    c->cycles += 39 + 3 + 16;
    int32_t inv_z = 0x10000 / z_near;
    int32_t hx = vx >> 1;
    int32_t hy = vy >> 1;
    if (vz - r >= far_limit) {
        c->cycles += 3;
        return 1u;
    }
    int32_t x_hi = scale_limit(base_x_hi);
    int32_t x_lo = psx_gte_widescreen_enabled() ? -x_hi : base_x_lo;

    c->cycles += 16;
    if ((int32_t)((int64_t)(hx - r) * inv_z) > x_hi) { c->cycles += 3; return 1u; }
    c->cycles += 15;
    if ((int32_t)((int64_t)(hx + r) * inv_z) < x_lo) { c->cycles += 3; return 1u; }
    c->cycles += 14;
    if ((int32_t)((int64_t)(hy - r) * inv_z) > 0x08200) { c->cycles += 3; return 1u; }
    c->cycles += 15;
    if ((int32_t)((int64_t)(hy + r) * inv_z) < -0x08200) { c->cycles += 3; return 1u; }
    c->cycles += 2;
    return 0u;
}

/* Shared sphere-vs-frustum classifier: US 0x800197CC and p1999 0x80017DBC.
 * Returns 0 = outside, 1 = intersecting frustum boundary, 2 = completely inside. */
static uint32_t classify_view_body(psx_cpu *c, int32_t vx, int32_t vy, int32_t vz, int32_t r,
                                   int32_t far_limit, int32_t cull_hi, int32_t cull_lo,
                                   int32_t base_hi, int32_t base_lo) {
    c->cycles += 10;
    uint32_t outside = cull_view_body(c, vx, vy, vz, r, far_limit, cull_hi, cull_lo);
    c->cycles += 2;
    if (outside) { c->cycles += 17; return 0u; }

    c->cycles += 9;
    int32_t zn = vz - r;
    if (zn <= 0) { c->cycles += 18; return 1u; }
    c->cycles += 3;
    if (vz + r >= far_limit) { c->cycles += 17; return 1u; }

    int32_t lim_hi = scale_limit(base_hi - 1) + 1;
    int32_t lim_lo = psx_gte_widescreen_enabled() ? -(lim_hi - 1) : base_lo;

    c->cycles += 46 + 3 + 5;
    if ((int32_t)((uint32_t)(vx + r) << 12) / zn >= lim_hi) { c->cycles += 18; return 1u; }
    c->cycles += 39 + 3 + 5;
    if ((int32_t)((uint32_t)(vx - r) << 12) / zn < lim_lo) { c->cycles += 17; return 1u; }
    c->cycles += 46 + 3 + 5;
    if ((int32_t)((uint32_t)(vy + r) << 12) / zn >= 2081) { c->cycles += 18; return 1u; }
    c->cycles += 39 + 3 + 5;
    if ((int32_t)((uint32_t)(vy - r) << 12) / zn < -2080) { c->cycles += 17; return 1u; }

    c->cycles += 17;
    return 2u;
}

/* ---- US retail (SLUS_008.24) overrides -------------------------------------------------------- */
void mksf_frustum_cull_view(psx_cpu *c) {
    uint32_t vec = c->r[4];
    int32_t r = (int32_t)c->r[5];
    int32_t vx = (int32_t)psx_lw(c, vec + 0u, 0x80019734u);
    int32_t vy = (int32_t)psx_lw(c, vec + 4u, 0x80019738u);
    int32_t vz = (int32_t)psx_lw(c, vec + 8u, 0x800196E8u);
    c->r[2] = cull_view_body(c, vx, vy, vz, r, 3073, 0x10A00, -0x10A00);
}

void mksf_frustum_classify_view(psx_cpu *c) {
    uint32_t vec = c->r[4];
    int32_t r = (int32_t)c->r[5];
    int32_t vx = (int32_t)psx_lw(c, vec + 0u, 0x80019810u);
    int32_t vy = (int32_t)psx_lw(c, vec + 4u, 0x8001989Cu);
    int32_t vz = (int32_t)psx_lw(c, vec + 8u, 0x800197F0u);
    c->r[2] = classify_view_body(c, vx, vy, vz, r, 3073, 0x10A00, -0x10A00, 4257, -4256);
}

void mksf_frustum_classify_world(psx_cpu *c) {
    uint32_t svec = c->r[4];
    int32_t r = (int32_t)c->r[5];
    c->cycles += 35;
    gte_write_data(c, 0, psx_lw(c, svec + 0u, 0x80019950u));
    gte_write_data(c, 1, psx_lw(c, svec + 4u, 0x80019954u));
    gte_command(c, 0x0480012u, 0x80019960u);
    int32_t vx = (int32_t)gte_read_data(c, 25);
    int32_t vy = (int32_t)gte_read_data(c, 26);
    int32_t vz = (int32_t)gte_read_data(c, 27);

    uint32_t outside = cull_view_body(c, vx, vy, vz, r, 3073, 0x10A00, -0x10A00);
    c->cycles += 2;
    if (outside) { c->cycles += 12; c->r[2] = 0u; return; }

    c->cycles += 10;
    int32_t zn = vz - r;
    if (zn >= 3073) { c->cycles += 12; c->r[2] = 0u; return; }
    c->cycles += 2;
    if (zn <= 0) { c->cycles += 12; c->r[2] = 1u; return; }
    c->cycles += 4;
    if (vz + r >= 3073) { c->cycles += 12; c->r[2] = 1u; return; }

    int32_t lim_hi = scale_limit(4256) + 1;
    int32_t lim_lo = -(lim_hi - 1);

    c->cycles += 46 + 3 + 5;
    if ((int32_t)((uint32_t)(vx + r) << 12) / zn >= lim_hi) { c->cycles += 13; c->r[2] = 1u; return; }
    c->cycles += 39 + 3 + 5;
    if ((int32_t)((uint32_t)(vx - r) << 12) / zn < lim_lo) { c->cycles += 12; c->r[2] = 1u; return; }
    c->cycles += 46 + 3 + 5;
    if ((int32_t)((uint32_t)(vy + r) << 12) / zn >= 2081) { c->cycles += 13; c->r[2] = 1u; return; }
    c->cycles += 39 + 3 + 5;
    if ((int32_t)((uint32_t)(vy - r) << 12) / zn < -2080) { c->cycles += 12; c->r[2] = 1u; return; }

    c->cycles += 12;
    c->r[2] = 2u;
}

/* ---- May 11, 1999 prototype (p1999 PSX.EXE) overrides ----------------------------------------- */
void mksf_p1999_frustum_cull_view(psx_cpu *c) {
    uint32_t vec = c->r[4];
    int32_t r = (int32_t)c->r[5];
    int32_t vx = (int32_t)psx_lw(c, vec + 0u, 0x80017D24u);
    int32_t vy = (int32_t)psx_lw(c, vec + 4u, 0x80017D28u);
    int32_t vz = (int32_t)psx_lw(c, vec + 8u, 0x80017CD8u);
    /* Prototype 4:3 baseline used asymmetric -0xF600 (0xFFFF0A00) on the left edge; preserve when off. */
    c->r[2] = cull_view_body(c, vx, vy, vz, r, 5121, 0x10A00, -0x0F600);
}

void mksf_p1999_frustum_classify_view(psx_cpu *c) {
    uint32_t vec = c->r[4];
    int32_t r = (int32_t)c->r[5];
    int32_t vx = (int32_t)psx_lw(c, vec + 0u, 0x80017E00u);
    int32_t vy = (int32_t)psx_lw(c, vec + 4u, 0x80017E8Cu);
    int32_t vz = (int32_t)psx_lw(c, vec + 8u, 0x80017DE0u);
    c->r[2] = classify_view_body(c, vx, vy, vz, r, 5121, 0x10A00, -0x0F600, 4257, -3936);
}
