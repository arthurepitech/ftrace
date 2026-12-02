/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Starting the traced program
*/

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "process.h"

extern char **environ;

static bool is_executable_file(const char *path)
{
    struct stat info;

    return stat(path, &info) == 0 && S_ISREG(info.st_mode)
        && access(path, X_OK) == 0;
}

/* A name without a slash is searched in PATH before forking. */
bool resolve_command(const char *command, char *path, size_t size)
{
    const char *search = getenv("PATH");
    const char *start = NULL;
    size_t length = 0;

    if (strchr(command, '/') != NULL || search == NULL) {
        snprintf(path, size, "%s", command);
        return access(path, F_OK) == 0;
    }
    for (start = search; *start != '\0'; start += length + (start[length]
        == ':')) {
        length = strcspn(start, ":");
        if ((int)snprintf(path, size, "%.*s%s%s", (int)length, start,
            length > 0 ? "/" : "", command) < (int)size
            && is_executable_file(path))
            return true;
    }
    snprintf(path, size, "%s", command);
    return false;
}

/*
** The child stops itself before execve, so that the tracer single-steps
** through execve and shows it.
*/
pid_t spawn_traced(const char *program, const char *path, char **argv)
{
    pid_t pid = fork();

    if (pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", program, strerror(errno));
        return -1;
    }
    if (pid == 0) {
        if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) < 0) {
            fprintf(stderr, "%s: ptrace(PTRACE_TRACEME): %s\n", program,
                strerror(errno));
            _exit(84);
        }
        kill(getpid(), SIGSTOP);
        execve(path, argv, environ);
        fprintf(stderr, "%s: exec: %s\n", program, strerror(errno));
        _exit(84);
    }
    return pid;
}

/*
** Whether the process has a handler for a signal (SigCgt in
** /proc/PID/status): a handled signal runs code before the instruction
** the process was about to execute.
*/
bool caught_signal(pid_t pid, int signal)
{
    char path[64];
    char line[256];
    unsigned long long mask = 0;
    bool found = false;
    FILE *status = NULL;

    snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
    status = fopen(path, "r");
    if (status == NULL)
        return false;
    while (!found && fgets(line, sizeof(line), status) != NULL)
        found = sscanf(line, "SigCgt: %llx", &mask) == 1;
    fclose(status);
    return found && signal >= 1 && signal <= 64 && (mask >> (signal - 1)) & 1;
}
