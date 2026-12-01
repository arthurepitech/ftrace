/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** System call names and argument counts
*/

#ifndef SYSCALL_TABLE_H_
    #define SYSCALL_TABLE_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "arch.h"

typedef struct syscall_desc_s {
    const char *name;
    uint8_t nargs;
    bool returns;
} syscall_desc_t;

typedef struct syscall_table_s {
    const syscall_desc_t *entries;
    size_t count;
} syscall_table_t;

/* src/syscall_table.c, generated */
extern const syscall_table_t SYSCALLS_X86_64;

/*
** The table of an ABI: x86-64 only for the program (src/abi.c); i386 too
** in the bonus build (bonus/src/abi.c), since 32-bit programs are a bonus.
*/
const syscall_table_t *abi_syscalls(abi_t abi);

/* syscall_lookup.c */
const syscall_desc_t *syscall_lookup(abi_t abi, long number);
long syscall_number(abi_t abi, const char *name);

#endif /* !SYSCALL_TABLE_H_ */
