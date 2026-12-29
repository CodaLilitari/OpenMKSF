/* The libraries the game calls: Sony's, by the names they are known by, and the BIOS.
 *
 * Those that reach the console's hardware are native (src/ and psyq-recomp's runtime), and library.c has the others. What each
 * does can be read there, and for the BIOS and the hardware in psx-spx. A pointer to a variable of the C is fine for all of
 * them, and so is a text of the C, unless the comment says that the library keeps the address.
 *
 * What C has itself has no prototype here. strcpy, strcat, strcmp, strlen, strchr, memcpy, memset and sprintf work on the
 * game's memory as they are, through AT; and printf, which nobody hears, is left out.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LIBRARY_H
#define MKSF_LIBRARY_H

#include "port.h"
#include "port_names.h"

/* ---- numbers and points ------------------------------------------------------------------------------------------------ */

/* Angles have 4096 to a turn, and sines and the like 4096 for 1. */
struct vector { int32_t x, y, z, pad; };
struct short_vector { int16_t x, y, z, pad; };
struct matrix { int16_t m[3][3], pad; int32_t t[3]; };  /* a rotation, and what is added to it */

/* 8008702c */ int32_t rsin(int32_t angle);
/* 800870fc */ int32_t rcos(int32_t angle);
/* 800892dc */ int32_t ratan2(int32_t y, int32_t x);
/* 8008733c */ int32_t SquareRoot0(int32_t of);                 /* of 100 it is 10. Up to 0.8 percent too small: of 10000 it is 99 */
/* 8008767c */ int32_t SquareRoot12(int32_t of);                /* 4096 for 1: of 4096 it is 4096 */
/* These three give the square of the length. The result is 4096 long. */
/* 80087458 */ int32_t VectorNormalS(const struct vector *v, struct short_vector *result);
/* 8008746c */ int32_t VectorNormal(const struct vector *v, struct vector *result);
/* 8008749c */ int32_t VectorNormalSS(const struct short_vector *v, struct short_vector *result);
/* 80087e4c */ void RotMatrix(const struct short_vector *angles, struct matrix *result);
/* 800880dc */ void RotMatrixYXZ(const struct short_vector *angles, struct matrix *result);
/* 8008836c */ void RotMatrixZXY(const struct short_vector *angles, struct matrix *result);
/* 800885fc */ void RotMatrixZYX_gte(const struct short_vector *angles, struct matrix *result);
/* 800887fc */ void RotMatrix_gte(const struct short_vector *angles, struct matrix *result);
/* 80088a0c */ void RotMatrixYXZ_gte(const struct short_vector *angles, struct matrix *result);
/* 800879dc */ void MulMatrix(struct matrix *a, const struct matrix *b);               /* a = a b */
/* 80087aec */ void MulMatrix2(const struct matrix *a, struct matrix *b);              /* b = a b */
/* 8008771c */ void MulMatrix0(const struct matrix *a, const struct matrix *b, struct matrix *result);
/* 80087bfc */ void ApplyMatrixSV(const struct matrix *m, const struct short_vector *v, struct short_vector *result);
/* 8008782c */ void ApplyMatrixLV(const struct matrix *m, const struct vector *v, struct vector *result);

/* The GTE. What is set here stays set for all that comes after. */
/* 800872b4 */ void InitGeom(void);
/* 8008719c */ void SetFogNearFar(int32_t near, int32_t far, int32_t distance);
/* 80087c5c */ void SetRotMatrix(const struct matrix *m);
/* 80087c8c */ void SetTransMatrix(const struct matrix *m);
/* 8008798c */ void ReadRotMatrix(struct matrix *result);
/* 80087dbc */ void SetGeomOffset(int32_t x, int32_t y);
/* 80087ddc */ void SetGeomScreen(int32_t distance);
/* 80087dec */ int32_t RotTransPers(const struct short_vector *v, uint32_t *place, int32_t *depth_cue, int32_t *flags);
/* 80087e1c */ void RotTrans(const struct short_vector *v, struct vector *result, int32_t *flags);
/* Draws a quad of one color in pieces, 4 for the first time that it is divided and 4 times as many for the next, and gives the
 * place after its packets. `room` is g_quad_divider: the times, the width and the height of the picture, and behind them what the
 * library keeps while it works, for 5 times at most. */
