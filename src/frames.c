/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The functions entered and not left yet, innermost last
*/

#include <stdlib.h>
#include <string.h>
#include "frames.h"

void frames_init(frames_t *frames)
{
    frames->items = NULL;
    frames->count = 0;
    frames->capacity = 0;
}

void frames_free(frames_t *frames)
{
    for (size_t i = 0; i < frames->count; i++)
        free(frames->items[i].name);
    free(frames->items);
    frames_init(frames);
}

bool frames_push(frames_t *frames, const char *name, uint64_t stack)
{
    size_t capacity = frames->capacity > 0 ? frames->capacity * 2 : 64;
    frame_t *grown = NULL;
    char *copy = strdup(name);

    if (copy == NULL)
        return false;
    if (frames->count == frames->capacity) {
        grown = realloc(frames->items, capacity * sizeof(frame_t));
        if (grown == NULL) {
            free(copy);
            return false;
        }
        frames->items = grown;
        frames->capacity = capacity;
    }
    frames->items[frames->count].name = copy;
    frames->items[frames->count].stack = stack;
    frames->count++;
    return true;
}

/*
** A ret executed with the stack pointer at `stack` leaves the frame that
** was entered at that stack pointer, and any deeper one left without a ret
** of its own (longjmp, a function that jumped to another one). The caller
** takes ownership of out->name.
*/
bool frames_pop_returning(frames_t *frames, uint64_t stack, frame_t *out)
{
    if (frames->count == 0 || frames->items[frames->count - 1].stack > stack)
        return false;
    frames->count--;
    *out = frames->items[frames->count];
    return true;
}
