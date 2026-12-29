/* OpenMKSF: clean-room 16:9 widescreen frustum widening for the prototype. Retail's is in added/widescreen.c.
 *
 * When psyq-recomp's GTE widescreen projection is enabled (--widescreen / F3 -> 16:9-wide),
 * RTPS/RTPT scales projected X around OFX by num/den (3/4 for 16:9), expanding horizontal FOV
 * by +33.3%. Without widening the game's own sphere-frustum cullers and portal limits, BSP nodes
 * and characters near the new outer 16:9 edges would pop out early.
 *
 * When widescreen is OFF (num == den), every override executes the exact original 4:3 thresholds
 * and exact cycle charges.
 */
#include <stdint.h>

#include "devices.h"

static int32_t scale_limit(int32_t base) {
    int num = 1, den = 1;
    psx_gte_get_widescreen(&num, &den);
    if (num == den) return base;
    int64_t mag = base < 0 ? -(int64_t)base : (int64_t)base;
    int64_t widened = (mag * den + num - 1) / num;
    return base < 0 ? (int32_t)-widened : (int32_t)widened;
}

/* Shared sphere-outside-frustum test: p1999 0x80017CD8.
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

/* Shared sphere-vs-frustum classifier: p1999 0x80017DBC.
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
