/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Runs a program and single-steps it, reporting function calls and returns,
** system calls and signals
*/

#ifndef FTRACE_H_
    #define FTRACE_H_

    #include "options.h"

/* Returns the exit status ftrace should end with. */
int ftrace_run(const options_t *options);

#endif /* !FTRACE_H_ */
