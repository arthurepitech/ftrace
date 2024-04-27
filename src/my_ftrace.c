/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** my_ftrace
*/

#include "../include/my_ftrace.h"

t_trace_info *init_trace_info(char *command, char **argv)
{
    t_trace_info *info = malloc(sizeof(t_trace_info));

    info->status = 0;
    info->elf = NULL;
    info->child_pid = start_tracing(command, argv);
    if (info->child_pid < 0)
        return NULL;
    waitpid(info->child_pid, &info->status, 0);
    ptrace(PTRACE_SETOPTIONS, info->child_pid, 0
        , PTRACE_O_TRACECLONE | PTRACE_O_TRACEFORK |
        PTRACE_O_TRACEVFORK |PTRACE_O_TRACEEXEC);
    return info;
}

int ftrace(char *command, char **argv)
{
    t_trace_info *info = init_trace_info(command, argv);
    char *current_func_name = NULL;
    unsigned long previous_rip = 0;

    while (WIFSTOPPED(info->status)) {
        ptrace(PTRACE_GETREGS, info->child_pid, NULL, &info->regs);
        if (info->regs.orig_rax != -1 && table[info->regs.orig_rax].name)
            handle_syscall(info);
        ptrace(PTRACE_SINGLESTEP, info->child_pid, NULL, NULL);
        waitpid(info->child_pid, &info->status, 0);
    }
    free(info);
    return 0;
}
