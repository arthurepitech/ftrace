/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The functions of one ELF file, by link-time address
*/

#ifndef SYMBOLS_H_
    #define SYMBOLS_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "elf_reader.h"

    #define PLT_SECTION_COUNT 3

typedef struct symbol_s {
    uint64_t address;
    char *name;
    int rank;
} symbol_t;

typedef struct address_range_s {
    uint64_t start;
    uint64_t end;
} address_range_t;

typedef struct symbol_table_s {
    symbol_t *functions;
    size_t function_count;
    symbol_t *stubs;
    size_t stub_count;
    address_range_t plt[PLT_SECTION_COUNT];
    uint64_t link_base;
    bool relocatable;
} symbol_table_t;

void symbols_init(symbol_table_t *table);
bool symbols_load(symbol_table_t *table, const elf_file_t *elf);
void symbols_free(symbol_table_t *table);
const char *symbols_function_at(const symbol_table_t *table, uint64_t address);
const char *symbols_stub_at(const symbol_table_t *table, uint64_t address);
bool symbols_in_plt(const symbol_table_t *table, uint64_t address);

#endif /* !SYMBOLS_H_ */
