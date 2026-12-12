/* SPDX-License-Identifier: GPL-3.0-only */
/* GM-347: the sound engine, after a 2018 semi-modular analog monosynth. By Luxman, with Claude.
 *
 *   Per MIDI channel one PART: its patch, its LFO (triangle, square, saw, ramp, sample & hold), its
 *   patch bay (GR_NCABLE virtual cables, source -> destination with an attenuator), its mode: MONO
 *   (one voice, last-note priority, glide, legato or multi-trigger, the VCA in DRONE if the patch says
 *   so) or POLY (a voice a key from the shared pool, the same patch).
 *
 *   A VOICE: two band-limited oscillators (triangle, saw, square, narrow pulse; octave 32'..2', osc 2
 *   detuned up to a fifth either way, hard sync 2 -> 1, osc 2 off the keyboard for drones), white
 *   noise, the mixer (whose overdrive pushes the filter), a one-pole high-pass, the four-pole ladder
 *   low-pass (resonance up to self-oscillation, envelope amount, keyboard tracking), one ADSR for
 *   both the filter and the VCA.
 *
 *   One spring reverb on the mix (gr_spring_*): two springs, dispersive all-passes in their loops (the
 *   chirp), damped, slightly wobbling.
 *
 * Header only (static functions): gm.c includes it. Floats only, no libm (fastmath.h), as everything
 * that runs in the audio interrupt. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

#define GR_BLOCK 16                    /* frames per control step (coefficients, LFO, glide, cables) */
#define GR_STACK 10                    /* held keys remembered for last-note priority */
#define GR_NCABLE 4                    /* the patch bay's cables a part */
#define GR_NV 16                       /* the voice pool (all the parts) */

enum { GR_TRI, GR_SAW, GR_SQR, GR_PUL, GR_NWAVE };                      /* oscillator waves */
enum { GL_TRI, GL_SQR, GL_SAW, GL_RAMP, GL_SH, GL_NWAVE };              /* LFO waves */
/* the patch bay: sources and destinations. GS_OSC2 and GS_NOISE are audio-rate: on a pitch they are
 * linear FM, on the cutoff, the pulse width, the VCA or a level they move it sample by sample */
enum { GS_NONE, GS_LFO_TRI, GS_LFO_SQR, GS_LFO_SAW, GS_LFO_RAMP, GS_SH, GS_ENV, GS_KB, GS_VEL, GS_MODW,
       GS_RAND, GS_OSC2, GS_NOISE, GS_N };
enum { GD_NONE, GD_PITCH, GD_OSC1, GD_OSC2, GD_PW, GD_CUT, GD_HPF, GD_RES, GD_VCA, GD_LFO, GD_MIX1, GD_MIX2,
       GD_NOISE, GD_SPRING, GD_N };

static const char *const GR_SRC_NAME[GS_N] = {"--", "LFO TRI", "LFO SQR", "LFO SAW", "LFO RAMP", "S&H", "ENV",
                                              "KB", "VEL", "MODW", "RANDOM", "OSC 2", "NOISE"};
static const char *const GR_DST_NAME[GD_N] = {"--", "PITCH", "OSC1 PIT", "OSC2 PIT", "PW", "CUTOFF", "HPF",
                                              "RESO", "VCA", "LFO RATE", "OSC1 LVL", "OSC2 LVL", "NOISE",
                                              "SPRING"};
static const char *const GR_LFO_NAME[GL_NWAVE] = {"TRI", "SQUARE", "SAW", "RAMP", "S&H"};

typedef struct { uint8_t src, dst; int8_t amt; } gr_cable_t;   /* amt -63..63 (the attenuator: -1..1) */
typedef struct { float a, d, s, r; } gr_adsr_t;                /* seconds, seconds, 0..1, seconds */

