/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** start_tracing
*/

#include "../include/my_ftrace.h"

int start_tracing(char *command, char **argv)   
{
    pid_t pid = fork();

    if (pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        execvp(command, argv);
        perror("execvp");
        exit(EXIT_FAILURE);
    } else if (pid < 0) {
        perror("fork");
        return -1;
    }
    return pid;
}