/* 80088c0c */ ref DivideF4(const struct short_vector *a, const struct short_vector *b, const struct short_vector *c, const struct short_vector *d, const uint32_t *color, ref packets, ref order, ref room);       // room: 0x801136c8 to 0x801136c8

/* ---- pictures ------------------------------------------------------------------------------------------------------------ */

struct rect { int16_t x, y, w, h; };
struct color { uint8_t r, g, b, code; };
struct draw_env {                                       /* where and how the GPU draws */
    struct rect clip;
    int16_t offset[2];
    struct rect texture_window;
    uint16_t texture_page;
    uint8_t dither, draw_shown, clear, r, g, b;
    uint32_t packet[16];
};
struct disp_env { struct rect shown, screen; uint8_t interlaced, colors_24_bit, pad[2]; };

/* What the GPU is given to draw. The first word is a link to the next packet, with the number of words that follow it. */
struct line_f2 { uint32_t tag; uint8_t r, g, b, code; int16_t x0, y0, x1, y1; };
struct line_f3 { uint32_t tag; uint8_t r, g, b, code; int16_t x0, y0, x1, y1, x2, y2; uint32_t end; };
struct line_g2 { uint32_t tag; uint8_t r0, g0, b0, code; int16_t x0, y0; uint8_t r1, g1, b1, pad1; int16_t x1, y1; };
struct poly_f3 { uint32_t tag; uint8_t r, g, b, code; int16_t x0, y0, x1, y1, x2, y2; };
struct poly_f4 { uint32_t tag; uint8_t r, g, b, code; int16_t x0, y0, x1, y1, x2, y2, x3, y3; };
struct poly_ft3 {
    uint32_t tag;
    uint8_t r, g, b, code;
    int16_t x0, y0; uint8_t u0, v0; uint16_t palette;
    int16_t x1, y1; uint8_t u1, v1; uint16_t texture_page;
    int16_t x2, y2; uint8_t u2, v2; uint16_t pad;
};
struct poly_ft4 {
    uint32_t tag;
    uint8_t r, g, b, code;
    int16_t x0, y0; uint8_t u0, v0; uint16_t palette;
    int16_t x1, y1; uint8_t u1, v1; uint16_t texture_page;
    int16_t x2, y2; uint8_t u2, v2; uint16_t pad2;
    int16_t x3, y3; uint8_t u3, v3; uint16_t pad3;
};
struct poly_g3 {
    uint32_t tag;
    uint8_t r0, g0, b0, code; int16_t x0, y0;
    uint8_t r1, g1, b1, pad1; int16_t x1, y1;
    uint8_t r2, g2, b2, pad2; int16_t x2, y2;
};
struct poly_g4 {
    uint32_t tag;
    uint8_t r0, g0, b0, code; int16_t x0, y0;
    uint8_t r1, g1, b1, pad1; int16_t x1, y1;
    uint8_t r2, g2, b2, pad2; int16_t x2, y2;
    uint8_t r3, g3, b3, pad3; int16_t x3, y3;
};
struct poly_gt3 {
    uint32_t tag;
    uint8_t r0, g0, b0, code; int16_t x0, y0; uint8_t u0, v0; uint16_t palette;
    uint8_t r1, g1, b1, pad1; int16_t x1, y1; uint8_t u1, v1; uint16_t texture_page;
    uint8_t r2, g2, b2, pad2; int16_t x2, y2; uint8_t u2, v2; uint16_t pad3;
};
struct poly_gt4 {
    uint32_t tag;
    uint8_t r0, g0, b0, code; int16_t x0, y0; uint8_t u0, v0; uint16_t palette;
    uint8_t r1, g1, b1, pad1; int16_t x1, y1; uint8_t u1, v1; uint16_t texture_page;
    uint8_t r2, g2, b2, pad2; int16_t x2, y2; uint8_t u2, v2; uint16_t pad3;
    uint8_t r3, g3, b3, pad4; int16_t x3, y3; uint8_t u3, v3; uint16_t pad5;
};
struct sprite { uint32_t tag; uint8_t r, g, b, code; int16_t x, y; uint8_t u, v; uint16_t palette; int16_t w, h; };
struct tile { uint32_t tag; uint8_t r, g, b, code; int16_t x, y, w, h; };
struct draw_mode { uint32_t tag, words[2]; };           /* also what sets the area and the offset for drawing */

