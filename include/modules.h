/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The files mapped in the traced process, and their functions
*/

#ifndef MODULES_H_
    #define MODULES_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include <sys/types.h>
    #include "symbols.h"

typedef struct module_s {
    char *path;
    const char *name;
    uint64_t start;
    uint64_t end;
    uint64_t first_mapping;
    uint64_t bias;
    symbol_table_t symbols;
} module_t;

typedef struct modules_s {
    pid_t pid;
    module_t *items;
    size_t count;
    bool stale;
} modules_t;

void modules_init(modules_t *modules, pid_t pid);
void modules_free(modules_t *modules);
void modules_invalidate(modules_t *modules);
const module_t *modules_find(modules_t *modules, uint64_t address);
bool modules_parse_line(const char *line, uint64_t *start, uint64_t *end,
    uint64_t *offset, char *path, size_t size);

#endif /* !MODULES_H_ */
