/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** handle_syscall
*/

#include "../include/my_ftrace.h"

void handle_syscall(t_trace_info *info)
{
    int syscall_num = info->regs.orig_rax;
    syscall_t syscall = table[syscall_num];
    unsigned long param_value = 0;

    printf("Syscall %s (", syscall.name);
    for (int i = 0; i < syscall.nparams; i++) {
        switch (i) {
            case 0: param_value = info->regs.rdi; break;
            case 1: param_value = info->regs.rsi; break;
            case 2: param_value = info->regs.rdx; break;
            case 3: param_value = info->regs.r10; break;
            case 4: param_value = info->regs.r8; break;
            case 5: param_value = info->regs.r9; break;
            default: param_value = 0; break;
        }
        if (i > 0)
            printf(", ");
        printf("0x%lx", param_value);
    }
    printf(") = 0x%llx\n", info->regs.rax);
}
