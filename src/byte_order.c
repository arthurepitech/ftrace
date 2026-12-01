/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Little endian reads that do not depend on alignment or host order
*/

#include "elf_reader.h"

uint16_t read_u16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | (bytes[1] << 8));
}

uint32_t read_u32(const uint8_t *bytes)
{
    return (uint32_t)read_u16(bytes) | ((uint32_t)read_u16(bytes + 2) << 16);
}

uint64_t read_u64(const uint8_t *bytes)
{
    return (uint64_t)read_u32(bytes) | ((uint64_t)read_u32(bytes + 4) << 32);
}

uint64_t read_word(const uint8_t *bytes, bool is_64)
{
    return is_64 ? read_u64(bytes) : read_u32(bytes);
}
