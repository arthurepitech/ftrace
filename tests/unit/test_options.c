/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Command line parsing
*/

#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include "options.h"

Test(options, command_and_its_arguments)
{
    char *argv[] = {"./ftrace", "./a.out", "-x", NULL};
    options_t options;

    cr_assert_eq(options_parse(3, argv, &options), OPTIONS_RUN);
    cr_assert_str_eq(options.command[0], "./a.out");
    cr_assert_str_eq(options.command[1], "-x");
}

Test(options, help)
{
    char *argv[] = {"./ftrace", "--help", NULL};
    options_t options;

    cr_assert_eq(options_parse(2, argv, &options), OPTIONS_HELP);
}

Test(options, double_dash)
{
    char *argv[] = {"./ftrace", "--", "-name", NULL};
    options_t options;

    cr_assert_eq(options_parse(3, argv, &options), OPTIONS_RUN);
    cr_assert_str_eq(options.command[0], "-name");
}

Test(options, errors, .init = cr_redirect_stderr)
{
    char *nothing[] = {"./ftrace", NULL};
    char *option[] = {"./ftrace", "-s", "ls", NULL};
    char *dashes[] = {"./ftrace", "--", NULL};
    options_t options;

    cr_assert_eq(options_parse(1, nothing, &options), OPTIONS_ERROR);
    cr_assert_eq(options_parse(3, option, &options), OPTIONS_ERROR);
    cr_assert_eq(options_parse(2, dashes, &options), OPTIONS_ERROR);
}

Test(options, usage_text, .init = cr_redirect_stdout)
{
    options_usage(1);
    fflush(stdout);
    cr_assert_stdout_eq_str("USAGE: ftrace <command>\n");
}
