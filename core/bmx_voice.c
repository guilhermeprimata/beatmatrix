/* BEATMATRIX v1.0.0 - 6-Piece Hybrid Drum Synthesizer (Analog/FM + Procedural XIP Transient Wavelets)
 * Voices: Kick (sub + beater wavelet + FM-1 speaker warmth), Snare (bimodal + wire + crack wavelet),
 * Clap/Rim (4-burst 909/808 clap + rim), CH/OH (6-osc metallic + instant choke), Ride/Tom/Cowbell.
 * Pure C11 float32, zero heap, zero mul64+ld16 hazard, sample-accurate microtiming & 1/32-1/16T rolls! */
#include "bmx/voice.h"
#include <string.h>

float bmx_sin_tab[256];
static bool g_dsp_tab_ready = false;

void bmx_dsp_tables_init(void)
{
    if (g_dsp_tab_ready) return;
    for (int i = 0; i < 256; ++i) {
        bmx_sin_tab[i] = sinf(BMX_TWO_PI * (float)i * (1.0f / 256.0f));
    }
    g_dsp_tab_ready = true;
}

/* Procedural XIP Flash Transient Kernels (100% mathematically constructed, zero external WAVs!) */
static const int16_t k_kick_beater[48] = {
    28000, 32000, 18000, -22000, -31000, -12000, 19000, 26000,
    8000, -16000, -20000, -5000, 13000, 15000, 3000, -10000,
    -11000, -2000, 7500, 8200, 1200, -5800, -6100, -900,
    4400, 4600, 600, -3400, -3500, -400, 2600, 2700,
    300, -1900, -2000, -200, 1400, 1400, 150, -1000,
    -950, -100, 650, 600, 50, -400, -300, 0
};

static const int16_t k_snare_crack[48] = {
    31000, -29000, 26000, -24000, 22000, -18000, 17000, -19000,
    14000, -12000, 15000, -11000, 9500, -10500, 8000, -7500,
    9200, -6800, 6200, -7100, 5100, -4800, 5500, -4200,
    3800, -4100, 3200, -2900, 3100, -2500, 2200, -2300,
    1800, -1700, 1600, -1400, 1200, -1100, 1000, -900,
    800, -700, 600, -500, 400, -300, 200, 0
};

static inline float drum_decay(float tau_s, float inv_sr)
{
    if (tau_s < 0.002f) tau_s = 0.002f;
    return bmx_exp2((-1.44269504f * inv_sr) / tau_s);
}

static void trigger_mask_now(bmx_303_t *v, uint8_t mask, uint8_t vel_u8)
{
    float vel = bmx_clampf((float)vel_u8 * (1.0f / 127.0f), 0.22f, 1.0f);
    if (mask & BMX_BIT_KICK) {
        v->k_ph   = 0.0f;
        v->k_env  = 1.0f;
        v->k_penv = 1.0f;
        v->k_vel  = vel;
        v->k_wpos = 0u;
    }
    if (mask & BMX_BIT_SNARE) {
        v->s_ph1  = 0.0f;
        v->s_ph2  = 0.0f;
        v->s_env  = 1.0f;
        v->s_nenv = 1.0f;
        v->s_vel  = vel;
        v->s_wpos = 0u;
    }
    if (mask & BMX_BIT_CLAP) {
        v->c_env = 1.0f;
        v->c_vel = vel;
        v->c_age = 0u;
        v->c_ph  = 0.0f;
    }
    if (mask & BMX_BIT_CH) {
        v->ch_env = 1.0f;
        v->ch_vel = vel;
        v->oh_env *= 0.08f; /* Authentic instant hi-hat choke! */
    }
    if (mask & BMX_BIT_OH) {
        v->oh_env = 1.0f;
        v->oh_vel = vel;
        v->ch_env *= 0.15f;
    }
    if (mask & BMX_BIT_RIDE) {
        v->r_ph1  = 0.0f;
        v->r_ph2  = 0.0f;
        v->r_env  = 1.0f;
        v->r_penv = 1.0f;
        v->r_vel  = vel;
    }
    v->last_hit_mask |= (uint8_t)(mask & 0x3Fu);
    if (mask & (BMX_BIT_KICK | BMX_BIT_SNARE)) v->ui_accent_flash = bmx_maxf(v->ui_accent_flash, vel);
}

