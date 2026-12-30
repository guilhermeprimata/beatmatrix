/* BEATMATRIX v2.0.0 - 1-Knob Audio FX Macros + Speaker-Safe Limiter */
#ifndef BMX_FX_H
#define BMX_FX_H

#include "bmx/dsp.h"

#define BMX_DLY_LEN 16384u
#define BMX_REV_LINES 4u
#define BMX_REV_MAX 2400u

typedef struct {
    float sr, inv_sr, bpm;
    uint8_t speaker;

    /* Distortion (1-knob) */
    float dist_lp;

    /* Compressor (1-knob) */
    float comp_env;

    /* Synced 1/8D Stereo Ping-Pong Delay (1-knob) */
    int16_t dly_buf[2][BMX_DLY_LEN];
    uint32_t dly_w;
    float dly_len_cur, dly_lp[2];
    bmx_svf_t dly_hp[2];

    /* Compact 4-line FDN Reverb (1-knob) */
    float rev_buf[BMX_REV_LINES][BMX_REV_MAX];
    uint32_t rev_w[BMX_REV_LINES];
    float rev_lp[BMX_REV_LINES];
    bmx_svf_t rev_hp[2];

    /* Master cone-protection HPF, DC blocker & brickwall limiter */
    bmx_svf_t hp34;
    float lim_gain, auto_env, auto_gain, dc_x[2], dc_y[2];
    float peak_l, peak_r, gr_meter;
} bmx_fx_t;

void bmx_fx_init(bmx_fx_t *f, float sr);
void bmx_fx_reset(bmx_fx_t *f);
void bmx_fx_set_tempo(bmx_fx_t *f, float bpm);
void bmx_fx_set_speaker(bmx_fx_t *f, uint8_t mode);

void bmx_fx_pre_chop(bmx_fx_t *f, const bmx_track_t *trk, const float *mono_in, float *out_l, float *out_r, uint32_t n);
void bmx_fx_post_chop(bmx_fx_t *f, const bmx_track_t *trk, float *io_l, float *io_r, float *out_lr, uint32_t n);

#endif
