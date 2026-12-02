/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Functions and PLT stubs of the fixture programs (make fixtures first)
*/

#include <criterion/criterion.h>
#include <string.h>
#include "file_buffer.h"
#include "symbols.h"

static file_buffer_t image;
static elf_file_t elf;
static symbol_table_t table;

static void load(const char *path)
{
    cr_assert_eq(file_buffer_load(path, &image), LOAD_OK, "%s", path);
    cr_assert(elf_open(&elf, image.data, image.size));
    symbols_init(&table);
    cr_assert(symbols_load(&table, &elf));
}

static void teardown(void)
{
    symbols_free(&table);
    file_buffer_free(&image);
}

static uint64_t address_of(const char *name)
{
    for (size_t i = 0; i < table.function_count; i++) {
        if (strcmp(table.functions[i].name, name) == 0)
            return table.functions[i].address;
    }
    return 0;
}

static uint64_t stub_of(const char *name)
{
    for (size_t i = 0; i < table.stub_count; i++) {
        if (strcmp(table.stubs[i].name, name) == 0)
            return table.stubs[i].address;
    }
    return 0;
}

TestSuite(symbols, .fini = teardown);

Test(symbols, static_program)
{
    load("tests/fixtures/bin/putstr_static");
    cr_assert_not(table.relocatable);
    cr_assert_neq(address_of("main"), 0);
    cr_assert_neq(address_of("my_putchar"), 0);
    cr_assert_str_eq(symbols_function_at(&table, address_of("my_putstr")),
        "my_putstr");
    cr_assert_null(symbols_function_at(&table, address_of("my_putstr") + 1));
}

Test(symbols, position_independent_program_and_its_plt)
{
    uint64_t stub = 0;

    load("tests/fixtures/bin/putstr");
    cr_assert(table.relocatable);
    cr_assert_eq(table.link_base, 0);
    stub = stub_of("write");
    cr_assert_neq(stub, 0);
    cr_assert(symbols_in_plt(&table, stub));
    cr_assert_str_eq(symbols_stub_at(&table, stub), "write");
    cr_assert_not(symbols_in_plt(&table, address_of("main")));
}

Test(symbols, stripped_program_keeps_dynamic_symbols_only)
{
    load("tests/fixtures/bin/putstr_stripped");
    cr_assert_eq(address_of("my_putstr"), 0);
    cr_assert_neq(stub_of("write"), 0);
}

Test(symbols, thirty_two_bit_program)
{
    load("tests/fixtures/bin/putstr32_static");
    cr_assert_not(elf.is_64);
    cr_assert_neq(address_of("my_putchar"), 0);
}

Test(symbols, shared_library_names)
{
    load("/lib/x86_64-linux-gnu/libc.so.6");
    cr_assert(table.relocatable);
    cr_assert_neq(address_of("printf"), 0);
    cr_assert_str_eq(symbols_function_at(&table, address_of("puts")), "puts");
}
