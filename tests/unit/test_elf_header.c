/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The checks of the ELF header: each rule refused on its own, on a file
** built byte by byte
*/

#include <criterion/criterion.h>
#include <string.h>
#include "elf_reader.h"

    #define HEADER 64
    #define SECTION 64
    #define FILE_SIZE (HEADER + 2 * SECTION)

static uint8_t file[FILE_SIZE];
static elf_file_t elf;

static void put16(size_t offset, uint16_t value)
{
    memcpy(file + offset, &value, sizeof(value));
}

static void put32(size_t offset, uint32_t value)
{
    memcpy(file + offset, &value, sizeof(value));
}

static void put64(size_t offset, uint64_t value)
{
    memcpy(file + offset, &value, sizeof(value));
}

/*
** A valid 64-bit file: the header, then two sections, the empty one and 16
** bytes of data, which also stand for the section name table.
*/
static void build(void)
{
    memset(file, 0, sizeof(file));
    memcpy(file, "\177ELF\2\1\1", 7);
    put16(16, 2);
    put16(18, 62);
    put64(40, HEADER);
    put16(54, 56);
    put16(58, SECTION);
    put16(60, 2);
    put16(62, 1);
    put32(HEADER + SECTION + 4, 1);
    put64(HEADER + SECTION + 32, 16);
}

TestSuite(elf_header, .init = build);

Test(elf_header, a_valid_file)
{
    cr_assert(elf_open(&elf, file, sizeof(file)));
    cr_assert(elf.is_64);
    cr_assert_eq(elf.header.shnum, 2);
    cr_assert_eq(elf.header.machine, 62);
}

Test(elf_header, identification)
{
    cr_assert_not(elf_open(&elf, file, 40));
    file[1] = 'X';
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    build();
    file[4] = 3;
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    file[4] = 2;
    file[5] = 2;
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    file[5] = 1;
    file[6] = 0;
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    file[6] = 1;
    cr_assert_not(elf_open(&elf, file, 60));
}

/* A 32-bit header is 52 bytes, and may have no section at all. */
Test(elf_header, thirty_two_bits_without_sections)
{
    memset(file, 0, sizeof(file));
    memcpy(file, "\177ELF\1\1\1", 7);
    put16(16, 2);
    put16(18, 3);
    cr_assert(elf_open(&elf, file, 52));
    cr_assert_not(elf.is_64);
    cr_assert_eq(elf.header.shnum, 0);
    cr_assert_eq(elf.header.machine, 3);
}

/* 0xff00 sections or more: the count and the name table index move to the first section. */
Test(elf_header, extended_numbering)
{
    put16(60, 0);
    put16(62, 0xffff);
    put64(HEADER + 32, 2);
    put32(HEADER + 40, 1);
    cr_assert(elf_open(&elf, file, sizeof(file)));
    cr_assert_eq(elf.header.shnum, 2);
    cr_assert_eq(elf.header.shstrndx, 1);
    put64(40, 4096);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
}

Test(elf_header, section_table)
{
    put16(58, 40);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    build();
    put64(40, 4096);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    build();
    put64(HEADER + SECTION + 24, 1000);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    build();
    put16(62, 5);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
}

/* Data that no section holds, as .bss, may be anywhere. */
Test(elf_header, a_section_without_data_is_not_checked)
{
    put32(HEADER + SECTION + 4, 8);
    put64(HEADER + SECTION + 24, 1000);
    cr_assert(elf_open(&elf, file, sizeof(file)));
}

Test(elf_header, segment_table)
{
    put16(56, 1);
    put64(32, HEADER);
    cr_assert(elf_open(&elf, file, sizeof(file)));
    put16(54, 32);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
    put16(54, 56);
    put64(32, 4096);
    cr_assert_not(elf_open(&elf, file, sizeof(file)));
}

Test(elf_header, ranges)
{
    cr_assert(range_fits(0, 10, 10));
    cr_assert(range_fits(10, 0, 10));
    cr_assert_not(range_fits(11, 0, 10));
    cr_assert_not(range_fits(5, 6, 10));
    cr_assert_not(is_elf_magic(file, 3));
}
