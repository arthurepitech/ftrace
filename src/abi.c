/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The x86-64 conventions, the only ones of the program
*/

#include "arch.h"
#include "syscall_table.h"

abi_t regs_abi(const regs_t *regs, insn_kind_t kind)
{
    (void)regs;
    (void)kind;
    return ABI_X86_64;
}

void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS])
{
    (void)pid;
    (void)kind;
    regs_args_64(regs, args);
}

/* An x86-64 program enters the kernel with syscall alone (src/arch.c). */
insn_kind_t abi_kernel_entry(const uint8_t *code, size_t size)
{
    (void)code;
    (void)size;
    return INSN_OTHER;
}

const syscall_table_t *abi_syscalls(abi_t abi)
{
    (void)abi;
    return &SYSCALLS_X86_64;
}
