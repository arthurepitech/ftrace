/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The growing text buffer of a line
*/

#include <criterion/criterion.h>
#include "buffer.h"

Test(buffer, empty_cleared_and_freed)
{
    buffer_t buffer;

    buffer_init(&buffer);
    buffer_clear(&buffer);
    cr_assert_str_eq(buffer_text(&buffer), "");
    buffer_printf(&buffer, "%s", "");
    cr_assert_eq(buffer.length, 0);
    buffer_append(&buffer, "abc");
    buffer_clear(&buffer);
    cr_assert_str_eq(buffer_text(&buffer), "");
    buffer_free(&buffer);
    cr_assert_null(buffer.data);
}

Test(buffer, grows_and_pads)
{
    buffer_t buffer;

    buffer_init(&buffer);
    for (int i = 0; i < 1000; i++)
        buffer_append_char(&buffer, 'x');
    cr_assert_eq(buffer.length, 1000);
    buffer_clear(&buffer);
    buffer_printf(&buffer, "%d calls", 12);
    buffer_pad_to(&buffer, 12);
    buffer_append(&buffer, "|");
    cr_assert_str_eq(buffer_text(&buffer), "12 calls    |");
    buffer_free(&buffer);
}
