/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The functions entered and not left yet, innermost last
*/

#ifndef FRAMES_H_
    #define FRAMES_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

/* stack: the stack pointer right after the call pushed its return address. */
typedef struct frame_s {
    char *name;
    uint64_t stack;
} frame_t;

typedef struct frames_s {
    frame_t *items;
    size_t count;
    size_t capacity;
} frames_t;

void frames_init(frames_t *frames);
void frames_free(frames_t *frames);
bool frames_push(frames_t *frames, const char *name, uint64_t stack);
bool frames_pop_returning(frames_t *frames, uint64_t stack, frame_t *out);

#endif /* !FRAMES_H_ */
