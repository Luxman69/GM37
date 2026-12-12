#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# GM-347: the 128 presets (16 families of 8), all original, into firmware/src/dsp/gr_patches.h.
# Cables: (source, destination, amount in percent); the amount is stored as -63..63 (CC 20..31: value 64 + it).
# The levels come from tools/gr_levels.txt (written by tools/gr_level.sh: each preset rendered on the host
# and evened out); a preset missing there plays at 1.
#   python3 tools/gen_gr_patches.py
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'firmware', 'src', 'dsp', 'gr_patches.h')
LEVELS = os.path.join(HERE, 'gr_levels.txt')

D = dict(w1='SAW', w2='SAW', o1=0, o2=0, semi2=0.0, pw1=.5, pw2=.5, sync=0, kb2off=0, m1=.8, m2=0.0, nz=0.0,
         drive=1.5, hpf=20, cut=800, res=.2, fenv=2.0, fkb=.5, a=.003, d=.3, s=.7, r=.2, drone=0, lw='TRI',
         lhz=5.0, lpitch=0.0, lcut=0.0, lpw=0.0, lsync=0, glide=0.0, legato=0, poly=0, spring=.15, vel=.4, cab=())

FAM = []   # (family name, [(name, overrides), ...8])


def fam(name, *patches):
    assert len(patches) == 8, name
    FAM.append((name, patches))


