/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Signal names, as strace prints them
*/

#include <stdio.h>
#include <string.h>
#include "signals.h"

    #define RT_SIGNAL_MIN 32
    #define RT_SIGNAL_MAX 64

static const char *const names[] = {
    NULL, "SIGHUP", "SIGINT", "SIGQUIT", "SIGILL", "SIGTRAP", "SIGABRT",
    "SIGBUS", "SIGFPE", "SIGKILL", "SIGUSR1", "SIGSEGV", "SIGUSR2",
    "SIGPIPE", "SIGALRM", "SIGTERM", "SIGSTKFLT", "SIGCHLD", "SIGCONT",
    "SIGSTOP", "SIGTSTP", "SIGTTIN", "SIGTTOU", "SIGURG", "SIGXCPU",
    "SIGXFSZ", "SIGVTALRM", "SIGPROF", "SIGWINCH", "SIGIO", "SIGPWR",
    "SIGSYS", "SIGRTMIN",
};

/* Real time signals past SIGRTMIN are SIGRT_1 to SIGRT_32, as in strace. */
const char *signal_name(int number)
{
    static char realtime[sizeof("SIGRT_") + 3];

    if (number > 0 && (size_t)number < sizeof(names) / sizeof(names[0]))
        return names[number];
    if (number > RT_SIGNAL_MIN && number <= RT_SIGNAL_MAX) {
        snprintf(realtime, sizeof(realtime), "SIGRT_%d",
            number - RT_SIGNAL_MIN);
        return realtime;
    }
    return NULL;
}

void format_signal(buffer_t *out, int number)
{
    const char *name = signal_name(number);

    if (name != NULL)
        buffer_append(out, name);
    else
        buffer_printf(out, "%d", number);
}
