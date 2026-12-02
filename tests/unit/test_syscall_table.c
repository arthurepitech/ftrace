/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The generated system call table of x86-64
*/

#include <criterion/criterion.h>
#include <string.h>
#include "syscall_table.h"

Test(syscall_table, names_counts_and_returns)
{
    const syscall_desc_t *write_call = syscall_lookup(ABI_X86_64, 1);
    const syscall_desc_t *exit_call = syscall_lookup(ABI_X86_64, 231);

    cr_assert_str_eq(write_call->name, "write");
    cr_assert_eq(write_call->nargs, 3);
    cr_assert(write_call->returns);
    cr_assert_str_eq(exit_call->name, "exit_group");
    cr_assert_not(exit_call->returns);
}

Test(syscall_table, unknown_numbers_and_names)
{
    cr_assert_null(syscall_lookup(ABI_X86_64, -1));
    cr_assert_null(syscall_lookup(ABI_X86_64, 400));
    cr_assert_null(syscall_lookup(ABI_X86_64, 100000));
    cr_assert_eq(syscall_number(ABI_X86_64, "restart_syscall"), 219);
    cr_assert_eq(syscall_number(ABI_X86_64, "no_such_call"), -1);
}
