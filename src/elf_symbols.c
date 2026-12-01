/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Symbol tables (.symtab, .dynsym) and relocation tables
*/

#include "elf_reader.h"

#define SYMBOL_SIZE_32 16
#define SYMBOL_SIZE_64 24

bool elf_find_section_type(const elf_file_t *elf, uint32_t type,
    elf_section_t *out)
{
    for (uint32_t i = 0; i < elf->header.shnum; i++) {
        if (elf_section(elf, i, out) && out->type == type)
            return true;
    }
    return false;
}

uint64_t elf_symbol_count(const elf_file_t *elf, const elf_section_t *table)
{
    uint64_t entry_size = elf->is_64 ? SYMBOL_SIZE_64 : SYMBOL_SIZE_32;

    if (table->entsize != entry_size)
        return 0;
    return table->size / entry_size;
}

bool elf_symbol(const elf_file_t *elf, const elf_section_t *table,
    uint64_t index, elf_symbol_t *out)
{
    uint64_t entry_size = elf->is_64 ? SYMBOL_SIZE_64 : SYMBOL_SIZE_32;
    const uint8_t *raw = elf_section_data(elf, table);

    if (raw == NULL || index >= elf_symbol_count(elf, table))
        return false;
    raw += index * entry_size;
    out->name = read_u32(raw);
    if (elf->is_64) {
        out->info = raw[4];
        out->shndx = read_u16(raw + 6);
        out->value = read_u64(raw + 8);
    } else {
        out->value = read_u32(raw + 4);
        out->info = raw[12];
        out->shndx = read_u16(raw + 14);
    }
    return true;
}

static uint64_t relocation_size(const elf_file_t *elf, uint32_t type)
{
    if (type == SHT_RELA)
        return elf->is_64 ? 24 : 12;
    return elf->is_64 ? 16 : 8;
}

uint64_t elf_relocation_count(const elf_file_t *elf,
    const elf_section_t *table)
{
    if (table->type != SHT_RELA && table->type != SHT_REL)
        return 0;
    return table->size / relocation_size(elf, table->type);
}

/* The symbol index is the high half of r_info: 32 bits, or 24 in ELF32. */
bool elf_relocation(const elf_file_t *elf, const elf_section_t *table,
    uint64_t index, elf_relocation_t *out)
{
    const uint8_t *raw = elf_section_data(elf, table);
    uint64_t entry_size = relocation_size(elf, table->type);

    if (raw == NULL || index >= elf_relocation_count(elf, table))
        return false;
    raw += index * entry_size;
    out->offset = read_word(raw, elf->is_64);
    if (elf->is_64)
        out->symbol = read_u32(raw + 12);
    else
        out->symbol = read_u32(raw + 4) >> 8;
    return true;
}
