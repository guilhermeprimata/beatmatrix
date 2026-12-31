/* BEATMATRIX v1.0.0 - 16-Style Hybrid Drum Machine & Rhythm Generator Types (FM-1_753) */
#ifndef BMX_TYPES_H
#define BMX_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BMX_MAGIC          0x31584D42u /* 'BMX1' */
#define BMX_FORMAT_VERSION 1u
#define BMX_MAX_BLOCK      256u
#define BMX_CTRL_BLOCK     8u

#define BMX_STEPS          64u
#define BMX_SLOTS          32u
#define BMX_UNDO_MAX       8u

/* 6-piece drum trigger bitmask (packed in r_flags bits 0..5!) */
#define BMX_BIT_KICK   0x01u
#define BMX_BIT_SNARE  0x02u
#define BMX_BIT_CLAP   0x04u
#define BMX_BIT_CH     0x08u
#define BMX_BIT_OH     0x10u
#define BMX_BIT_RIDE   0x20u
#define BMX_BIT_ACC    0x40u
#define BMX_BIT_GHOST  0x80u

/* Compatibility aliases for shared UI/test step ring */
#define BMX_RF_ON      0x3Fu
#define BMX_RF_TIE     0x00u
#define BMX_RF_ACCENT  BMX_BIT_ACC
#define BMX_MF_SLIDE   0x01u

/* Editable parameters (0..25):
 * 5 Pages x 4 Knobs (0..19) + 6 Live Drum Performance Knobs (20..25) */
typedef enum {
    /* Page 0: GLOBAL */
    AP_BPM = 0,     /* 60..200 BPM */
    AP_SWING,       /* 50..75 % */
    AP_LENGTH,      /* 0..3 -> 8, 16, 32, 64 steps */
    AP_COMPLEXITY,  /* 0..15 -> 16 Drum Styles! */
    /* Page 1: ENVELOPE (Kit Contour) */
    AP_ENV_A,       /* 0..100 Kick Decay */
    AP_ENV_D,       /* 0..100 Snare Snap/Decay */
    AP_ENV_S,       /* 0..100 Hat/Cymbal Decay */
    AP_ENV_R,       /* 0..100 Kit Tightness */
    /* Page 2: ASPECT (Kit Timbre) */
    AP_WAVE,        /* 0..100 Kit Model (808 -> 909 -> Acoustic -> Linn -> Industrial) */
    AP_CONTOUR,     /* 0..100 Punch / Transient Wavelet Attack */
    AP_WARM,        /* 0..100 Sub-Harmonic Weight */
    AP_SATUR,       /* 0..100 Analog Tape Grit */
    /* Page 3: PATTERN (Groove & Variation Controls) */
    AP_DENSITY,     /* 15..100 % Overall Density */
    AP_RANGE,       /* 0..100 % Crazy Kicks */
    AP_SLIDE,       /* 0..100 % Crazy Hats & Rolls */
    AP_CHAOS,       /* 0..100 % Ghost Notes & Bar-4 Fills */
    /* Page 4: AUDIO (Single-Knob Drum Bus FX Macros) */
    AP_COMP,        /* 0..100 % Bus Glue Compressor */
    AP_DIST,        /* 0..100 % Drum Saturation / Drive */
    AP_REVERB,      /* 0..100 % Studio/Gated Room Reverb (HPF 260 Hz) */
    AP_DELAY,       /* 0..100 % Synced Dub Delay */
    /* 6 Live Drum Performance Knobs (PLAY Screen) */
    AP_CUTOFF,      /* 0..100 % Bipolar DJ Filter (50=Open, <47=LP, >53=HP) */
    AP_RESO,        /* 0..100 % Kick Punch & Sub Weight */
    AP_ENVMOD,      /* 0..100 % Hat/Ride Decay Macro */
    AP_DECAY,       /* 0..100 % Live Roll/Fill Boost */
    AP_TUNE,        /* -12..+12 semitones Global Kit Pitch */
    AP_ACCENT,      /* 0..100 % Bus Slam & Accent Punch */
    AP_COUNT
} bmx_acid_param_t;

typedef enum {
    PG_GLOBAL = 0,
    PG_ENVELOPE,
    PG_ASPECT,
    PG_PATTERN,
    PG_AUDIO,
    PG_COUNT
} bmx_param_page_t;

typedef struct {
    uint8_t r_flags;   /* bits 0..5 = 6-piece drum mask, bit 6 = ACC, bit 7 = GHOST */
    uint8_t gate;      /* velocity 35..127 */
    int8_t  degree;    /* sub-step roll mode: 0=none, 1=1/32, 2=1/16T triplet, 3=quad */
    int8_t  oct;       /* microtiming delay ticks (0..10) */
    uint8_t m_flags;   /* bit0=roll/accent indicator, bits1..3=kit flavor tweak */
} bmx_step_t;

#define BMX_STYLE_COUNT 16u

typedef struct {
    uint8_t    used;
    uint8_t    root;          /* Base kit tuning MIDI (36..48) */
    uint8_t    scale;         /* Active Drum Style 0..15 */
    uint8_t    reserved;
    int16_t    p[AP_COUNT];
    bmx_step_t steps[BMX_STEPS];
} bmx_track_t;

typedef struct {
    uint32_t    magic;
    uint8_t     active_slot;
    uint8_t     speaker_mode;
    uint8_t     midi_ch;
    uint8_t     reserved;
    bmx_track_t slots[BMX_SLOTS];
} bmx_save_t;

typedef struct {
    const char *name;
    int16_t     min;
    int16_t     max;
    int16_t     def;
} bmx_param_info_t;

extern const bmx_param_info_t bmx_param_info[AP_COUNT];


/* Track Origin & Safe Live/Step/Arp Keyboard Recording Modes (v2) */
#define BMX_ORIGIN_GEN      0u
#define BMX_ORIGIN_USER     1u
#define BMX_ORIGIN_INSPIRED 2u
#define BMX_KBD_CHOP        0u
#define BMX_KBD_PLAY        1u
#define BMX_MF_RAW_MIDI     0x80u

typedef enum {
    BMX_PMODE_LIVE = 0,
    BMX_PMODE_STEP,
    BMX_PMODE_ARP_UP,
    BMX_PMODE_ARP_DN,
    BMX_PMODE_ARP_UD,
    BMX_PMODE_ARP_RND,
    BMX_PMODE_COUNT
} bmx_play_mode_t;

#endif
