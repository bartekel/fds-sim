/*
 * image.h - memory image produced by the assembler.
 *
 * Text format, one record per line (easy to read and diff):
 *   W <addr> <word>   a word of memory (hex)
 *   R <addr> <type>   the word at <addr> holds a memory address
 *                     (relocation entry, like a linker's .rel table):
 *                     type 1 = 12-bit operand of an instruction,
 *                     type 2 = full 16-bit pointer (.word label)
 *   V <addr>          the word is a variable (.var): it changes while the
 *                     program runs, so "diff" does not report it
 */
#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>
#include "isa.h"

#define RELOC_OPERAND 1
#define RELOC_POINTER 2

struct image {
    uint16_t word[MEM_WORDS];
    uint8_t  used[MEM_WORDS];   /* 1 = word belongs to the program     */
    uint8_t  reloc[MEM_WORDS];  /* RELOC_OPERAND / RELOC_POINTER / 0    */
    uint8_t  var[MEM_WORDS];    /* 1 = variable, changes at run time    */
};

int image_load(struct image *img, const char *path);  /* 0 = ok */
int image_save(const struct image *img, const char *path);

#endif
