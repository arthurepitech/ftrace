/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Registers and instructions of the traced process
*/

#ifndef ARCH_H_
    #define ARCH_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include <sys/types.h>
    #include <sys/user.h>

    #define INSN_PEEK_SIZE 16
    #define SYSCALL_MAX_ARGS 6

/* The system call conventions a process can use on this architecture. */
typedef enum abi_e {
    ABI_X86_64,
    ABI_I386
} abi_t;

#if defined(__x86_64__)
    #define ABI_NATIVE ABI_X86_64
#elif defined(__i386__)
    #define ABI_NATIVE ABI_I386
#else
    #error "ftrace supports x86-64 and i386 only"
#endif

typedef enum insn_kind_e {
    INSN_OTHER,
    INSN_SYSCALL,
    INSN_INT80,
    INSN_SYSENTER,
    INSN_CALL,
    INSN_RET,
    INSN_JUMP
} insn_kind_t;

typedef struct regs_s {
    struct user_regs_struct raw;
} regs_t;

bool regs_fetch(pid_t pid, regs_t *regs);
uint64_t regs_pc(const regs_t *regs);
uint64_t regs_sp(const regs_t *regs);
long regs_result(const regs_t *regs);
long regs_entry_number(const regs_t *regs);
long regs_orig_number(const regs_t *regs);
void regs_args_64(const regs_t *regs, uint64_t args[SYSCALL_MAX_ARGS]);

/* abi.c: the conventions of the process, x86-64 or, as a bonus, i386 */
abi_t regs_abi(const regs_t *regs, insn_kind_t kind);
void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS]);
insn_kind_t abi_kernel_entry(const uint8_t *code, size_t size);

insn_kind_t insn_classify(const uint8_t *code, size_t size);
size_t insn_fetch(pid_t pid, uint64_t pc, uint8_t code[INSN_PEEK_SIZE]);

#endif /* !ARCH_H_ */
