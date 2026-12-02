/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Reads the memory of the traced process: process_vm_readv when the kernel
** allows it, PTRACE_PEEKDATA word by word otherwise
*/

#include <errno.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include "tracee.h"

#define PAGE_SIZE_MIN 4096

static bool vm_readv_unavailable = false;

static bool read_with_peek(pid_t pid, uint64_t address, uint8_t *destination,
    size_t length)
{
    uint64_t aligned = address & ~(uint64_t)(sizeof(long) - 1);
    size_t skip = (size_t)(address - aligned);
    size_t done = 0;
    long word = 0;

    while (done < length) {
        errno = 0;
        word = ptrace(PTRACE_PEEKDATA, pid, (void *)(uintptr_t)aligned, NULL);
        if (errno != 0)
            return false;
        for (size_t i = skip; i < sizeof(word) && done < length; i++)
            destination[done++] = ((const uint8_t *)&word)[i];
        skip = 0;
        aligned += sizeof(word);
    }
    return true;
}

bool tracee_read(pid_t pid, uint64_t address, void *destination,
    size_t length)
{
    struct iovec local = {destination, length};
    struct iovec remote = {(void *)(uintptr_t)address, length};
    ssize_t got = 0;

    if (length == 0)
        return true;
    if (address + length < address || (uintptr_t)address != address)
        return false;
    if (!vm_readv_unavailable) {
        got = process_vm_readv(pid, &local, 1, &remote, 1, 0);
        if (got == (ssize_t)length)
            return true;
        if (got >= 0 || (errno != ENOSYS && errno != EPERM))
            return false;
        vm_readv_unavailable = true;
    }
    return read_with_peek(pid, address, destination, length);
}

/* Reads page by page: stops at the first page that is not mapped. */
size_t tracee_read_partial(pid_t pid, uint64_t address, void *destination,
    size_t length)
{
    size_t done = 0;
    size_t chunk = 0;

    while (done < length) {
        chunk = PAGE_SIZE_MIN - ((address + done) % PAGE_SIZE_MIN);
        if (chunk > length - done)
            chunk = length - done;
        if (!tracee_read(pid, address + done, (uint8_t *)destination + done,
            chunk))
            break;
        done += chunk;
    }
    return done;
}

/*
** Copies at most capacity - 1 bytes and always terminates the copy.
** TRUNCATED means no terminator was found within capacity - 1 bytes.
*/
cstring_status_t tracee_read_cstring(pid_t pid, uint64_t address,
    char *destination, size_t capacity, size_t *length)
{
    size_t done = 0;
    size_t chunk = 0;
    const char *end = NULL;

    *length = 0;
    if (capacity == 0)
        return CSTRING_FAULT;
    while (done < capacity - 1) {
        chunk = PAGE_SIZE_MIN - ((address + done) % PAGE_SIZE_MIN);
        if (chunk > capacity - 1 - done)
            chunk = capacity - 1 - done;
        if (!tracee_read(pid, address + done, destination + done, chunk))
            return CSTRING_FAULT;
        end = memchr(destination + done, '\0', chunk);
        if (end != NULL) {
            *length = (size_t)(end - destination);
            return CSTRING_COMPLETE;
        }
        done += chunk;
    }
    destination[done] = '\0';
    *length = done;
    return CSTRING_TRUNCATED;
}
