/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The stack of entered functions
*/

#include <criterion/criterion.h>
#include <stdlib.h>
#include "frames.h"

Test(frames, a_return_leaves_its_frame)
{
    frames_t frames;
    frame_t frame;

    frames_init(&frames);
    cr_assert(frames_push(&frames, "main", 0x7000));
    cr_assert(frames_push(&frames, "inner", 0x6f00));
    cr_assert_not(frames_pop_returning(&frames, 0x6e00, &frame));
    cr_assert(frames_pop_returning(&frames, 0x6f00, &frame));
    cr_assert_str_eq(frame.name, "inner");
    free(frame.name);
    cr_assert_not(frames_pop_returning(&frames, 0x6f00, &frame));
    cr_assert_eq(frames.count, 1);
    frames_free(&frames);
    cr_assert_eq(frames.count, 0);
}

Test(frames, longjmp_leaves_several_frames)
{
    frames_t frames;
    frame_t frame;
    const char *expected[] = {"deepest", "deeper", "main"};
    size_t left = 0;

    frames_init(&frames);
    frames_push(&frames, "main", 0x7000);
    frames_push(&frames, "deeper", 0x6f00);
    frames_push(&frames, "deepest", 0x6e00);
    while (frames_pop_returning(&frames, 0x7000, &frame)) {
        cr_assert_str_eq(frame.name, expected[left++]);
        free(frame.name);
    }
    cr_assert_eq(left, 3);
    frames_free(&frames);
}

Test(frames, grows)
{
    frames_t frames;

    frames_init(&frames);
    for (uint64_t i = 0; i < 1000; i++)
        cr_assert(frames_push(&frames, "f", 0x100000 - i * 16));
    cr_assert_eq(frames.count, 1000);
    frames_free(&frames);
}
