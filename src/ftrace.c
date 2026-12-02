/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The tracing loop: the process is single-stepped, and before each
** instruction the tracer notes whether it is a call, a return, a jump or a
** system call, to report what it did once it ran.
*/

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ftrace.h"
#include "process.h"
#include "tracee.h"
#include "tracer.h"

    #define RESTART_RESTARTBLOCK 516
    #define SYSCALL_INSN_SIZE 2
    #define PATH_LIMIT 4096

static void start_syscall(tracer_t *tracer, const regs_t *regs,
    insn_kind_t kind, long number, uint64_t pc)
{
    syscall_entry_t *entry = &tracer->syscall;

    regs_syscall_args(tracer->pid, regs, kind, entry->args);
    entry->abi = regs_abi(regs, kind);
    entry->number = number;
    entry->desc = syscall_lookup(entry->abi, number);
    entry->pc = pc;
}

/* New mappings may hold new code: the module list is read again on demand. */
static void complete_syscall(tracer_t *tracer, bool returned, long result)
{
    const char *name = tracer->syscall.desc != NULL
        ? tracer->syscall.desc->name : "";

    report_syscall(tracer, returned, result);
    if (strncmp(name, "mmap", 4) == 0 || strcmp(name, "munmap") == 0
        || strcmp(name, "mremap") == 0)
        tracer->modules.stale = true;
}

static bool is_restart_code(long value)
{
    return value == -512 || value == -513 || value == -514
        || value == -RESTART_RESTARTBLOCK;
}

/* An interrupted call may run again on resume: see the strace project. */
static void expect_restart(tracer_t *tracer, const regs_t *regs, uint64_t pc)
{
    uint8_t code[INSN_PEEK_SIZE];
    long number = regs_orig_number(regs);
    insn_kind_t kind;

    if (pc < SYSCALL_INSN_SIZE || number < 0
        || !is_restart_code(regs_result(regs))
        || insn_fetch(tracer->pid, pc - SYSCALL_INSN_SIZE, code)
            < SYSCALL_INSN_SIZE)
        return;
    kind = insn_classify(code, SYSCALL_INSN_SIZE);
    if (kind != INSN_SYSCALL && kind != INSN_INT80)
        return;
    if (regs_result(regs) == -RESTART_RESTARTBLOCK)
        number = syscall_number(regs_abi(regs, kind), "restart_syscall");
    start_syscall(tracer, regs, kind, number, pc - SYSCALL_INSN_SIZE);
    tracer->pending = PENDING_RESTART;
}

static void inspect_next(tracer_t *tracer, const regs_t *regs)
{
    uint8_t code[INSN_PEEK_SIZE];
    uint64_t pc = regs_pc(regs);
    size_t size = insn_fetch(tracer->pid, pc, code);
    insn_kind_t kind = insn_classify(code, size);

    tracer->resume_pc = pc;
    tracer->last_kind = kind;
    tracer->last_stack = regs_sp(regs);
    if (kind == INSN_SYSCALL || kind == INSN_INT80 || kind == INSN_SYSENTER) {
        start_syscall(tracer, regs, kind, regs_entry_number(regs), pc);
        tracer->pending = PENDING_NEXT;
        return;
    }
    expect_restart(tracer, regs, pc);
}

static void on_step(tracer_t *tracer, const regs_t *regs)
{
    if (tracer->pending == PENDING_NEXT)
        complete_syscall(tracer, true, regs_result(regs));
    else if (tracer->pending == PENDING_RESTART
        && regs_pc(regs) == tracer->resume_pc
        && !is_restart_code(regs_result(regs)))
        complete_syscall(tracer, true, regs_result(regs));
    tracer->pending = PENDING_NONE;
    if (!tracer->started)
        tracer->expect_handler = false;
    else if (tracer->expect_handler)
        enter_handler(tracer, regs);
    else
        follow_instruction(tracer, regs);
    inspect_next(tracer, regs);
}

