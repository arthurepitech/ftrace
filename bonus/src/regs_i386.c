/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The registers of the process when ftrace itself is built for i386 (bonus)
*/

#include "arch.h"

#if !defined(__i386__)
    #error "regs_i386.c is the i386 build; x86-64 builds use src/regs_x86_64.c"
#endif

uint64_t regs_pc(const regs_t *regs)
{
    return (uint32_t)regs->raw.eip;
}

uint64_t regs_sp(const regs_t *regs)
{
    return (uint32_t)regs->raw.esp;
}

long regs_result(const regs_t *regs)
{
    return regs->raw.eax;
}

long regs_entry_number(const regs_t *regs)
{
    return regs->raw.eax;
}

long regs_orig_number(const regs_t *regs)
{
    return regs->raw.orig_eax;
}
