/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The registers of a process on x86-64
*/

#include "arch.h"

#if !defined(__x86_64__)
    #error "ftrace is built for x86-64; 32-bit programs are a bonus (bonus/)"
#endif

uint64_t regs_pc(const regs_t *regs)
{
    return regs->raw.rip;
}

uint64_t regs_sp(const regs_t *regs)
{
    return regs->raw.rsp;
}

/* A 32-bit system call (int $0x80) returns its result in eax only. */
long regs_result(const regs_t *regs)
{
    return (long)regs->raw.rax;
}

long regs_entry_number(const regs_t *regs)
{
    return (long)regs->raw.rax;
}

long regs_orig_number(const regs_t *regs)
{
    return (long)regs->raw.orig_rax;
}

void regs_args_64(const regs_t *regs, uint64_t args[SYSCALL_MAX_ARGS])
{
    args[0] = regs->raw.rdi;
    args[1] = regs->raw.rsi;
    args[2] = regs->raw.rdx;
    args[3] = regs->raw.r10;
    args[4] = regs->raw.r8;
    args[5] = regs->raw.r9;
}
