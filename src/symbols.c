/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The functions of one ELF file: its symbols, and its PLT stubs, which are
** named after the function their relocation asks the dynamic linker for
*/

#include <stdlib.h>
#include <string.h>
#include "symbols.h"

    #define PLT_ENTRY_SIZE 16
    #define ST_TYPE(info) ((info) & 0xf)
    #define ST_BIND(info) ((info) >> 4)

static const char *const plt_sections[PLT_SECTION_COUNT] = {
    ".plt", ".plt.sec", ".plt.got"
};

void symbols_init(symbol_table_t *table)
{
    memset(table, 0, sizeof(*table));
}

void symbols_free(symbol_table_t *table)
{
    for (size_t i = 0; i < table->function_count; i++)
        free(table->functions[i].name);
    for (size_t i = 0; i < table->stub_count; i++)
        free(table->stubs[i].name);
    free(table->functions);
    free(table->stubs);
    symbols_init(table);
}

/*
** Several names can share an address (puts and _IO_puts): the one shown is
** a name without a leading underscore over one with, then a global name
** over a weak or local one, then the first in alphabetical order.
*/
static int rank_of(uint8_t info, const char *name)
{
    int rank = 0;

    if (ST_BIND(info) == STB_GLOBAL)
        rank += 4;
    else if (ST_BIND(info) == STB_WEAK)
        rank += 2;
    if (name[0] != '_')
        rank += 8;
    return rank;
}

static bool push_symbol(symbol_t **array, size_t *count, uint64_t address,
    const char *name, int rank)
{
    symbol_t *grown = realloc(*array, (*count + 1) * sizeof(symbol_t));
    char *copy = strdup(name);

    if (grown == NULL || copy == NULL) {
        free(copy);
        if (grown != NULL)
            *array = grown;
        return false;
    }
    *array = grown;
    grown[*count].address = address;
    grown[*count].name = copy;
    grown[*count].rank = rank;
    *count += 1;
    return true;
}

static bool is_function(const elf_symbol_t *symbol)
{
    uint8_t type = ST_TYPE(symbol->info);

    return (type == STT_FUNC || type == STT_GNU_IFUNC)
        && symbol->shndx != SHN_UNDEF && symbol->value != 0;
}

static bool load_functions(symbol_table_t *table, const elf_file_t *elf,
    const elf_section_t *symtab)
{
    elf_symbol_t symbol;
    const char *name = NULL;
    uint64_t count = elf_symbol_count(elf, symtab);

    for (uint64_t i = 0; i < count; i++) {
        if (!elf_symbol(elf, symtab, i, &symbol) || !is_function(&symbol))
            continue;
        name = elf_string(elf, symtab->link, symbol.name);
        if (name == NULL || name[0] == '\0')
            continue;
        if (!push_symbol(&table->functions, &table->function_count,
            symbol.value, name, rank_of(symbol.info, name)))
            return false;
    }
    return true;
}

static int by_address_then_rank(const void *left, const void *right)
{
    const symbol_t *a = left;
    const symbol_t *b = right;

    if (a->address != b->address)
        return a->address < b->address ? -1 : 1;
    if (a->rank != b->rank)
        return b->rank - a->rank;
    return strcmp(a->name, b->name);
}

/* Keeps the best ranked name of each address. */
static void sort_unique(symbol_t *array, size_t *count)
{
    size_t kept = 0;

    if (*count == 0)
        return;
    qsort(array, *count, sizeof(symbol_t), by_address_then_rank);
    for (size_t i = 0; i < *count; i++) {
        if (kept > 0 && array[kept - 1].address == array[i].address) {
            free(array[i].name);
            continue;
        }
        array[kept++] = array[i];
    }
    *count = kept;
}

static const symbol_t *find(const symbol_t *array, size_t count,
    uint64_t address)
{
    size_t low = 0;
    size_t high = count;
    size_t middle = 0;

    while (low < high) {
        middle = low + (high - low) / 2;
        if (array[middle].address == address)
            return &array[middle];
        if (array[middle].address < address)
            low = middle + 1;
        else
            high = middle;
    }
    return NULL;
}