/* 8008a28c */ void ResetGraph(int32_t mode);
/* 8008a400 */ void SetGraphDebug(int32_t level);
/* 8008a510 */ void DrawSyncCallback(ref function);
/* 8008a570 */ void SetDispMask(int32_t on);
/* 8008a608 */ void DrawSync(int32_t mode);
/* 8008a78c */ void ClearImage(const struct rect *where, uint8_t r, uint8_t g, uint8_t b);
/* 8008a8b4 */ void LoadImage(const struct rect *where, ref pixels);
/* 8008a974 */ void MoveImage(const struct rect *from, int32_t x, int32_t y);
/* 8008aaf4 */ void ClearOTagR(ref table, int32_t entries);
/* 8008abfc */ void DrawOTag(ref table);
/* 8008ac6c */ void PutDrawEnv(struct draw_env *env);
/* 8008ae38 */ void PutDispEnv(const struct disp_env *env);
/* 800896ec */ void SetDefDrawEnv(struct draw_env *env, int32_t x, int32_t y, int32_t w, int32_t h);
/* 800897a0 */ void SetDefDispEnv(struct disp_env *env, int32_t x, int32_t y, int32_t w, int32_t h);
/* 8008b3cc */ void SetDrawArea(struct draw_mode *packet, const struct rect *area);
/* 8008b44c */ void SetDrawOffset(struct draw_mode *packet, const int16_t offset[2]);
/* 8008d4ac */ void SetDrawTPage(struct draw_mode *packet, int32_t draw_shown, int32_t dither, uint32_t texture_page);
/* 8008d29c */ uint32_t GetTPage(int32_t colors, int32_t blending, int32_t x, int32_t y);
/* 8008d2dc */ uint32_t GetClut(int32_t x, int32_t y);
/* 8008d35c */ void SetSemiTrans(struct poly_f3 *packet, int32_t on);       /* for a packet of any kind */
/* 8008d38c */ void SetPolyFT3(struct poly_ft3 *packet);
/* 8008d3ac */ void SetPolyF4(struct poly_f4 *packet);
/* 8008d3cc */ void SetPolyFT4(struct poly_ft4 *packet);
/* 8008d3ec */ void SetPolyG4(struct poly_g4 *packet);
/* 8008d44c */ void SetLineF2(struct line_f2 *packet);
/* 8008d46c */ void SetLineG2(struct line_g2 *packet);
/* 8008d48c */ void SetLineF3(struct line_f3 *packet);
/* 80089ec0 */ int32_t FntPrint(const char *format, uint32_t a, uint32_t b, uint32_t c);      /* like printf, into a picture */
/* 80089ba4 */ void FntFlush(int32_t stream);

/* ---- time ------------------------------------------------------------------------------------------------------------------ */

