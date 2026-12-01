/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The lines ftrace prints: system calls, signals, functions, the end
*/

#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include "tracer.h"

static tracer_t tracer;

static void setup(void)
{
    memset(&tracer, 0, sizeof(tracer));
    modules_init(&tracer.modules, getpid());
    frames_init(&tracer.frames);
    buffer_init(&tracer.line);
    cr_redirect_stderr();
}

static void teardown(void)
{
    modules_free(&tracer.modules);
    frames_free(&tracer.frames);
    buffer_free(&tracer.line);
}

TestSuite(report, .init = setup, .fini = teardown);

static void start_call(abi_t abi, long number, uint64_t first)
{
    tracer.syscall.abi = abi;
    tracer.syscall.number = number;
    tracer.syscall.desc = syscall_lookup(abi, number);
    memset(tracer.syscall.args, 0, sizeof(tracer.syscall.args));
    tracer.syscall.args[0] = first;
}

Test(report, system_calls)
{
    start_call(ABI_X86_64, 1, 1);
    tracer.syscall.args[2] = 6;
    report_syscall(&tracer, true, 6);
    start_call(ABI_X86_64, 231, 2);
    report_syscall(&tracer, true, 0);
    start_call(ABI_X86_64, 1000, 0x10);
    report_syscall(&tracer, false, 0);
    fflush(stderr);
    cr_assert_stderr_eq_str("Syscall write (0x1, 0, 0x6) = 0x6\n"
        "Syscall exit_group (0x2) = ?\n"
        "Syscall syscall_0x3e8 (0x10, 0, 0, 0, 0, 0) = ?\n");
}

/* A 32-bit call has 32-bit registers: its -1 is 0xffffffff. */
Test(report, the_words_of_a_32_bit_call)
{
    start_call(ABI_I386, 1000, 0x123456789);
    report_syscall(&tracer, true, -1);
    fflush(stderr);
    cr_assert_stderr_eq_str("Syscall syscall_0x3e8 (0x23456789, 0, 0, 0, 0, 0) "
        "= 0xffffffff\n");
}

Test(report, signals_and_ends)
{
    report_signal(&tracer, SIGUSR1);
    report_end(&tracer, 3 << 8);
    report_end(&tracer, SIGSEGV | 0x80);
    report_end(&tracer, SIGKILL);
    fflush(stderr);
    cr_assert_stderr_eq_str("Received signal SIGUSR1\n"
        "+++ exited with 3 +++\n"
        "+++ killed by SIGSEGV (core dumped) +++\n"
        "+++ killed by SIGKILL +++\n");
}

/* Outside every mapped file, a function is named after its address alone. */
Test(report, functions_entered_and_left)
{
    report_enter(&tracer, 0x1000, NULL, 0x7000);
    report_enter(&tracer, 0x2000, "puts", 0x6ff0);
    report_returns(&tracer, 0x6ff0);
    report_returns(&tracer, 0x7000);
    fflush(stderr);
    cr_assert_stderr_eq_str("Entering function func_0x1000 at 0x1000\n"
        "Entering function puts at 0x2000\n"
        "Leaving function puts\n"
        "Leaving function func_0x1000\n");
}
