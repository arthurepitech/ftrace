/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Program headers: where the loadable segments go in memory
*/

#include "elf_reader.h"

bool elf_segment(const elf_file_t *elf, uint16_t index, elf_segment_t *out)
{
    uint64_t entry_size = elf->is_64 ? 56 : 32;
    const uint8_t *raw = NULL;

    if (index >= elf->header.phnum)
        return false;
    raw = elf->data + elf->header.phoff + index * entry_size;
    out->type = read_u32(raw);
    if (elf->is_64) {
        out->offset = read_u64(raw + 8);
        out->vaddr = read_u64(raw + 16);
        out->filesz = read_u64(raw + 32);
        out->memsz = read_u64(raw + 40);
    } else {
        out->offset = read_u32(raw + 4);
        out->vaddr = read_u32(raw + 8);
        out->filesz = read_u32(raw + 16);
        out->memsz = read_u32(raw + 20);
    }
    return true;
}

/*
** The lowest address of the first loadable segment, rounded down to a page:
** a position independent module is loaded that far below its mapping start.
*/
uint64_t elf_link_base(const elf_file_t *elf)
{
    elf_segment_t segment;

    for (uint16_t i = 0; i < elf->header.phnum; i++) {
        if (elf_segment(elf, i, &segment) && segment.type == PT_LOAD)
            return segment.vaddr & ~(uint64_t)0xfff;
    }
    return 0;
}
