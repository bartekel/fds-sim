/*
 * asm.c - a tiny two-pass assembler for the toy FDS processor.
 *
 *   usage: fdsasm program.asm program.img
 *
 * Syntax (one statement per line, ';' starts a comment):
 *   label:  MNEMONIC operand
 *           .org  0x100        set the location counter
 *           .word 42 / label   put a word (a label makes it relocatable)
 *           .var  0            a variable: like .word, but expected to change
 * Operands: 123, 0x7B, 'A', label, label+3
 *
 * Besides the memory words the assembler writes a relocation table:
 * the list of words that contain addresses. Without it a "linker"
 * cannot tell an address from ordinary data - exactly the problem
 * JPL engineers faced when moving FDS code around a dead chip in 2024.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"

#define MAX_SYMS  512
#define MAX_LINE  256

enum kind { K_NONE, K_ADDR, K_IMM, K_IO_N, K_IO_0 };

static const struct { const char *name; int op; int sub; enum kind kind; } mnem[] = {
    {"HLT", OP_HLT, 0, K_NONE},
    {"LDA", OP_LDA, 0, K_ADDR}, {"STA", OP_STA, 0, K_ADDR},
    {"ADD", OP_ADD, 0, K_ADDR}, {"SUB", OP_SUB, 0, K_ADDR},
    {"AND", OP_AND, 0, K_ADDR}, {"XOR", OP_XOR, 0, K_ADDR},
    {"LDI", OP_LDI, 0, K_IMM},
    {"JMP", OP_JMP, 0, K_ADDR}, {"JZ",  OP_JZ,  0, K_ADDR},
    {"JNZ", OP_JNZ, 0, K_ADDR}, {"JSR", OP_JSR, 0, K_ADDR},
    {"JMI", OP_JMI, 0, K_ADDR}, {"LDX", OP_LDX, 0, K_ADDR},
    {"STX", OP_STX, 0, K_ADDR},
    {"IN",  OP_IO, IO_IN,   K_IO_N}, {"OUT",  OP_IO, IO_OUT,  K_IO_0},
    {"WAIT",OP_IO, IO_WAIT, K_IO_0}, {"SHL",  OP_IO, IO_SHL,  K_IO_N},
    {"SHR", OP_IO, IO_SHR,  K_IO_N}, {"PET",  OP_IO, IO_PET,  K_IO_0},
};
#define N_MNEM (int)(sizeof mnem / sizeof mnem[0])

static struct { char name[32]; int value; } sym[MAX_SYMS];
static int nsym, errors, lineno;

static void err(const char *msg, const char *what)
{
    fprintf(stderr, "line %d: %s '%s'\n", lineno, msg, what);
    errors++;
}

static int find_sym(const char *name)
{
    for (int i = 0; i < nsym; i++)
        if (strcmp(sym[i].name, name) == 0) return i;
    return -1;
}

/* Evaluate an operand. Sets *is_label when a symbol was used. */
static int eval(const char *s, int pass, int *is_label)
{
    *is_label = 0;
    if (s[0] == '\'' && s[1] && s[2] == '\'') return (unsigned char)s[1];
    if (isdigit((unsigned char)s[0]) || s[0] == '-') return (int)strtol(s, NULL, 0);

    char name[32]; int off = 0;
    const char *plus = strchr(s, '+');
    size_t len = plus ? (size_t)(plus - s) : strlen(s);
    if (len >= sizeof name) len = sizeof name - 1;
    memcpy(name, s, len); name[len] = 0;
    if (plus) off = (int)strtol(plus + 1, NULL, 0);
    *is_label = 1;
    int i = find_sym(name);
    if (i < 0) { if (pass == 2) err("unknown symbol", name); return 0; }
    return sym[i].value + off;
}

