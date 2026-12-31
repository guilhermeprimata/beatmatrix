/* BEATMATRIX v2.0.0 - Top-level Acid Line Generator Engine (TB-303 + Sequencer + CHOP + FX + Undo) */
#ifndef BMX_ENGINE_H
#define BMX_ENGINE_H

#include "bmx/types.h"
#include "bmx/spsc.h"
#include "bmx/voice.h"
#include "bmx/fx.h"
#include "bmx/chop.h"

typedef enum {
    BMX_CMD_NONE = 0,
    BMX_CMD_PLAY,
    BMX_CMD_STOP,
    BMX_CMD_GEN_FULL,
    BMX_CMD_GEN_RHYTHM,
    BMX_CMD_GEN_MELODY,
    BMX_CMD_GEN_INSPIRE,
    BMX_CMD_LIVE_KEY,
    BMX_CMD_CLEAR_USER,
    BMX_CMD_ALTER_MELODY,
    BMX_CMD_ALTER_RHYTHM,
    BMX_CMD_UNDO,
    BMX_CMD_CHOP_KEYS,
    BMX_CMD_LOAD_SLOT,
    BMX_CMD_MIDI_BYTE,
    BMX_CMD_PANIC,
    BMX_CMD_SET_SPEAKER
} bmx_cmd_type_t;

typedef enum {
    BMX_OP_NONE = 0,
    BMX_OP_GEN_FULL_PARAMS,
    BMX_OP_GEN_FULL_RAND,
    BMX_OP_GEN_RHYTHM,
    BMX_OP_GEN_MELODY,
    BMX_OP_GEN_INSPIRE,
    BMX_OP_ALT_MELODY,
    BMX_OP_ALT_RHYTHM,
    BMX_OP_LOAD_SLOT
} bmx_pending_op_t;

typedef struct {
    uint32_t     sr;
    uint32_t     rng;
    uint32_t     dirty_gen;
    bool         flash_ok;
    uint32_t     flash_saves;

    bmx_track_t  live;                  /* Active playing/editing track (double-buffered from UI ops) */
    bmx_track_t  user_seed;
    bool         has_user_seed;
    uint8_t      kbd_mode;
    uint8_t      play_mode;
    uint8_t      arp_rate;
    int8_t       rec_oct;
    bool         rec_arm;
    bool         rec_replace;
    uint8_t      step_cursor;
    uint32_t     arp_sample_acc;
    uint8_t      arp_idx;
    int8_t       arp_dir;
    bmx_save_t   bank;                  /* 32 savable slots + global device settings */

    /* 8-level Undo ring buffer */
    bmx_track_t  undo_ring[BMX_UNDO_MAX];
    uint8_t      undo_head;
    uint8_t      undo_count;

    /* Sequencer transport & bar-quantized pending op */
    bool         playing;
    uint8_t      step;
    uint32_t     sample_in_step;
    uint32_t     step_len;
    uint32_t     gate_off_at;
    bool         fired;
    bool         gate_open;
    uint8_t      cur_midi;              /* Currently active MIDI note (for central-octave key LEDs) */
    uint32_t     wraps;

    uint8_t      pending_op;
    uint8_t      pending_arg;
    uint32_t     pending_seed;

    /* Audio engines */
    bmx_303_t    voice;
    bmx_fx_t     fx;
    bmx_chop_t   chop;
    bmx_spsc_t   cmd_q;

    /* Live CHOP key state mirrored for UI/LEDs */
    uint32_t     key_mask;
    uint8_t      chop_white;
    uint8_t      chop_black;

    /* MIDI I/O */
    uint8_t      midi_status;
    uint8_t      midi_d0;
    uint8_t      midi_need;
    uint8_t      midi_tx_buf[32];
    uint8_t      midi_tx_r;
    uint8_t      midi_tx_w;

    float        mono_buf[BMX_MAX_BLOCK];
    float        buf_l[BMX_MAX_BLOCK];
    float        buf_r[BMX_MAX_BLOCK];
} bmx_engine_t;

void   bmx_engine_init(bmx_engine_t *eng, uint32_t sample_rate);
void   bmx_engine_sync_hardware(bmx_engine_t *eng);
void   bmx_engine_process(bmx_engine_t *eng, float *out_lr, uint32_t frames);

/* Command posting (UI -> Audio ISR) */
bool   bmx_engine_post_play(bmx_engine_t *eng, bool start);
bool   bmx_engine_post_gen(bmx_engine_t *eng, uint8_t cmd_type, uint8_t arg, uint32_t seed);
bool   bmx_engine_post_undo(bmx_engine_t *eng);
bool   bmx_engine_post_live_key(bmx_engine_t *eng, uint8_t key_id, bool pressed);
bool   bmx_engine_post_clear_user(bmx_engine_t *eng);
bool   bmx_engine_post_chop_keys(bmx_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
bool   bmx_engine_post_load_slot(bmx_engine_t *eng, uint8_t slot);
bool   bmx_engine_post_midi_byte(bmx_engine_t *eng, uint8_t byte);
bool   bmx_engine_post_panic(bmx_engine_t *eng);
bool   bmx_engine_post_speaker(bmx_engine_t *eng, uint8_t mode);
size_t bmx_engine_pop_midi_tx(bmx_engine_t *eng, uint8_t *dst, size_t max_len);

/* Synchronous helpers for unit tests & UI direct ops */
void   bmx_engine_push_undo(bmx_engine_t *eng);
bool   bmx_engine_pop_undo(bmx_engine_t *eng);
void   bmx_engine_save_to_slot(bmx_engine_t *eng, uint8_t slot);
void   bmx_engine_load_from_slot(bmx_engine_t *eng, uint8_t slot);
uint32_t bmx_engine_step_len_for(const bmx_engine_t *eng, uint8_t s);

#endif
