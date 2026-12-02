/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Entry point
*/

#include <unistd.h>
#include "ftrace.h"
#include "options.h"

int main(int argc, char **argv)
{
    options_t options;

    switch (options_parse(argc, argv, &options)) {
    case OPTIONS_HELP:
        options_usage(STDOUT_FILENO);
        return 0;
    case OPTIONS_ERROR:
        return 84;
    default:
        return ftrace_run(&options);
    }
}
