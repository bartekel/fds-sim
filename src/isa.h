/*
 * isa.h - instruction set of the toy "FDS" processor used by fds-sim.
 *
 * This is NOT the real Voyager FDS instruction set (which is not public).
 * It only borrows the proportions and constraints of the original:
 *   - 16-bit words, 8192 words of memory (two banks of 4096),
 *   - an instruction can address only the lower 4K words directly
 *     (12-bit address field); the upper bank is reachable through pointers,
 *   - "special registers" live in ordinary RAM (words 0x000..0x07F),
 *   - a small instruction set (16 opcodes here, the real FDS had 36).
 *
 * Instruction word:   [ opcode : 4 bits ][ operand : 12 bits ]
 */
#ifndef ISA_H
#define ISA_H

#include <stdint.h>

#define MEM_WORDS     8192      /* 2 banks x 4096 words              */
#define ADDR_MASK     0x1FFF    /* 13-bit physical address            */
#define OPERAND_MASK  0x0FFF    /* 12-bit operand -> lower bank only  */

enum opcode {
    OP_HLT = 0x0, /* stop the processor                           */
    OP_LDA = 0x1, /* A = M[a]                                     */
    OP_STA = 0x2, /* M[a] = A                                     */
    OP_ADD = 0x3, /* A = A + M[a]                                 */
    OP_SUB = 0x4, /* A = A - M[a]                                 */
    OP_AND = 0x5, /* A = A & M[a]                                 */
    OP_XOR = 0x6, /* A = A ^ M[a]                                 */
    OP_LDI = 0x7, /* A = k   (12-bit immediate)                   */
    OP_JMP = 0x8, /* PC = a                                       */
    OP_JZ  = 0x9, /* if A == 0: PC = a                            */
    OP_JNZ = 0xA, /* if A != 0: PC = a                            */
    OP_JSR = 0xB, /* M[a] = return address; PC = a + 1 (PDP-8!)   */
    OP_JMI = 0xC, /* PC = M[a]  (jump indirect, used to return)   */
    OP_LDX = 0xD, /* A = M[M[a]]  (pointer can reach upper bank)  */
    OP_STX = 0xE, /* M[M[a]] = A                                  */
    OP_IO  = 0xF  /* I/O and misc group, see below                */
};

/* OP_IO sub-operations: operand = [ sub : 4 bits ][ n : 8 bits ] */
enum io_sub {
    IO_IN   = 0x0, /* A = sensor[n]                        */
    IO_OUT  = 0x1, /* send A to the transmitter            */
    IO_WAIT = 0x2, /* end of telemetry frame, wait for tick */
    IO_SHL  = 0x3, /* A <<= n                              */
    IO_SHR  = 0x4, /* A >>= n                              */
    IO_PET  = 0x5  /* "pet" the watchdog: I am alive        */
};

/* Opcodes whose 12-bit operand is a memory address (must be relocated). */
static inline int op_has_address(int op)
{
    return (op >= OP_LDA && op <= OP_XOR) || (op >= OP_JMP && op <= OP_STX);
}

#endif
