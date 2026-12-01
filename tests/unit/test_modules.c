/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Lines of /proc/PID/maps
*/

#include <criterion/criterion.h>
#include <unistd.h>
#include "modules.h"

Test(modules, file_mapping)
{
    char path[256];
    uint64_t start = 0;
    uint64_t end = 0;
    uint64_t offset = 0;

    cr_assert(modules_parse_line("7f1c2a3b4000-7f1c2a3d6000 r-xp 00028000 "
        "08:01 1234 /usr/lib/x86_64-linux-gnu/libc.so.6\n", &start, &end,
        &offset, path, sizeof(path)));
    cr_assert_eq(start, 0x7f1c2a3b4000);
    cr_assert_eq(end, 0x7f1c2a3d6000);
    cr_assert_eq(offset, 0x28000);
    cr_assert_str_eq(path, "/usr/lib/x86_64-linux-gnu/libc.so.6");
}

Test(modules, vdso_kept_other_specials_skipped)
{
    char path[64];
    uint64_t start = 0;
    uint64_t end = 0;
    uint64_t offset = 0;

    cr_assert(modules_parse_line("7ffd1000-7ffd3000 r-xp 00000000 00:00 0      "
        "            [vdso]\n", &start, &end, &offset, path, sizeof(path)));
    cr_assert_str_eq(path, "[vdso]");
    cr_assert_not(modules_parse_line("7ffd0000-7ffd1000 rw-p 00000000 00:00 0 "
        "[stack]\n", &start, &end, &offset, path, sizeof(path)));
    cr_assert_not(modules_parse_line("7f0000-7f1000 rw-p 00000000 00:00 0\n",
        &start, &end, &offset, path, sizeof(path)));
    cr_assert_not(modules_parse_line("garbage\n", &start, &end, &offset, path,
        sizeof(path)));
    cr_assert_not(modules_parse_line("1000-2000 r-xp 0 08:01 5 /tmp/x "
        "(deleted)\n", &start, &end, &offset, path, sizeof(path)));
}

Test(modules, path_too_long_is_skipped)
{
    char path[8];
    uint64_t start = 0;
    uint64_t end = 0;
    uint64_t offset = 0;

    cr_assert_not(modules_parse_line("1000-2000 r-xp 0 08:01 5 /a/long/path\n",
        &start, &end, &offset, path, sizeof(path)));
}

Test(modules, finds_the_test_program_itself)
{
    modules_t modules;
    const module_t *module = NULL;

    modules_init(&modules, getpid());
    module = modules_find(&modules, (uint64_t)(uintptr_t)&modules_find);
    cr_assert_not_null(module);
    cr_assert_str_eq(symbols_function_at(&module->symbols,
        (uint64_t)(uintptr_t)&modules_find - module->bias), "modules_find");
    cr_assert_null(modules_find(&modules, 16));
    modules_free(&modules);
}
