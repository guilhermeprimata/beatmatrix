#undef NDEBUG
/* BEATMATRIX v1.0.0 Unit Tests — 16-Style Drum Generator, 4+4 Alterers, Undo, Controls, Flash A/B & UI */
#include "bmx/engine.h"
#include "bmx/storage.h"
#include "bmx/ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_16_styles_and_glo_invariants(void)
{
    static bmx_track_t trk, copy;
    uint32_t rng = 0x98765432u;
    bmx_track_init_default(&trk, &rng);

    for (uint8_t style = 0u; style < BMX_STYLE_COUNT; ++style) {
        trk.p[AP_COMPLEXITY] = (int16_t)style;
        for (int trial = 0; trial < 12; ++trial) {
            bmx_gen_full(&trk, &rng);
            uint8_t len = bmx_track_length_steps(&trk);
            assert(len == 8u || len == 16u || len == 32u || len == 64u);
            assert(trk.steps[0].r_flags & BMX_RF_ON);
            for (uint8_t s = 0u; s < len; ++s) {
                uint8_t midi = bmx_step_to_midi(&trk, &trk.steps[s]);
                assert(midi >= 60u && midi <= 69u);
            }
        }
    }

    /* GLO Hold (New Kit/Flavor) MUST preserve drum trigger pattern bit-for-bit! */
    copy = trk;
    bmx_gen_melody(&trk, &rng);
    for (uint8_t s = 0u; s < BMX_STEPS; ++s) {
        assert((trk.steps[s].r_flags & BMX_RF_ON) == (copy.steps[s].r_flags & BMX_RF_ON));
    }

    /* GLO Tap (New Rhythm) regenerates rhythm keeping step 0 active */
    bmx_gen_rhythm(&trk, &rng);
    assert(trk.steps[0].r_flags & BMX_RF_ON);
    printf("  [PASS] 16-Style drum generator & GLO Tap/Hold invariants (192 trials)\n");
}

static void test_alterers_strength(void)
{
    static bmx_track_t orig, trk;
    uint32_t rng = 0x5555AAAAu;
    bmx_track_init_default(&orig, &rng);
    orig.p[AP_LENGTH] = 2; /* 32 steps */
    bmx_gen_full(&orig, &rng);

    uint32_t fill_changes[4] = { 0, 0, 0, 0 };
    uint32_t rhy_changes[4]  = { 0, 0, 0, 0 };
    for (int trial = 0; trial < 120; ++trial) {
        for (uint8_t lv = 1u; lv <= 4u; ++lv) {
            trk = orig;
            bmx_alter_melody(&trk, lv, &rng);
            for (uint8_t s = 0u; s < 32u; ++s) {
                if (trk.steps[s].degree  != orig.steps[s].degree  ||
                    trk.steps[s].oct     != orig.steps[s].oct     ||
                    trk.steps[s].r_flags != orig.steps[s].r_flags ||
                    trk.steps[s].gate    != orig.steps[s].gate) {
                    fill_changes[lv - 1u]++;
                }
            }
            if (trk.p[AP_WAVE] != orig.p[AP_WAVE] || trk.p[AP_SATUR] != orig.p[AP_SATUR]) {
                fill_changes[lv - 1u]++;
            }

            trk = orig;
            bmx_alter_rhythm(&trk, lv, &rng);
            for (uint8_t s = 0u; s < 32u; ++s) {
                if (trk.steps[s].r_flags != orig.steps[s].r_flags ||
                    trk.steps[s].gate    != orig.steps[s].gate    ||
                    trk.steps[s].degree  != orig.steps[s].degree) {
                    rhy_changes[lv - 1u]++;
                }
            }
        }
    }
    assert(fill_changes[3] >= fill_changes[0]);
    assert(rhy_changes[3]  >  rhy_changes[0] * 2u);
    printf("  [PASS] 4+4 Drum Alterers scale cleanly (Kit/Fills L1=%u..L4=%u, Groove L1=%u..L4=%u)\n",
           fill_changes[0], fill_changes[3], rhy_changes[0], rhy_changes[3]);
}

