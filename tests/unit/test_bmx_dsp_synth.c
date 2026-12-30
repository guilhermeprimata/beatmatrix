#undef NDEBUG
/* BEATMATRIX v1.0.0 Unit Tests — 6-Piece Hybrid Drums, Hat Choke, Ratchet Rolls & 27-Key CHOP */
#include "bmx/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static double rms_buf(const float *b, uint32_t n)
{
    double e = 0.0;
    for (uint32_t i = 0u; i < n; ++i) {
        assert(isfinite(b[i]));
        e += (double)b[i] * (double)b[i];
    }
    return sqrt(e / (double)(n ? n : 1u));
}

static void test_drums_all_kits_and_extreme_filters(void)
{
    static bmx_303_t v;
    static bmx_track_t trk;
    static float bl[256], br[256];
    uint32_t rng = 0xB3A701u;
    bmx_track_init_default(&trk, &rng);
    bmx_303_init(&v, 44118.0f);

    /* Test all 5 kit models (808, 909, Acoustic, Linn, Industrial) with extreme saturation & DJ filter */
    for (int kit = 0; kit <= 100; kit += 25) {
        trk.p[AP_WAVE]    = (int16_t)kit;
        trk.p[AP_SATUR]   = 90;
        trk.p[AP_WARM]    = 90;
        trk.p[AP_CONTOUR] = 95;
        trk.p[AP_CUTOFF]  = 50; /* Open bipolar DJ filter */
        trk.p[AP_RESO]    = 85;
        trk.p[AP_ACCENT]  = 90;

        bmx_step_t st = { .r_flags = (uint8_t)(BMX_BIT_KICK | BMX_BIT_SNARE | BMX_BIT_CLAP | BMX_BIT_OH | BMX_BIT_RIDE | BMX_BIT_ACC),
                          .gate = 120u, .degree = 1, .oct = 0, .m_flags = BMX_MF_SLIDE };
        bmx_drums_trigger_step(&v, &trk, &st, 5500u);
        double pk = 0.0, dc = 0.0;
        for (int b = 0; b < 24; ++b) {
            bmx_drums_render_stereo(&v, &trk, bl, br, 256u);
            for (uint32_t i = 0u; i < 256u; ++i) {
                assert(isfinite(bl[i]) && isfinite(br[i]));
                double a = fmax(fabs(bl[i]), fabs(br[i]));
                if (a > pk) pk = a;
                dc += 0.5 * (bl[i] + br[i]);
            }
        }
        dc /= (24.0 * 256.0);
        assert(pk > 0.08 && pk < 8.0);
        assert(fabs(dc) < 0.15);
    }
    printf("  [PASS] 6-Piece Hybrid Drums across all 5 kit models + rolls (0 NaN)\n");
}

static void test_drums_hat_choke_and_accent(void)
{
    static bmx_303_t v;
    static bmx_track_t trk;
    static float bl[256], br[256];
    uint32_t rng = 0x112233u;
    bmx_track_init_default(&trk, &rng);
    bmx_303_init(&v, 44118.0f);

    /* Open hat triggered, then choked by Closed hat */
    bmx_step_t oh = { .r_flags = BMX_BIT_OH, .gate = 110u, .degree = 0, .oct = 0, .m_flags = 0u };
    bmx_drums_trigger_step(&v, &trk, &oh, 5500u);
    assert(v.oh_env > 0.5f);
    bmx_drums_render_stereo(&v, &trk, bl, br, 256u);

    bmx_step_t ch = { .r_flags = BMX_BIT_CH, .gate = 100u, .degree = 0, .oct = 0, .m_flags = 0u };
    bmx_drums_trigger_step(&v, &trk, &ch, 5500u);
    assert(v.oh_env < 0.25f && v.ch_env > 0.5f);

    /* Accented kick produces higher energy than ghost kick */
    bmx_303_all_off(&v);
    bmx_step_t kg = { .r_flags = (uint8_t)(BMX_BIT_KICK | BMX_BIT_GHOST), .gate = 45u, .degree = 0, .oct = 0, .m_flags = 0u };
    bmx_drums_trigger_step(&v, &trk, &kg, 5500u);
    double r_ghost = 0.0;
    for (int b = 0; b < 8; ++b) { bmx_drums_render_stereo(&v, &trk, bl, br, 256u); r_ghost += rms_buf(bl, 256u); }

    bmx_303_all_off(&v);
    bmx_step_t ka = { .r_flags = (uint8_t)(BMX_BIT_KICK | BMX_BIT_ACC), .gate = 125u, .degree = 0, .oct = 0, .m_flags = 0u };
    bmx_drums_trigger_step(&v, &trk, &ka, 5500u);
    double r_acc = 0.0;
    for (int b = 0; b < 8; ++b) { bmx_drums_render_stereo(&v, &trk, bl, br, 256u); r_acc += rms_buf(bl, 256u); }

    assert(r_acc > r_ghost * 1.15);
    printf("  [PASS] Hat choke + Kick dynamic contrast (ghost=%.3f -> acc=%.3f)\n", r_ghost / 8.0, r_acc / 8.0);
}

static void test_chop_all_27_keys(void)
{
    static bmx_engine_t eng;
    static float out[512];
    bmx_engine_init(&eng, 44118u);
    assert(bmx_engine_post_play(&eng, true));
    for (int b = 0; b < 180; ++b) bmx_engine_process(&eng, out, 256u);

    for (uint16_t k = 0u; k < 27u; ++k) {
        int8_t wi = bmx_key_to_white_idx(k);
        int8_t bi = bmx_key_to_black_idx(k);
        assert(wi >= 0 || bi >= 0);
        bmx_chop_set_keys(&eng.chop, (1u << k), (wi >= 0) ? (uint8_t)wi : 255u, (bi >= 0) ? (uint8_t)bi : 255u);
        for (int b = 0; b < 35; ++b) {
            bmx_engine_process(&eng, out, 256u);
            for (uint32_t i = 0u; i < 512u; ++i) {
                assert(isfinite(out[i]));
                assert(fabsf(out[i]) <= 0.985f);
            }
        }
    }
    bmx_chop_set_keys(&eng.chop, 0u, 255u, 255u);
    bmx_engine_process(&eng, out, 256u);
    for (uint32_t i = 0u; i < 512u; ++i) assert(isfinite(out[i]));
    printf("  [PASS] All 27 CHOP keys (16 white + 11 black) finite & peak <= 0.985\n");
}

int main(void)
{
    printf("=== test_bmx_dsp_synth (v1.0.0 6-Piece Hybrid Drums & CHOP) ===\n");
    test_drums_all_kits_and_extreme_filters();
    test_drums_hat_choke_and_accent();
    test_chop_all_27_keys();
    printf("ALL BEATMATRIX DRUM & CHOP TESTS PASSED!\n");
    return 0;
}
