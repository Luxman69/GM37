/* SPDX-License-Identifier: GPL-3.0-only */
/* GM-347: the sound controllers (FM1-XA's), the numbers and their slots; the engine is gr_synth.h.
 * (FM1-XA: the "analog" part, after the analog section of a 2015 analog/digital crossover synth.)
 *
 *   One monophonic part per MIDI channel: two band-limited oscillators (saw, pulse with PWM, triangle,
 *   sine, noise), hard sync (osc 2 to osc 1), ring modulation, cross-mod (osc 2 bends osc 1's
 *   frequency), a pitch sweep on osc 2 from the filter envelope (the classic sync lead), a drive, a
 *   ladder low-pass (24 or 12 dB) or a state-variable high / band-pass, two ADSRs, one LFO (pitch,
 *   cutoff, pulse width), portamento and legato, last-note priority.
 *
 * Header only (static functions): gm.c includes it, so the build lists stay as they are. Floats only,
 * no libm (fastmath.h), as everything that runs in the audio interrupt. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

#define XA_BLOCK 16                    /* frames per control step (filter coefficients, LFO, glide) */
#define XA_STACK 10                    /* held keys remembered for last-note priority */

enum { XA_SAW, XA_SQR, XA_TRI, XA_SIN, XA_NOISE };

/* FM1-XA: the sound controllers a MIDI controller can turn, per channel, on any patch (digital and analog).
 * 64 leaves the patch as it is; below and above move it either way. Standard numbers where there is one
 * (the GM2 sound controllers 71..79, portamento time 5), the general-purpose 16..19 for the analog part's
 * own controls. */
enum { XA_CC_PORTA, XA_CC_RES, XA_CC_REL, XA_CC_ATK, XA_CC_CUT, XA_CC_DEC, XA_CC_VRATE, XA_CC_VDEPTH,
       XA_CC_FENV, XA_CC_DRIVE, XA_CC_OSC2, XA_CC_XMOD, XA_CC_SWEEP, XA_CC_SUS,
       XA_CC_FATK, XA_CC_FDEC, XA_CC_FSUS, XA_CC_FREL, XA_NCC };   /* XA347: the filter envelope's own A D S R */
enum { XA_CC_NUM_PORTA = 5, XA_CC_NUM_RES = 71, XA_CC_NUM_REL = 72, XA_CC_NUM_ATK = 73, XA_CC_NUM_CUT = 74,
       XA_CC_NUM_DEC = 75, XA_CC_NUM_VRATE = 76, XA_CC_NUM_VDEPTH = 77, XA_CC_NUM_FENV = 79,
       XA_CC_NUM_DRIVE = 16, XA_CC_NUM_OSC2 = 17, XA_CC_NUM_XMOD = 18, XA_CC_NUM_SWEEP = 19,
       XA_CC_NUM_SUS = 80,             /* sustain level: general purpose 5 (no standard number) */
       /* XA347 (the SMK-37's FADER BANK): the filter envelope alone, on top of 73 / 75 / 80 / 72, which move both
        * envelopes; undefined controller numbers 102..105 */
       XA_CC_NUM_FATK = 102, XA_CC_NUM_FDEC = 103, XA_CC_NUM_FSUS = 104, XA_CC_NUM_FREL = 105 };
static inline int xa_cc_index(uint32_t num)    /* the controller number -> XA_CC_*, or -1 */
{
    switch (num) {
    case XA_CC_NUM_PORTA: return XA_CC_PORTA;
    case XA_CC_NUM_RES: return XA_CC_RES;
    case XA_CC_NUM_REL: return XA_CC_REL;
    case XA_CC_NUM_ATK: return XA_CC_ATK;
    case XA_CC_NUM_CUT: return XA_CC_CUT;
    case XA_CC_NUM_DEC: return XA_CC_DEC;
    case XA_CC_NUM_VRATE: return XA_CC_VRATE;
    case XA_CC_NUM_VDEPTH: return XA_CC_VDEPTH;
    case XA_CC_NUM_FENV: return XA_CC_FENV;
    case XA_CC_NUM_DRIVE: return XA_CC_DRIVE;
    case XA_CC_NUM_OSC2: return XA_CC_OSC2;
    case XA_CC_NUM_XMOD: return XA_CC_XMOD;
    case XA_CC_NUM_SWEEP: return XA_CC_SWEEP;
    case XA_CC_NUM_SUS: return XA_CC_SUS;
    case XA_CC_NUM_FATK: return XA_CC_FATK;
    case XA_CC_NUM_FDEC: return XA_CC_FDEC;
    case XA_CC_NUM_FSUS: return XA_CC_FSUS;
    case XA_CC_NUM_FREL: return XA_CC_FREL;
    default: return -1;
    }
}

