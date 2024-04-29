/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Reads the memory of the traced process
*/

#ifndef TRACEE_H_
    #define TRACEE_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include <sys/types.h>

typedef enum cstring_status_e {
    CSTRING_FAULT,
    CSTRING_COMPLETE,
    CSTRING_TRUNCATED
} cstring_status_t;

bool tracee_read(pid_t pid, uint64_t address, void *destination,
    size_t length);
size_t tracee_read_partial(pid_t pid, uint64_t address, void *destination,
    size_t length);
cstring_status_t tracee_read_cstring(pid_t pid, uint64_t address,
    char *destination, size_t capacity, size_t *length);

#endif /* !TRACEE_H_ */