fam('Bass',
    ('Nonna Bass', dict(w2='SQR', o2=-1, m2=.6, cut=180, res=.35, fenv=4.2, d=.4, s=.8, r=.08, drive=1.8)),
    ('Round Sub', dict(w1='TRI', w2='SQR', o1=-1, o2=-1, m1=.9, m2=.3, cut=260, res=.05, fenv=1.0, s=.9, glide=.05, legato=1)),
    ('Saw Growl', dict(w2='SAW', semi2=.12, m2=.7, cut=150, res=.45, fenv=3.6, drive=3.0, d=.35, s=.75, r=.1)),
    ('Pulse Bass', dict(w1='PUL', w2='SQR', o2=-1, m2=.5, pw1=.6, cut=240, res=.3, fenv=3.0, lpw=.15, lhz=.35, s=.85, r=.1)),
    ('Fifth Bass', dict(w2='SAW', semi2=7, m2=.45, cut=200, res=.4, fenv=3.5, drive=2.6, d=.3, s=.7, r=.08)),
    ('Sync Bass', dict(w2='SAW', sync=1, semi2=5, m1=.3, m2=.8, cut=500, res=.25, fenv=2.4, d=.25, s=.6, r=.08,
                       cab=(('ENV', 'OSC2', 40),))),
    ('Rubber Bass', dict(w1='SQR', w2='TRI', o2=-1, m2=.6, cut=130, res=.55, fenv=4.5, a=.002, d=.18, s=.3, r=.1, glide=.03, legato=1)),
    ('Deep Ladder', dict(w2='SAW', o2=-1, semi2=-.08, m2=.8, cut=90, res=.75, fenv=3.0, fkb=1.0, d=.6, s=.5, r=.15, drive=2.2)),
)
fam('Lead',
    ('Classic Lead', dict(w2='SAW', semi2=.1, m2=.7, cut=900, res=.3, fenv=2.5, s=.9, glide=.03, legato=1, vel=.3)),
    ('Fat Twin', dict(w2='SAW', o2=-1, semi2=.15, m2=.8, cut=650, res=.35, fenv=3.0, drive=3.2, s=.9, glide=.05, legato=1)),
    ('Square Song', dict(w1='SQR', w2='SQR', o2=1, semi2=.05, m1=.7, m2=.35, cut=1400, res=.2, fenv=1.5, lpitch=.12, s=.9, glide=.02, legato=1)),
    ('Reso Whistle', dict(w1='TRI', m1=.6, cut=1200, res=.95, fenv=1.2, fkb=1.0, a=.04, s=.9, r=.3, lpitch=.15, glide=.07, legato=1)),
    ('Fifth Lead', dict(w2='SAW', semi2=7, m2=.55, cut=1100, res=.3, fenv=2.0, drive=2.2, s=.9, glide=.03, legato=1)),
    ('Pulse Lead', dict(w1='PUL', w2='SQR', o2=-1, m2=.3, cut=1600, res=.15, fenv=1.2, lpw=.1, lhz=6, s=.9, glide=.02, legato=1)),
    ('Glide Lead', dict(w2='SQR', o2=1, m2=.4, cut=1000, res=.45, fenv=2.0, glide=.18, legato=1, s=.85, r=.3)),
    ('Scream Lead', dict(w2='SAW', semi2=.2, m2=.8, cut=700, res=.85, fenv=3.0, drive=4.0, a=.01, s=.85, r=.25, glide=.04, legato=1)),
)
fam('Sync FM',
    ('Sync Sweep', dict(w2='SAW', sync=1, semi2=7, m1=.2, m2=.8, cut=2500, res=.15, fenv=1.0, s=.9, r=.3,
                        cab=(('ENV', 'OSC2', 60),), glide=.03, legato=1)),
    ('Sync Stab', dict(w2='SAW', sync=1, m1=.3, m2=.8, cut=1500, res=.3, fenv=2.0, a=.001, d=.25, s=.2, r=.2,
                       cab=(('ENV', 'OSC2', 80),))),
    ('Sync Scream', dict(w2='SQR', sync=1, semi2=3, m1=.2, m2=.8, cut=1800, res=.4, drive=3.0, s=.9,
                         cab=(('LFO_TRI', 'OSC2', 35),), lhz=.3, glide=.03, legato=1)),
    ('Env Sync', dict(w1='SQR', w2='SAW', sync=1, o2=1, m1=.2, m2=.8, cut=2000, res=.2, fenv=.8, a=.6, d=1.5, s=.6, r=.6,
                      cab=(('ENV', 'OSC2', 55),))),
    ('FM Bell', dict(w1='TRI', w2='TRI', o2=1, semi2=7, m1=.8, m2=0, cut=5000, res=0, fenv=.5, a=.001, d=1.2, s=0, r=.9,
                     poly=1, spring=.3, cab=(('OSC2', 'OSC1', 45), ('ENV', 'VCA', 0)))),
    ('FM Growl', dict(w2='SQR', o2=-1, m1=.8, cut=500, res=.4, fenv=2.5, drive=2.5, s=.8,
                      cab=(('OSC2', 'OSC1', 30), ('ENV', 'CUT', 20)))),
    ('FM Metal', dict(w1='SQR', w2='TRI', semi2=6.3, m1=.7, cut=2200, res=.3, fenv=1.0, a=.001, d=.7, s=.2, r=.5,
                      cab=(('OSC2', 'OSC1', 70),))),
    ('Noise FM', dict(w1='TRI', m1=.8, cut=1500, res=.5, fenv=1.0, s=.8, cab=(('NOISE', 'OSC1', 15), ('MODW', 'CUT', 40)))),
)
fam('Drone',
    ('Low Drone', dict(w2='SAW', o1=-1, o2=-1, semi2=.06, m2=.8, cut=250, res=.4, fenv=1.0, a=2.0, d=3.0, s=.6, r=3.0,
                       drone=1, lcut=.6, lhz=.08, spring=.25)),
    ('Fifth Drone', dict(w2='SAW', o1=-1, semi2=7, m2=.6, cut=400, res=.3, fenv=1.0, a=1.5, d=2.0, s=.7, r=2.5,
                         drone=1, lcut=.5, lhz=.1, spring=.3)),
    ('Dark Drone', dict(w1='SQR', w2='SAW', o1=-2, o2=-1, semi2=-.1, m2=.8, cut=160, res=.65, fenv=1.5, a=3, d=3, s=.5, r=4,
                        drone=1, lcut=.8, lhz=.05, drive=2.5)),
    ('S&H Drone', dict(w2='SQR', o1=-1, semi2=12.0 - 12, m2=.6, cut=500, res=.7, fenv=.5, a=1, d=2, s=.8, r=3, drone=1,
                       lw='SH', lhz=3.0, lcut=1.0, spring=.4)),
    ('Wind Drone', dict(m1=0, nz=.9, cut=700, res=.85, fenv=1.0, a=2, d=2, s=.7, r=3, drone=1, lcut=1.5, lhz=.12, fkb=1.0,
                        spring=.35)),
    ('Pulse Drone', dict(w1='PUL', w2='PUL', o1=-1, o2=-1, semi2=.08, m2=.7, cut=600, res=.35, fenv=.8, a=1, d=2, s=.7, r=3,
                         drone=1, lpw=.3, lhz=.15)),
    ('Sync Drone', dict(w2='SAW', sync=1, o1=-1, m1=.2, m2=.8, cut=900, res=.3, a=2, d=2, s=.8, r=3, drone=1,
                        cab=(('LFO_TRI', 'OSC2', 25),), lhz=.07)),
    ('Abyss Drone', dict(w1='TRI', w2='SAW', o1=-2, o2=-2, semi2=.15, m1=.9, m2=.5, nz=.05, cut=120, res=.8, fenv=2.0,
                         a=4, d=4, s=.6, r=3, drone=1, lcut=.7, lhz=.04, drive=3.0, spring=.4)),
)
fam('Techno',
    ('Techno Stab', dict(w2='SAW', semi2=7, m2=.6, cut=900, res=.45, fenv=2.5, a=.001, d=.18, s=0, r=.15, spring=.3, poly=1)),
    ('Detroit Bass', dict(w1='SQR', w2='SAW', o2=-1, m1=.6, m2=.6, cut=220, res=.5, fenv=3.0, d=.2, s=.4, r=.08, drive=2.5)),
    ('Warehouse', dict(w2='SQR', o2=-1, semi2=.1, m2=.6, cut=300, res=.6, fenv=3.5, d=.15, s=.1, r=.1, drive=3.5)),
    ('Berlin Pulse', dict(w1='PUL', o1=-1, m1=.9, cut=350, res=.55, fenv=2.5, d=.12, s=0, r=.1, lpw=.2, lhz=.2, spring=.25)),
    ('Minimal Blip', dict(w1='TRI', o1=1, m1=.9, cut=2000, res=.6, fenv=1.0, a=.001, d=.06, s=0, r=.05, spring=.3)),
    ('Industrial', dict(w2='SQR', semi2=6.1, m2=.7, nz=.2, cut=600, res=.7, fenv=2.0, d=.3, s=.3, r=.1, drive=5.0,
                        cab=(('OSC2', 'CUT', 25),))),
    ('Pump Bass', dict(w2='SAW', o2=-1, m2=.7, cut=200, res=.3, fenv=3.0, a=.05, d=.25, s=.2, r=.1, drive=2.0)),
    ('Dub Stab', dict(w1='SQR', w2='SQR', semi2=7, m1=.6, m2=.5, cut=700, res=.4, fenv=2.0, d=.2, s=0, r=.3, spring=.6)),
)
fam('Acid',
    ('Acid Line', dict(w2='SAW', semi2=.09, m2=.7, cut=140, res=.72, fenv=5.0, fkb=.5, d=.18, s=.0, r=.06, drive=2.2,
                       glide=.045, legato=1, vel=.5)),
    ('Acid Square', dict(w1='SQR', m1=.9, cut=150, res=.75, fenv=4.6, d=.2, s=0, r=.06, drive=2.0, glide=.04, legato=1)),
    ('Acid Scream', dict(w2='SAW', semi2=.12, m2=.7, cut=200, res=.92, fenv=5.0, d=.3, s=.1, r=.08, drive=4.5, glide=.05, legato=1)),
    ('Acid Slide', dict(w2='SQR', m2=.4, cut=180, res=.7, fenv=4.0, d=.25, s=.2, r=.08, drive=2.0, glide=.12, legato=1)),
    ('Acid Sub', dict(w2='SQR', o2=-1, m2=.7, cut=120, res=.65, fenv=4.0, d=.2, s=.1, r=.06, drive=2.0, glide=.05, legato=1)),
    ('Acid Nasal', dict(w1='PUL', m1=.9, hpf=200, cut=260, res=.8, fenv=4.0, d=.2, s=.1, r=.06, drive=2.5, glide=.04, legato=1)),
    ('Acid Drive', dict(w2='SAW', o2=1, m2=.3, cut=160, res=.8, fenv=5.0, d=.22, s=0, r=.06, drive=6.0, glide=.04, legato=1)),
    ('Acid Wobble', dict(w2='SAW', semi2=.1, m2=.7, cut=200, res=.75, fenv=2.5, d=.3, s=.4, r=.08, drive=2.5,
                         lcut=2.0, lhz=3.0, lsync=1, glide=.04, legato=1)),
)
fam('Keys',
    ('Poly Keys', dict(w2='SQR', o2=1, m2=.3, cut=1200, res=.15, fenv=1.5, a=.002, d=1.0, s=.3, r=.4, poly=1, spring=.2)),
    ('Soft Keys', dict(w1='TRI', w2='SAW', semi2=.07, m1=.8, m2=.3, cut=900, res=.1, fenv=1.2, a=.004, d=1.4, s=.4, r=.5, poly=1)),
    ('Poly Organ', dict(w1='SQR', w2='TRI', o2=1, m1=.6, m2=.6, cut=3000, res=0, fenv=0, a=.002, d=.1, s=1, r=.05, poly=1, spring=.25)),
    ('Clav Pulse', dict(w1='PUL', w2='PUL', o2=1, m2=.3, hpf=150, cut=1800, res=.35, fenv=2.0, a=.001, d=.35, s=.2, r=.12, poly=1)),
    ('Poly Brass', dict(w2='SAW', semi2=.1, m2=.7, cut=600, res=.15, fenv=2.0, a=.05, d=.5, s=.7, r=.3, poly=1)),
    ('Bell Keys', dict(w1='TRI', w2='SQR', o2=2, m1=.8, m2=.2, cut=4000, res=.1, fenv=.5, a=.001, d=1.5, s=.1, r=1.0, poly=1,
                       spring=.35, cab=(('OSC2', 'OSC1', 20),))),
    ('Wurly Tri', dict(w1='TRI', w2='SQR', m1=.8, m2=.25, cut=1500, res=.2, fenv=1.0, a=.003, d=1.2, s=.35, r=.3, poly=1,
                       lw='TRI', lhz=5.5, cab=(('LFO_TRI', 'VCA', 15),))),
    ('Poly Stab', dict(w2='SAW', semi2=-.1, m2=.7, cut=800, res=.3, fenv=2.5, a=.001, d=.25, s=.0, r=.2, poly=1, spring=.3)),
)
fam('Pads',
    ('Warm Pad', dict(w2='SAW', semi2=.12, m2=.7, cut=700, res=.15, fenv=1.0, a=.8, d=1.5, s=.8, r=1.5, poly=1, spring=.4,
                      lpitch=.05, lhz=.3)),
    ('Slow Pad', dict(w2='SQR', o2=-1, m2=.5, cut=500, res=.2, fenv=1.5, a=2.0, d=2.0, s=.7, r=2.5, poly=1, spring=.45)),
    ('PWM Pad', dict(w1='SQR', w2='SQR', semi2=.08, m1=.6, m2=.6, cut=1000, res=.1, fenv=.8, a=.6, d=1, s=.8, r=1.5, poly=1,
                     lpw=.25, lhz=.4, spring=.4)),
    ('Fifth Pad', dict(w2='SAW', semi2=7, m2=.5, cut=800, res=.2, fenv=1.0, a=1.0, d=1.5, s=.8, r=1.8, poly=1, spring=.45)),
    ('Dark Pad', dict(w2='SAW', o2=-1, semi2=.1, m2=.7, cut=300, res=.35, fenv=1.5, a=1.5, d=2, s=.7, r=2.5, poly=1,
                      lcut=.4, lhz=.1, spring=.5)),
    ('Glass Pad', dict(w1='TRI', w2='TRI', o2=1, semi2=.05, m1=.7, m2=.5, hpf=300, cut=4000, res=.3, fenv=.5, a=.5, d=1.5, s=.7,
                       r=2.0, poly=1, spring=.5)),
    ('Swell Pad', dict(w2='SAW', semi2=.15, m2=.7, cut=250, res=.3, fenv=3.0, a=2.5, d=3, s=.8, r=2.0, poly=1, spring=.45)),
    ('Choir Tri', dict(w1='TRI', w2='SAW', semi2=.1, m1=.8, m2=.25, hpf=250, cut=1300, res=.5, fenv=.5, a=.7, d=1.5, s=.8, r=1.5,
                       poly=1, lpitch=.08, lhz=4.5, spring=.45)),
)
fam('Plucks',
    ('Saw Pluck', dict(w2='SAW', semi2=.1, m2=.6, cut=300, res=.3, fenv=4.0, a=.001, d=.25, s=0, r=.25, poly=1, spring=.25)),
    ('Pulse Pluck', dict(w1='PUL', w2='SQR', m2=.3, cut=400, res=.35, fenv=3.5, a=.001, d=.2, s=0, r=.2, poly=1, spring=.25)),
    ('Marimba', dict(w1='TRI', w2='TRI', o2=2, m1=.9, m2=.15, cut=1500, res=.4, fenv=1.5, a=.001, d=.35, s=0, r=.3, poly=1)),
    ('Kalimba', dict(w1='TRI', w2='SQR', o2=1, semi2=7, m1=.9, m2=.1, cut=2500, res=.3, fenv=1.0, a=.001, d=.5, s=0, r=.4, poly=1,
                     spring=.3)),
    ('Wood Pluck', dict(w1='SQR', m1=.8, nz=.15, hpf=200, cut=900, res=.6, fenv=3.0, a=.001, d=.12, s=0, r=.1, poly=1)),
    ('Harp Pluck', dict(w1='TRI', w2='SAW', o2=1, m1=.8, m2=.2, cut=2000, res=.2, fenv=2.0, a=.001, d=.8, s=0, r=.7, poly=1,
                        spring=.35)),
    ('Spring Pluck', dict(w2='SQR', o2=1, m2=.3, cut=600, res=.5, fenv=3.0, a=.001, d=.2, s=0, r=.2, poly=1, spring=.8)),
    ('Fifth Pluck', dict(w2='SAW', semi2=7, m2=.5, cut=350, res=.4, fenv=3.5, a=.001, d=.22, s=0, r=.2, poly=1, spring=.3)),
)
fam('Brass Str',
    ('Mono Brass', dict(w2='SAW', semi2=.1, m2=.7, cut=500, res=.15, fenv=2.5, a=.06, d=.4, s=.75, r=.2, glide=.02, legato=1)),
    ('Horn Swell', dict(w2='SQR', m2=.4, cut=350, res=.1, fenv=2.0, a=.35, d=.8, s=.8, r=.4, lpitch=.08, lhz=5.0)),
    ('Brass Stab', dict(w2='SAW', semi2=-.08, m2=.7, cut=700, res=.2, fenv=2.5, a=.01, d=.3, s=.3, r=.2, poly=1)),
    ('Solo String', dict(w2='SAW', semi2=.06, m2=.6, hpf=120, cut=1500, res=.15, fenv=.8, a=.25, d=.5, s=.9, r=.5,
                         lpitch=.15, lhz=5.5, glide=.04, legato=1)),
    ('Cello Tri', dict(w1='TRI', w2='SAW', o1=-1, o2=-1, m1=.7, m2=.4, cut=900, res=.2, fenv=.8, a=.2, d=.5, s=.9, r=.4,
                       lpitch=.12, lhz=5.0, glide=.05, legato=1)),
    ('Tuba', dict(w1='SQR', w2='SAW', o1=-1, o2=-1, m1=.6, m2=.4, cut=260, res=.1, fenv=1.5, a=.04, d=.4, s=.8, r=.15)),
    ('Fanfare', dict(w2='SAW', semi2=7, m2=.5, cut=900, res=.2, fenv=2.0, a=.03, d=.3, s=.7, r=.25, poly=1, spring=.3)),
    ('Bowed Saw', dict(w2='SAW', semi2=.15, m2=.7, cut=600, res=.3, fenv=1.5, a=.5, d=1, s=.8, r=1.0, poly=1,
                       lpitch=.1, lhz=4.8, spring=.35)),
)
fam('Perc',
    ('Analog Kick', dict(w1='TRI', o1=-1, m1=1.0, cut=300, res=.2, fenv=1.0, a=.001, d=.35, s=0, r=.3, fkb=0,
                         cab=(('ENV', 'PITCH', 30),), vel=.6)),
    ('Deep Kick', dict(w1='TRI', o1=-2, m1=1.0, cut=200, res=.3, fenv=1.5, a=.001, d=.6, s=0, r=.5, fkb=0,
                       cab=(('ENV', 'PITCH', 40),), drive=2.0, vel=.6)),
    ('Tom Low', dict(w1='TRI', o1=-1, m1=.9, nz=.1, cut=800, res=.3, fenv=1.0, a=.001, d=.4, s=0, r=.4,
                     cab=(('ENV', 'PITCH', 12),), spring=.3, vel=.6, poly=1)),
    ('Tom High', dict(w1='TRI', m1=.9, nz=.1, cut=1200, res=.3, fenv=1.0, a=.001, d=.3, s=0, r=.3,
                      cab=(('ENV', 'PITCH', 12),), spring=.3, vel=.6, poly=1)),
    ('Snare Tone', dict(w1='TRI', m1=.5, nz=.8, hpf=200, cut=3000, res=.2, fenv=1.0, a=.001, d=.18, s=0, r=.18,
                        cab=(('ENV', 'PITCH', 10),), spring=.35, vel=.6, poly=1)),
    ('Clap Noise', dict(m1=0, nz=1.0, hpf=700, cut=1800, res=.5, fenv=1.0, a=.001, d=.12, s=0, r=.25, spring=.5, vel=.6, poly=1)),
    ('Hi-Hat', dict(m1=0, nz=1.0, hpf=6000, cut=9000, res=.2, fenv=.5, a=.001, d=.05, s=0, r=.05, fkb=0, vel=.6, poly=1)),
    ('Cowbell', dict(w1='SQR', w2='SQR', o1=1, o2=1, semi2=7.6, m1=.6, m2=.6, hpf=400, cut=2500, res=.5, fenv=.5, a=.001,
                     d=.25, s=0, r=.25, vel=.6, poly=1)),
)
fam('Spring',
    ('Spring Drop', dict(w1='TRI', w2='SQR', o2=1, m1=.8, m2=.2, cut=2500, res=.3, fenv=1.0, a=.001, d=.15, s=0, r=.2, poly=1,
                         spring=1.0)),
    ('Surf Twang', dict(w2='SQR', m2=.3, cut=1200, res=.3, fenv=2.0, a=.001, d=.6, s=.3, r=.4, spring=.9, lpitch=.15, lhz=6.0)),
    ('Dub Spring', dict(w1='SQR', w2='SQR', semi2=7, m1=.6, m2=.4, cut=500, res=.5, fenv=2.0, a=.001, d=.15, s=0, r=.2,
                        spring=1.0, poly=1)),
    ('Spring Hit', dict(m1=0, nz=1.0, hpf=500, cut=4000, res=.4, fenv=1.0, a=.001, d=.04, s=0, r=.05, spring=1.0, poly=1)),
    ('Splash', dict(w2='SAW', semi2=.2, m2=.6, nz=.4, cut=1500, res=.5, fenv=2.5, a=.001, d=.3, s=0, r=.3, spring=1.0, poly=1)),
    ('Spring Pad', dict(w1='TRI', w2='SAW', semi2=.1, m2=.4, cut=1000, res=.2, fenv=.8, a=.8, d=1.5, s=.8, r=1.5, poly=1,
                        spring=.9)),
    ('Boing', dict(w1='TRI', m1=.9, cut=1500, res=.6, fenv=1.0, a=.001, d=.3, s=0, r=.3, spring=1.0,
                   cab=(('ENV', 'PITCH', -25),))),
    ('Cave', dict(w1='SQR', w2='TRI', o1=-1, m1=.5, m2=.5, cut=400, res=.6, fenv=1.0, a=.01, d=.5, s=.2, r=.8, spring=1.0, poly=1)),
)
fam('Cables',
    ('S&H Filter', dict(w2='SAW', semi2=.1, m2=.7, cut=600, res=.75, fenv=.5, s=.9, r=.3, lw='SH', lhz=8.0,
                        cab=(('SH', 'CUT', 45),))),
    ('Noise Cutoff', dict(w2='SQR', m2=.5, cut=500, res=.7, fenv=1.0, s=.9, cab=(('NOISE', 'CUT', 40),))),
    ('Osc2 FM Cut', dict(w2='SQR', semi2=7, o2=-1, m2=.3, cut=700, res=.6, fenv=1.0, s=.9, cab=(('OSC2', 'CUT', 60),))),
    ('Env Pitch', dict(w1='SQR', w2='SAW', m2=.5, cut=1200, res=.3, fenv=1.0, a=.001, d=.4, s=.3, r=.3,
                       cab=(('ENV', 'PITCH', 20), ('ENV', 'PW', -30)))),
    ('Vel Bright', dict(w2='SAW', semi2=.1, m2=.6, cut=250, res=.4, fenv=1.0, a=.003, d=.6, s=.5, r=.3, poly=1,
                        cab=(('VEL', 'CUT', 60), ('VEL', 'RES', 20)))),
    ('Random Pitch', dict(w1='TRI', w2='TRI', semi2=12, m1=.7, m2=.4, cut=2000, res=.3, a=.002, d=.3, s=.2, r=.4, spring=.5,
                          cab=(('RAND', 'PITCH', 6), ('RAND', 'CUT', 30)), poly=1)),
    ('Mod Wheel PW', dict(w1='SQR', w2='PUL', semi2=.07, m1=.6, m2=.6, cut=1500, res=.2, fenv=.8, s=.9,
                          cab=(('MODW', 'PW', 80), ('LFO_TRI', 'PW', 15)), lhz=.5)),
    ('Kb HPF', dict(w2='SAW', semi2=.1, m2=.7, hpf=100, cut=3000, res=.5, fenv=.5, s=.9, cab=(('KB', 'HPF', 70), ('LFO_SAW', 'VCA', 20)), lhz=6)),
)
fam('Arp',
    ('Arp Saw', dict(w2='SAW', semi2=.1, m2=.6, cut=500, res=.4, fenv=3.0, a=.001, d=.15, s=0, r=.12, spring=.3)),
    ('Arp Square', dict(w1='SQR', w2='SQR', o2=1, m2=.3, cut=900, res=.3, fenv=2.0, a=.001, d=.12, s=.1, r=.1, spring=.3)),
    ('Arp Pluck', dict(w1='PUL', w2='TRI', o2=1, m2=.4, cut=700, res=.5, fenv=3.0, a=.001, d=.1, s=0, r=.1, spring=.35)),
    ('Arp Sync', dict(w2='SAW', sync=1, semi2=9, m1=.2, m2=.8, cut=2000, res=.2, fenv=1.0, a=.001, d=.15, s=0, r=.12,
                      cab=(('ENV', 'OSC2', 50),))),
    ('Arp Tri', dict(w1='TRI', w2='TRI', o2=1, m1=.8, m2=.3, cut=3000, res=.3, fenv=1.0, a=.001, d=.2, s=0, r=.2, spring=.4)),
    ('Arp Acid', dict(w2='SAW', m2=.4, cut=180, res=.8, fenv=4.5, a=.001, d=.14, s=0, r=.06, drive=3.0, glide=.02)),
    ('Arp Bell', dict(w1='TRI', w2='TRI', semi2=7, o2=1, m1=.8, cut=4000, res=.1, a=.001, d=.5, s=0, r=.4, spring=.4,
                      cab=(('OSC2', 'OSC1', 35),))),
    ('Arp Noise', dict(w1='SQR', m1=.6, nz=.4, cut=1200, res=.7, fenv=2.0, a=.001, d=.08, s=0, r=.08, spring=.3)),
)
fam('FX',
    ('Laser', dict(w1='SQR', m1=.8, cut=3000, res=.6, a=.001, d=.4, s=0, r=.3, cab=(('ENV', 'PITCH', 90),), spring=.4)),
    ('Siren', dict(w1='TRI', w2='SQR', m1=.7, m2=.2, cut=2000, res=.3, s=1, r=.5, lw='TRI', lhz=.6, lpitch=7.0)),
    ('Wind', dict(m1=0, nz=1.0, cut=800, res=.9, fenv=.5, a=1.0, d=1, s=.8, r=2.0, lcut=1.5, lhz=.15, fkb=1.0, spring=.4)),
    ('Rain', dict(m1=0, nz=.8, hpf=1500, cut=3000, res=.8, a=.3, d=1, s=.8, r=1.0, lw='SH', lhz=14.0, lcut=1.5, spring=.6)),
    ('Zap', dict(w2='SQR', sync=1, m1=.3, m2=.8, cut=4000, res=.4, a=.001, d=.15, s=0, r=.1, cab=(('ENV', 'OSC2', 100), ('ENV', 'PITCH', 40)))),
    ('Alarm', dict(w1='SQR', w2='SQR', semi2=.3, m1=.6, m2=.6, cut=2500, res=.3, s=1, r=.2, lw='SQR', lhz=2.0, lpitch=5.0)),
    ('Ufo', dict(w1='TRI', w2='SAW', semi2=.5, m1=.7, m2=.3, cut=1500, res=.7, s=1, r=1.0, lw='TRI', lhz=7.0, lpitch=1.5,
                 cab=(('LFO_SAW', 'CUT', 40),), spring=.5)),
    ('Thunder', dict(m1=0, nz=1.0, cut=200, res=.6, fenv=3.0, a=.01, d=2.5, s=0, r=2.5, drive=4.0, lw='SH', lhz=20, lcut=.8,
                     fkb=0, spring=.8)),
)
# Luxman's antifascist family: original sounds named after the Italian Resistance
fam('Antifa',
    ('Bella Ciao', dict(w1='SQR', w2='TRI', o2=1, m1=.6, m2=.4, cut=1600, res=.2, fenv=1.0, a=.02, s=.9, r=.3,
                        lpitch=.15, lhz=5.5, glide=.04, legato=1, spring=.3)),
    ('Partigiano', dict(w2='SQR', o2=-1, m2=.6, cut=200, res=.45, fenv=3.8, d=.35, s=.6, r=.1, drive=2.8)),
    ('Staffetta', dict(w1='PUL', w2='TRI', o2=1, m2=.4, cut=800, res=.45, fenv=2.5, a=.001, d=.15, s=0, r=.15, spring=.35)),
    ('25 Aprile', dict(w2='SAW', semi2=7, m2=.6, cut=800, res=.2, fenv=2.2, a=.03, d=.4, s=.75, r=.4, poly=1, spring=.4)),
    ('Liberazione', dict(w2='SAW', semi2=.12, m2=.7, cut=600, res=.25, fenv=2.0, a=1.2, d=2, s=.8, r=2.0, poly=1, spring=.5,
                         lpitch=.05, lhz=.3)),
    ('Brigata', dict(w2='SAW', semi2=5, m2=.6, cut=800, res=.5, fenv=2.8, a=.001, d=.2, s=0, r=.15, drive=3.0, spring=.3, poly=1)),
    ('Montagna', dict(w2='SAW', o1=-1, o2=-1, semi2=7, m2=.6, cut=300, res=.5, fenv=1.0, a=3, d=3, s=.7, r=4, drone=1,
                      lcut=.6, lhz=.06, spring=.45)),
    ('Resistenza', dict(w2='SAW', sync=1, semi2=7, m1=.3, m2=.8, cut=1800, res=.35, fenv=1.0, s=.9, r=.3, drive=2.5,
                        cab=(('ENV', 'OSC2', 45), ('MODW', 'CUT', 40)), glide=.03, legato=1)),
)