/* The GOT slot a stub jumps through: jmp *disp(%rip), *abs or *disp(%ebx). */
static bool stub_slot(const elf_file_t *elf, const uint8_t *code, size_t size,
    uint64_t address, uint64_t got_base, uint64_t *slot)
{
    for (size_t i = 0; i + 6 <= size; i++) {
        if (code[i] != 0xff || (code[i + 1] != 0x25 && code[i + 1] != 0xa3))
            continue;
        if (elf->is_64)
            *slot = address + i + 6 + (uint64_t)(int64_t)(int32_t)read_u32(
                code + i + 2);
        else if (code[i + 1] == 0x25)
            *slot = read_u32(code + i + 2);
        else
            *slot = got_base
                + (uint64_t)(int64_t)(int32_t)read_u32(code + i + 2);
        return true;
    }
    return false;
}

static const char *slot_name(const elf_file_t *elf, uint64_t slot)
{
    static const char *const tables[] = {".rela.plt", ".rel.plt", ".rela.dyn",
        ".rel.dyn"};
    elf_section_t relocations;
    elf_section_t dynsym;
    elf_relocation_t relocation;
    elf_symbol_t symbol;

    if (!elf_find_section_type(elf, SHT_DYNSYM, &dynsym))
        return NULL;
    for (size_t t = 0; t < sizeof(tables) / sizeof(tables[0]); t++) {
        if (!elf_find_section(elf, tables[t], &relocations))
            continue;
        for (uint64_t i = 0; i < elf_relocation_count(elf, &relocations); i++) {
            if (elf_relocation(elf, &relocations, i, &relocation)
                && relocation.offset == slot && relocation.symbol != 0
                && elf_symbol(elf, &dynsym, relocation.symbol, &symbol))
                return elf_string(elf, dynsym.link, symbol.name);
        }
    }
    return NULL;
}

static bool load_stubs_of(symbol_table_t *table, const elf_file_t *elf,
    const elf_section_t *plt, uint64_t got_base)
{
    const uint8_t *code = elf_section_data(elf, plt);
    uint64_t entry = plt->entsize > 0 ? plt->entsize : PLT_ENTRY_SIZE;
    uint64_t slot = 0;
    const char *name = NULL;

    if (code == NULL)
        return true;
    for (uint64_t offset = 0; offset + entry <= plt->size; offset += entry) {
        if (!stub_slot(elf, code + offset, (size_t)entry, plt->addr + offset,
            got_base, &slot))
            continue;
        name = slot_name(elf, slot);
        if (name != NULL && name[0] != '\0'
            && !push_symbol(&table->stubs, &table->stub_count,
                plt->addr + offset, name, 0))
            return false;
    }
    return true;
}

static bool load_plt(symbol_table_t *table, const elf_file_t *elf)
{
    elf_section_t section;
    uint64_t got_base = 0;

    if (elf_find_section(elf, ".got.plt", &section))
        got_base = section.addr;
    for (size_t i = 0; i < PLT_SECTION_COUNT; i++) {
        if (!elf_find_section(elf, plt_sections[i], &section))
            continue;
        table->plt[i].start = section.addr;
        table->plt[i].end = section.addr + section.size;
        if (!load_stubs_of(table, elf, &section, got_base))
            return false;
    }
    return true;
}

bool symbols_load(symbol_table_t *table, const elf_file_t *elf)
{
    elf_section_t symtab;
    bool found = elf_find_section_type(elf, SHT_SYMTAB, &symtab)
        || elf_find_section_type(elf, SHT_DYNSYM, &symtab);

    table->link_base = elf_link_base(elf);
    table->relocatable = elf->header.type == ET_DYN;
    if ((found && !load_functions(table, elf, &symtab))
        || !load_plt(table, elf))
        return false;
    sort_unique(table->functions, &table->function_count);
    sort_unique(table->stubs, &table->stub_count);
    return true;
}

const char *symbols_function_at(const symbol_table_t *table, uint64_t address)
{
    const symbol_t *found = find(table->functions, table->function_count,
        address);

    return found != NULL ? found->name : NULL;
}

const char *symbols_stub_at(const symbol_table_t *table, uint64_t address)
{
    const symbol_t *found = find(table->stubs, table->stub_count, address);

    return found != NULL ? found->name : NULL;
}

bool symbols_in_plt(const symbol_table_t *table, uint64_t address)
{
    for (size_t i = 0; i < PLT_SECTION_COUNT; i++) {
        if (address >= table->plt[i].start && address < table->plt[i].end)
            return true;
    }
    return false;
}
