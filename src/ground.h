/*
 * ground.h - a toy "Deep Space Network" receiver.
 *
 * The flight program sends 16-bit words. The channel turns them into a
 * stream of bits and may flip some of them (noise). The receiver does not
 * know where frames start: it must find the synchronisation marker.
 */
#ifndef GROUND_H
#define GROUND_H

#include <stdint.h>

/* 32-bit attached sync marker. This particular value is the one used
   by the modern CCSDS standard (not by Voyager); it is here because it
   is a well-known, well-designed pattern. */
#define SYNC_MARKER   0x1ACFFC1Du
#define FRAME_SAMPLES 4
#define FRAME_WORDS   (2 + 1 + FRAME_SAMPLES + 1)  /* sync, counter, samples, checksum */
#define FRAME_BITS    (FRAME_WORDS * 16)

struct ground {
    double noise;      /* probability that a bit flips in the channel */
    int    tolerance;  /* how many sync bits may differ (Hamming)     */
    unsigned seed;
};

struct ground_report {
    int  carrier;      /* anything received at all?                 */
    int  locked;       /* frame sync found (2 markers in a row)     */
    int  verified;     /* confirmed by a 3rd marker                 */
    int  frames;       /* frames decoded                            */
    int  bad_sums;     /* frames with a wrong checksum              */
    int  bit_errors;   /* bits flipped by the channel               */
    char text[512];    /* decoded message                           */
};

void ground_receive(const struct ground *g, const uint16_t *words, int nwords,
                    struct ground_report *r, int verbose);

#endif
