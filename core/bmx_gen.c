/* BEATMATRIX v1.0.0 - 16-Style Global Drum Pattern Generator & 4+4 Progressive Mutators
 * Covers all 10 Moon Series styles + 6 classic global drum genres (Dembow, Afrobeat, Garage, Breakbeat, EBM, Electro)
 * with authentic microtiming, ghost snares, crazy kicks, crazy hats, 1/32 & 1/16T rolls, and bar-4 fills! */
#include "bmx/voice.h"
#include <string.h>

const bmx_param_info_t bmx_param_info[AP_COUNT] = {
    /* GLOBAL */
    [AP_BPM]        = { "BPM",    60, 200, 128 },
    [AP_SWING]      = { "SWING",  50,  75,  54 },
    [AP_LENGTH]     = { "LENGTH",  0,   3,   2 }, /* default 32 steps (2 full bars w/ turnaround!) */
    [AP_COMPLEXITY] = { "STYLE",   0,  15,   1 }, /* 0..15 = 16 Authentic Drum Styles */
    /* ENVELOPE */
    [AP_ENV_A]      = { "K.DEC",   0, 100,  52 },
    [AP_ENV_D]      = { "S.SNAP",  0, 100,  55 },
    [AP_ENV_S]      = { "H.DEC",   0, 100,  42 },
    [AP_ENV_R]      = { "TIGHT",   0, 100,  32 },
    /* ASPECT */
    [AP_WAVE]       = { "KIT",     0, 100,  35 },
    [AP_CONTOUR]    = { "PUNCH",   0, 100,  62 },
    [AP_WARM]       = { "SUB.W",   0, 100,  64 },
    [AP_SATUR]      = { "GRIT",    0, 100,  28 },
    /* PATTERN */
    [AP_DENSITY]    = { "DENSTY", 15, 100,  68 },
    [AP_RANGE]      = { "CZ.KCK",  0, 100,  32 },
    [AP_SLIDE]      = { "CZ.HAT",  0, 100,  42 },
    [AP_CHAOS]      = { "FILLS",   0, 100,  45 },
    /* AUDIO */
    [AP_COMP]       = { "COMP",    0, 100,  46 },
    [AP_DIST]       = { "DRIVE",   0, 100,  24 },
    [AP_REVERB]     = { "ROOM",    0, 100,  18 },
    [AP_DELAY]      = { "DELAY",   0, 100,  12 },
    /* 6 LIVE DRUM PERFORMANCE KNOBS */
    [AP_CUTOFF]     = { "DJ.FLT",  0, 100,  50 },
    [AP_RESO]       = { "K.WGHT",  0, 100,  64 },
    [AP_ENVMOD]     = { "H.DEC",   0, 100,  44 },
    [AP_DECAY]      = { "ROLLS",   0, 100,  35 },
    [AP_TUNE]       = { "PITCH", -12,  12,   0 },
    [AP_ACCENT]     = { "SLAM",    0, 100,  58 }
};

static const char *const k_style_names[BMX_STYLE_COUNT] = {
    "ACID909", "TECHNO", "HOUSE",  "DNB174",
    "TRAPDRL", "BOOMBAP","KINGDUB","OUTRUN",
    "IDMGLTC", "CHIP8B", "DEMBOW", "AFROBT",
    "GARAGE",  "BREAKS", "EBMIND", "ELC808"
};

/* Recommended BPM & Swing per style */
static const uint8_t k_style_bpm[BMX_STYLE_COUNT] = {
    134, 136, 124, 174, 142, 92, 74, 114,
    118, 138, 96, 118, 132, 130, 126, 128
};
static const uint8_t k_style_swg[BMX_STYLE_COUNT] = {
    52, 51, 57, 52, 52, 62, 55, 51,
    54, 50, 52, 56, 62, 56, 50, 53
};

/* Curated community-approved Crazy Kick & Crazy Hat 16-step bitmasks */
static const uint16_t k_crazy_kicks[8] = {
    0x1111u, 0x1151u, 0x0911u, 0x2511u, 0x0491u, 0x4909u, 0x0529u, 0x1551u
};
static const uint16_t k_crazy_hats[8] = {
    0x5555u, 0xFFFFu, 0x7777u, 0xDDDDu, 0x5757u, 0xEFDFu, 0xB5B5u, 0x4A4Au
};