void bmx_303_init(bmx_303_t *v, float sr)
{
    memset(v, 0, sizeof(*v));
    bmx_dsp_tables_init();
    v->sr = (sr >= 8000.0f) ? sr : 44118.0f;
    v->inv_sr = 1.0f / v->sr;
    v->rng = 0xB3A79091u;
    v->k_wpos = 48u;
    v->s_wpos = 48u;
    v->sm_cut = 50.0f; v->sm_kwt = 64.0f; v->sm_hdec = 44.0f;
    v->sm_roll = 35.0f; v->sm_slam = 58.0f; v->sm_tune = 0.0f;

    bmx_svf_reset(&v->s_bp); bmx_svf_set_g(&v->s_bp, bmx_g_of(2400.0f, v->inv_sr), 1.15f);
    bmx_svf_reset(&v->c_bp); bmx_svf_set_g(&v->c_bp, bmx_g_of(1350.0f, v->inv_sr), 0.95f);
    bmx_svf_reset(&v->h_hp); bmx_svf_set_g(&v->h_hp, bmx_g_of(6200.0f, v->inv_sr), 1.25f);
    bmx_svf_reset(&v->h_bp); bmx_svf_set_g(&v->h_bp, bmx_g_of(9200.0f, v->inv_sr), 1.35f);
    bmx_svf_reset(&v->r_bp); bmx_svf_set_g(&v->r_bp, bmx_g_of(4400.0f, v->inv_sr), 1.10f);
    bmx_svf_reset(&v->dj_l); bmx_svf_reset(&v->dj_r);
}

void bmx_303_set_speaker(bmx_303_t *v, uint8_t mode) { v->speaker_mode = mode ? 1u : 0u; }

void bmx_303_note_on(bmx_303_t *v, uint8_t midi_note, bool accent, bool slide)
{
    (void)slide;
    uint8_t vel = accent ? 122u : 94u;
    uint8_t mask = (uint8_t)(1u << (midi_note % 6u));
    trigger_mask_now(v, mask, vel);
}

