/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The generated system call table of i386 (bonus: 32-bit programs)
*/

#include <criterion/criterion.h>
#include <string.h>
#include "syscall_table.h"

Test(syscall_table_i386, names_counts_and_returns)
{
    const syscall_desc_t *write_call = syscall_lookup(ABI_I386, 4);
    const syscall_desc_t *exit_call = syscall_lookup(ABI_I386, 252);

    cr_assert_str_eq(write_call->name, "write");
    cr_assert_eq(write_call->nargs, 3);
    cr_assert_str_eq(exit_call->name, "exit_group");
    cr_assert_not(exit_call->returns);
    cr_assert_str_eq(syscall_lookup(ABI_I386, 192)->name, "mmap2");
}

Test(syscall_table_i386, unknown_numbers_and_names)
{
    cr_assert_null(syscall_lookup(ABI_I386, 1000));
    cr_assert_eq(syscall_number(ABI_I386, "restart_syscall"), 0);
    cr_assert_eq(syscall_number(ABI_I386, "no_such_call"), -1);
}