const char *bmx_scale_name(uint8_t scale) { return k_style_names[scale % BMX_STYLE_COUNT]; }

uint8_t bmx_track_length_steps(const bmx_track_t *t)
{
    static const uint8_t lens[4] = { 8u, 16u, 32u, 64u };
    return lens[(uint8_t)bmx_clampi(t->p[AP_LENGTH], 0, 3)];
}

/* Map active drum pieces cleanly onto central-octave keyboard LEDs (C4=60..F4=65) */
uint8_t bmx_step_to_midi(const bmx_track_t *t, const bmx_step_t *st)
{
    (void)t;
    uint8_t m = (uint8_t)(st->r_flags & 0x3Fu);
    if (m & BMX_BIT_KICK)  return 60u; /* C4 */
    if (m & BMX_BIT_SNARE) return 62u; /* D4 */
    if (m & BMX_BIT_CLAP)  return 64u; /* E4 */
    if (m & BMX_BIT_CH)    return 65u; /* F4 */
    if (m & BMX_BIT_OH)    return 67u; /* G4 */
    if (m & BMX_BIT_RIDE)  return 69u; /* A4 */
    return 60u;
}

void bmx_gen_randomize_params(bmx_track_t *t, uint32_t *rng)
{
    uint8_t st = (uint8_t)bmx_rng_range(rng, BMX_STYLE_COUNT);
    t->p[AP_COMPLEXITY] = (int16_t)st;
    t->scale            = st;
    t->p[AP_BPM]        = (int16_t)bmx_clampi((int)k_style_bpm[st] + (int)bmx_rng_range(rng, 11u) - 5, 60, 200);
    t->p[AP_SWING]      = (int16_t)k_style_swg[st];
    t->p[AP_LENGTH]     = (int16_t)(1 + (int)bmx_rng_range(rng, 3u));
    t->p[AP_ENV_A]      = (int16_t)(30 + (int)bmx_rng_range(rng, 58u));
    t->p[AP_ENV_D]      = (int16_t)(32 + (int)bmx_rng_range(rng, 55u));
    t->p[AP_ENV_S]      = (int16_t)(22 + (int)bmx_rng_range(rng, 60u));
    t->p[AP_ENV_R]      = (int16_t)(15 + (int)bmx_rng_range(rng, 50u));
    t->p[AP_WAVE]       = (int16_t)bmx_rng_range(rng, 100u);
    t->p[AP_CONTOUR]    = (int16_t)(38 + (int)bmx_rng_range(rng, 55u));
    t->p[AP_WARM]       = (int16_t)(42 + (int)bmx_rng_range(rng, 50u));
    t->p[AP_SATUR]      = (int16_t)(12 + (int)bmx_rng_range(rng, 55u));
    t->p[AP_DENSITY]    = (int16_t)(58 + (int)bmx_rng_range(rng, 38u));
    t->p[AP_RANGE]      = (int16_t)(15 + (int)bmx_rng_range(rng, 68u));
    t->p[AP_SLIDE]      = (int16_t)(20 + (int)bmx_rng_range(rng, 68u));
    t->p[AP_CHAOS]      = (int16_t)(20 + (int)bmx_rng_range(rng, 65u));
    t->p[AP_COMP]       = (int16_t)(30 + (int)bmx_rng_range(rng, 45u));
    t->p[AP_DIST]       = (int16_t)(10 + (int)bmx_rng_range(rng, 45u));
    t->p[AP_REVERB]     = (int16_t)(8 + (int)bmx_rng_range(rng, 32u));
    t->p[AP_DELAY]      = (int16_t)(st == 6u ? 42 : (int)bmx_rng_range(rng, 22u));
    t->p[AP_CUTOFF]     = 50; /* Open DJ Filter */
    t->p[AP_RESO]       = (int16_t)(48 + (int)bmx_rng_range(rng, 40u));
    t->p[AP_ENVMOD]     = (int16_t)(28 + (int)bmx_rng_range(rng, 52u));
    t->p[AP_DECAY]      = (int16_t)(15 + (int)bmx_rng_range(rng, 55u));
    t->p[AP_TUNE]       = (int16_t)((int)bmx_rng_range(rng, 7u) - 3);
    t->p[AP_ACCENT]     = (int16_t)(42 + (int)bmx_rng_range(rng, 45u));
}

