/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Growable text buffer: each trace line is assembled here, then written once
*/

#ifndef BUFFER_H_
    #define BUFFER_H_

    #include <stddef.h>

typedef struct buffer_s {
    char *data;
    size_t length;
    size_t capacity;
} buffer_t;

void buffer_init(buffer_t *buffer);
void buffer_free(buffer_t *buffer);
void buffer_clear(buffer_t *buffer);
void buffer_append(buffer_t *buffer, const char *text);
void buffer_append_n(buffer_t *buffer, const char *text, size_t length);
void buffer_append_char(buffer_t *buffer, char c);
void buffer_printf(buffer_t *buffer, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
void buffer_pad_to(buffer_t *buffer, size_t column);
const char *buffer_text(buffer_t *buffer);

#endif /* !BUFFER_H_ */
