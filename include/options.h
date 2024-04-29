/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Command line: ftrace <command>
*/

#ifndef OPTIONS_H_
    #define OPTIONS_H_

typedef enum options_status_e {
    OPTIONS_RUN,
    OPTIONS_HELP,
    OPTIONS_ERROR
} options_status_t;

typedef struct options_s {
    const char *program;
    char **command;
} options_t;

options_status_t options_parse(int argc, char **argv, options_t *options);
void options_usage(int fd);

#endif /* !OPTIONS_H_ */
