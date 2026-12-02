/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Growable text buffer
*/

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"

static void buffer_reserve(buffer_t *buffer, size_t extra)
{
    size_t needed = buffer->length + extra + 1;
    size_t capacity = buffer->capacity > 0 ? buffer->capacity : 128;
    char *grown = NULL;

    if (needed <= buffer->capacity)
        return;
    while (capacity < needed)
        capacity *= 2;
    grown = realloc(buffer->data, capacity);
    if (grown == NULL) {
        fputs("ftrace: out of memory\n", stderr);
        exit(84);
    }
    buffer->data = grown;
    buffer->capacity = capacity;
}

void buffer_init(buffer_t *buffer)
{
    buffer->data = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

void buffer_free(buffer_t *buffer)
{
    free(buffer->data);
    buffer_init(buffer);
}

void buffer_clear(buffer_t *buffer)
{
    buffer->length = 0;
    if (buffer->data != NULL)
        buffer->data[0] = '\0';
}

void buffer_append_n(buffer_t *buffer, const char *text, size_t length)
{
    buffer_reserve(buffer, length);
    memcpy(buffer->data + buffer->length, text, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
}

void buffer_append(buffer_t *buffer, const char *text)
{
    buffer_append_n(buffer, text, strlen(text));
}

void buffer_append_char(buffer_t *buffer, char c)
{
    buffer_append_n(buffer, &c, 1);
}

void buffer_printf(buffer_t *buffer, const char *format, ...)
{
    va_list args;
    va_list copy;
    int needed = 0;

    va_start(args, format);
    va_copy(copy, args);
    needed = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (needed > 0) {
        buffer_reserve(buffer, (size_t)needed);
        vsnprintf(buffer->data + buffer->length, (size_t)needed + 1,
            format, args);
        buffer->length += (size_t)needed;
    }
    va_end(args);
}

/* Pads with spaces up to a column, like strace aligns the " = " of results. */
void buffer_pad_to(buffer_t *buffer, size_t column)
{
    while (buffer->length < column)
        buffer_append_char(buffer, ' ');
}

const char *buffer_text(buffer_t *buffer)
{
    if (buffer->data == NULL)
        buffer_append_n(buffer, "", 0);
    return buffer->data;
}
