/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Section headers, section names and section contents
*/

#include <string.h>
#include "elf_reader.h"

static void decode_section_64(const uint8_t *raw, elf_section_t *out)
{
    out->name = read_u32(raw);
    out->type = read_u32(raw + 4);
    out->flags = read_u64(raw + 8);
    out->addr = read_u64(raw + 16);
    out->offset = read_u64(raw + 24);
    out->size = read_u64(raw + 32);
    out->link = read_u32(raw + 40);
    out->info = read_u32(raw + 44);
    out->entsize = read_u64(raw + 56);
}

static void decode_section_32(const uint8_t *raw, elf_section_t *out)
{
    out->name = read_u32(raw);
    out->type = read_u32(raw + 4);
    out->flags = read_u32(raw + 8);
    out->addr = read_u32(raw + 12);
    out->offset = read_u32(raw + 16);
    out->size = read_u32(raw + 20);
    out->link = read_u32(raw + 24);
    out->info = read_u32(raw + 28);
    out->entsize = read_u32(raw + 36);
}

bool elf_section(const elf_file_t *elf, uint32_t index, elf_section_t *out)
{
    uint64_t entry_size = elf->is_64 ? 64 : 40;
    uint64_t offset = elf->header.shoff + (uint64_t)index * entry_size;

    if (index >= elf->header.shnum
        || !range_fits(offset, entry_size, elf->size))
        return false;
    if (elf->is_64)
        decode_section_64(elf->data + offset, out);
    else
        decode_section_32(elf->data + offset, out);
    return true;
}

const uint8_t *elf_section_data(const elf_file_t *elf,
    const elf_section_t *section)
{
    if (section->type == SHT_NOBITS
        || !range_fits(section->offset, section->size, elf->size))
        return NULL;
    return elf->data + section->offset;
}

/* NULL when the offset is out of the table or the string is unterminated. */
const char *elf_string(const elf_file_t *elf, uint32_t table,
    uint32_t offset)
{
    elf_section_t section;
    const uint8_t *data = NULL;

    if (!elf_section(elf, table, &section) || section.type != SHT_STRTAB)
        return NULL;
    data = elf_section_data(elf, &section);
    if (data == NULL || offset >= section.size)
        return NULL;
    if (memchr(data + offset, '\0', section.size - offset) == NULL)
        return NULL;
    return (const char *)data + offset;
}

const char *elf_section_name(const elf_file_t *elf,
    const elf_section_t *section)
{
    const char *name = elf_string(elf, elf->header.shstrndx, section->name);

    return name != NULL ? name : "";
}

bool elf_find_section(const elf_file_t *elf, const char *name,
    elf_section_t *out)
{
    for (uint32_t i = 0; i < elf->header.shnum; i++) {
        if (elf_section(elf, i, out) && strcmp(elf_section_name(elf, out),
            name) == 0)
            return true;
    }
    return false;
}
