/* OpenMKSF: clean-room direct mouse aiming & sniper zoom glue for US retail and p1999 (Phase 4).
 *
 * Driven per vblank via psx_game_frame_hook (zero guest RAM writes when --mouse is off).
 *
 * Verified guest addresses:
 *   US retail (SLUS_008.24, gp = 0x800B43CC):
 *     - 0x800B4EB0: camera mode (4 = first-person look / gun aim / sniper zoom, 1 = third-person)
 *     - gp + 3764 (0x800B5280): max sniper zoom distance
 *     - gp + 3768 (0x800B5284): zoom sensitivity divisor (4096 = 1x, scales linearly with zoom)
 *     - gp + 3776 (0x800B528C): enter-look transition timer (>= 14 = active aiming)
 *     - gp + 3780 / 3784: yaw / pitch stick inertia velocities
 *     - gp + 3812 / 3816: first-person yaw (0..4095) and pitch (clamped [-568, +685])
 *     - gp + 3832: target sniper zoom (clamped [200, max_zoom])
 *     - 0x800B5248: player pointer; *(player + 8) = transform object; *(int16_t*)(obj + 122) = rot_y
 *
 *   May 11, 1999 prototype (PSX.EXE, gp = 0x800959B8):
 *     - 0x80095F58: camera mode (4 = first-person look / sniper zoom, 1 = third-person)
 *     - gp + 2408 (0x80096320): max sniper zoom distance
 *     - gp + 2416 (0x80096328): zoom sensitivity divisor (4096 = 1x)
 *     - gp + 2428 (0x80096334): enter-look transition timer (>= 14 = active aiming)
 *     - gp + 2432 / 2436: yaw / pitch stick inertia velocities
 *     - gp + 2460 / 2464: first-person yaw (0..4095) and pitch (clamped [-600, +700])
 *     - gp + 2476: target sniper zoom (clamped [200, max_zoom])
 *     - 0x80096300: player pointer; *(player + 8) = transform object; *(int16_t*)(obj + 114) = rot_y
 */
#include <stdint.h>

#include "devices.h"

typedef struct aim_layout {
    uint32_t gp;
    uint32_t mode_addr;
    uint32_t max_zoom_off;
    uint32_t zoom_div_off;
    uint32_t timer_off;
    uint32_t yaw_vel_off;
    uint32_t pitch_vel_off;
    uint32_t yaw_off;
    uint32_t pitch_off;
    uint32_t zoom_target_off;
    int32_t pitch_min, pitch_max;
    uint32_t player_ptr_addr;
    uint32_t obj_rot_y_off;
} aim_layout;

static const aim_layout us_aim = {
    0x800B43CCu, 0x800B4EB0u,
    3764u, 3768u, 3776u, 3780u, 3784u, 3812u, 3816u, 3832u,
    -568, 685,
    0x800B5248u, 122u,
};

static const aim_layout p1999_aim = {
    0x800959B8u, 0x80095F58u,
    2408u, 2416u, 2428u, 2432u, 2436u, 2460u, 2464u, 2476u,
    -600, 700,
    0x80096300u, 114u,
};

static float frac_yaw;
static float frac_pitch;

void mksf_aim_reset(void) {
    frac_yaw = 0.0f;
    frac_pitch = 0.0f;
    if (psx_mouse_is_enabled()) psx_mouse_game_handled = 1;
}

static int valid_kseg0(uint32_t addr) {
    return addr >= 0x80010000u && addr < 0x801FFF00u && (addr & 3u) == 0u;
}

