/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Validation of the ELF header and of the section header table
*/

#include "elf_reader.h"

#define EI_CLASS 4
#define EI_DATA 5
#define EI_VERSION 6
#define ELFCLASS32 1
#define ELFCLASS64 2
#define ELFDATA2LSB 1
#define EV_CURRENT 1

#define HEADER_SIZE_32 52
#define HEADER_SIZE_64 64
#define SECTION_SIZE_32 40
#define SECTION_SIZE_64 64
#define SEGMENT_SIZE_32 32
#define SEGMENT_SIZE_64 56

bool range_fits(uint64_t offset, uint64_t length, uint64_t total)
{
    return offset <= total && length <= total - offset;
}

bool is_elf_magic(const uint8_t *data, size_t size)
{
    return size >= 4 && data[0] == 0x7f && data[1] == 'E'
        && data[2] == 'L' && data[3] == 'F';
}

static void read_header(elf_file_t *elf, uint16_t *section_entry_size)
{
    const uint8_t *raw = elf->data;
    size_t shift = elf->is_64 ? 12 : 0;

    elf->header.type = read_u16(raw + 16);
    elf->header.machine = read_u16(raw + 18);
    elf->header.entry = read_word(raw + 24, elf->is_64);
    elf->header.phoff = read_word(raw + 28 + (elf->is_64 ? 4 : 0), elf->is_64);
    elf->header.shoff = read_word(raw + (elf->is_64 ? 40 : 32), elf->is_64);
    elf->header.phnum = read_u16(raw + 44 + shift);
    *section_entry_size = read_u16(raw + 46 + shift);
    elf->header.shnum = read_u16(raw + 48 + shift);
    elf->header.shstrndx = read_u16(raw + 50 + shift);
}

/*
** Files with 0xff00 sections or more keep the real count and the index of
** the section name table in the first section header (ELF extended numbering).
*/
static bool resolve_extended_numbering(elf_file_t *elf, uint64_t entry_size)
{
    const uint8_t *first;

    if (elf->header.shoff == 0)
        return true;
    if (!range_fits(elf->header.shoff, entry_size, elf->size))
        return false;
    first = elf->data + elf->header.shoff;
    if (elf->header.shnum == 0)
        elf->header.shnum = (uint32_t)read_word(first + (elf->is_64 ? 32 : 20),
            elf->is_64);
    if (elf->header.shstrndx == SHN_XINDEX)
        elf->header.shstrndx = read_u32(first + (elf->is_64 ? 40 : 24));
    return true;
}

static bool segments_are_valid(const elf_file_t *elf)
{
    const uint8_t *raw = elf->data;
    uint64_t entry_size = elf->is_64 ? SEGMENT_SIZE_64 : SEGMENT_SIZE_32;

    if (elf->header.phnum == 0)
        return true;
    return read_u16(raw + (elf->is_64 ? 54 : 42)) == entry_size
        && range_fits(elf->header.phoff, elf->header.phnum * entry_size,
            elf->size);
}

static bool sections_are_valid(const elf_file_t *elf)
{
    elf_section_t section;

    for (uint32_t i = 0; i < elf->header.shnum; i++) {
        if (!elf_section(elf, i, &section))
            return false;
        if (section.type != SHT_NOBITS && section.type != SHT_NULL
            && !range_fits(section.offset, section.size, elf->size))
            return false;
    }
    return elf->header.shnum == 0 || elf->header.shstrndx < elf->header.shnum;
}

bool elf_open(elf_file_t *elf, const uint8_t *data, size_t size)
{
    uint16_t entry_size = 0;
    uint64_t expected_entry = 0;

    if (!is_elf_magic(data, size) || size < HEADER_SIZE_32)
        return false;
    if ((data[EI_CLASS] != ELFCLASS32 && data[EI_CLASS] != ELFCLASS64)
        || data[EI_DATA] != ELFDATA2LSB || data[EI_VERSION] != EV_CURRENT)
        return false;
    elf->data = data;
    elf->size = size;
    elf->is_64 = data[EI_CLASS] == ELFCLASS64;
    if (elf->is_64 && size < HEADER_SIZE_64)
        return false;
    read_header(elf, &entry_size);
    expected_entry = elf->is_64 ? SECTION_SIZE_64 : SECTION_SIZE_32;
    if (!resolve_extended_numbering(elf, expected_entry))
        return false;
    if (elf->header.shnum > 0 && (entry_size != expected_entry
        || !range_fits(elf->header.shoff,
            (uint64_t)elf->header.shnum * expected_entry, size)))
        return false;
    return segments_are_valid(elf) && sections_are_valid(elf);
}
