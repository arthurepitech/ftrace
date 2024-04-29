/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Signal names
*/

#ifndef SIGNALS_H_
    #define SIGNALS_H_

    #include "buffer.h"

const char *signal_name(int number);
void format_signal(buffer_t *out, int number);

#endif /* !SIGNALS_H_ */