static void test_control_map_undo_and_flash(void)
{
    static bmx_engine_t eng, eng2;
    static bmx_ui_t ui;
    static float out[512];
    bmx_engine_init(&eng, 44118u);
    bmx_ui_init(&ui, bmx_hal_display_framebuffer());
    ui.screen = BMX_SCR_PARAMS;

    assert(ui.param_page == PG_GLOBAL);
    eng.live.p[AP_BPM] = 126;
    for (int i = 1; i <= 6; ++i) {
        bmx_ui_on_encoder(&ui, &eng, BMX_ENC_K1, 1);
        assert(eng.live.p[AP_BPM] == 126 + i);
    }
    assert(eng.live.p[AP_BPM] == 132);
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_SELECT, 1);
    assert(ui.param_page == PG_ENVELOPE);

    /* OCT+ starts PLAY */
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_PLUS, true);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_PLUS, false);
    bmx_engine_process(&eng, out, 256u);
    assert(eng.playing && ui.screen == BMX_SCR_PLAY);

    int16_t cut0 = eng.live.p[AP_CUTOFF];
    int16_t tun0 = eng.live.p[AP_TUNE];
    int16_t acc0 = eng.live.p[AP_ACCENT];
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_K1, 2);
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_PRESETS, 1);
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_ALGORITHM, 1);
    assert(eng.live.p[AP_CUTOFF] > cut0);
    assert(eng.live.p[AP_TUNE]   > tun0);
    assert(eng.live.p[AP_ACCENT] > acc0);

    /* During PLAY, SELECT cycles edit pages live */
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_SELECT, 1);
    assert(ui.screen == BMX_SCR_PARAMS && ui.param_page == PG_GLOBAL);
    int16_t bpm_play = eng.live.p[AP_BPM];
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_K1, 1);
    assert(eng.live.p[AP_BPM] == bpm_play + 1);
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_SELECT, -1);
    assert(ui.screen == BMX_SCR_PLAY);

    /* OCT- stops PLAY */
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_MINUS, true);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_MINUS, false);
    bmx_engine_process(&eng, out, 256u);
    assert(!eng.playing && ui.screen == BMX_SCR_PARAMS);

    /* REC tap -> PLAY undo */
    bmx_track_t before = eng.live;
    bmx_ui_on_button(&ui, &eng, BMX_BTN_REC, true);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_REC, false);
    bmx_engine_process(&eng, out, 256u);
    assert(memcmp(&before.steps, &eng.live.steps, sizeof(before.steps)) != 0);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_PLAY, true);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_PLAY, false);
    bmx_engine_process(&eng, out, 256u);
    assert(memcmp(&before.steps, &eng.live.steps, sizeof(before.steps)) == 0);

    /* SAVE Hold -> Slots -> Flash A/B */
    bmx_ui_on_button(&ui, &eng, BMX_BTN_SAVE, true);
    bmx_ui_service(&ui, &eng, 750u);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_SAVE, false);
    assert(ui.screen == BMX_SCR_SLOTS);
    bmx_ui_on_encoder(&ui, &eng, BMX_ENC_SELECT, 5);
    assert(ui.slot_cursor == 5u);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_PLUS, true);
    bmx_ui_on_button(&ui, &eng, BMX_BTN_OCT_PLUS, false);
    assert(ui.flash_save_req && eng.bank.slots[5].used == 1u);

    bmx_storage_io_t sio = {
        .read       = bmx_hal_storage_read,
        .erase_slot = bmx_hal_storage_erase_slot,
        .write      = bmx_hal_storage_write,
        .slot_count = (uint32_t)bmx_hal_storage_slot_count()
    };
    assert(bmx_storage_save(&sio, &eng.bank, true) == BMX_STORE_OK);
    assert(bmx_storage_load(&sio, &eng2.bank, NULL));
    assert(eng2.bank.slots[5].used == 1u && eng2.bank.active_slot == 5u);

    for (uint8_t s = 0u; s < BMX_SCR_COUNT; ++s) {
        ui.screen = (bmx_screen_t)s;
        ui.needs_redraw = true;
        bmx_ui_render(&ui, &eng);
        assert(ui.gfx.dirty);
        bmx_gfx_clear_dirty(&ui.gfx);
    }
    for (uint16_t b = 0u; b < BMX_BTN_COUNT; ++b) assert(bmx_ui_btn_led(&ui, &eng, b) <= 3u);
    for (uint16_t k = 0u; k < 27u; ++k) assert(bmx_ui_key_led(&ui, &eng, k) <= 3u);
    printf("  [PASS] Control map, Undo, Save/Load Slots + Flash A/B + all Boom-Bot UI screens\n");
}

int main(void)
{
    printf("=== test_bmx_seq_stack (v1.0.0) ===\n");
    test_16_styles_and_glo_invariants();
    test_alterers_strength();
    test_control_map_undo_and_flash();
    printf("ALL BEATMATRIX GENERATOR, CONTROL & UI TESTS PASSED!\n");
    return 0;
}