void bmx_gen_rhythm(bmx_track_t *t, uint32_t *rng)
{
    uint8_t st    = (uint8_t)bmx_clampi(t->p[AP_COMPLEXITY], 0, 15);
    t->scale      = st;
    uint8_t dens  = (uint8_t)bmx_clampi(t->p[AP_DENSITY], 15, 100);
    uint8_t czk   = (uint8_t)bmx_clampi(t->p[AP_RANGE], 0, 100);
    uint8_t czh   = (uint8_t)bmx_clampi(t->p[AP_SLIDE], 0, 100);
    uint8_t fills = (uint8_t)bmx_clampi(t->p[AP_CHAOS], 0, 100);

    uint16_t ckm = k_crazy_kicks[bmx_rng_range(rng, 8u)];
    uint16_t chm = k_crazy_hats[bmx_rng_range(rng, 8u)];

    for (uint8_t s = 0u; s < BMX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t m = 0u;
        uint8_t vel = 96u;
        int8_t roll = 0;
        int8_t micro = 0;

        switch (st) {
        case 0u: case 1u: /* ACID 909 / BERLIN TECHNO */
            if ((p & 3u) == 0u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 114u; }
            if (p == 4u || p == 12u) m |= BMX_BIT_CLAP;
            if ((p & 3u) == 2u) { m |= BMX_BIT_OH; vel = 92u; } else m |= BMX_BIT_CH;
            if (st == 1u && (p == 2u || p == 6u || p == 10u || p == 14u)) m |= BMX_BIT_RIDE;
            break;
        case 2u: /* DEEP / CHICAGO HOUSE */
            if ((p & 3u) == 0u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 110u; }
            if (p == 4u || p == 12u) { m |= (BMX_BIT_CLAP | BMX_BIT_SNARE); micro = 1; }
            if ((p & 3u) == 2u) { m |= BMX_BIT_OH; micro = 2; }
            if ((p & 1u) == 1u) { m |= BMX_BIT_CH; vel = 68u; micro = 3; }
            break;
        case 3u: /* 174 DNB / AMEN JUNGLE */
            if (p == 0u || p == 10u || (bar == 3u && p == 14u)) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 116u; }
            if (p == 4u || p == 12u) { m |= BMX_BIT_SNARE | BMX_BIT_ACC; vel = 118u; }
            if (p == 7u || p == 9u || p == 15u) { m |= (BMX_BIT_SNARE | BMX_BIT_GHOST); vel = 54u; }
            if ((p & 1u) == 0u) m |= BMX_BIT_CH;
            if (p == 14u) m |= BMX_BIT_RIDE;
            break;
        case 4u: /* TRAP / UK DRILL */
            if (p == 0u || p == 6u || (p == 10u && (bar & 1u))) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 118u; }
            if (p == 8u || (bar == 3u && p == 11u)) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP | BMX_BIT_ACC); vel = 116u; }
            if ((p & 1u) == 0u) m |= BMX_BIT_CH;
            if ((p == 6u || p == 14u) && bmx_rng_range(rng, 100u) < (uint32_t)(45u + czh / 2u)) {
                m |= BMX_BIT_CH; roll = (bmx_rng_range(rng, 2u) ? 2 : 1); /* 1/16T triplet or 1/32 roll! */
            }
            break;
        case 5u: /* BOOM-BAP / DILLA */
            if (p == 0u || p == 7u || p == 10u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; micro = (p == 0u ? 0 : 2); }
            if (p == 4u || p == 12u) { m |= BMX_BIT_SNARE | BMX_BIT_ACC; micro = 4; }
            if ((p & 1u) == 0u) { m |= BMX_BIT_CH; vel = ((p & 3u) == 2u) ? 84u : 66u; micro = 3; }
            if (p == 15u && (bar & 1u)) { m |= (BMX_BIT_SNARE | BMX_BIT_GHOST); vel = 52u; }
            break;
        case 6u: /* KINGSTON ONE-DROP / STEPPERS DUB */
            if (p == 8u || (bar == 2u && (p & 3u) == 0u)) { m |= BMX_BIT_KICK | BMX_BIT_ACC; }
            if (p == 8u) { m |= BMX_BIT_CLAP; micro = 2; }
            if ((p & 1u) == 0u) { m |= BMX_BIT_CH; vel = ((p & 3u) == 2u) ? 88u : 58u; micro = 2; }
            if (p == 14u && bar == 3u) { m |= BMX_BIT_SNARE; roll = 1; }
            break;
        case 7u: /* 80S OUTRUN / LINN */
            if (p == 0u || p == 6u || p == 8u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; }
            if (p == 4u || p == 12u) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP | BMX_BIT_ACC); vel = 116u; }
            if ((p & 1u) == 0u) m |= BMX_BIT_CH;
            if (p == 14u) m |= BMX_BIT_OH;
            break;
        case 8u: /* IDM / GLITCH */
            if (p == 0u || p == 5u || p == 11u) m |= BMX_BIT_KICK;
            if (p == 4u || p == 13u) { m |= BMX_BIT_SNARE; if (p == 13u) roll = 2; }
            if (((p * 7u) % 16u) < 7u) { m |= BMX_BIT_CH; micro = (int8_t)(p & 3u); }
            if (p == 9u) m |= BMX_BIT_RIDE;
            break;
        case 9u: /* 8-BIT / 16-BIT ARCADE */
            if (p == 0u || p == 6u || p == 8u || p == 14u) m |= BMX_BIT_KICK;
            if (p == 4u || p == 12u) m |= BMX_BIT_SNARE | BMX_BIT_ACC;
            if ((p & 1u) == 0u) m |= BMX_BIT_CH;
            break;
        case 10u: /* DEMBOW / REGGAETON (3+3+2 iconic Latin pulse!) */
            if ((p & 3u) == 0u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 116u; }
            if (p == 3u || p == 6u || p == 11u || p == 14u) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP); vel = 108u; }
            if ((p & 1u) == 0u) { m |= BMX_BIT_CH; vel = 72u; }
            break;
        case 11u: /* AFROBEAT / AFRO-HOUSE */
            if (p == 0u || p == 4u || p == 8u || p == 12u) { m |= BMX_BIT_KICK; }
            if (p == 3u || p == 6u || p == 10u || p == 14u) { m |= BMX_BIT_CLAP; micro = 2; }
            if (p == 2u || p == 5u || p == 9u || p == 13u) { m |= BMX_BIT_RIDE; vel = 82u; }
            m |= BMX_BIT_CH;
            break;
        case 12u: /* UK GARAGE 2-STEP */
            if (p == 0u || p == 10u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; }
            if (p == 4u || p == 12u) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP); micro = 2; }
            if (p == 2u || p == 6u || p == 10u || p == 14u) { m |= BMX_BIT_OH; micro = 4; }
            if (p == 3u || p == 9u || p == 15u) { m |= BMX_BIT_CH; vel = 76u; micro = 4; }
            break;
        case 13u: /* BIG BEAT / BREAKBEAT */
            if (p == 0u || p == 2u || p == 10u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; }
            if (p == 4u || p == 12u) { m |= BMX_BIT_SNARE | BMX_BIT_ACC; }
            if (p == 7u || p == 9u) { m |= (BMX_BIT_SNARE | BMX_BIT_GHOST); vel = 56u; }
            if ((p & 1u) == 0u) m |= BMX_BIT_CH;
            if (p == 14u) m |= BMX_BIT_OH;
            break;
        case 14u: /* EBM / INDUSTRIAL */
            if ((p & 3u) == 0u || (p == 14u && (bar & 1u))) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 120u; }
            if (p == 4u || p == 12u) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP | BMX_BIT_ACC); vel = 118u; }
            if ((p & 1u) == 0u) m |= BMX_BIT_RIDE;
            break;
        default: /* 15: ELECTRO / MIAMI 808 */
            if (p == 0u || p == 6u || p == 10u) { m |= BMX_BIT_KICK | BMX_BIT_ACC; vel = 116u; }
            if (p == 4u || p == 12u) { m |= (BMX_BIT_SNARE | BMX_BIT_CLAP); vel = 112u; }
            if (p == 2u || p == 8u || p == 14u) m |= BMX_BIT_RIDE; /* 808 Cowbell! */
            m |= BMX_BIT_CH;
            break;
        }

        /* Crazy Kicks & Crazy Hats curated overlays */
        if (czk > 25u && ((ckm >> p) & 1u) && bmx_rng_range(rng, 100u) < (uint32_t)(czk - 15u)) {
            m |= BMX_BIT_KICK;
        }
        if (czh > 25u && ((chm >> p) & 1u) && bmx_rng_range(rng, 100u) < (uint32_t)(czh - 15u)) {
            m |= ((p & 3u) == 2u && bmx_rng_range(rng, 100u) < 30u) ? BMX_BIT_OH : BMX_BIT_CH;
            if (czh > 65u && p >= 12u && bmx_rng_range(rng, 100u) < 35u) roll = 1;
        }
        /* Density thinning for sparse grooves */
        if (dens < 55u && p > 0u && (m & BMX_BIT_CH) && !(m & (BMX_BIT_KICK | BMX_BIT_SNARE))) {
            if (bmx_rng_range(rng, 100u) > (uint32_t)(dens + 25u)) m &= (uint8_t)~BMX_BIT_CH;
        }
        /* Bar-4 turnaround fill */
        if (bar == 3u && p >= 12u && fills > 25u && bmx_rng_range(rng, 100u) < fills) {
            m |= BMX_BIT_SNARE;
            vel = (uint8_t)(86u + (p - 12u) * 10u);
            if (p >= 14u && fills > 55u) roll = (p == 15u) ? 2 : 1;
        }

        t->steps[s].r_flags = m;
        t->steps[s].gate    = vel;
        t->steps[s].degree  = roll;
        t->steps[s].oct     = micro;
        t->steps[s].m_flags = (roll > 0) ? BMX_MF_SLIDE : 0u;
    }
    /* Guarantee beat 1 always hits! */
    if ((t->steps[0].r_flags & 0x3Fu) == 0u) t->steps[0].r_flags |= BMX_BIT_KICK | BMX_BIT_ACC;
}

