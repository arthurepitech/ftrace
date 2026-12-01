/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Bounds checked reader for ELF files, 32 and 64 bit, little endian (from
** the nm-objdump project), with segments and relocations added
*/

#ifndef ELF_READER_H_
    #define ELF_READER_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

/*
** Every field is decoded from raw bytes rather than through <elf.h>
** structures: the reader works on untrusted input, needs no alignment
** and builds on any platform, including WebAssembly.
*/

    #define ET_REL 1
    #define ET_EXEC 2
    #define ET_DYN 3

    #define EM_386 3
    #define EM_ARM 40
    #define EM_X86_64 62
    #define EM_AARCH64 183
    #define EM_RISCV 243

    #define SHT_NULL 0
    #define SHT_PROGBITS 1
    #define SHT_SYMTAB 2
    #define SHT_STRTAB 3
    #define SHT_RELA 4
    #define SHT_NOBITS 8
    #define SHT_REL 9
    #define SHT_DYNSYM 11

    #define PT_LOAD 1

    #define SHF_WRITE 0x1
    #define SHF_ALLOC 0x2
    #define SHF_EXECINSTR 0x4

    #define SHN_UNDEF 0
    #define SHN_LORESERVE 0xff00
    #define SHN_ABS 0xfff1
    #define SHN_COMMON 0xfff2
    #define SHN_XINDEX 0xffff

    #define STB_LOCAL 0
    #define STB_GLOBAL 1
    #define STB_WEAK 2
    #define STB_GNU_UNIQUE 10

    #define STT_NOTYPE 0
    #define STT_OBJECT 1
    #define STT_FUNC 2
    #define STT_SECTION 3
    #define STT_FILE 4
    #define STT_GNU_IFUNC 10

typedef struct elf_header_s {
    uint16_t type;
    uint16_t machine;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint16_t phnum;
    uint32_t shnum;
    uint32_t shstrndx;
} elf_header_t;

typedef struct elf_section_s {
    uint32_t name;
    uint32_t type;
    uint64_t flags;
    uint64_t addr;
    uint64_t offset;
    uint64_t size;
    uint32_t link;
    uint32_t info;
    uint64_t entsize;
} elf_section_t;

typedef struct elf_symbol_s {
    uint32_t name;
    uint8_t info;
    uint16_t shndx;
    uint64_t value;
} elf_symbol_t;

typedef struct elf_segment_s {
    uint32_t type;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t filesz;
    uint64_t memsz;
} elf_segment_t;

typedef struct elf_relocation_s {
    uint64_t offset;
    uint32_t symbol;
} elf_relocation_t;

typedef struct elf_file_s {
    const uint8_t *data;
    size_t size;
    bool is_64;
    elf_header_t header;
} elf_file_t;

/* elf_reader.c */
bool range_fits(uint64_t offset, uint64_t length, uint64_t total);
bool is_elf_magic(const uint8_t *data, size_t size);
bool elf_open(elf_file_t *elf, const uint8_t *data, size_t size);

/* elf_sections.c */
bool elf_section(const elf_file_t *elf, uint32_t index, elf_section_t *out);
const char *elf_string(const elf_file_t *elf, uint32_t table,
    uint32_t offset);
const char *elf_section_name(const elf_file_t *elf,
    const elf_section_t *section);
const uint8_t *elf_section_data(const elf_file_t *elf,
    const elf_section_t *section);

/* elf_sections.c */
bool elf_find_section(const elf_file_t *elf, const char *name,
    elf_section_t *out);

/* elf_segments.c */
bool elf_segment(const elf_file_t *elf, uint16_t index, elf_segment_t *out);
uint64_t elf_link_base(const elf_file_t *elf);

/* elf_symbols.c */
bool elf_find_section_type(const elf_file_t *elf, uint32_t type,
    elf_section_t *out);
uint64_t elf_symbol_count(const elf_file_t *elf, const elf_section_t *table);
bool elf_symbol(const elf_file_t *elf, const elf_section_t *table,
    uint64_t index, elf_symbol_t *out);
uint64_t elf_relocation_count(const elf_file_t *elf,
    const elf_section_t *table);
bool elf_relocation(const elf_file_t *elf, const elf_section_t *table,
    uint64_t index, elf_relocation_t *out);

/* byte_order.c */
uint16_t read_u16(const uint8_t *bytes);
uint32_t read_u32(const uint8_t *bytes);
uint64_t read_u64(const uint8_t *bytes);
uint64_t read_word(const uint8_t *bytes, bool is_64);

#endif /* !ELF_READER_H_ */
