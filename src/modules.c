/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The files mapped in the traced process (/proc/PID/maps). Each file is
** read once; the maps are read again after the process maps something new.
*/

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_buffer.h"
#include "modules.h"
#include "tracee.h"

    #define VDSO_NAME "[vdso]"
    #define VDSO_SIZE_LIMIT (1 << 20)

void modules_init(modules_t *modules, pid_t pid)
{
    modules->pid = pid;
    modules->items = NULL;
    modules->count = 0;
    modules->stale = true;
}

void modules_free(modules_t *modules)
{
    for (size_t i = 0; i < modules->count; i++) {
        free(modules->items[i].path);
        symbols_free(&modules->items[i].symbols);
    }
    free(modules->items);
    modules_init(modules, modules->pid);
}

/* After execve the whole address space changes: forget every module. */
void modules_invalidate(modules_t *modules)
{
    modules_free(modules);
}

/* "start-end perms offset dev inode path": keeps file and vDSO mappings. */
bool modules_parse_line(const char *line, uint64_t *start, uint64_t *end,
    uint64_t *offset, char *path, size_t size)
{
    int consumed = 0;
    const char *name = NULL;
    size_t length = 0;

    if (sscanf(line, "%" SCNx64 "-%" SCNx64 " %*s %" SCNx64 " %*s %*s %n",
        start, end, offset, &consumed) != 3 || consumed == 0)
        return false;
    name = line + consumed;
    length = strcspn(name, "\n");
    if (length == 0 || length >= size || (name[0] != '/'
        && strncmp(name, VDSO_NAME, length) != 0))
        return false;
    memcpy(path, name, length);
    path[length] = '\0';
    return strstr(path, " (deleted)") == NULL;
}

static module_t *module_named(modules_t *modules, const char *path)
{
    for (size_t i = 0; i < modules->count; i++) {
        if (strcmp(modules->items[i].path, path) == 0)
            return &modules->items[i];
    }
    return NULL;
}

static module_t *add_module(modules_t *modules, const char *path)
{
    module_t *grown = realloc(modules->items,
        (modules->count + 1) * sizeof(module_t));
    module_t *module = NULL;
    const char *slash = NULL;

    if (grown == NULL)
        return NULL;
    modules->items = grown;
    module = &grown[modules->count];
    memset(module, 0, sizeof(*module));
    module->path = strdup(path);
    if (module->path == NULL)
        return NULL;
    slash = strrchr(module->path, '/');
    module->name = slash != NULL ? slash + 1 : module->path;
    module->start = UINT64_MAX;
    symbols_init(&module->symbols);
    modules->count++;
    return module;
}

static bool load_image(modules_t *modules, module_t *module,
    file_buffer_t *image)
{
    uint64_t size = module->end - module->start;

    if (strcmp(module->path, VDSO_NAME) != 0)
        return file_buffer_load(module->path, image) == LOAD_OK;
    if (size == 0 || size > VDSO_SIZE_LIMIT)
        return false;
    image->data = malloc((size_t)size);
    image->size = (size_t)size;
    return image->data != NULL && tracee_read(modules->pid, module->start,
        image->data, image->size);
}

/*
** A position independent file is loaded at an address chosen at run time:
** the bias is how far its first mapping is from its link-time base.
*/
static void load_symbols(modules_t *modules, module_t *module)
{
    file_buffer_t image = {NULL, 0};
    elf_file_t elf;

    if (load_image(modules, module, &image)
        && elf_open(&elf, image.data, image.size)
        && symbols_load(&module->symbols, &elf)
        && module->symbols.relocatable)
        module->bias = module->first_mapping - module->symbols.link_base;
    file_buffer_free(&image);
}

static void record_mapping(modules_t *modules, uint64_t start, uint64_t end,
    uint64_t offset, const char *path)
{
    module_t *module = module_named(modules, path);

    if (module == NULL)
        module = add_module(modules, path);
    if (module == NULL)
        return;
    if (start < module->start)
        module->start = start;
    if (end > module->end)
        module->end = end;
    if (offset == 0 && (module->first_mapping == 0
        || start < module->first_mapping))
        module->first_mapping = start;
}

static void refresh(modules_t *modules)
{
    char maps_path[64];
    char line[PATH_MAX + 128];
    char path[PATH_MAX];
    uint64_t start = 0;
    uint64_t end = 0;
    uint64_t offset = 0;
    size_t known = modules->count;
    FILE *maps = NULL;

    snprintf(maps_path, sizeof(maps_path), "/proc/%d/maps", (int)modules->pid);
    maps = fopen(maps_path, "r");
    modules->stale = false;
    if (maps == NULL)
        return;
    while (fgets(line, sizeof(line), maps) != NULL) {
        if (modules_parse_line(line, &start, &end, &offset, path, sizeof(path)))
            record_mapping(modules, start, end, offset, path);
    }
    fclose(maps);
    for (size_t i = known; i < modules->count; i++)
        load_symbols(modules, &modules->items[i]);
}

const module_t *modules_find(modules_t *modules, uint64_t address)
{
    for (int attempt = 0; attempt < 2; attempt++) {
        for (size_t i = 0; i < modules->count; i++) {
            if (address >= modules->items[i].start
                && address < modules->items[i].end)
                return &modules->items[i];
        }
        if (!modules->stale)
            return NULL;
        refresh(modules);
    }
    return NULL;
}