void bmx_drums_trigger_step(bmx_303_t *v, const bmx_track_t *trk, const bmx_step_t *st, uint32_t step_len)
{
    uint8_t mask = (uint8_t)(st->r_flags & 0x3Fu);
    if (mask == 0u) return;

    uint8_t vel = (st->gate >= 30u) ? st->gate : 92u;
    if (st->r_flags & BMX_BIT_ACC)   vel = (uint8_t)bmx_clampi((int)vel + 18, 40, 127);
    if (st->r_flags & BMX_BIT_GHOST) vel = (uint8_t)bmx_clampi((int)vel * 42 / 100, 32, 62);

    /* Flush any lingering pending hit cleanly */
    if (v->pend_rem > 0u && v->pend_mask != 0u) {
        trigger_mask_now(v, v->pend_mask, v->pend_vel);
        v->pend_rem = 0u; v->pend_mask = 0u; v->pend_cnt = 0u;
    }

    int roll = (int)st->degree;
    /* Live PLAY knob AP_DECAY boosts roll intensity on hi-hats/snares! */
    if (roll == 0 && trk->p[AP_DECAY] > 72 && (mask & (BMX_BIT_CH | BMX_BIT_SNARE)) && bmx_rng_range(&v->rng, 100u) < 35u) {
        roll = 1;
    }

    if (roll > 0 && step_len >= 64u) {
        trigger_mask_now(v, mask, vel);
        uint8_t rmask = (mask & (BMX_BIT_CH | BMX_BIT_OH))
                      ? (uint8_t)(mask & (BMX_BIT_CH | BMX_BIT_OH))
                      : (uint8_t)(mask & (BMX_BIT_SNARE | BMX_BIT_CLAP));
        if (rmask == 0u) rmask = mask;
        uint32_t div = (uint32_t)bmx_clampi(roll + 1, 2, 4);
        v->pend_gap  = step_len / div;
        v->pend_rem  = v->pend_gap;
        v->pend_mask = rmask;
        v->pend_vel  = (vel > 22u) ? (uint8_t)(vel - 14u) : vel;
        v->pend_cnt  = (uint8_t)(div - 2u);
        v->ui_slide_amt = 1.0f;
    } else if (st->oct > 0 && step_len >= 64u) {
        /* Sample-accurate microtiming (keep kick tight on beat 1, delay hats/snare/clap pocket!) */
        uint8_t now_m = (mask & BMX_BIT_KICK) ? BMX_BIT_KICK : 0u;
        uint8_t del_m = (uint8_t)(mask & (uint8_t)~now_m);
        if (now_m) trigger_mask_now(v, now_m, vel);
        uint32_t ds = (step_len * (uint32_t)bmx_clampi(st->oct, 1, 10)) / 24u;
        if (del_m && ds >= 16u && ds < step_len) {
            v->pend_rem  = ds;
            v->pend_gap  = 0u;
            v->pend_mask = del_m;
            v->pend_vel  = vel;
            v->pend_cnt  = 0u;
        } else if (del_m) {
            trigger_mask_now(v, del_m, vel);
        }
    } else {
        trigger_mask_now(v, mask, vel);
    }
}

void bmx_303_note_off(bmx_303_t *v) { (void)v; }

void bmx_303_all_off(bmx_303_t *v)
{
    v->k_env = v->s_env = v->s_nenv = v->c_env = v->ch_env = v->oh_env = v->r_env = 0.0f;
    v->pend_rem = 0u; v->pend_mask = 0u; v->pend_cnt = 0u;
    v->peak = 0.0f; v->last_hit_mask = 0u;
}