/* 80081f8c */ uint32_t VSync(int32_t mode);            /* 1: lines since it last waited; 0 waits; -1 frames so far */
/* 8008222c */ void VSyncCallback(ref function);
/* 8008e05c */ int32_t SetRCnt(uint32_t counter, uint32_t target, uint32_t mode);
/* 8008e130 */ int32_t StartRCnt(uint32_t counter);
/* 8008e160 */ int32_t StopRCnt(uint32_t counter);

/* ---- the BIOS ----------------------------------------------------------------------------------------------------------------- */

/* 8008d59c A0:2F */ int32_t bios_rand(void);                 /* 0 to 32767 */
/* 8008d5ac A0:30 */ void bios_srand(uint32_t seed);
/* 8008deec A0:39 */ void InitHeap(ref first, uint32_t bytes);     /* what bios_malloc has to give */
/* 8008d5bc A0:33 */ ref bios_malloc(int32_t bytes);
/* 8008defc A0:44 */ void FlushCache(void);
/* 8008df3c A0:A0 */ void WarmBoot(void);
/* 8008df5c B0:08 */ int32_t OpenEvent(uint32_t class, uint32_t spec, uint32_t mode, ref function);
/* 8008df6c B0:09 */ int32_t CloseEvent(int32_t event);
/* 8008df9c B0:0C */ int32_t EnableEvent(int32_t event);
/* 8008dfac B0:0D */ int32_t DisableEvent(int32_t event);
/* 8008dffc */ int32_t EnterCriticalSection(void);
/* 8008e00c */ void ExitCriticalSection(void);

HOST(8008d5dc, sprintf)

/* ---- controllers ----------------------------------------------------------------------------------------------------------------- */

/* 8007f74c */ void PadInitDirect(ref first, ref second);   /* keeps the addresses */
/* 8007d66c */ void PadStartCom(void);
/* 8007d6f8 */ int32_t PadGetState(int32_t port);
/* 8007da2c */ int32_t PadSetActAlign(int32_t port, ref align);
/* 8007daac */ void PadSetAct(int32_t port, ref motors, int32_t count);     /* keeps the address */
/* 8007d64c */ int32_t PadChkVsync(void);

/* ---- memory cards ------------------------------------------------------------------------------------------------------------------ */

/* 8008e61c */ void MemCardInit(int32_t with_pads);
/* 8008e648 */ void MemCardEnd(void);
/* 8008e668 */ void MemCardStart(void);
/* 8008e6b8 */ void MemCardStop(void);
/* 8008e6f8 */ int32_t MemCardExist(int32_t slot);
/* 8008e934 */ int32_t MemCardAccept(int32_t slot);
/* 8008f184 */ int32_t MemCardReadFile(int32_t slot, ref name, ref to, int32_t offset, int32_t bytes);
/* 8008f3a4 */ int32_t MemCardWriteFile(int32_t slot, ref name, ref from, int32_t offset, int32_t bytes);
/* 8008f838 */ int32_t MemCardSync(int32_t mode, int32_t *command, int32_t *result);
/* 8008f954 */ int32_t MemCardCreateFile(int32_t slot, ref name, int32_t blocks);
/* 8008fd18 */ int32_t MemCardFormat(int32_t slot);

/* ---- the disc ------------------------------------------------------------------------------------------------------------------------ */

struct cd_position { uint8_t minute, second, sector, pad; };                    /* two decimal digits each */
struct cd_file { struct cd_position position; uint32_t bytes; char name[16]; };

