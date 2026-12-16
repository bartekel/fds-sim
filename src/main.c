/*
 * main.c - "mission control" console for fds-sim.
 *
 *   usage: fds-sim program.img [script.txt]
 *
 * Without a script the console is interactive (type "help").
 * A script is just a list of console commands; lines starting with '#'
 * are printed as comments, which makes scenarios readable.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"
#include "ground.h"
#include "image.h"

#define SV_ADDR 0x080   /* state vector lives right after the special registers */
#define SV_LEN  16

static struct cpu cpu;
static struct image ref;          /* "ground reference": what memory should hold */
static struct ground gnd = { 0.0, 0, 1977 };

static void load_into_cpu(void)
{
    for (int a = 0; a < MEM_WORDS; a++)
        if (ref.used[a]) cpu.mem[a] = ref.word[a];
}

static void help(void)
{
    puts("commands:\n"
         "  run [n]              run the flight program for n frames (default 3) and receive\n"
         "  status               processor and receiver state\n"
         "  dump addr [n]        show n words of memory, with disassembly\n"
         "  diff                 compare memory with the ground reference image\n"
         "  flip addr bit        flip one bit in memory (a cosmic ray, a glitch...)\n"
         "  poke addr value      write a word to memory (a ground command)\n"
         "  deadchip base [n]    a memory chip dies: n words (default 256) read 0xFFFF\n"
         "  relocate from to [n] move n words of code using the relocation table\n"
         "  restore addr [n]     copy n words back from the ground reference\n"
         "  fixsv                restore the state vector (0x080..0x08F)\n"
         "  reset                processor reset (RAM is kept!)\n"
         "  noise p              bit error probability of the channel (e.g. 0.001)\n"
         "  tol k                sync marker may differ in k bits (Hamming distance)\n"
         "  seed n               random seed of the channel\n"
         "  quit");
}

static void status(void)
{
    printf("  cpu: PC=0x%04X A=0x%04X cycles=%ld watchdog resets=%d %s%s\n",
           cpu.pc, cpu.a, cpu.cycles, cpu.resets,
           cpu.halted ? "HALTED: " : "running",
           cpu.halted && cpu.why_halted ? cpu.why_halted : "");
    printf("  channel: noise=%g  sync tolerance=%d bit(s)\n", gnd.noise, gnd.tolerance);
}

static void dump(int addr, int n)
{
    char dis[32];
    for (int i = 0; i < n; i++) {
        int a = (addr + i) & ADDR_MASK;
        uint16_t w = cpu_read(&cpu, a);
        cpu_disasm(w, dis, sizeof dis);
        printf("  %04X: %04X  %-16s%s%s%s\n", a, w, dis,
               cpu.dead[a] ? " [dead chip]" : "",
               ref.reloc[a] ? " [reloc]" : "",
               ref.var[a] ? " [variable]" : "");
    }
}

static void diff(void)
{
    int n = 0;
    for (int a = 0; a < MEM_WORDS; a++) {
        if (!ref.used[a] || ref.var[a]) continue;   /* variables change, skip them */
        uint16_t now = cpu_read(&cpu, a);
        if (now == ref.word[a]) continue;
        uint16_t x = now ^ ref.word[a];
        printf("  %04X: expected %04X, found %04X  (xor %04X)%s\n", a, ref.word[a], now, x,
               cpu.dead[a] ? " [dead chip]" : "");
        if (++n >= 20) { puts("  ..."); break; }
    }
    if (n == 0) puts("  memory matches the ground reference");
}

static void run(int frames)
{
    int done = cpu_run(&cpu, frames, (long)frames * 4 * WATCHDOG_LIMIT);
    struct ground_report r;
    ground_receive(&gnd, cpu.tx, cpu.ntx, &r, 1);
    printf("  >> carrier: %s | frame sync: %s%s | frames: %d | checksum errors: %d | channel bit errors: %d\n",
           r.carrier ? "YES" : "no",
           r.locked ? "YES" : "NO", r.verified ? " (verified)" : "",
           r.frames, r.bad_sums, r.bit_errors);
    if (r.frames) printf("  >> message: \"%s\"\n", r.text);
    else if (cpu.ntx) printf("  >> %d words received, but no frame could be found: carrier without data\n", cpu.ntx);
    else printf("  >> nothing modulated on the carrier: the flight program is not sending\n");
    if (done < frames) printf("  >> flight program completed only %d of %d frames%s\n", done, frames,
                              cpu.resets ? " (watchdog resets observed)" : "");
}