/* GLO Hold (in BEATMATRIX) = Generate new Kit Timbre/Tuning while keeping exact Groove pattern! */
void bmx_gen_melody(bmx_track_t *t, uint32_t *rng)
{
    t->p[AP_WAVE]    = (int16_t)bmx_rng_range(rng, 100u);
    t->p[AP_CONTOUR] = (int16_t)(35 + (int)bmx_rng_range(rng, 60u));
    t->p[AP_ENV_A]   = (int16_t)(28 + (int)bmx_rng_range(rng, 60u));
    t->p[AP_ENV_D]   = (int16_t)(30 + (int)bmx_rng_range(rng, 58u));
    t->p[AP_ENV_S]   = (int16_t)(22 + (int)bmx_rng_range(rng, 62u));
    t->p[AP_TUNE]    = (int16_t)((int)bmx_rng_range(rng, 9u) - 4);
    for (uint8_t s = 0u; s < BMX_STEPS; ++s) {
        t->steps[s].m_flags = (uint8_t)((t->steps[s].m_flags & 1u) | ((bmx_rng_range(rng, 6u) & 7u) << 1));
    }
}

void bmx_gen_full(bmx_track_t *t, uint32_t *rng)
{
    if (t) t->reserved = BMX_ORIGIN_GEN;
    t->root = 36u;
    bmx_gen_rhythm(t, rng);
    t->used = 1u;
}