SRC = {'LFO_TRI': 'GS_LFO_TRI', 'LFO_SQR': 'GS_LFO_SQR', 'LFO_SAW': 'GS_LFO_SAW', 'LFO_RAMP': 'GS_LFO_RAMP', 'SH': 'GS_SH',
       'ENV': 'GS_ENV', 'KB': 'GS_KB', 'VEL': 'GS_VEL', 'MODW': 'GS_MODW', 'RAND': 'GS_RAND', 'OSC2': 'GS_OSC2',
       'NOISE': 'GS_NOISE'}
DST = {'PITCH': 'GD_PITCH', 'OSC1': 'GD_OSC1', 'OSC2': 'GD_OSC2', 'PW': 'GD_PW', 'CUT': 'GD_CUT', 'HPF': 'GD_HPF',
       'RES': 'GD_RES', 'VCA': 'GD_VCA', 'LFO': 'GD_LFO', 'MIX1': 'GD_MIX1', 'MIX2': 'GD_MIX2', 'NOISE': 'GD_NOISE',
       'SPRING': 'GD_SPRING'}


def f(x):
    s = ('%.4g' % x)
    if 'e' not in s and '.' not in s:
        s += '.0'
    return s + 'f'


def main():
    levels = {}
    if os.path.exists(LEVELS):
        for line in open(LEVELS):
            if line.strip() and not line.startswith('#'):
                i, v = line.split()[:2]
                levels[int(i)] = float(v)
    names, fams, rows = [], [], []
    n = 0
    for fname, pats in FAM:
        fams.append(fname)
        for name, ov in pats:
            q = dict(D)
            for k in ov:
                assert k in D, (name, k)
            q.update(ov)
            assert len(name) <= 13, name
            cabs = list(q['cab']) + [None] * (4 - len(q['cab']))
            cs = ', '.join('{GS_NONE, GD_NONE, 0}' if c is None else '{%s, %s, %d}' % (SRC[c[0]], DST[c[1]], round(c[2] * 63 / 100))
                           for c in cabs)
            lvl = levels.get(n, 1.0)
            rows.append(
                '    {.wave = {GR_%s, GR_%s}, .oct = {%d, %d}, .semi2 = %s, .pw = {%s, %s}, .sync = %d, .kb2off = %d,\n'
                '     .mix1 = %s, .mix2 = %s, .noise = %s, .drive = %s, .hpf = %s, .cut = %s, .res = %s, .fenv = %s,\n'
                '     .fkb = %s, .env = {%s, %s, %s, %s}, .drone = %d, .lfo_wave = GL_%s, .lfo_sync = %d, .lfo_hz = %s,\n'
                '     .lfo_pitch = %s, .lfo_cut = %s, .lfo_pw = %s, .glide = %s, .legato = %d, .poly = %d, .spring = %s,\n'
                '     .vel = %s, .level = %s, .cab = {%s}},   /* %d %s */'
                % (q['w1'], q['w2'], q['o1'], q['o2'], f(q['semi2']), f(q['pw1']), f(q['pw2']), q['sync'], q['kb2off'],
                   f(q['m1']), f(q['m2']), f(q['nz']), f(q['drive']), f(q['hpf']), f(q['cut']), f(q['res']),
                   f(q['fenv']), f(q['fkb']), f(q['a']), f(q['d']), f(q['s']), f(q['r']), q['drone'], q['lw'],
                   q['lsync'], f(q['lhz']), f(q['lpitch']), f(q['lcut']), f(q['lpw']), f(q['glide']), q['legato'],
                   q['poly'], f(q['spring']), f(q['vel']), f(lvl), cs, n + 1, name))
            names.append(name)
            n += 1
    assert n == 128 and len(set(names)) == 128
    out = ['/* SPDX-License-Identifier: GPL-3.0-only */',
           '/* GM-347: the 128 presets, sixteen families of eight. All original. Generated by tools/gen_gr_patches.py:',
           ' * edit that, not this. */',
           '#pragma once',
           '#include "gr_synth.h"',
           '',
           '#define GR_NPROG 128',
           '',
           'static const gr_patch_t GR_PATCH[GR_NPROG] = {']
    out += rows
    out += ['};', '', 'static const char *const GR_NAME[GR_NPROG] = {']
    for i in range(0, 128, 4):
        out.append('    ' + ' '.join('"%s",' % x for x in names[i:i + 4]))
    out += ['};', '', 'static const char *const GR_FAMILY[GR_NPROG / 8] = {']
    for i in range(0, 16, 4):
        out.append('    ' + ' '.join('"%s",' % x for x in fams[i:i + 4]))
    out += ['};', '']
    open(OUT, 'w').write('\n'.join(out))
    print('gr_patches.h: %d presets' % n)


if __name__ == '__main__':
    main()
