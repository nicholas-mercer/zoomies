/* SPDX-License-Identifier: GPL-3.0-only */
/* forge.h's three ways, counted over 4,000 seeds a feel. The score is only what band.c goes by: that a tune has more of it doesn't make it a better one. */
#include "forge.h"

int main(void)
{
    static const char *const HOW[3] = {"the first", "best of 8", "a bank of 128"}, *const FEEL[NFEELS] = {"drive", "slow", "jagged", "gentle"};
    static tune_t t[4000];
    uint32_t feel, how, i, k;
    uint8_t *raw = (uint8_t *)bank;
    printf("| feel | way | score, mean | worst twentieth | different tunes in 4,000 seeds | different rhythms | likeness to the nearest of 200 others |\n| --- | --- | --- | --- | --- | --- | --- |\n");
    for (feel = 0; feel < NFEELS; feel++) {
        bank_make(feel);
        for (how = 0; how < 3u; how++) {
            uint32_t hist[64] = {0}, n, tunes = 0, rhythms = 0, near = 0;
            int sum = 0;
            for (i = 0; i < 4000u; i++) {
                int s;
                forged(&t[i], i + 1u, feel, how);
                s = band_score(&t[i]);
                sum += s;
                hist[s + 24]++;
                for (k = 0, n = 0; k < i && !n; k++)
                    n = !memcmp(&t[i], &t[k], sizeof t[i]);
                tunes += !n;
                for (k = 0, n = 0; k < i && !n; k++) {
                    uint32_t q;
                    n = t[k].n == t[i].n && t[k].span == t[i].span;
                    for (q = 0; q < t[i].n && n; q++)
                        n = t[k].note[q].at == t[i].note[q].at;
                }
                rhythms += !n;
            }
            for (i = 0; i < 200u; i++) {
                uint32_t most = 0;
                for (k = 0; k < 200u; k++)
                    if (k != i && shared(&t[i], &t[k]) > most)
                        most = shared(&t[i], &t[k]);
                near += most;
            }
            for (i = 0, n = 0; n < 200u; i++)
                n += hist[i];
            printf("| %s | %s | %.1f | %d | %u | %u | %u%% |\n", FEEL[feel], HOW[how], sum / 4000.0, (int)i - 25, tunes, rhythms, near / 200u);
        }
    }
    printf("\nThe bank: %u bytes packed (17 a tune), CRC %08x\n", NFEELS * BANK * 17u, save_crc(raw, sizeof bank));
    return 0;
}