/* Top-row 4 Alterers (FX..LFO): Mutate Fills, Rolls, Ghost Notes & Accents (keeps core Kick/Snare) */
void bmx_alter_melody(bmx_track_t *t, uint8_t level_1_4, uint32_t *rng)
{
    static const uint8_t k_prob[4] = { 16u, 32u, 52u, 78u };
    uint8_t prob = k_prob[(level_1_4 > 0u ? level_1_4 - 1u : 0u) & 3u];
    for (uint8_t s = 0u; s < BMX_STEPS; ++s) {
        if (bmx_rng_range(rng, 100u) >= prob) continue;
        uint32_t r = bmx_rng_range(rng, 100u);
        if (r < 35u) {
            t->steps[s].degree = (int8_t)((t->steps[s].degree == 0) ? (1 + (level_1_4 >= 3u ? 1 : 0)) : 0);
            t->steps[s].m_flags = (t->steps[s].degree > 0) ? BMX_MF_SLIDE : 0u;
        } else if (r < 70u) {
            t->steps[s].r_flags ^= BMX_BIT_ACC;
        } else {
            t->steps[s].r_flags ^= (BMX_BIT_RIDE | BMX_BIT_GHOST);
        }
    }
}

/* Bottom-row 4 Alterers (HOME..SEQ): Mutate Kick/Snare/Hat Groove Skeleton */
void bmx_alter_rhythm(bmx_track_t *t, uint8_t level_1_4, uint32_t *rng)
{
    static const uint8_t k_prob[4] = { 14u, 28u, 48u, 72u };
    uint8_t prob = k_prob[(level_1_4 > 0u ? level_1_4 - 1u : 0u) & 3u];
    for (uint8_t s = 1u; s < BMX_STEPS; ++s) {
        if (bmx_rng_range(rng, 100u) >= prob) continue;
        uint32_t r = bmx_rng_range(rng, 100u);
        if (r < 34u)      t->steps[s].r_flags ^= BMX_BIT_KICK;
        else if (r < 62u) t->steps[s].r_flags ^= BMX_BIT_CH;
        else if (r < 84u) t->steps[s].r_flags ^= BMX_BIT_CLAP;
        else              t->steps[s].r_flags ^= BMX_BIT_OH;
    }
    if ((t->steps[0].r_flags & 0x3Fu) == 0u) t->steps[0].r_flags |= BMX_BIT_KICK;
}