typedef struct {
    uint8_t wave[2];
    int8_t oct[2];                     /* octaves from 8' (-2 32' .. +2 2') */
    float semi2;                       /* osc 2 detune, semitones (-7..7) */
    float pw[2];                       /* pulse width of the square (0.5) / pulse (narrow) waves, 0.05..0.95 */
    uint8_t sync;                      /* osc 2 hard-synced to osc 1 */
    uint8_t kb2off;                    /* osc 2 off the keyboard: it stays on C3 (48), a drone */
    float mix1, mix2, noise;           /* the mixer, 0..1 */
    float drive;                       /* the mixer into the filter: 1 clean .. 4 overdriven */
    float hpf;                         /* Hz (20: open) */
    float cut, res;                    /* Hz; 0..1 (1: self-oscillation) */
    float fenv, fkb;                   /* octaves of envelope; keyboard tracking 0, 0.5, 1 */
    gr_adsr_t env;
    uint8_t drone;                     /* VCA open (mono): the envelope only moves the filter */
    uint8_t lfo_wave, lfo_sync;        /* GL_*; 1: restarts at each new note */
    float lfo_hz, lfo_pitch, lfo_cut, lfo_pw;   /* Hz; semitones; octaves; pulse width */
    float glide;                       /* seconds (0: none) */
    uint8_t legato;                    /* mono: a key held over another glides and does not retrigger */
    uint8_t poly;                      /* the mode the patch starts in */
    float spring;                      /* the patch's own spring send (0..1) */
    float vel;                         /* 0..1 velocity to level */
    float level;
    gr_cable_t cab[GR_NCABLE];
} gr_patch_t;

/* the controllers as the engine uses them (gm.c fills it in from the channel's; 1 / 0 the patch as it is) */
typedef struct {
    float cut;                         /* cutoff x */
    float res;                         /* resonance + (-1..1) */
    float fenv;                        /* envelope amount x (0..2) */
    float atk, dec, rel;               /* envelope times x */
    float sus;                         /* sustain level x (0..2) */
    float drive;                       /* drive x */
    float mix1, mix2, noise;           /* mixer: x, x, + */
    float fm;                          /* osc 2 -> osc 1 linear FM + (0..1) */
    float semi2;                       /* osc 2 detune + semitones */
    float lfo;                         /* LFO rate x */
    float vib;                         /* vibrato + semitones (mod wheel) */
    float modw;                        /* the mod wheel 0..1 (the patch bay's MODW) */
    float porta;                       /* glide: -1 (off) .. 0 (the patch's) .. 1 (long) */
    float hpf;                         /* high-pass x */
} gr_mod_t;

enum { GR_IDLE, GR_ATK, GR_DEC, GR_SUS, GR_REL };
typedef struct { uint8_t st; float lvl, from; } gr_env_t;

typedef struct {
    int8_t part;                       /* the channel it plays for, -1 free */
    uint8_t note, held;
    uint32_t age;
    float ph[2], o2_prev;
    float pitch, target;               /* MIDI semitones */
    float lad[4], hp;
    gr_env_t env;
    float velf, rnd;
    /* this block's, worked out by gr_voice_control */
    float dt1, dt2, pw1, pw2, g, fb, ghp, l1, l2, ln, drv, amp, fm;
    float ainc, adec, arel;
    gr_adsr_t es;
    float ak2[5], akn[5];              /* audio-rate cables: pitch 1, pitch 2, pw, cutoff, VCA; x osc 2, x noise */
    uint8_t audio;                     /* any audio-rate cable */
} gr_voice_t;

typedef struct {
    const gr_patch_t *p;
    gr_cable_t cab[GR_NCABLE];         /* the patch's, changed live (CC20..31) */
    uint8_t poly, lfo_wave;            /* the mode (CC126 / 127), the LFO's wave (CC86) */
    uint8_t drone;                     /* mono: the VCA in DRONE (CC87), from the patch */
    uint8_t keys[GR_STACK], nkeys;     /* mono: keys held, last-note priority */
    int8_t mono;                       /* mono: its voice, -1 none */
    uint8_t drone_on;                  /* mono drone: the VCA open until all notes off */
    float lfo_ph, lfo, sh, lfo_dt;
    float last;                        /* the last note played (poly glide starts there) */
    uint32_t rng;
    float spring;                      /* this block's spring send (the SPRING cable) */
} gr_part_t;

static inline float gr_hz(float semi) { return 440.0f * fm_exp2f((semi - 69.0f) * (1.0f / 12.0f)); }

static inline float gr_blep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

