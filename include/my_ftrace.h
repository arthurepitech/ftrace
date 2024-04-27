/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** my_ftrace
*/

#pragma once

#include "syscall.h"
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <elf.h>
#include <libelf.h>
#include <stdbool.h>
#include <fcntl.h>
#include <gelf.h>

typedef struct s_function_info {
    unsigned long long addr;
    char *name;
} t_function_info;

typedef struct s_trace_info {
    pid_t child_pid;
    struct user_regs_struct regs;
    int status;
    Elf *elf;
    size_t functions_count;
    t_function_info *functions;
} t_trace_info;

int ftrace(char *binary_path, char **argv);
int start_tracing(char *command, char **argv);
t_function_info *load_function_symbols(const char *filename, size_t *count);
char *get_func_name_from_addr(Elf *elf, unsigned long addr);
void handle_syscall(t_trace_info *info);
