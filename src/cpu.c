/*
 * cpu.c - fetch, decode, execute.
 *
 * Every instruction takes the same number of cycles (one for the CPU and
 * one reserved for DMA), as in the real FDS: timing is predictable,
 * which matters more than speed in a real-time system.
 */
#include <stdio.h>
#include <string.h>
#include "cpu.h"

#define CYCLES_PER_INSN 2   /* 1 CPU + 1 DMA slot, always */

void cpu_init(struct cpu *c)
{
    memset(c, 0, sizeof *c);
    c->sensor_text = "J23 ZNOWU NADAJE. ";
}

void cpu_reset(struct cpu *c)
{
    c->pc = 0;              /* reset vector: the word at address 0 */
    c->a = 0;
    c->halted = 0;
    c->why_halted = NULL;
    c->watchdog = 0;
    /* RAM is NOT cleared: CMOS memory keeps its contents, including
       a corrupted state vector. Reset alone does not fix bad data. */
}

uint16_t cpu_read(const struct cpu *c, int addr)
{
    addr &= ADDR_MASK;
    return c->dead[addr] ? 0xFFFF : c->mem[addr];   /* a dead chip reads all ones */
}

void cpu_write(struct cpu *c, int addr, uint16_t v)
{
    addr &= ADDR_MASK;
    if (!c->dead[addr]) c->mem[addr] = v;            /* writes to a dead chip are lost */
}

static uint16_t sensor(struct cpu *c, int port)
{
    (void)port;
    const char *t = c->sensor_text;
    uint16_t v = (unsigned char)t[c->sensor_pos];
    c->sensor_pos = (c->sensor_pos + 1) % (int)strlen(t);
    return v;
}

static void halt(struct cpu *c, const char *why)
{
    c->halted = 1;
    c->why_halted = why;
}

/* Execute one instruction. Returns 1 when a WAIT (end of frame) was hit. */
static int step(struct cpu *c)
{
    c->cycles += CYCLES_PER_INSN;
    c->watchdog += CYCLES_PER_INSN;
    if (c->watchdog > WATCHDOG_LIMIT) {        /* nobody said "I am alive" */
        c->resets++;
        cpu_reset(c);
        return 0;
    }
    if (c->halted) return 0;

    uint16_t w = cpu_read(c, c->pc);
    int op = w >> 12, a = w & OPERAND_MASK;
    uint16_t next = (uint16_t)((c->pc + 1) & ADDR_MASK);
    c->pc = next;

    switch (op) {
    case OP_HLT: halt(c, "HLT"); break;
    case OP_LDA: c->a = cpu_read(c, a); break;
    case OP_STA: cpu_write(c, a, c->a); break;
    case OP_ADD: c->a = (uint16_t)(c->a + cpu_read(c, a)); break;
    case OP_SUB: c->a = (uint16_t)(c->a - cpu_read(c, a)); break;
    case OP_AND: c->a &= cpu_read(c, a); break;
    case OP_XOR: c->a ^= cpu_read(c, a); break;
    case OP_LDI: c->a = (uint16_t)a; break;
    case OP_JMP: c->pc = (uint16_t)a; break;
    case OP_JZ:  if (c->a == 0) c->pc = (uint16_t)a; break;
    case OP_JNZ: if (c->a != 0) c->pc = (uint16_t)a; break;
    case OP_JSR: cpu_write(c, a, next); c->pc = (uint16_t)((a + 1) & ADDR_MASK); break;
    case OP_JMI: c->pc = cpu_read(c, a) & ADDR_MASK; break;
    case OP_LDX: c->a = cpu_read(c, cpu_read(c, a)); break;
    case OP_STX: cpu_write(c, cpu_read(c, a), c->a); break;
    case OP_IO: {
        int sub = a >> 8, n = a & 0xFF;
        switch (sub) {
        case IO_IN:   c->a = sensor(c, n); break;
        case IO_OUT:  if (c->ntx < TX_MAX) c->tx[c->ntx++] = c->a; break;
        case IO_WAIT: return 1;
        case IO_SHL:  c->a = (uint16_t)(c->a << n); break;
        case IO_SHR:  c->a = (uint16_t)(c->a >> n); break;
        case IO_PET:  c->watchdog = 0; break;
        default:      halt(c, "illegal instruction"); break;
        }
        break;
    }
    }
    return 0;
}

int cpu_run(struct cpu *c, int frames, long max_cycles)
{
    int done = 0;
    long end = c->cycles + max_cycles;
    c->ntx = 0;
    while (done < frames && c->cycles < end)
        done += step(c);
    return done;
}

void cpu_disasm(uint16_t w, char *buf, int len)
{
    static const char *name[16] = {"HLT","LDA","STA","ADD","SUB","AND","XOR","LDI",
                                   "JMP","JZ","JNZ","JSR","JMI","LDX","STX","IO"};
    static const char *io[16] = {"IN","OUT","WAIT","SHL","SHR","PET"};
    int op = w >> 12, a = w & OPERAND_MASK;
    if (op == OP_HLT && a == 0)          snprintf(buf, len, "HLT");
    else if (op == OP_IO && (a >> 8) <= IO_PET) {
        int sub = a >> 8, n = a & 0xFF;
        if (sub == IO_IN || sub == IO_SHL || sub == IO_SHR) snprintf(buf, len, "%s %d", io[sub], n);
        else snprintf(buf, len, "%s", io[sub]);
    }
    else if (op == OP_IO)                snprintf(buf, len, "??? (illegal)");
    else if (op == OP_LDI)               snprintf(buf, len, "LDI %d", a);
    else                                 snprintf(buf, len, "%s 0x%03X", name[op], a);
}