static inline float gr_sat(float x)    /* soft clip, tanh-like, cheap */
{
    x = fm_clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

static inline float gr_rand(uint32_t *s)   /* -1..1 */
{
    *s = *s * 1664525u + 1013904223u;
    return (float)(int32_t)*s * (1.0f / 2147483648.0f);
}

static inline float gr_k(float t, float sr)    /* a one-pole step reaching ~99% in t seconds */
{
    return t < 0.0005f ? 1.0f : 1.0f - fm_expf(-5.0f / (t * sr));
}

/* ------------------------------------------------------------- parts --- */
static void gr_part_patch(gr_part_t *x, const gr_patch_t *p)   /* a program change: the patch as it is */
{
    uint32_t i;
    x->p = p;
    for (i = 0; i < GR_NCABLE; i++)
        x->cab[i] = p->cab[i];
    x->poly = p->poly;
    x->lfo_wave = p->lfo_wave;
    x->drone = p->drone;
}

static void gr_part_init(gr_part_t *x, const gr_patch_t *p, uint32_t seed)
{
    uint32_t i;
    uint8_t *b = (uint8_t *)x;
    for (i = 0; i < sizeof *x; i++)
        b[i] = 0;
    x->mono = -1;
    x->rng = 0x2545F491u ^ (seed * 2654435761u);
    x->last = 60.0f;
    gr_part_patch(x, p);
}

static inline int gr_has_dst(const gr_part_t *x, int dst)
{
    int i;
    for (i = 0; i < GR_NCABLE; i++)
        if (x->cab[i].dst == dst && x->cab[i].src != GS_NONE && x->cab[i].amt)
            return 1;
    return 0;
}

/* the part's LFO, once a block: its phase, its value (-1..1) for the wave, the S&H on each new cycle */
static void gr_part_lfo(gr_part_t *x, float sr, uint32_t n, const gr_mod_t *m, float rate_oct)
{
    const gr_patch_t *p = x->p;
    float ph;
    x->lfo_dt = p->lfo_hz * m->lfo * fm_exp2f(fm_clampf(rate_oct, -6.0f, 6.0f)) * (float)n / sr;
    x->lfo_ph += x->lfo_dt;
    if (x->lfo_ph >= 1.0f) {
        x->lfo_ph -= fm_floorf(x->lfo_ph);
        x->sh = gr_rand(&x->rng);
    }
    ph = x->lfo_ph;
    switch (x->lfo_wave) {
    case GL_SQR: x->lfo = ph < 0.5f ? 1.0f : -1.0f; break;
    case GL_SAW: x->lfo = 1.0f - 2.0f * ph; break;     /* down */
    case GL_RAMP: x->lfo = 2.0f * ph - 1.0f; break;    /* up */
    case GL_SH: x->lfo = x->sh; break;
    default: x->lfo = 4.0f * fm_fabsf(ph - 0.5f) - 1.0f; break;
    }
}

/* a control-rate source for voice v (-1..1, or 0..1 for the one-sided) */
static inline float gr_src(const gr_part_t *x, const gr_voice_t *v, int s, const gr_mod_t *m)
{
    float ph = x->lfo_ph;
    switch (s) {
    case GS_LFO_TRI: return 4.0f * fm_fabsf(ph - 0.5f) - 1.0f;
    case GS_LFO_SQR: return ph < 0.5f ? 1.0f : -1.0f;
    case GS_LFO_SAW: return 1.0f - 2.0f * ph;
    case GS_LFO_RAMP: return 2.0f * ph - 1.0f;
    case GS_SH: return x->sh;
    case GS_ENV: return v->env.lvl;
    case GS_KB: return (v->pitch - 60.0f) * (1.0f / 24.0f);
    case GS_VEL: return v->velf;
    case GS_MODW: return m->modw;
    case GS_RAND: return v->rnd;
    default: return 0.0f;
    }
}

/* ------------------------------------------------------------ voices --- */
static void gr_gate(gr_env_t *e, int on)
{
    e->from = e->lvl;
    e->st = on ? GR_ATK : (e->st == GR_IDLE ? GR_IDLE : GR_REL);
}

static inline int gr_voice_sounding(const gr_voice_t *v) { return v->part >= 0; }

/* a voice from the pool for part c: one of its own on the same note, a free one, the oldest released,
 * the oldest; at most max voices in use */
static int gr_alloc(gr_voice_t *pool, int c, int note, uint32_t max)
{
    uint32_t i, used = 0, best_age = 0;
    int best = -1, rel = -1, free_v = -1;
    uint32_t rel_age = 0;
    if (max > GR_NV)
        max = GR_NV;
    for (i = 0; i < GR_NV; i++) {
        gr_voice_t *v = &pool[i];
        if (v->part < 0) {
            if (free_v < 0)
                free_v = (int)i;
            continue;
        }
        used++;
        if (v->part == c && v->note == note)
            return (int)i;
        if (v->env.st == GR_REL && (rel < 0 || v->age < rel_age)) {
            rel = (int)i;
            rel_age = v->age;
        }
        if (best < 0 || v->age < best_age) {
            best = (int)i;
            best_age = v->age;
        }
    }
    if (free_v >= 0 && used < max)
        return free_v;
    return rel >= 0 ? rel : best;
}

static void gr_voice_start(gr_voice_t *v, gr_part_t *x, int c, int note, int vel, float from, int retrig,
                           uint32_t age)
{
    int fresh = v->part != c;
    if (fresh) {                       /* a new voice: from silence */
        uint32_t i;
        uint8_t *b = (uint8_t *)v;
        for (i = 0; i < sizeof *v; i++)
            b[i] = 0;
        v->pitch = from;
    }
    v->part = (int8_t)c;
    v->note = (uint8_t)note;
    v->held = 1;
    v->age = age;
    v->target = (float)note;
    if (x->p->glide <= 0.0f && !fresh)
        v->pitch = v->target;
    if (retrig || fresh) {
        v->velf = (float)vel * (1.0f / 127.0f);
        v->rnd = gr_rand(&x->rng);
        gr_gate(&v->env, 1);
    }
}

static void gr_note_on(gr_part_t *x, gr_voice_t *pool, int c, int note, int vel, uint32_t max, uint32_t *age)
{
    const gr_patch_t *p = x->p;
    int i, was = x->nkeys > 0;
    for (i = 0; i < x->nkeys; i++)
        if (x->keys[i] == note) {
            for (; i + 1 < x->nkeys; i++)
                x->keys[i] = x->keys[i + 1];
            x->nkeys--;
            break;
        }
    if (x->nkeys == GR_STACK) {
        for (i = 0; i + 1 < GR_STACK; i++)
            x->keys[i] = x->keys[i + 1];
        x->nkeys--;
    }
    x->keys[x->nkeys++] = (uint8_t)note;
    if (p->lfo_sync && !was)
        x->lfo_ph = 0.0f;
    (*age)++;
    if (x->poly) {
        int k = gr_alloc(pool, c, note, max);
        if (k >= 0)
            gr_voice_start(&pool[k], x, c, note, vel, x->last, 1, *age);
    } else {
        gr_voice_t *v = x->mono >= 0 && pool[x->mono].part == c ? &pool[x->mono] : 0;
        if (!v) {
            int k = gr_alloc(pool, c, -1, max);
            if (k < 0)
                return;
            v = &pool[k];
            if (v->part >= 0 && v->part != c)
                v->part = -1;          /* stolen from another part: it starts from silence */
            x->mono = (int8_t)k;
        }
        gr_voice_start(v, x, c, note, vel, x->last, !was || !p->legato || v->env.st == GR_IDLE || v->env.st == GR_REL,
                       *age);
        if (x->drone)
            x->drone_on = 1;
    }
    x->last = (float)note;
}

static void gr_note_off(gr_part_t *x, gr_voice_t *pool, int c, int note)
{
    int i;
    for (i = 0; i < x->nkeys; i++)
        if (x->keys[i] == note) {
            for (; i + 1 < x->nkeys; i++)
                x->keys[i] = x->keys[i + 1];
            x->nkeys--;
            break;
        }
    if (x->poly) {
        for (i = 0; i < GR_NV; i++)
            if (pool[i].part == c && pool[i].note == note && pool[i].held) {
                pool[i].held = 0;
                gr_gate(&pool[i].env, 0);
            }
        return;
    }
    if (x->mono < 0 || pool[x->mono].part != c)
        return;
    if (x->nkeys) {                    /* back to the last key still held */
        gr_voice_t *v = &pool[x->mono];
        v->target = (float)x->keys[x->nkeys - 1];
        v->note = x->keys[x->nkeys - 1];
        if (!x->p->legato)
            gr_gate(&v->env, 1);
    } else {
        pool[x->mono].held = 0;
        gr_gate(&pool[x->mono].env, 0);
    }
}

/* the drone closes: the VCA, open at full, falls with the release */
static void gr_drone_close(gr_part_t *x, gr_voice_t *pool, int c)
{
    int i;
    if (!x->drone_on)
        return;
    x->drone_on = 0;
    for (i = 0; i < GR_NV; i++)
        if (pool[i].part == c && !pool[i].held) {
            pool[i].env.lvl = 1.0f;
            pool[i].env.from = 1.0f;
            pool[i].env.st = GR_REL;
        }
}

/* every key up (all notes off): the drone closes too */
static void gr_release(gr_part_t *x, gr_voice_t *pool, int c)
{
    int i;
    x->nkeys = 0;
    for (i = 0; i < GR_NV; i++)
        if (pool[i].part == c) {
            pool[i].held = 0;
            gr_gate(&pool[i].env, 0);
        }
    gr_drone_close(x, pool, c);
}

static void gr_silence(gr_part_t *x, gr_voice_t *pool, int c)
{
    int i;
    x->nkeys = 0;
    x->drone_on = 0;
    x->mono = -1;
    for (i = 0; i < GR_NV; i++)
        if (pool[i].part == c)
            pool[i].part = -1;
}

static inline float gr_env(gr_env_t *e, const gr_adsr_t *d, float inc, float dec, float rel)
{
    switch (e->st) {
    case GR_ATK:                       /* an RC charging past full: fast at first, as the analog one */
        e->lvl += (1.3f - e->lvl) * inc;
        if (e->lvl >= 1.0f) {
            e->lvl = 1.0f;
            e->from = 1.0f;
            e->st = GR_DEC;
        }
        break;
    case GR_DEC:
        e->lvl += (d->s - e->lvl) * dec;
        if (fm_fabsf(e->lvl - d->s) < 0.0005f) {
            e->lvl = d->s;
            e->st = GR_SUS;
        }
        break;
    case GR_SUS:
        e->lvl = d->s;
        break;
    case GR_REL:
        e->lvl -= e->lvl * rel;
        if (e->lvl < 0.0002f) {
            e->lvl = 0.0f;
            e->st = GR_IDLE;
        }
        break;
    default:
        break;
    }
    return e->lvl;
}

static inline float gr_glide(const gr_patch_t *p, const gr_mod_t *m)
{
    if (m->porta < -0.9f)
        return 0.0f;
    if (p->glide > 0.0f)
        return p->glide * fm_exp2f(m->porta * 3.0f);
    return m->porta > 0.05f ? 0.02f * fm_exp2f(m->porta * 4.0f) : 0.0f;
}

/* voice v's coefficients for the next n frames: the glide, the cables, the oscillators, the filters */
static void gr_voice_control(gr_voice_t *v, const gr_part_t *x, float sr, uint32_t n, float bend, float vib,
                             const gr_mod_t *m)
{
    const gr_patch_t *p = x->p;
    float glide = gr_glide(p, m), lfo = x->lfo, sum[GD_N], pitch, p1, p2, oct, fc, res, a, hpf, r1;
    int i;
    for (i = 0; i < GD_N; i++)
        sum[i] = 0.0f;
    v->audio = 0;
    for (i = 0; i < 5; i++)
        v->ak2[i] = v->akn[i] = 0.0f;
    for (i = 0; i < GR_NCABLE; i++) {  /* the patch bay */
        const gr_cable_t *cb = &x->cab[i];
        float amt = (float)cb->amt * (1.0f / 63.0f);
        if (cb->src == GS_NONE || cb->dst == GD_NONE || !cb->amt || cb->dst >= GD_N)
            continue;
        if (cb->src == GS_OSC2 || cb->src == GS_NOISE) {
            static const int8_t AT[GD_N] = {-1, 0, 0, 1, 2, 3, -1, -1, 4, -1, -1, -1, -1, -1};
            int t = AT[cb->dst];
            float k = cb->dst <= GD_OSC2 ? amt * 2.0f : cb->dst == GD_PW ? amt * 0.45f : amt;
            if (t < 0)
                continue;
            if (cb->src == GS_OSC2)
                v->ak2[t] += k;
            else
                v->akn[t] += k;
            if (cb->dst == GD_PITCH) { /* both oscillators */
                if (cb->src == GS_OSC2)
                    v->ak2[1] += k;
                else
                    v->akn[1] += k;
            }
            v->audio = 1;
            continue;
        }
        if (cb->src < GS_N)
            sum[cb->dst] += amt * gr_src(x, v, cb->src, m);
    }
    if (glide > 0.0f)
        v->pitch += (v->target - v->pitch) * gr_k(glide, sr / (float)n);
    else
        v->pitch = v->target;
    pitch = v->pitch + bend + lfo * p->lfo_pitch + fm_sin_turns(x->lfo_ph) * (vib + m->vib) + sum[GD_PITCH] * 12.0f;
    p1 = pitch + (float)p->oct[0] * 12.0f + sum[GD_OSC1] * 12.0f;
    p2 = (p->kb2off ? 48.0f + bend : pitch) + (float)p->oct[1] * 12.0f + p->semi2 + m->semi2 + sum[GD_OSC2] * 12.0f;
    v->dt1 = fm_minf(gr_hz(p1) / sr, 0.45f);
    v->dt2 = fm_minf(gr_hz(p2) / sr, 0.45f);
    v->pw1 = fm_clampf(p->pw[0] + lfo * p->lfo_pw + sum[GD_PW] * 0.45f, 0.05f, 0.95f);
    v->pw2 = fm_clampf(p->pw[1] + lfo * p->lfo_pw + sum[GD_PW] * 0.45f, 0.05f, 0.95f);
    oct = p->fenv * m->fenv * v->env.lvl + lfo * p->lfo_cut + p->fkb * (v->pitch - 60.0f) * (1.0f / 12.0f)
        + sum[GD_CUT] * 5.0f;
    fc = fm_clampf(p->cut * m->cut * fm_exp2f(fm_clampf(oct, -10.0f, 10.0f)), 20.0f, sr * 0.42f);
    res = fm_clampf(p->res + m->res + sum[GD_RES], 0.0f, 1.05f);
    v->g = 1.0f - fm_expf(-FM_TWO_PI * fc / sr);
    v->fb = res * 4.1f;
    hpf = fm_clampf(p->hpf * m->hpf * fm_exp2f(fm_clampf(sum[GD_HPF] * 5.0f, -8.0f, 8.0f)), 10.0f, sr * 0.3f);
    v->ghp = 1.0f - fm_expf(-FM_TWO_PI * hpf / sr);
    v->l1 = fm_clampf(p->mix1 * m->mix1 + sum[GD_MIX1], 0.0f, 1.5f);
    v->l2 = fm_clampf(p->mix2 * m->mix2 + (p->mix2 < 0.05f ? (m->mix2 - 1.0f) * 0.5f : 0.0f) + sum[GD_MIX2], 0.0f, 1.5f);
    v->ln = fm_clampf(p->noise + m->noise + sum[GD_NOISE], 0.0f, 1.5f);
    v->drv = fm_clampf(p->drive * m->drive, 0.5f, 16.0f);
    v->fm = fm_clampf(m->fm, 0.0f, 1.0f);
    v->amp = fm_clampf(1.0f + sum[GD_VCA], 0.0f, 2.0f);
    a = p->env.a * m->atk;
    v->ainc = a < 0.0005f ? 1.0f : 1.0f - fm_expf(-1.2f / (a * sr));
    v->es = p->env;
    v->es.s = fm_minf(p->env.s * m->sus, 1.0f);
    v->adec = gr_k(p->env.d * m->dec, sr);
    r1 = p->env.r * m->rel;
    v->arel = gr_k(r1, sr);
}

static inline float gr_osc(int w, float ph, float dt, float pw)
{
    switch (w) {
    case GR_SAW:
        return 2.0f * ph - 1.0f - gr_blep(ph, dt);
    case GR_SQR:
    case GR_PUL: {
        float t2 = ph + 1.0f - pw, dc = 2.0f * pw - 1.0f;
        if (t2 >= 1.0f)
            t2 -= 1.0f;
        return (ph < pw ? 1.0f : -1.0f) + gr_blep(ph, dt) - gr_blep(t2, dt) - dc;
    }
    default:
        return 4.0f * fm_fabsf(ph - 0.5f) - 1.0f;
    }
}

/* n frames of voice v added to out (mono); 0 when it went quiet */
static int gr_voice_render(gr_voice_t *v, const gr_part_t *x, float *out, uint32_t n, uint32_t *rng)
{
    const gr_patch_t *p = x->p;
    uint32_t j;
    int drone = !x->poly && x->drone && x->drone_on;
    float g = p->level * (1.0f - p->vel + p->vel * v->velf) * v->amp;
    float pw1 = v->pw1, pw2 = v->pw2;
    if (p->wave[0] == GR_PUL)
        pw1 = fm_clampf(pw1 * 0.25f, 0.03f, 0.5f);   /* the narrow pulse */
    if (p->wave[1] == GR_PUL)
        pw2 = fm_clampf(pw2 * 0.25f, 0.03f, 0.5f);
    for (j = 0; j < n; j++) {
        float o1, o2, nz, s, y, e, d1, d2, gg = v->g, amp = 1.0f, q1 = pw1, q2 = pw2;
        int wrap = 0;
        e = gr_env(&v->env, &v->es, v->ainc, v->adec, v->arel);
        nz = gr_rand(rng);
        d1 = v->dt1 * (1.0f + v->fm * 4.0f * v->o2_prev);
        d2 = v->dt2;
        if (v->audio) {                 /* audio-rate cables */
            float o = v->o2_prev;
            d1 *= 1.0f + v->ak2[0] * o + v->akn[0] * nz;
            d2 *= 1.0f + v->ak2[1] * o + v->akn[1] * nz;
            q1 = fm_clampf(q1 + v->ak2[2] * o + v->akn[2] * nz, 0.03f, 0.97f);
            q2 = fm_clampf(q2 + v->ak2[2] * o + v->akn[2] * nz, 0.03f, 0.97f);
            gg = fm_clampf(gg * (1.0f + v->ak2[3] * o + v->akn[3] * nz), 0.0005f, 0.95f);
            amp = fm_clampf(1.0f + v->ak2[4] * o + v->akn[4] * nz, 0.0f, 2.0f);
        }
        d1 = fm_clampf(d1, 0.0f, 0.45f);
        d2 = fm_clampf(d2, 0.0f, 0.45f);
        v->ph[0] += d1;
        if (v->ph[0] >= 1.0f) {
            v->ph[0] -= 1.0f;
            wrap = 1;
        }
        o1 = gr_osc(p->wave[0], v->ph[0], d1, q1);
        v->ph[1] += d2;
        if (v->ph[1] >= 1.0f)
            v->ph[1] -= 1.0f;
        if (p->sync && wrap && d1 > 0.0f) {
            v->ph[1] = v->ph[0] * (d2 / d1);
            v->ph[1] -= fm_floorf(v->ph[1]);
        }
        o2 = gr_osc(p->wave[1], v->ph[1], d2, q2);
        v->o2_prev = o2;
        s = gr_sat((v->l1 * o1 + v->l2 * o2 + v->ln * nz) * v->drv * 0.6f);
        v->hp += v->ghp * (s - v->hp);   /* the high-pass first */
        s -= v->hp;
        {                               /* the ladder */
            float in = gr_sat(s - v->fb * v->lad[3]);
            v->lad[0] += gg * (in - v->lad[0]);
            v->lad[1] += gg * (v->lad[0] - v->lad[1]);
            v->lad[2] += gg * (v->lad[1] - v->lad[2]);
            v->lad[3] += gg * (v->lad[2] - v->lad[3]);
            y = v->lad[3] * (1.0f + v->fb * 0.3f);
        }
        out[j] += y * (drone ? 1.0f : e * e) * g * amp;
    }
    for (j = 0; j < 4; j++)
        v->lad[j] = fm_flush(v->lad[j]);
    v->hp = fm_flush(v->hp);
    if (v->env.st == GR_IDLE && !drone) {
        v->part = -1;
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------ spring --- */
/* two springs: a delay loop each, damped and high-passed, with dispersive all-passes in the loop (the chirp
 * of a real tank) and a slow wobble of the read point. The buffers are the caller's: GR_SPRING_FLOATS */
#define GR_SP1 1531
#define GR_SP2 1879
#define GR_SPAP 6                      /* all-pass stages a spring */
#define GR_SPK 4                       /* their stretch (samples) */
#define GR_SPRING_FLOATS (GR_SP1 + GR_SP2 + 2 * GR_SPAP * 2 * GR_SPK + 8)
typedef struct {
    float *buf[2];
    uint16_t len[2], w[2];
    float *apx[2], *apy[2];            /* [GR_SPAP * GR_SPK] each: the all-passes' x and y history */
    uint8_t api;
    float lp[2], hp[2], wob;
    float in_lp;
} gr_spring_t;

static void gr_spring_init(gr_spring_t *s, float *mem)
{
    uint32_t i;
    for (i = 0; i < GR_SPRING_FLOATS; i++)
        mem[i] = 0.0f;
    s->buf[0] = mem;
    s->buf[1] = mem + GR_SP1;
    s->len[0] = GR_SP1;
    s->len[1] = GR_SP2;
    mem += GR_SP1 + GR_SP2;
    for (i = 0; i < 2; i++) {
        s->apx[i] = mem;
        mem += GR_SPAP * GR_SPK;
        s->apy[i] = mem;
        mem += GR_SPAP * GR_SPK;
        s->w[i] = 0;
        s->lp[i] = s->hp[i] = 0.0f;
    }
    s->api = 0;
    s->wob = 0.0f;
    s->in_lp = 0.0f;
}

/* one frame: mono in, stereo out (the wet only) */
static inline void gr_spring_tick(gr_spring_t *s, float in, float *l, float *r)
{
    float o[2];
    uint32_t i, k, ai = s->api;
    s->wob += 1.1f / 44100.0f;
    if (s->wob >= 1.0f)
        s->wob -= 1.0f;
    s->in_lp += 0.45f * (in - s->in_lp);            /* the transducer: no highs in */
    for (i = 0; i < 2; i++) {
        float *b = s->buf[i], d, fr, y, x;
        uint32_t len = s->len[i], rp, rq;
        float wob = fm_sin_turns(s->wob + (float)i * 0.37f) * 1.5f + 2.0f;
        d = (float)s->w[i] + (float)len - ((float)len - 4.0f) + wob;   /* read len - 4 - wob behind */
        rp = (uint32_t)d;
        fr = d - (float)rp;
        rp %= len;
        rq = rp + 1u >= len ? 0u : rp + 1u;
        y = b[rp] + (b[rq] - b[rp]) * fr;
        /* the loop: damped, high-passed, through the dispersive all-passes */
        s->lp[i] += 0.38f * (y - s->lp[i]);
        s->hp[i] += 0.02f * (s->lp[i] - s->hp[i]);
        x = s->lp[i] - s->hp[i];
        for (k = 0; k < GR_SPAP; k++) {             /* y = a x + x[n-K] - a y[n-K] */
            float *hx = s->apx[i] + k * GR_SPK, *hy = s->apy[i] + k * GR_SPK, a = -0.62f;
            float yy = a * x + hx[ai] - a * hy[ai];
            hx[ai] = x;
            hy[ai] = yy;
            x = yy;
        }
        o[i] = x;
        b[s->w[i]] = gr_sat(s->in_lp + x * 0.74f);
        if (++s->w[i] >= len)
            s->w[i] = 0;
    }
    s->api = (uint8_t)(ai + 1u >= GR_SPK ? 0u : ai + 1u);
    *l = o[0] + 0.35f * o[1];
    *r = o[1] + 0.35f * o[0];
    for (i = 0; i < 2; i++) {
        s->lp[i] = fm_flush(s->lp[i]);
        s->hp[i] = fm_flush(s->hp[i]);
    }
}
