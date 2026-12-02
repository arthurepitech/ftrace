/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The lines ftrace prints, on the error output like strace
*/

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "signals.h"
#include "tracer.h"

void emit_line(tracer_t *tracer)
{
    buffer_append_char(&tracer->line, '\n');
    if (write(STDERR_FILENO, tracer->line.data, tracer->line.length) < 0)
        tracer->line.length = 0;
    buffer_clear(&tracer->line);
}

static uint64_t word_of(abi_t abi, uint64_t value)
{
    return abi == ABI_I386 ? (uint32_t)value : value;
}

/* Syscall write (0x1, 0x7ffd5a3e, 0x6) = 0x6: arguments and result in hex. */
void report_syscall(tracer_t *tracer, bool returned, long result)
{
    const syscall_entry_t *entry = &tracer->syscall;
    size_t count = entry->desc != NULL ? entry->desc->nargs : SYSCALL_MAX_ARGS;

    if (entry->desc != NULL)
        buffer_printf(&tracer->line, "Syscall %s (", entry->desc->name);
    else
        buffer_printf(&tracer->line, "Syscall syscall_%#lx (",
            (unsigned long)entry->number);
    for (size_t i = 0; i < count; i++)
        buffer_printf(&tracer->line, "%s%#" PRIx64, i > 0 ? ", " : "",
            word_of(entry->abi, entry->args[i]));
    if (!returned || (entry->desc != NULL && !entry->desc->returns))
        buffer_append(&tracer->line, ") = ?");
    else
        buffer_printf(&tracer->line, ") = %#" PRIx64,
            word_of(entry->abi, (uint64_t)result));
    emit_line(tracer);
    tracer->pending = PENDING_NONE;
}

void report_signal(tracer_t *tracer, int signal)
{
    buffer_append(&tracer->line, "Received signal ");
    format_signal(&tracer->line, signal);
    emit_line(tracer);
}

void report_end(tracer_t *tracer, int status)
{
    if (WIFEXITED(status)) {
        buffer_printf(&tracer->line, "+++ exited with %d +++",
            WEXITSTATUS(status));
    } else {
        buffer_append(&tracer->line, "+++ killed by ");
        format_signal(&tracer->line, WTERMSIG(status));
        buffer_append(&tracer->line, WCOREDUMP(status) ? " (core dumped) +++"
            : " +++");
    }
    emit_line(tracer);
}

/*
** A function is named after its symbol; without one, after its link-time
** address and its file, as the subject asks: func_0x401136@a.out.
*/
static void format_function(tracer_t *tracer, uint64_t address,
    buffer_t *out)
{
    const module_t *module = modules_find(&tracer->modules, address);
    const char *name = NULL;

    if (module != NULL)
        name = symbols_function_at(&module->symbols, address - module->bias);
    if (name != NULL)
        buffer_append(out, name);
    else if (module != NULL)
        buffer_printf(out, "func_0x%" PRIX64 "@%s", address - module->bias,
            module->name);
    else
        buffer_printf(out, "func_0x%" PRIX64, address);
}

/* known_name: the name the program called it by, when it went through a PLT. */
void report_enter(tracer_t *tracer, uint64_t address, const char *known_name,
    uint64_t stack)
{
    buffer_t name;

    buffer_init(&name);
    if (known_name != NULL)
        buffer_append(&name, known_name);
    else
        format_function(tracer, address, &name);
    buffer_printf(&tracer->line, "Entering function %s at %#" PRIx64,
        buffer_text(&name), address);
    emit_line(tracer);
    if (!frames_push(&tracer->frames, buffer_text(&name), stack)) {
        buffer_free(&name);
        fputs("ftrace: out of memory\n", stderr);
        exit(84);
    }
    buffer_free(&name);
}

void report_returns(tracer_t *tracer, uint64_t stack)
{
    frame_t frame;

    while (frames_pop_returning(&tracer->frames, stack, &frame)) {
        buffer_printf(&tracer->line, "Leaving function %s", frame.name);
        emit_line(tracer);
        free(frame.name);
    }
}
