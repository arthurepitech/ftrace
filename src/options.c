/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Command line: everything after ftrace is the command to trace
*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "options.h"

void options_usage(int fd)
{
    dprintf(fd, "USAGE: ftrace <command>\n");
}

options_status_t options_parse(int argc, char **argv, options_t *options)
{
    int index = 1;

    options->program = argc > 0 ? argv[0] : "ftrace";
    options->command = NULL;
    if (argc > 1 && (strcmp(argv[1], "--help") == 0
        || strcmp(argv[1], "-h") == 0))
        return OPTIONS_HELP;
    if (argc > 1 && strcmp(argv[1], "--") == 0)
        index++;
    else if (argc > 1 && argv[1][0] == '-') {
        fprintf(stderr, "%s: invalid option '%s'\n", options->program, argv[1]);
        options_usage(STDERR_FILENO);
        return OPTIONS_ERROR;
    }
    if (index >= argc) {
        options_usage(STDERR_FILENO);
        return OPTIONS_ERROR;
    }
    options->command = argv + index;
    return OPTIONS_RUN;
}
