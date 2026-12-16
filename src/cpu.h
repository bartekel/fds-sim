/*
 * cpu.h - emulator of the toy FDS processor.
 */
#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include "isa.h"

#define WATCHDOG_LIMIT  3000   /* cycles without PET before a reset */
#define TX_MAX          65536  /* words the transmitter can buffer  */

struct cpu {
    uint16_t mem[MEM_WORDS];
    uint8_t  dead[MEM_WORDS];  /* 1 = memory chip failed (reads 0xFFFF) */
    uint16_t a;                /* accumulator                           */
    uint16_t pc;               /* 13-bit program counter                */
    int      halted;
    long     cycles;
    long     watchdog;         /* cycles since the last PET             */
    int      resets;           /* watchdog resets so far                */
    const char *why_halted;

    /* "sensor" feeding the flight program (a looping text message) */
    const char *sensor_text;
    int         sensor_pos;

    /* transmitter: words sent with OUT during the current run */
    uint16_t tx[TX_MAX];
    int      ntx;
};

void     cpu_init(struct cpu *c);
void     cpu_reset(struct cpu *c);             /* PC = 0, RAM is kept (CMOS) */
uint16_t cpu_read(const struct cpu *c, int addr);
void     cpu_write(struct cpu *c, int addr, uint16_t v);

/* Run until `frames` WAIT instructions or `max_cycles`.
 * Returns the number of completed frames. */
int cpu_run(struct cpu *c, int frames, long max_cycles);

/* Disassemble one word into buf. */
void cpu_disasm(uint16_t w, char *buf, int len);

#endif
