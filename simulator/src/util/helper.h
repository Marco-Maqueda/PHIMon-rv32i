/*
 * helper.h -- Defines functions to help with RISC-V instruction decoding.
 */

#include <stdint.h>

/**
 * @brief Extract a range of bits from a 32-bit word.
 *
 * Extracts bits from position @p low to @p high (both inclusive),
 * and returns them right-aligned (LSB-aligned).
 *
 * @param word  Input 32-bit value.
 * @param low   Index of the least significant bit to extract (0–31).
 * @param high  Index of the most significant bit to extract (0–31).
 *
 * @return The extracted bitfield (right-aligned).
 *
 * @note The behavior is undefined if low > high or indices are out of range.
 */
static inline uint32_t extract_bits(uint32_t word, uint8_t low, uint8_t high)
{
    uint32_t shifted = word >> low;
    uint32_t mask = (1U << (high - low + 1)) - 1;
    
    return shifted & mask;
}

/**
 * @brief Sign-extends a value from a specific bit-width to 32 bits.
 * 
 * @param value The raw bits extracted from the instruction.
 * @param bits  The width of the immediate (e.g., 12 for I-type).
 * 
 * @return The 32-bit signed representation.
 */
static inline int32_t sign_extend(uint32_t value, uint8_t bits)
{
    uint32_t shift = 32 - bits;
    return ((int32_t)value << shift) >> shift;
}