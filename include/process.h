/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Starting the traced program
*/

#ifndef PROCESS_H_
    #define PROCESS_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <sys/types.h>

bool resolve_command(const char *command, char *path, size_t size);
pid_t spawn_traced(const char *program, const char *path, char **argv);
bool caught_signal(pid_t pid, int signal);

#endif /* !PROCESS_H_ */