void bmx_drums_render_stereo(bmx_303_t *v, const bmx_track_t *trk, float *out_l, float *out_r, uint32_t n)
{
    const float kit_n  = (float)bmx_clampi(trk->p[AP_WAVE], 0, 100) * 0.01f;    /* 808..909..Ac..Linn..Ind */
    const float punc_n = (float)bmx_clampi(trk->p[AP_CONTOUR], 0, 100) * 0.01f; /* Transient wavelet punch */
    const float warm_n = (float)bmx_clampi(trk->p[AP_WARM], 0, 100) * 0.01f;    /* Sub-harmonic weight */
    const float grit_n = (float)bmx_clampi(trk->p[AP_SATUR], 0, 100) * 0.01f;
    const float tight  = 1.0f - (float)bmx_clampi(trk->p[AP_ENV_R], 0, 100) * 0.0055f;

    const float k_dec_s = (0.11f + (float)bmx_clampi(trk->p[AP_ENV_A], 0, 100) * 0.0065f) * tight;
    const float s_dec_s = (0.065f + (float)bmx_clampi(trk->p[AP_ENV_D], 0, 100) * 0.0022f) * tight;
    const float h_base  = (float)bmx_clampi(trk->p[AP_ENV_S], 0, 100) * 0.01f;

    const float k_dec  = drum_decay(k_dec_s, v->inv_sr);
    const float k_pdec = drum_decay(0.022f + (1.0f - kit_n) * 0.028f, v->inv_sr);
    const float s_dec  = drum_decay(s_dec_s * 0.65f, v->inv_sr);
    const float s_ndec = drum_decay(s_dec_s, v->inv_sr);
    const float c_dec  = drum_decay(0.075f * tight, v->inv_sr);
    const float r_dec  = drum_decay(0.18f * tight, v->inv_sr);
    const float r_pdec = drum_decay(0.032f, v->inv_sr);

    /* 6-oscillator inharmonic metallic hat ratios (808/909 classic cluster) */
    static const float k_hat_hz[6] = { 263.0f, 389.0f, 523.0f, 681.0f, 829.0f, 1047.0f };
    float pitch_mul = 1.0f;
    float ch_dec = drum_decay(0.035f, v->inv_sr);
    float oh_dec = drum_decay(0.24f,  v->inv_sr);
    bool dj_hp = false, dj_open = true;
    float blk_pk = 0.0f;

    for (uint32_t i = 0u; i < n; ++i) {
        /* Service pending microtiming / sub-step ratchet roll queue sample-accurately! */
        if (v->pend_rem > 0u) {
            if (--v->pend_rem == 0u && v->pend_mask != 0u) {
                trigger_mask_now(v, v->pend_mask, v->pend_vel);
                if (v->pend_cnt > 0u && v->pend_gap > 0u) {
                    v->pend_cnt--;
                    v->pend_rem = v->pend_gap;
                    v->pend_vel = (uint8_t)bmx_clampi((int)v->pend_vel + 8, 40, 124);
                } else {
                    v->pend_mask = 0u;
                }
            }
        }

        if (v->ctrl_left == 0u) {
            v->ctrl_left = BMX_CTRL_BLOCK;
            const float sm = 0.08f;
            v->sm_cut  += ((float)bmx_clampi(trk->p[AP_CUTOFF],  0, 100) - v->sm_cut)  * sm;
            v->sm_kwt  += ((float)bmx_clampi(trk->p[AP_RESO],    0, 100) - v->sm_kwt)  * sm;
            v->sm_hdec += ((float)bmx_clampi(trk->p[AP_ENVMOD],  0, 100) - v->sm_hdec) * sm;
            v->sm_slam += ((float)bmx_clampi(trk->p[AP_ACCENT],  0, 100) - v->sm_slam) * sm;
            v->sm_tune += ((float)bmx_clampi(trk->p[AP_TUNE],  -12,  12) - v->sm_tune) * sm;

            pitch_mul = bmx_exp2(v->sm_tune * (1.0f / 12.0f));
            float hd_eff = bmx_clampf(0.5f * (h_base + v->sm_hdec * 0.01f), 0.05f, 1.0f);
            ch_dec = drum_decay((0.018f + hd_eff * 0.055f) * tight, v->inv_sr);
            oh_dec = drum_decay((0.085f + hd_eff * 0.380f) * tight, v->inv_sr);

            /* Bipolar DJ Filter on K1 during PLAY (47..53 = bypass/open!) */
            dj_open = (v->sm_cut >= 46.5f && v->sm_cut <= 53.5f);
            dj_hp   = (v->sm_cut > 53.5f);
            if (!dj_open) {
                float fc = dj_hp
                    ? (60.0f + ((v->sm_cut - 53.5f) / 46.5f) * ((v->sm_cut - 53.5f) / 46.5f) * 4800.0f)
                    : (140.0f + (v->sm_cut / 46.5f) * (v->sm_cut / 46.5f) * 12000.0f);
                bmx_svf_set_g(&v->dj_l, bmx_g_of(fc, v->inv_sr), 1.15f);
                bmx_svf_set_g(&v->dj_r, bmx_g_of(fc, v->inv_sr), 1.15f);
            }

            v->ui_cutoff_norm = v->sm_cut * 0.01f;
            v->ui_reso_norm   = v->sm_kwt * 0.01f;
            v->ui_accent_flash *= 0.90f;
            v->ui_slide_amt    *= 0.90f;
        }
        v->ctrl_left--;

        float noise = bmx_rng_f(&v->rng) * 2.0f - 1.0f;
        float ml = 0.0f, mr = 0.0f;

        /* 1. KICK (Strict Mono Center!) */
        if (v->k_env > 0.0005f) {
            float k_f0 = (45.0f + kit_n * 14.0f) * pitch_mul;
            float k_hz = k_f0 + v->k_penv * (145.0f + punc_n * 120.0f) * pitch_mul;
            v->k_ph += k_hz * v->inv_sr; if (v->k_ph >= 1.0f) v->k_ph -= 1.0f;
            float body = bmx_sin_phase(v->k_ph);
            /* FM-1 speaker psychoacoustic 2nd harmonic warmth so kick hits HARD on small speakers! */
            float ph2 = v->k_ph * 2.0f; if (ph2 >= 1.0f) ph2 -= 1.0f;
            float warm2 = bmx_sin_phase(ph2) * (warm_n * 0.30f + (v->speaker_mode == 0u ? 0.20f : 0.05f));
            float beat = 0.0f;
            if (v->k_wpos < 48u) {
                beat = (float)k_kick_beater[v->k_wpos++] * (1.0f / 32768.0f) * (0.35f + punc_n * 0.75f);
            }
            float ks = bmx_tanh((body + warm2 + beat) * (1.15f + grit_n * 1.4f + v->sm_kwt * 0.012f));
            ks *= v->k_env * v->k_vel * (0.88f + v->sm_kwt * 0.0045f);
            ml += ks; mr += ks;
            v->k_env  *= k_dec;
            v->k_penv *= k_pdec;
        }

        /* 2. SNARE (Bimodal Body + Wire + Crack Wavelet) */
        if (v->s_env > 0.0005f || v->s_nenv > 0.0005f) {
            float sf1 = (182.0f + kit_n * 42.0f) * pitch_mul;
            float sf2 = sf1 * 1.54f;
            v->s_ph1 += sf1 * v->inv_sr; if (v->s_ph1 >= 1.0f) v->s_ph1 -= 1.0f;
            v->s_ph2 += sf2 * v->inv_sr; if (v->s_ph2 >= 1.0f) v->s_ph2 -= 1.0f;
            float sbody = (bmx_sin_phase(v->s_ph1) * 0.72f + bmx_sin_phase(v->s_ph2) * 0.35f) * v->s_env;
            bmx_svf_run(&v->s_bp, noise);
            float swire = (v->s_bp.bp * 0.75f + v->s_bp.hp * 0.25f) * v->s_nenv * (0.72f + punc_n * 0.35f);
            float crack = 0.0f;
            if (v->s_wpos < 48u) {
                crack = (float)k_snare_crack[v->s_wpos++] * (1.0f / 32768.0f) * (0.28f + punc_n * 0.55f);
            }
            float ss = bmx_tanh((sbody + swire + crack) * (1.15f + grit_n * 0.8f)) * v->s_vel * 0.78f;
            ml += ss * 0.98f; mr += ss * 1.02f;
            v->s_env  *= s_dec;
            v->s_nenv *= s_ndec;
        }

        /* 3. CLAP / RIM (4-Microburst Analog 909/808 Clap + Rimshot) */
        if (v->c_env > 0.0005f) {
            float burst = 1.0f;
            if (v->c_age < 1500u) {
                uint32_t ph_b = v->c_age % 440u;
                burst = (ph_b < 220u) ? 1.0f : 0.18f;
            }
            v->c_age++;
            bmx_svf_run(&v->c_bp, noise);
            v->c_ph += (680.0f * pitch_mul) * v->inv_sr; if (v->c_ph >= 1.0f) v->c_ph -= 1.0f;
            float rim = bmx_sin_phase(v->c_ph) * (v->c_age < 380u ? 0.55f : 0.0f);
            float cs = (v->c_bp.bp * burst * (1.0f - kit_n * 0.30f) + rim * (0.25f + kit_n * 0.45f)) * v->c_env * v->c_vel * 0.76f;
            ml += cs * 1.08f; mr += cs * 0.92f;
            v->c_env *= c_dec;
        }

        /* 4 & 5. CLOSED / OPEN HAT (6-Osc Metallic Cluster — crisp, zero ear-fatigue!) */
        if (v->ch_env > 0.0005f || v->oh_env > 0.0005f) {
            float metal = 0.0f;
            for (int m = 0; m < 6; ++m) {
                v->h_ph[m] += (k_hat_hz[m] * pitch_mul) * v->inv_sr;
                if (v->h_ph[m] >= 1.0f) v->h_ph[m] -= 1.0f;
                metal += (v->h_ph[m] < 0.5f) ? 0.166f : -0.166f;
            }
            float raw_h = metal * 0.62f + noise * 0.38f;
            bmx_svf_run(&v->h_hp, raw_h);
            bmx_svf_run(&v->h_bp, v->h_hp.hp);
            float hsig = (v->h_bp.bp * 0.68f + v->h_hp.hp * 0.32f);
            float hs = (hsig * v->ch_env * v->ch_vel * 0.46f) + (hsig * v->oh_env * v->oh_vel * 0.52f);
            ml += hs * 0.90f; mr += hs * 1.10f;
            v->ch_env *= ch_dec;
            v->oh_env *= oh_dec;
        }

        /* 6. RIDE / TOM / COWBELL */
        if (v->r_env > 0.0005f) {
            float rf = (155.0f + kit_n * 390.0f + v->r_penv * 110.0f) * pitch_mul;
            v->r_ph1 += rf * v->inv_sr; if (v->r_ph1 >= 1.0f) v->r_ph1 -= 1.0f;
            v->r_ph2 += (rf * 1.48f) * v->inv_sr; if (v->r_ph2 >= 1.0f) v->r_ph2 -= 1.0f;
            float rt = (bmx_sin_phase(v->r_ph1) * 0.65f + bmx_sin_phase(v->r_ph2) * 0.35f);
            bmx_svf_run(&v->r_bp, rt + noise * 0.22f);
            float rs = (rt * (1.0f - kit_n * 0.45f) + v->r_bp.bp * (0.35f + kit_n * 0.45f)) * v->r_env * v->r_vel * 0.54f;
            ml += rs * 1.12f; mr += rs * 0.88f;
            v->r_env  *= r_dec;
            v->r_penv *= r_pdec;
        }

        /* Bus Slam (AP_ACCENT) + Live DJ Filter (K1 during PLAY) */
        float slam = 1.0f + v->sm_slam * 0.008f;
        ml = bmx_tanh(ml * slam);
        mr = bmx_tanh(mr * slam);
        if (!dj_open) {
            bmx_svf_run(&v->dj_l, ml);
            bmx_svf_run(&v->dj_r, mr);
            ml = dj_hp ? v->dj_l.hp : v->dj_l.lp;
            mr = dj_hp ? v->dj_r.hp : v->dj_r.lp;
        }

        out_l[i] = ml;
        out_r[i] = mr;

        float a = bmx_absf(ml); float b = bmx_absf(mr);
        float p = (a > b) ? a : b;
        if (p > blk_pk) blk_pk = p;
        if (++v->scope_div >= 3u) {
            v->scope_div = 0u;
            v->scope[v->scope_w & (BMX_SCOPE_LEN - 1u)] = (int8_t)bmx_clampi((int)(0.5f * (ml + mr) * 115.0f), -127, 127);
            v->scope_w++;
        }
    }
    v->peak = v->peak * 0.68f + blk_pk * 0.32f;
}

void bmx_303_render(bmx_303_t *v, const bmx_track_t *trk, float *out_mono, uint32_t n)
{
    float tl[BMX_MAX_BLOCK], tr[BMX_MAX_BLOCK];
    uint32_t done = 0u;
    while (done < n) {
        uint32_t sub = n - done;
        if (sub > BMX_MAX_BLOCK) sub = BMX_MAX_BLOCK;
        bmx_drums_render_stereo(v, trk, tl, tr, sub);
        for (uint32_t i = 0u; i < sub; ++i) out_mono[done + i] = 0.5f * (tl[i] + tr[i]);
        done += sub;
    }
}
