/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** State of the tracing loop, shared by its parts
*/

#ifndef TRACER_H_
    #define TRACER_H_

    #include <stdbool.h>
    #include <stdint.h>
    #include <sys/types.h>
    #include "arch.h"
    #include "buffer.h"
    #include "frames.h"
    #include "modules.h"
    #include "options.h"
    #include "syscall_table.h"

typedef enum pending_e {
    PENDING_NONE,
    PENDING_NEXT,
    PENDING_RESTART
} pending_t;

typedef struct syscall_entry_s {
    abi_t abi;
    long number;
    const syscall_desc_t *desc;
    uint64_t args[SYSCALL_MAX_ARGS];
    uint64_t pc;
} syscall_entry_t;

/* A call into a PLT stub, followed until the stub reaches the function. */
typedef struct resolving_s {
    bool active;
    uint64_t stack;
    char *stub_name;
} resolving_t;

typedef struct tracer_s {
    const options_t *options;
    pid_t pid;
    modules_t modules;
    frames_t frames;
    buffer_t line;
    pending_t pending;
    syscall_entry_t syscall;
    uint64_t resume_pc;
    int inject;
    insn_kind_t last_kind;
    uint64_t last_stack;
    resolving_t resolving;
    bool expect_handler;
    bool started;
} tracer_t;

/* report.c: the lines ftrace prints */
void emit_line(tracer_t *tracer);
void report_syscall(tracer_t *tracer, bool returned, long result);
void report_signal(tracer_t *tracer, int signal);
void report_end(tracer_t *tracer, int status);
void report_enter(tracer_t *tracer, uint64_t address, const char *known_name,
    uint64_t stack);
void report_returns(tracer_t *tracer, uint64_t stack);

/* calls.c: function calls and returns */
void follow_instruction(tracer_t *tracer, const regs_t *regs);
void enter_handler(tracer_t *tracer, const regs_t *regs);
void forget_calls(tracer_t *tracer);

#endif /* !TRACER_H_ */
