/* OpenMKSF: clean-room direct mouse aiming & sniper zoom glue for US retail and p1999 (Phase 4).
 *
 * Driven per vblank via psx_game_frame_hook (zero guest RAM writes when --mouse is off).
 */
#include <stdint.h>

#include "devices.h"

int mksf_is_prototype(void);                                /* mksf_level.c */

/* Where each edition keeps what the mouse moves. Retail's have names in port/: follow_camera.h, gun_sight.h and game.h. */
typedef struct aim_layout {
    uint32_t mode_addr;                                     /* 4 = first-person look / gun aim / sniper zoom, 1 = third-person */
    uint32_t max_zoom_addr;                                 /* how far the sniper scope can go */
    uint32_t zoom_div_addr;                                 /* 4096 = 1x, scales linearly with the zoom */
    uint32_t timer_addr;                                    /* since the look began: 14 and he can aim */
    uint32_t yaw_vel_addr, pitch_vel_addr;                  /* what the stick or the pad has turned on */
    uint32_t yaw_addr, pitch_addr;                          /* first-person yaw (0..4095) and pitch, between the limits below */
    uint32_t zoom_target_addr;                              /* the wanted sniper zoom, from 200 to the farthest */
    int32_t pitch_min, pitch_max;
    uint32_t player_ptr_addr;                               /* the player; *(player + 8) = its transform object */
    uint32_t obj_rot_y_off;                                 /* *(int16_t*)(object + this) = which way it faces */
} aim_layout;

static const aim_layout us_aim = {
    0x800B4EB0u, 0x800B5280u, 0x800B5284u, 0x800B528Cu,
    0x800B5290u, 0x800B5294u, 0x800B52B0u, 0x800B52B4u, 0x800B52C4u,
    -568, 685,
    0x800B5248u, 122u,
};

static const aim_layout p1999_aim = {
    0x80095F58u, 0x80096320u, 0x80096328u, 0x80096334u,
    0x80096338u, 0x8009633Cu, 0x80096354u, 0x80096358u, 0x80096364u,
    -600, 700,
    0x80096300u, 114u,
};

static const aim_layout *layout;
static float frac_yaw;
static float frac_pitch;

void mksf_aim_reset(void) {
    layout = mksf_is_prototype() ? &p1999_aim : &us_aim;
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

    const aim_layout *L = layout;
    uint32_t cam_mode = psx_lw(c, L->mode_addr, 0);
    int32_t timer = (int32_t)psx_lw(c, L->timer_addr, 0);

    if (cam_mode == 4u && timer >= 14) {
        /* Mode 1: First-person Look / Gun Aim / Sniper Zoom — raw zero-inertia mouse look. */
        if (md.dx != 0.0f || md.dy != 0.0f) {
            int32_t zoom_scale = (int32_t)psx_lw(c, L->zoom_div_addr, 0);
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
                int32_t yaw = (int32_t)psx_lw(c, L->yaw_addr, 0);
                yaw = (yaw + dyaw) & 0x0FFF;
                psx_sw(c, L->yaw_addr, (uint32_t)yaw, 0);
                psx_sw(c, L->yaw_vel_addr, 0u, 0);
            }
            if (dpitch != 0) {
                int32_t pitch = (int32_t)psx_lw(c, L->pitch_addr, 0);
                pitch += dpitch;
                if (pitch < L->pitch_min) pitch = L->pitch_min;
                if (pitch > L->pitch_max) pitch = L->pitch_max;
                psx_sw(c, L->pitch_addr, (uint32_t)pitch, 0);
                psx_sw(c, L->pitch_vel_addr, 0u, 0);
            }
        }
        /* Mouse wheel zooms the sniper scope smoothly in/out. */
        if (md.wheel_y != 0.0f) {
            int32_t cur_zoom = (int32_t)psx_lw(c, L->zoom_target_addr, 0);
            int32_t max_zoom = (int32_t)psx_lw(c, L->max_zoom_addr, 0);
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
            psx_sw(c, L->zoom_target_addr, (uint32_t)nz, 0);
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
