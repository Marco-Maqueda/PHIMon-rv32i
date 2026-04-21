/*
 * ram.h -- Flat RAM with a hardcoded default program.
 */

#ifndef RAM_H
#define RAM_H

#include <stdint.h>
#include <string.h>
#include "../util/log.h"

#define RAM_SIZE  (1 * 1024 * 1024)   /* 1 MB */

/*
 * Program extracted from critical.o (RV32I):
 * li   a4, 5               (Load immediate 5)
 * lw   a5, 0(a0)           (Load word from address a0)
 * sub  a1, a5, a1          (a1 = a5 - a1)
 * lw   a5, 4(a0)           (Load word from a0 + 4)
 * add  a1, a1, a5          (a1 = a1 + a5)
 * lw   a0, 8(a0)           (Load word from a0 + 8)
 * beq  a0, a1, +16         (Branch if a0 == a1)
 * sub  a0, a1, a0          (a0 = a1 - a0)
 * sw   a1, 8(a4)           (Store word a1 to 8(a4))
 * ret                      (Return)
 * li   a0, 0               (a0 = 0)
 * ret                      (Return)
 */
static const uint8_t DEFAULT_PROGRAM[] = {
    0x13, 0x07, 0x05, 0x00,   /* addi a4, zero, 5     */
    0x83, 0x27, 0x05, 0x00,   /* lw   a5, 0(a0)       */
    0xB3, 0x85, 0xB7, 0x40,   /* sub  a1, a5, a1      */
    0x83, 0x27, 0x45, 0x00,   /* lw   a5, 4(a0)       */
    0xB3, 0x85, 0xF5, 0x00,   /* add  a1, a1, a5      */
    0x03, 0x25, 0x85, 0x00,   /* lw   a0, 8(a0)       */
    0x63, 0x08, 0xB5, 0x00,   /* beq  a0, a1, 16      */
    0x33, 0x85, 0xA5, 0x40,   /* sub  a0, a1, a0      */
    0x23, 0x24, 0xB7, 0x00,   /* sw   a1, 8(a4)       */
    0x67, 0x80, 0x00, 0x00,   /* jalr x0, 0(ra)       */
    0x13, 0x05, 0x00, 0x00,   /* addi a0, zero, 0     */
    0x67, 0x80, 0x00, 0x00,   /* jalr x0, 0(ra)       */
};

typedef struct {
    uint8_t data[RAM_SIZE];
} RAM;

static inline void ram_init(RAM *ram)
{
    memset(ram->data, 0, sizeof(ram->data));
    memcpy(ram->data, DEFAULT_PROGRAM, sizeof(DEFAULT_PROGRAM));
    LOG_INFO("RAM initialised (%d KB). Default program loaded (%zu bytes).",
             RAM_SIZE / 1024, sizeof(DEFAULT_PROGRAM));
}

#endif