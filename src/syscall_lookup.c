/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** System calls by number and by name, in the table of an ABI
*/

#include <string.h>
#include "syscall_table.h"

const syscall_desc_t *syscall_lookup(abi_t abi, long number)
{
    const syscall_table_t *table = abi_syscalls(abi);

    if (number < 0 || (unsigned long)number >= table->count
        || table->entries[number].name == NULL)
        return NULL;
    return &table->entries[number];
}

long syscall_number(abi_t abi, const char *name)
{
    const syscall_table_t *table = abi_syscalls(abi);

    for (size_t i = 0; i < table->count; i++) {
        if (table->entries[i].name != NULL
            && strcmp(table->entries[i].name, name) == 0)
            return (long)i;
    }
    return -1;
}