static void relocate(int from, int to, int n)
{
    int delta = to - from;
    for (int i = 0; i < n; i++) {
        int d = (to + i) & ADDR_MASK;
        if (cpu.dead[d] || (ref.used[d] && !(d >= from && d < from + n))) {
            printf("  destination 0x%04X is not free, aborting\n", d);
            return;
        }
    }
    if (to + n > OPERAND_MASK + 1)
        puts("  warning: code moved above 0x0FFF cannot be reached by direct jumps");

    static struct image nw;
    memcpy(&nw, &ref, sizeof nw);
    /* 1. move the block (its content comes from the reference: the dead chip is unreadable) */
    for (int i = 0; i < n; i++) { nw.used[from + i] = 0; nw.reloc[from + i] = 0; nw.var[from + i] = 0; }
    for (int i = 0; i < n; i++) {
        int s = from + i, d = to + i;
        if (!ref.used[s]) continue;
        nw.word[d] = ref.word[s]; nw.used[d] = 1; nw.reloc[d] = ref.reloc[s]; nw.var[d] = ref.var[s];
    }
    /* 2. patch every address that points into the moved block */
    int patched = 0;
    for (int a = 0; a < MEM_WORDS; a++) {
        if (!nw.used[a] || !nw.reloc[a]) continue;
        uint16_t w = nw.word[a];
        if (nw.reloc[a] == RELOC_OPERAND) {
            int op = w & OPERAND_MASK;
            if (op >= from && op < from + n) { nw.word[a] = (uint16_t)((w & 0xF000) | ((op + delta) & OPERAND_MASK)); patched++; }
        } else {
            if (w >= from && w < from + n) { nw.word[a] = (uint16_t)(w + delta); patched++; }
        }
    }
    /* 3. upload: the moved block plus every patched word outside it */
    int uploaded = 0;
    for (int a = 0; a < MEM_WORDS; a++) {
        int changed = nw.used[a] && (!ref.used[a] || nw.word[a] != ref.word[a]);
        if (changed && !cpu.dead[a]) { cpu.mem[a] = nw.word[a]; uploaded++; }
    }
    memcpy(&ref, &nw, sizeof ref);
    printf("  relocated %d words 0x%04X -> 0x%04X, patched %d addresses, uploaded %d words\n",
           n, from, to, patched, uploaded);
}

static int command(char *line, int echo)
{
    char cmd[32] = ""; long x = 0, y = 0, z = 0;
    char *nl = strchr(line, '\n'); if (nl) *nl = 0;
    if (line[0] == '#') { printf("%s\n", line); return 1; }
    int n = sscanf(line, "%31s %li %li %li", cmd, &x, &y, &z);
    if (n < 1) return 1;
    if (echo) printf("fds> %s\n", line);

    if      (!strcmp(cmd, "help"))   help();
    else if (!strcmp(cmd, "quit") || !strcmp(cmd, "exit")) return 0;
    else if (!strcmp(cmd, "run"))    run(n >= 2 ? (int)x : 3);
    else if (!strcmp(cmd, "status")) status();
    else if (!strcmp(cmd, "dump"))   dump((int)x, n >= 3 ? (int)y : 16);
    else if (!strcmp(cmd, "diff"))   diff();
    else if (!strcmp(cmd, "flip") && n == 3) {
        cpu_write(&cpu, (int)x, (uint16_t)(cpu_read(&cpu, (int)x) ^ (1u << (y & 15))));
        printf("  bit %ld of word 0x%04lX flipped\n", y & 15, x & ADDR_MASK);
    }
    else if (!strcmp(cmd, "poke") && n == 3) cpu_write(&cpu, (int)x, (uint16_t)y);
    else if (!strcmp(cmd, "deadchip") && n >= 2) {
        int len = n >= 3 ? (int)y : 256;
        for (int i = 0; i < len; i++) cpu.dead[(x + i) & ADDR_MASK] = 1;
        printf("  memory chip 0x%04lX..0x%04lX is dead\n", x & ADDR_MASK, (x + len - 1) & ADDR_MASK);
    }
    else if (!strcmp(cmd, "relocate") && n >= 3) relocate((int)x, (int)y, n >= 4 ? (int)z : 256);
    else if (!strcmp(cmd, "restore") && n >= 2) {
        int len = n >= 3 ? (int)y : 1;
        for (int i = 0; i < len; i++) { int a = (int)(x + i) & ADDR_MASK; if (ref.used[a]) cpu_write(&cpu, a, ref.word[a]); }
        printf("  %d word(s) restored from the ground reference\n", len);
    }
    else if (!strcmp(cmd, "fixsv")) {
        for (int i = 0; i < SV_LEN; i++) if (ref.used[SV_ADDR + i]) cpu_write(&cpu, SV_ADDR + i, ref.word[SV_ADDR + i]);
        puts("  state vector restored from the ground reference");
    }
    else if (!strcmp(cmd, "reset"))  { cpu_reset(&cpu); puts("  processor reset (memory contents kept)"); }
    else if (!strcmp(cmd, "noise") && n >= 2) gnd.noise = atof(strchr(line, ' ') + 1);
    else if (!strcmp(cmd, "tol") && n == 2)   gnd.tolerance = (int)x;
    else if (!strcmp(cmd, "seed") && n == 2)  gnd.seed = (unsigned)x;
    else printf("  unknown command or missing argument: %s (try 'help')\n", line);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s program.img [script.txt]\n", argv[0]); return 2; }
    cpu_init(&cpu);
    if (image_load(&ref, argv[1])) return 1;
    load_into_cpu();
    cpu_reset(&cpu);

    FILE *in = stdin;
    int script = argc >= 3;
    if (script && !(in = fopen(argv[2], "r"))) { perror(argv[2]); return 1; }
    if (!script) puts("fds-sim: toy Voyager-style Flight Data Subsystem. Type 'help'.");

    char line[256];
    for (;;) {
        if (!script) { printf("fds> "); fflush(stdout); }
        if (!fgets(line, sizeof line, in)) break;
        if (!command(line, script)) break;
    }
    if (script) fclose(in);
    return 0;
}
