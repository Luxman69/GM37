/* SPDX-License-Identifier: GPL-3.0-only */
/* GM-347: each preset's loudness on the host (a C major chord, the loudest 50 ms of its first 1.5 s, no spring),
 * for tools/gen_gr_patches.py: prints "program rms". tools/gr_level.sh builds and runs it. */
#include <stdio.h>
#include <math.h>
#include "gm.h"
int main(void)
{
    int p, j, k;
    gm_init();
    for (p = 0; p < 128; p++) {
        double s = 0, best = 0;
        int n = 0;
        static const int NOTES[3] = {60, 64, 67};
        gm_midi(0xB0, 123, 0);
        gm_midi(0xC0, (uint32_t)p, 0);
        gm_midi(0xB0, 91, 0);
        for (k = 0; k < 3; k++)
            gm_midi(0x90, (uint32_t)(NOTES[k] - (p < 8 ? 24 : 0)), 100);
        for (j = 0; j < 44100 * 3 / 2; j += GM_CHUNK) {     /* the loudest 50 ms in the first 1.5 s */
            float l[GM_CHUNK] = {0}, r[GM_CHUNK] = {0};
            gm_render(l, r, GM_CHUNK);
            for (k = 0; k < GM_CHUNK; k++, n++)
                s += (double)l[k] * l[k] + (double)r[k] * r[k];
            if (n >= 2205) {
                double w = sqrt(s / (2.0 * n));
                best = w > best ? w : best;
                s = 0;
                n = 0;
            }
        }
        printf("%d %.5f\n", p, best);
        gm_midi(0xB0, 120, 0);
        for (j = 0; j < 44100 * 2; j += GM_CHUNK) {
            float l[GM_CHUNK] = {0}, r[GM_CHUNK] = {0};
            gm_render(l, r, GM_CHUNK);
        }
    }
    return 0;
}
