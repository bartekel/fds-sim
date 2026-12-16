/*
 * ground.c - channel + receiver.
 *
 * Frame sync works like the DSN frame synchronizer described by JPL:
 * telemetry is accepted after two successive sync markers, a third one
 * confirms the lock, and the number of allowed mismatched bits per marker
 * is a setting (here: g->tolerance).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ground.h"

static unsigned rng_state;
static double rnd(void)            /* small, reproducible LCG */
{
    rng_state = rng_state * 1103515245u + 12345u;
    return (double)((rng_state >> 8) & 0xFFFFFF) / (double)0x1000000;
}

static int popcount32(uint32_t x)
{
    int n = 0;
    while (x) { x &= x - 1; n++; }
    return n;
}

static uint32_t bits32(const uint8_t *b, long nbits, long pos)
{
    uint32_t v = 0;
    for (int i = 0; i < 32; i++)
        v = (v << 1) | (pos + i < nbits ? b[pos + i] : 0);
    return v;
}

static uint16_t bits16(const uint8_t *b, long pos)
{
    uint16_t v = 0;
    for (int i = 0; i < 16; i++) v = (uint16_t)((v << 1) | b[pos + i]);
    return v;
}

static int is_sync(const struct ground *g, const uint8_t *b, long nbits, long pos)
{
    if (pos + 32 > nbits) return 0;
    return popcount32(bits32(b, nbits, pos) ^ SYNC_MARKER) <= g->tolerance;
}

void ground_receive(const struct ground *g, const uint16_t *words, int nwords,
                    struct ground_report *r, int verbose)
{
    memset(r, 0, sizeof *r);
    long nbits = (long)nwords * 16;
    r->carrier = 1;                 /* the transmitter is always on */
    if (nbits == 0) return;

    uint8_t *b = malloc((size_t)nbits);
    if (!b) return;

    /* 1. words -> bits (MSB first) -> noisy channel */
    rng_state = g->seed;
    for (long i = 0; i < nbits; i++) {
        b[i] = (words[i / 16] >> (15 - i % 16)) & 1;
        if (g->noise > 0 && rnd() < g->noise) { b[i] ^= 1; r->bit_errors++; }
    }

    /* 2. search for frame sync, then decode frame after frame */
    long pos = 0;
    size_t tl = 0;
    while (pos + FRAME_BITS <= nbits) {
        if (!(is_sync(g, b, nbits, pos) && is_sync(g, b, nbits, pos + FRAME_BITS))) {
            pos++;                          /* slide one bit and keep looking */
            continue;
        }
        if (!r->locked && verbose) printf("  [rx] frame sync acquired at bit %ld\n", pos);
        r->locked = 1;
        if (is_sync(g, b, nbits, pos + 2 * FRAME_BITS)) r->verified = 1;

        while (pos + FRAME_BITS <= nbits && is_sync(g, b, nbits, pos)) {
            uint16_t cnt = bits16(b, pos + 32), sum = 0;
            char chunk[FRAME_SAMPLES + 1];
            for (int i = 0; i < FRAME_SAMPLES; i++) {
                uint16_t s = bits16(b, pos + 48 + 16 * i);
                sum ^= s;
                chunk[i] = (s >= 32 && s < 127) ? (char)s : '?';
            }
            chunk[FRAME_SAMPLES] = 0;
            int ok = (sum == bits16(b, pos + 48 + 16 * FRAME_SAMPLES));
            if (!ok) r->bad_sums++;
            if (verbose) printf("  [rx] frame #%-5u \"%s\"  checksum %s\n", cnt, chunk, ok ? "OK" : "BAD");
            if (tl + FRAME_SAMPLES < sizeof r->text) { memcpy(r->text + tl, chunk, FRAME_SAMPLES); tl += FRAME_SAMPLES; }
            r->frames++;
            pos += FRAME_BITS;
        }
        if (pos + FRAME_BITS <= nbits && verbose) printf("  [rx] frame sync lost at bit %ld\n", pos);
    }
    r->text[tl] = 0;
    free(b);
}
