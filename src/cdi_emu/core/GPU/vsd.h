/*
 * vsd.h - CD-i 205 Video Synthesizer/Decoder ("V.S.D.", the back-end
 * processor fed by the two SCC66470 video ports, see the 205 block diagram)
 *
 * The SCC66470 forwards "BEP CONTROL" words (ICA/DCA instructions with
 * bit 31 set) to this chip. Their encoding matches the back-end command
 * set later integrated in the MCD212:
 *   80..BF  load CLUT entry (bank * 64 + low 6 bits) with RGB 8:8:8
 *   C0      image coding method   (plane A in bits 3-0, plane B in 11-8)
 *   C1      transparency control  (plane A in bits 3-0, plane B in 11-8)
 *   C2      plane order
 *   C3      CLUT bank (0..3)
 *   C4/C6   transparent colour A/B,  C7/C9 mask colour A/B
 *   CD/CE/CF cursor position / control / pattern row
 *   CA/CB   DYUV start value A/B (Y in bits 23-16, U 15-8, V 7-0)
 *   D8      backdrop colour,  DB/DC weight A/B
 * Only what the 205 boot and the CD-RTOS shell use is interpreted; the
 * encoding is inferred from the firmware traces (see VSD_NOTES in vsd.c).
 */

#ifndef VSD_H
#define VSD_H

#include <stdint.h>

typedef struct vsd {
    uint32_t clut[256];        /* RGB 8:8:8 */
    int      bank;
    uint32_t icm;              /* image coding method */
    uint32_t tcr;              /* transparency control */
    uint32_t plane_order;
    uint32_t transp_a, transp_b, mask_a, mask_b;
    uint32_t backdrop;
    uint32_t weight_a, weight_b;
    uint32_t dyuv_start_a, dyuv_start_b;   /* Y:U:V start of each line */
    uint32_t cursor_pos, cursor_ctrl;
    uint16_t cursor_pat[16];
    uint32_t region[8];        /* region control D0-D7: op 23-20, flag 16, weight 15-10, X 9-0 */
    uint32_t unknown_count;    /* commands not interpreted */
} vsd_t;

void     vsd_reset(vsd_t *v);
void     vsd_command(vsd_t *v, uint32_t word);
/* Same, from plane A (0) or B (1): per-plane registers only from their plane */
void     vsd_command_plane(vsd_t *v, uint32_t word, int plane_b);

/* Combine plane A (master VSC, V7..V0) and plane B (slave VSC, V15..V8)
 * pixel values into ARGB8888. a_on / b_on: that VSC is displaying (DE). */
extern int      vsd_ext_on;            /* set per pixel: external video replaces the backdrop */
extern uint32_t vsd_ext_rgb;
/* region flags 0 / 1 for the pixel being mixed (vsd_region_flags) */
extern int      vsd_rflag[2];
/* weights set by the regions at that X (-1: registers DB / DC) */
extern int      vsd_rweight[2];
/* region flags at X (0..767, high-resolution pixels) of the current line */
void     vsd_region_flags(const vsd_t *v, int x, int flag[2]);
uint32_t vsd_mix(const vsd_t *v, uint8_t a, int a_on, uint8_t b, int b_on);

/* Same, with an already decoded RGB for a plane coded in DYUV
 * (rgb_a / rgb_b = NULL when that plane uses a CLUT coding) */
uint32_t vsd_mix_rgb(const vsd_t *v, uint8_t a, int a_on, const uint32_t *rgb_a,
                     uint8_t b, int b_on, const uint32_t *rgb_b);

/* 1 if plane A (0) / B (1) is coded in DYUV (ICM = 5) */
int      vsd_plane_dyuv(const vsd_t *v, int plane_b);

/* Decode one DYUV line. src = output pixels of the VSC (4-bit pixel units:
 * one 8-bit pixel is 2 output pixels wide), w = width in output pixels.
 * Writes w RGB 8:8:8 values to out. */
void     vsd_dyuv_line(const vsd_t *v, int plane_b, const uint8_t *src, int w, uint32_t *out);

/* Overlay the hardware cursor on an ARGB frame (w x h, row pitch in pixels) */
void     vsd_draw_cursor(const vsd_t *v, uint32_t *argb, int w, int h, int pitch);

#endif /* VSD_H */
