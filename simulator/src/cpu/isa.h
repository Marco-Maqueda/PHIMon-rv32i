/*
 * isa.h -- Contains all the RV32I ISA, with the respective:
 * opcodes, register arguments, and function masks for parsing.
 * Instructions `ecall` and `ebreak` are not implemented.
 * Source: https://docs.riscv.org/reference/isa/unpriv/rv32.html
*/

#ifndef ISA_H
#define ISA_H

#include "../util/helper.h"

#define OP_R_TYPE    0b0110011
#define OP_I_ARITH   0b0010011
#define OP_I_LOAD    0b0000011
#define OP_I_JALR    0b1100111
#define OP_S_TYPE    0b0100011
#define OP_B_TYPE    0b1100011
#define OP_U_LUI     0b0110111
#define OP_U_AUIPC   0b0010111
#define OP_J_JAL     0b1101111

#define ADD  ((cpu->funct3 == 0x0) && (cpu->funct7 == 0x00))
#define SUB  ((cpu->funct3 == 0x0) && (cpu->funct7 == 0x20))
#define XOR   (cpu->funct3 == 0x4)
#define OR    (cpu->funct3 == 0x6)
#define AND   (cpu->funct3 == 0x7)
#define SLL   (cpu->funct3 == 0x1)
#define SRL  ((cpu->funct3 == 0x5) && (cpu->funct7 == 0x00))
#define SRA  ((cpu->funct3 == 0x5) && (cpu->funct7 == 0x20))
#define SLT   (cpu->funct3 == 0x2)
#define SLTU  (cpu->funct3 == 0x3)

#define ADDI   (cpu->funct3 == 0x0)
#define SLTI   (cpu->funct3 == 0x2)
#define SLTIU  (cpu->funct3 == 0x3)
#define XORI   (cpu->funct3 == 0x4)
#define ORI    (cpu->funct3 == 0x6)
#define ANDI   (cpu->funct3 == 0x7)
#define SLLI  ((cpu->funct3 == 0x1) && (cpu->funct7 == 0x00))
#define SRLI  ((cpu->funct3 == 0x5) && (cpu->funct7 == 0x00))
#define SRAI  ((cpu->funct3 == 0x5) && (cpu->funct7 == 0x20))

#define LB    (cpu->funct3 == 0x0)
#define LH    (cpu->funct3 == 0x1)
#define LW    (cpu->funct3 == 0x2)
#define LBU   (cpu->funct3 == 0x4)
#define LHU   (cpu->funct3 == 0x5)

#define SB    (cpu->funct3 == 0x0)
#define SH    (cpu->funct3 == 0x1)
#define SW    (cpu->funct3 == 0x2)

#define BEQ   (cpu->funct3 == 0x0)
#define BNE   (cpu->funct3 == 0x1)
#define BLT   (cpu->funct3 == 0x4)
#define BGE   (cpu->funct3 == 0x5)
#define BLTU  (cpu->funct3 == 0x6)
#define BGEU  (cpu->funct3 == 0x7)

static inline uint8_t extract_opcode(uint32_t word) { return (uint8_t)extract_bits(word, 0, 6);  }
static inline uint8_t extract_rd    (uint32_t word) { return (uint8_t)extract_bits(word, 7, 11); }
static inline uint8_t extract_rs1   (uint32_t word) { return (uint8_t)extract_bits(word, 15, 19);}
static inline uint8_t extract_rs2   (uint32_t word) { return (uint8_t)extract_bits(word, 20, 24);}
static inline uint8_t extract_funct3(uint32_t word) { return (uint8_t)extract_bits(word, 12, 14);}
static inline uint8_t extract_funct7(uint32_t word) { return (uint8_t)extract_bits(word, 25, 31);}

/* I-Type: imm[31:20] */
static inline int32_t extract_imm_I(uint32_t word)
{
    uint32_t imm = extract_bits(word, 20, 31);
    return sign_extend(imm, 12);
}

// S-Type: imm[31:25] and imm[11:7] */
static inline int32_t extract_imm_S(uint32_t word)
{
    uint32_t imm = (extract_bits(word, 25, 31) << 5) | 
                    extract_bits(word, 7, 11);
    return sign_extend(imm, 12);
}

// B-Type: imm[12|10:5] and imm[4:1|11] */
static inline int32_t extract_imm_B(uint32_t word)
{
    uint32_t imm = (extract_bits(word, 31, 31) << 12) |
                   (extract_bits(word, 7, 7)   << 11) |
                   (extract_bits(word, 25, 30) << 5)  |
                   (extract_bits(word, 8, 11)  << 1);
    return sign_extend(imm, 13);
}

/* U-Type: imm[31:12] */
static inline int32_t extract_imm_U(uint32_t word)
{
    return (int32_t)(word & 0xFFFFF000);
}

/* J-Type: imm[20|10:1|11|19:12] */
static inline int32_t extract_imm_J(uint32_t word)
{
    uint32_t imm = (extract_bits(word, 31, 31) << 20) |
                   (extract_bits(word, 12, 19) << 12) |
                   (extract_bits(word, 20, 20) << 11) |
                   (extract_bits(word, 21, 30) << 1);
    return sign_extend(imm, 21);
}

#endif