/* 80082c4c */ int32_t CdInit(void);
/* 80082ee0 */ int32_t CdSync(int32_t mode, uint8_t result[8]);
/* 80082f00 */ int32_t CdReady(int32_t mode, uint8_t result[8]);
/* 80082f48 */ int32_t CdControl(uint8_t command, const uint8_t parameter[3], uint8_t result[8]);
/* 80083084 */ int32_t CdControlF(uint8_t command, const uint8_t parameter[3]);
/* 800831b8 */ int32_t CdControlB(uint8_t command, const uint8_t parameter[3], uint8_t result[8]);
/* 80083304 */ int32_t CdMix(const uint8_t volumes[4]);
/* 80083324 */ int32_t CdGetSector(ref to, int32_t words);
/* 80083388 */ int32_t CdDataSync(int32_t mode);
/* 800833a8 */ struct cd_position *CdIntToPos(int32_t sector, struct cd_position *result);
/* 800834ac */ int32_t CdPosToInt(const struct cd_position *position);
/* 80084c8c */ struct cd_file *CdSearchFile(struct cd_file *result, const char *name);
/* 80085cbc */ int32_t CdReadSync(int32_t mode, uint8_t result[8]);
/* 80085dac */ int32_t CdRead2(int32_t mode);
/* 80085e5c */ int32_t CdReadFile(const char *name, ref to, int32_t bytes);
/* 80082c1c */ void StSetRing(ref ring, int32_t sectors);
/* 8008610c */ void StUnSetRing(void);
/* 8008627c */ void StSetStream(uint32_t mode, uint32_t first, uint32_t last, ref on_first, ref on_last);
/* 8008630c */ uint32_t StFreeRing(ref frame);
/* 800863fc */ uint32_t StGetNext(uint32_t *frame, uint32_t *header);
/* 800864dc */ void StCdInterrupt(void);

/* ---- sound -------------------------------------------------------------------------------------------------------------------------------- */

struct spu_voice {                                      /* `what` has a bit for every part that counts */
    uint32_t voices, what;
    int16_t volume_left, volume_right, sweep_left, sweep_right, now_left, now_right;
    uint16_t pitch, note, root_note;
    int16_t envelope_now;
    uint32_t start, loop;
    int32_t attack_mode, sustain_mode, release_mode;
    uint16_t attack, decay, sustain, release, sustain_level, adsr1, adsr2, pad;
};
struct spu_common {
    uint32_t what;
    int16_t volume_left, volume_right, sweep_left, sweep_right, now_left, now_right;
    int16_t cd_left, cd_right;
    int32_t cd_reverb, cd_mix;
    int16_t external_left, external_right;
    int32_t external_reverb, external_mix;
};
struct spu_reverb { uint32_t what; int32_t mode; int16_t depth_left, depth_right; int32_t delay, feedback; };

/* 8009823c */ void SpuInit(void);
/* 80080f0c */ void _SpuInit(int32_t keep);                  /* what SpuInit does, given 0 */
/* 80096c64 */ void SpuQuit(void);
/* 8009825c */ int32_t SpuInitMalloc(int32_t blocks, ref list);
/* 800982bc */ int32_t SpuSetTransferMode(int32_t mode);     /* 0 with the DMA, 1 without */
/* 8008106c */ ref SpuSetTransferCallback(ref function);     /* called when a transfer is over; 0 for none */
/* 800802fc */ int32_t SpuSetReverb(int32_t on);
/* 800811ac */ int32_t SpuSetReverbModeParam(const struct spu_reverb *how);
/* 80081b5c */ int32_t SpuSetReverbDepth(const struct spu_reverb *how);
/* 80081d7c */ uint32_t SpuWrite(ref from, uint32_t bytes);
/* 80081ddc */ uint32_t SpuSetTransferStartAddr(uint32_t address);
/* 80081e3c */ int32_t SpuIsTransferCompleted(int32_t wait);
/* 80096ce4 */ uint32_t SpuSetReverbVoice(int32_t on, uint32_t voices);
/* 80096fd4 */ void SpuSetKey(int32_t on, uint32_t voices);
/* 80097194 */ void SpuSetKeyOnWithAttr(const struct spu_voice *how);
/* 80097298 */ void SpuGetAllKeysStatus(char status[24]);
/* 80097324 */ void SpuSetVoiceAttr(const struct spu_voice *how);
/* 800982ec */ void SpuSetCommonAttr(const struct spu_common *how);

#endif
