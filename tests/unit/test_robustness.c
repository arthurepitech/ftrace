/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Damaged ELF files: truncated and corrupted copies of the fixtures are
** loaded in memory; under AddressSanitizer any out of bounds read aborts
*/

#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include "file_buffer.h"
#include "symbols.h"

static const char *const fixtures[] = {
    "tests/fixtures/bin/putstr", "tests/fixtures/bin/putstr_static",
    "tests/fixtures/bin/putstr_stripped", "tests/fixtures/bin/putstr32_static",
    "tests/fixtures/bin/nolibc",
};

static void load(const uint8_t *bytes, size_t size)
{
    elf_file_t elf;
    symbol_table_t table;

    symbols_init(&table);
    if (elf_open(&elf, bytes, size))
        symbols_load(&table, &elf);
    symbols_free(&table);
}

/* A small deterministic generator, so that a failure can be replayed. */
static uint32_t next(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state >> 8;
}

Test(robustness, truncated_and_corrupted_files)
{
    file_buffer_t original;
    uint8_t *copy = NULL;
    uint32_t state = 1;

    for (size_t f = 0; f < sizeof(fixtures) / sizeof(fixtures[0]); f++) {
        cr_assert_eq(file_buffer_load(fixtures[f], &original), LOAD_OK, "%s", fixtures[f]);
        copy = malloc(original.size);
        cr_assert_not_null(copy);
        for (size_t cut = 0; cut < original.size; cut += original.size / 97 + 1) {
            memcpy(copy, original.data, cut);
            load(copy, cut);
        }
        for (int round = 0; round < 300; round++) {
            memcpy(copy, original.data, original.size);
            for (int flips = 0; flips < 8; flips++)
                copy[next(&state) % original.size] = (uint8_t)next(&state);
            load(copy, original.size);
        }
        free(copy);
        file_buffer_free(&original);
    }
}

Test(robustness, not_elf_and_empty)
{
    static const uint8_t text[] = "not an ELF file at all, just text";

    load(text, sizeof(text));
    load(text, 0);
    cr_assert_eq(file_buffer_load("tests/fixtures/src", &(file_buffer_t){NULL, 0}), LOAD_IS_DIRECTORY);
    cr_assert_eq(file_buffer_load("tests/fixtures/missing", &(file_buffer_t){NULL, 0}), LOAD_NOT_FOUND);
}
