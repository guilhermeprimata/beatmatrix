/* BEATMATRIX v1.0.0 - 6-Piece Hybrid Drum Synth (Analog/FM + XIP Transient Wavelets) & 16-Style Generator */
#ifndef BMX_VOICE_H
#define BMX_VOICE_H

#include "bmx/dsp.h"

#define BMX_SCOPE_LEN 128u

typedef struct {
    float    sr, inv_sr;
    uint8_t  speaker_mode;
    uint32_t rng;

    /* 1. KICK: Dual-pitch sine + XIP beater transient wavelet + FM-1 sub-harmonic body */
    float    k_ph, k_env, k_penv, k_vel;
    uint16_t k_wpos;

    /* 2. SNARE: Bimodal shell + snare-wire noise + XIP crack wavelet */
    float    s_ph1, s_ph2, s_env, s_nenv, s_vel;
    uint16_t s_wpos;
    bmx_svf_t s_bp;

    /* 3. CLAP / RIM: 4-microburst analog clap + wood/metal rim resonator */
    float    c_env, c_vel, c_ph;
    uint32_t c_age;
    bmx_svf_t c_bp;

    /* 4 & 5. CLOSED / OPEN HAT: 6-osc inharmonic metallic matrix + choke */
    float    h_ph[6];
    float    ch_env, ch_vel, oh_env, oh_vel;
    bmx_svf_t h_hp, h_bp;

    /* 6. RIDE / TOM / PERC: Adaptive 6th voice */
    float    r_ph1, r_ph2, r_env, r_penv, r_vel;
    bmx_svf_t r_bp;

    /* Live DJ Bipolar Filter (LP/HP on K1 during PLAY!) */
    bmx_svf_t dj_l, dj_r;

    /* Sub-step microtiming & ratchet roll queue */
    uint32_t pend_rem;
    uint32_t pend_gap;
    uint8_t  pend_mask;
    uint8_t  pend_vel;
    uint8_t  pend_cnt;

    /* Smoothed performance params */
    float    sm_cut, sm_kwt, sm_hdec, sm_roll, sm_slam, sm_tune;
    uint32_t ctrl_left;

    /* UI & Reactive Boom-Bot Telemetry */
    uint8_t  last_hit_mask;
    float    ui_cutoff_norm;
    float    ui_reso_norm;
    float    ui_accent_flash;
    float    ui_slide_amt;
    float    peak;
    int8_t   scope[BMX_SCOPE_LEN];
    uint32_t scope_w, scope_div;
} bmx_303_t;

void bmx_303_init(bmx_303_t *v, float sr);
void bmx_303_set_speaker(bmx_303_t *v, uint8_t mode);
void bmx_303_note_on(bmx_303_t *v, uint8_t midi_note, bool accent, bool slide);
void bmx_drums_trigger_step(bmx_303_t *v, const bmx_track_t *trk, const bmx_step_t *st, uint32_t step_len);
void bmx_303_note_off(bmx_303_t *v);
void bmx_303_all_off(bmx_303_t *v);
void bmx_303_render(bmx_303_t *v, const bmx_track_t *trk, float *out_mono, uint32_t n);
void bmx_drums_render_stereo(bmx_303_t *v, const bmx_track_t *trk, float *out_l, float *out_r, uint32_t n);

/* ---------- 16-Style Drum Generator & 4+4 Alterers ---------- */
uint8_t     bmx_track_length_steps(const bmx_track_t *t);
uint8_t     bmx_step_to_midi(const bmx_track_t *t, const bmx_step_t *st);
const char *bmx_scale_name(uint8_t scale);
void        bmx_track_init_default(bmx_track_t *t, uint32_t *rng);

void bmx_gen_randomize_params(bmx_track_t *t, uint32_t *rng);
void bmx_gen_full(bmx_track_t *t, uint32_t *rng);
void bmx_gen_rhythm(bmx_track_t *t, uint32_t *rng);
void bmx_gen_inspire(bmx_track_t *t, const bmx_track_t *user_src, uint32_t *rng);
void bmx_gen_melody(bmx_track_t *t, uint32_t *rng);
void bmx_alter_melody(bmx_track_t *t, uint8_t level_1_4, uint32_t *rng);
void bmx_alter_rhythm(bmx_track_t *t, uint8_t level_1_4, uint32_t *rng);

#endif
