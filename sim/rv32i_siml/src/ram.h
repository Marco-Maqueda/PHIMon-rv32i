/*
 * ram.h -- Flat RAM with a hardcoded default program.
 */

#ifndef RAM_H
#define RAM_H

#include <stdint.h>
#include <string.h>
#include "log.h"

#define RAM_SIZE  (1 * 1024 * 1024)   /* 1 MB */

/*
 * Default program:
 *   addi x1, x0, 5      (x1 = 5)
 *   addi x2, x0, 3      (x2 = 3)
 *   add  x3, x1, x2     (x3 = 8)
 *   jal  x0,  0         (infinite loop / halt)
 */
static const uint8_t DEFAULT_PROGRAM[] = {
    0x93, 0x00, 0x50, 0x00,   /* addi x1, x0, 5  */
    0x13, 0x01, 0x30, 0x00,   /* addi x2, x0, 3  */
    0xB3, 0x81, 0x20, 0x00,   /* add  x3, x1, x2 */
    0x6F, 0x00, 0x00, 0x00,   /* jal  x0, 0      */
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