void mksf_aim_on_frame(psx_cpu *c) {
    if (!psx_mouse_is_enabled()) return;
    psx_mouse_game_handled = 1;

    psx_mouse_delta md;
    psx_mouse_consume(&md);
    if (!md.captured) return;

    const aim_layout *L = NULL;
    if (c->r[28] == us_aim.gp) L = &us_aim;
    else if (c->r[28] == p1999_aim.gp) L = &p1999_aim;
    else return;

    uint32_t gp = L->gp;
    uint32_t cam_mode = psx_lw(c, L->mode_addr, 0);
    int32_t timer = (int32_t)psx_lw(c, gp + L->timer_off, 0);

    if (cam_mode == 4u && timer >= 14) {
        /* Mode 1: First-person Look / Gun Aim / Sniper Zoom — raw zero-inertia mouse look. */
        if (md.dx != 0.0f || md.dy != 0.0f) {
            int32_t zoom_scale = (int32_t)psx_lw(c, gp + L->zoom_div_off, 0);
            float zoom_div = (zoom_scale > 1024) ? ((float)zoom_scale / 4096.0f) : 1.0f;
            /* Base scale: ~2.0 PS1 angle units/px (~0.175 deg/px) at 1x zoom, scaling down with zoom. */
            float rate = (2.0f * psx_mouse_sensitivity()) / zoom_div;
            frac_yaw += md.dx * rate;
            /* Moving mouse UP (md.dy < 0) tilts camera UP (+pitch in GTE Y-down space). */
            float py_sign = psx_mouse_invert_y() ? 1.0f : -1.0f;
            frac_pitch += md.dy * rate * py_sign;

            int32_t dyaw = (int32_t)frac_yaw;
            int32_t dpitch = (int32_t)frac_pitch;
            frac_yaw -= (float)dyaw;
            frac_pitch -= (float)dpitch;

            if (dyaw != 0) {
                int32_t yaw = (int32_t)psx_lw(c, gp + L->yaw_off, 0);
                yaw = (yaw + dyaw) & 0x0FFF;
                psx_sw(c, gp + L->yaw_off, (uint32_t)yaw, 0);
                psx_sw(c, gp + L->yaw_vel_off, 0u, 0);
            }
            if (dpitch != 0) {
                int32_t pitch = (int32_t)psx_lw(c, gp + L->pitch_off, 0);
                pitch += dpitch;
                if (pitch < L->pitch_min) pitch = L->pitch_min;
                if (pitch > L->pitch_max) pitch = L->pitch_max;
                psx_sw(c, gp + L->pitch_off, (uint32_t)pitch, 0);
                psx_sw(c, gp + L->pitch_vel_off, 0u, 0);
            }
        }
        /* Mouse wheel zooms the sniper scope smoothly in/out. */
        if (md.wheel_y != 0.0f) {
            int32_t cur_zoom = (int32_t)psx_lw(c, gp + L->zoom_target_off, 0);
            int32_t max_zoom = (int32_t)psx_lw(c, gp + L->max_zoom_off, 0);
            if (max_zoom < 200) max_zoom = 200;
            if (cur_zoom < 200) cur_zoom = 200;
            float factor = 1.0f;
            float steps = md.wheel_y;
            while (steps >= 1.0f) { factor *= 1.25f; steps -= 1.0f; }
            while (steps <= -1.0f) { factor /= 1.25f; steps += 1.0f; }
            if (steps > 0.0f) factor *= (1.0f + 0.25f * steps);
            else if (steps < 0.0f) factor /= (1.0f - 0.25f * steps);
            int32_t nz = (int32_t)((float)cur_zoom * factor + 0.5f);
            if (nz < 200) nz = 200;
            if (nz > max_zoom) nz = max_zoom;
            psx_sw(c, gp + L->zoom_target_off, (uint32_t)nz, 0);
        }
    } else if (cam_mode == 1u && md.dx != 0.0f) {
        /* Mode 2: Third-person hip-fire / standing turn via Mouse X when not overriding WASD movement. */
        uint16_t dir_mask = PSX_PAD_UP | PSX_PAD_DOWN | PSX_PAD_LEFT | PSX_PAD_RIGHT;
        if ((psx_pad_buttons[0] & dir_mask) == 0u) {
            uint32_t player = psx_lw(c, L->player_ptr_addr, 0);
            if (valid_kseg0(player)) {
                uint32_t obj = psx_lw(c, player + 8u, 0);
                if (valid_kseg0(obj)) {
                    frac_yaw += md.dx * (2.2f * psx_mouse_sensitivity());
                    int32_t dyaw = (int32_t)frac_yaw;
                    frac_yaw -= (float)dyaw;
                    if (dyaw != 0) {
                        int32_t ry = (int32_t)(int16_t)psx_lhu(c, obj + L->obj_rot_y_off, 0);
                        ry = (ry + dyaw) & 0x0FFF;
                        psx_sh(c, obj + L->obj_rot_y_off, (uint32_t)ry, 0);
                    }
                }
            }
        }
    }
}