void bmx_track_init_default(bmx_track_t *t, uint32_t *rng)
{
    memset(t, 0, sizeof(*t));
    for (int i = 0; i < AP_COUNT; ++i) t->p[i] = bmx_param_info[i].def;
    t->root  = 36u;
    t->scale = 1u; /* BERLIN TECHNO */
    bmx_gen_full(t, rng);
}


/* Groove INSPIRE / POLISH: preserves user's recorded downbeat & drum/perc skeleton (~75%),
 * adds ghost notes, crisp hats/shakers, microtiming humanize, rolls/flams & bar-4 fill! */
void bmx_gen_inspire(bmx_track_t *t, const bmx_track_t *user_src, uint32_t *rng)
{
    if (!t || !user_src || !rng) return;
    *t = *user_src;
    uint8_t len = bmx_track_length_steps(t);
    uint8_t active = 0u;
    for (uint8_t s = 0u; s < len; ++s) {
        if (user_src->steps[s].r_flags & BMX_RF_ON) active++;
    }
    if (active == 0u) {
        bmx_gen_full(t, rng);
        t->reserved = BMX_ORIGIN_INSPIRED;
        return;
    }
    for (uint8_t s = 0u; s < len; ++s) {
        bmx_step_t *st = &t->steps[s];
        uint8_t m = (uint8_t)(st->r_flags & BMX_RF_ON);
        if (m) {
            if ((s & 3u) == 0u && bmx_rng_range(rng, 100u) < 60u) st->r_flags |= BMX_BIT_ACC;
            if ((s & 1u) && bmx_rng_range(rng, 100u) < 35u) st->m_flags |= BMX_MF_SLIDE;
        } else {
            /* Add pocket hats/shakers or ghost hits without overwriting user skeleton */
            if (((s & 1u) == 0u) && bmx_rng_range(rng, 100u) < 42u) {
                st->r_flags = (uint8_t)(BMX_BIT_CH | BMX_BIT_GHOST);
                st->gate    = (uint8_t)(52u + bmx_rng_range(rng, 26u));
            } else if ((s >= len - 3u) && bmx_rng_range(rng, 100u) < 62u) {
                st->r_flags = (uint8_t)(BMX_BIT_SNARE | BMX_BIT_ACC);
                st->gate    = 106u;
                st->m_flags |= BMX_MF_SLIDE;
            }
        }
    }
    t->reserved = BMX_ORIGIN_INSPIRED;
}