static void assemble(FILE *in, struct image *img, int pass)
{
    char line[MAX_LINE];
    int lc = 0;                       /* location counter */
    lineno = 0;
    rewind(in);
    while (fgets(line, sizeof line, in)) {
        lineno++;
        char *c = strchr(line, ';'); if (c) *c = 0;
        char *tok[3]; int nt = 0;
        for (char *t = strtok(line, " \t\r\n,"); t && nt < 3; t = strtok(NULL, " \t\r\n,"))
            tok[nt++] = t;
        if (nt == 0) continue;

        int k = 0;
        size_t l0 = strlen(tok[0]);
        if (tok[0][l0 - 1] == ':') {          /* label */
            tok[0][l0 - 1] = 0;
            if (pass == 1) {
                if (find_sym(tok[0]) >= 0) err("duplicate label", tok[0]);
                else if (nsym < MAX_SYMS) {
                    snprintf(sym[nsym].name, sizeof sym[nsym].name, "%s", tok[0]);
                    sym[nsym++].value = lc;
                }
            }
            k = 1;
        }
        if (k >= nt) continue;

        char *m = tok[k], *arg = (k + 1 < nt) ? tok[k + 1] : NULL;
        for (char *p = m; *p; p++) *p = (char)toupper((unsigned char)*p);
        int lab = 0;

        if (strcmp(m, ".ORG") == 0) {
            if (!arg) { err("missing value for", m); continue; }
            lc = eval(arg, pass, &lab) & ADDR_MASK;
            continue;
        }
        if (strcmp(m, ".WORD") == 0 || strcmp(m, ".VAR") == 0) {
            if (!arg) { err("missing value for", m); continue; }
            int v = eval(arg, pass, &lab);
            if (pass == 2) {
                img->word[lc] = (uint16_t)v; img->used[lc] = 1;
                img->reloc[lc] = lab ? RELOC_POINTER : 0;  /* a pointer to a label moves with it */
                img->var[lc] = (m[1] == 'V');              /* .var: changes at run time */
            }
            lc = (lc + 1) & ADDR_MASK;
            continue;
        }

        int i;
        for (i = 0; i < N_MNEM; i++) if (strcmp(mnem[i].name, m) == 0) break;
        if (i == N_MNEM) { if (pass == 2) err("unknown mnemonic", m); lc++; continue; }

        int w = mnem[i].op << 12;
        switch (mnem[i].kind) {
        case K_NONE: break;
        case K_IO_0: w |= mnem[i].sub << 8; break;
        case K_IO_N:
            w |= mnem[i].sub << 8;
            if (arg) w |= eval(arg, pass, &lab) & 0xFF;
            break;
        case K_IMM:
            if (!arg) { if (pass == 2) err("missing operand for", m); break; }
            w |= eval(arg, pass, &lab) & OPERAND_MASK;
            break;
        case K_ADDR:
            if (!arg) { if (pass == 2) err("missing operand for", m); break; }
            {
                int a = eval(arg, pass, &lab);
                if (pass == 2 && a > OPERAND_MASK)
                    err("address outside the directly addressable bank (use LDX/STX)", arg);
                w |= a & OPERAND_MASK;
            }
            break;
        }
        if (pass == 2) {
            img->word[lc] = (uint16_t)w; img->used[lc] = 1;
            img->reloc[lc] = mnem[i].kind == K_ADDR ? RELOC_OPERAND : 0;
        }
        lc = (lc + 1) & ADDR_MASK;
    }
}

int main(int argc, char **argv)
{
    if (argc != 3) { fprintf(stderr, "usage: %s program.asm program.img\n", argv[0]); return 2; }
    FILE *in = fopen(argv[1], "r");
    if (!in) { perror(argv[1]); return 1; }

    static struct image img;
    assemble(in, &img, 1);
    assemble(in, &img, 2);
    fclose(in);
    if (errors) { fprintf(stderr, "%d error(s)\n", errors); return 1; }

    int words = 0, rel = 0;
    for (int a = 0; a < MEM_WORDS; a++) { words += img.used[a]; rel += img.reloc[a]; }
    if (image_save(&img, argv[2])) return 1;
    printf("%s: %d words, %d relocation entries, %d symbols\n", argv[2], words, rel, nsym);
    return 0;
}
