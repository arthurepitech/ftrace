/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Function calls and returns, seen one instruction at a time: after a call
** the process is at the start of the called function, before a return its
** stack pointer tells which entered function is being left.
*/

#include <stdlib.h>
#include <string.h>
#include "tracer.h"

static void stop_resolving(tracer_t *tracer)
{
    free(tracer->resolving.stub_name);
    tracer->resolving.stub_name = NULL;
    tracer->resolving.active = false;
}

void forget_calls(tracer_t *tracer)
{
    stop_resolving(tracer);
    frames_free(&tracer->frames);
    tracer->expect_handler = false;
    tracer->last_kind = INSN_OTHER;
}

static bool in_plt(tracer_t *tracer, uint64_t address)
{
    const module_t *module = modules_find(&tracer->modules, address);

    return module != NULL
        && symbols_in_plt(&module->symbols, address - module->bias);
}

static const char *stub_name(tracer_t *tracer, uint64_t address)
{
    const module_t *module = modules_find(&tracer->modules, address);

    if (module == NULL)
        return NULL;
    return symbols_stub_at(&module->symbols, address - module->bias);
}

/*
** A call to a PLT stub reaches the library function through one or more
** jumps (and, the first time, through the dynamic linker): the function is
** entered once a jump lands outside the PLT with the stack as the call left it.
*/
static void enter_call(tracer_t *tracer, uint64_t target, uint64_t stack)
{
    const char *name = NULL;

    if (!in_plt(tracer, target)) {
        report_enter(tracer, target, NULL, stack);
        return;
    }
    name = stub_name(tracer, target);
    tracer->resolving.active = true;
    tracer->resolving.stack = stack;
    tracer->resolving.stub_name = name != NULL ? strdup(name) : NULL;
}

static void follow_resolution(tracer_t *tracer, uint64_t pc, uint64_t stack)
{
    if (stack > tracer->resolving.stack) {
        stop_resolving(tracer);
        return;
    }
    if (tracer->last_kind == INSN_JUMP && stack == tracer->resolving.stack
        && !in_plt(tracer, pc)) {
        report_enter(tracer, pc, tracer->resolving.stub_name, stack);
        stop_resolving(tracer);
    }
}

/* Called after each step, with the registers once the instruction ran. */
void follow_instruction(tracer_t *tracer, const regs_t *regs)
{
    uint64_t pc = regs_pc(regs);
    uint64_t stack = regs_sp(regs);

    if (tracer->resolving.active)
        follow_resolution(tracer, pc, stack);
    else if (tracer->last_kind == INSN_CALL && stack < tracer->last_stack)
        enter_call(tracer, pc, stack);
    else if (tracer->last_kind == INSN_RET)
        report_returns(tracer, tracer->last_stack);
}

/* The kernel started a signal handler: it is entered like a called function. */
void enter_handler(tracer_t *tracer, const regs_t *regs)
{
    tracer->expect_handler = false;
    report_enter(tracer, regs_pc(regs), NULL, regs_sp(regs));
}