/* A handled signal runs its handler before the instruction that was next. */
static void on_signal(tracer_t *tracer, const regs_t *regs, int signal)
{
    if (tracer->pending == PENDING_NEXT
        && regs_pc(regs) != tracer->syscall.pc)
        complete_syscall(tracer, true, regs_result(regs));
    report_signal(tracer, signal);
    tracer->inject = signal;
    if (caught_signal(tracer->pid, signal)) {
        tracer->pending = PENDING_NONE;
        tracer->expect_handler = true;
        tracer->last_kind = INSN_OTHER;
    }
}

/*
** Functions are followed from the start of the program: before execve, the
** process still runs ftrace's own code.
*/
static void on_exec(tracer_t *tracer, const regs_t *regs)
{
    if (tracer->pending == PENDING_NEXT)
        complete_syscall(tracer, true, 0);
    modules_invalidate(&tracer->modules);
    forget_calls(tracer);
    tracer->started = true;
    inspect_next(tracer, regs);
}

static void on_stop(tracer_t *tracer, int status)
{
    siginfo_t info;
    regs_t regs;

    if (!regs_fetch(tracer->pid, &regs))
        return;
    if ((unsigned)status >> 16 == PTRACE_EVENT_EXEC) {
        on_exec(tracer, &regs);
        return;
    }
    if (ptrace(PTRACE_GETSIGINFO, tracer->pid, NULL, &info) < 0)
        return;
    if (info.si_signo == SIGTRAP && info.si_code > 0
        && info.si_code != SI_KERNEL)
        on_step(tracer, &regs);
    else
        on_signal(tracer, &regs, info.si_signo);
}

static int trace_loop(tracer_t *tracer)
{
    int status = 0;

    for (;;) {
        ptrace(PTRACE_SINGLESTEP, tracer->pid, NULL,
            (void *)(long)tracer->inject);
        tracer->inject = 0;
        if (waitpid(tracer->pid, &status, __WALL) < 0) {
            if (errno == EINTR)
                continue;
            fprintf(stderr, "%s: waitpid: %s\n", tracer->options->program,
                strerror(errno));
            return -1;
        }
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            if (tracer->pending == PENDING_NEXT)
                complete_syscall(tracer, false, 0);
            report_end(tracer, status);
            return status;
        }
        on_stop(tracer, status);
    }
}

static bool start(tracer_t *tracer)
{
    char path[PATH_LIMIT];
    int status = 0;

    if (!resolve_command(tracer->options->command[0], path, sizeof(path))) {
        fprintf(stderr, "%s: Can't stat '%s': %s\n", tracer->options->program,
            tracer->options->command[0], strerror(ENOENT));
        return false;
    }
    tracer->pid = spawn_traced(tracer->options->program, path,
        tracer->options->command);
    if (tracer->pid < 0 || waitpid(tracer->pid, &status, 0) != tracer->pid
        || !WIFSTOPPED(status))
        return false;
    modules_init(&tracer->modules, tracer->pid);
    return ptrace(PTRACE_SETOPTIONS, tracer->pid, NULL,
        (void *)(long)(PTRACE_O_TRACEEXEC | PTRACE_O_EXITKILL)) == 0;
}

/* Ends like the traced program: its exit code, or killed by its signal. */
static int exit_code_of(int status)
{
    struct rlimit no_core = {0, 0};

    if (status < 0)
        return 84;
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    setrlimit(RLIMIT_CORE, &no_core);
    signal(WTERMSIG(status), SIG_DFL);
    kill(getpid(), WTERMSIG(status));
    return 128 + WTERMSIG(status);
}

int ftrace_run(const options_t *options)
{
    tracer_t tracer;
    struct sigaction ignore;
    int status = 0;

    memset(&tracer, 0, sizeof(tracer));
    memset(&ignore, 0, sizeof(ignore));
    tracer.options = options;
    frames_init(&tracer.frames);
    buffer_init(&tracer.line);
    if (!start(&tracer))
        return 84;
    ignore.sa_handler = SIG_IGN;
    sigaction(SIGINT, &ignore, NULL);
    sigaction(SIGQUIT, &ignore, NULL);
    status = trace_loop(&tracer);
    forget_calls(&tracer);
    modules_free(&tracer.modules);
    buffer_free(&tracer.line);
    return exit_code_of(status);
}
