/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Finding the program, reading the tracee's memory, signal names
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "process.h"
#include "signals.h"
#include "tracee.h"

Test(process, resolves_commands_like_execvp)
{
    char path[256];

    cr_assert(resolve_command("sh", path, sizeof(path)));
    cr_assert(strchr(path, '/') != NULL);
    cr_assert_not(resolve_command("no_such_program_anywhere", path, sizeof(path)));
    cr_assert(resolve_command("/bin/sh", path, sizeof(path)));
    cr_assert_not(resolve_command("./missing", path, sizeof(path)));
    cr_assert_not(caught_signal(getpid(), SIGUSR2));
    cr_assert_not(caught_signal(-1, SIGUSR2));
}

/* The search skips what execvp skips: directories and files it cannot run. */
Test(process, search_in_path_like_execvp)
{
    char path[256];
    char directory[] = "/tmp/ftrace-path-XXXXXX";
    char *saved = getenv("PATH") != NULL ? strdup(getenv("PATH")) : NULL;
    char search[512];

    cr_assert_not_null(mkdtemp(directory));
    snprintf(path, sizeof(path), "%s/tool", directory);
    cr_assert_eq(mkdir(path, 0755), 0);
    snprintf(path, sizeof(path), "%s/data", directory);
    fclose(fopen(path, "w"));
    snprintf(search, sizeof(search), "%s::/bin", directory);
    setenv("PATH", search, 1);
    cr_assert_not(resolve_command("tool", path, sizeof(path)));
    cr_assert_not(resolve_command("data", path, sizeof(path)));
    cr_assert(resolve_command("sh", path, sizeof(path)));
    cr_assert_str_eq(path, "/bin/sh");
    cr_assert_not(resolve_command("sh", path, 4));
    unsetenv("PATH");
    cr_assert_not(resolve_command("sh", path, sizeof(path)));
    cr_assert_str_eq(path, "sh");
    if (saved != NULL)
        setenv("PATH", saved, 1);
    free(saved);
    snprintf(path, sizeof(path), "%s/tool", directory);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/data", directory);
    unlink(path);
    rmdir(directory);
}

static void on_signal(int signal)
{
    (void)signal;
}

Test(process, a_handled_signal_shows_in_proc_status)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = on_signal;
    cr_assert_not(caught_signal(getpid(), SIGUSR1));
    cr_assert_eq(sigaction(SIGUSR1, &action, NULL), 0);
    cr_assert(caught_signal(getpid(), SIGUSR1));
    cr_assert_not(caught_signal(getpid(), 65));
    cr_assert_not(caught_signal(getpid(), 0));
    cr_assert_not(caught_signal(-1, SIGUSR1));
}

Test(tracee, reads_stop_at_an_unmapped_page)
{
    long page = sysconf(_SC_PAGESIZE);
    char *pages = mmap(NULL, (size_t)page * 2, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    char copy[64];
    size_t length = 0;

    cr_assert_neq(pages, MAP_FAILED);
    munmap(pages + page, (size_t)page);
    memset(pages + page - 8, 'x', 8);
    cr_assert_eq(tracee_read_partial(getpid(), (uint64_t)(uintptr_t)(pages + page - 8), copy, sizeof(copy)), 8);
    cr_assert_not(tracee_read(getpid(), (uint64_t)(uintptr_t)(pages + page - 8), copy, sizeof(copy)));
    cr_assert_eq(tracee_read_cstring(getpid(), (uint64_t)(uintptr_t)(pages + page - 8), copy, sizeof(copy), &length), CSTRING_FAULT);
    cr_assert_eq(tracee_read_cstring(getpid(), (uint64_t)(uintptr_t)"abc", copy, 3, &length), CSTRING_TRUNCATED);
    cr_assert_eq(tracee_read_cstring(getpid(), (uint64_t)(uintptr_t)"ab", copy, 8, &length), CSTRING_COMPLETE);
    cr_assert(tracee_read(getpid(), 0, copy, 0));
    cr_assert_not(tracee_read(getpid(), UINT64_MAX - 2, copy, 8));
    munmap(pages, (size_t)page);
}

Test(signals, names)
{
    buffer_t out;

    buffer_init(&out);
    cr_assert_str_eq(signal_name(SIGSEGV), "SIGSEGV");
    cr_assert_str_eq(signal_name(34), "SIGRT_2");
    cr_assert_null(signal_name(0));
    format_signal(&out, 99);
    cr_assert_str_eq(buffer_text(&out), "99");
    buffer_clear(&out);
    format_signal(&out, SIGUSR1);
    cr_assert_str_eq(buffer_text(&out), "SIGUSR1");
    buffer_free(&out);
}
