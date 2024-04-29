/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The i386 conventions next to the x86-64 ones (bonus: 32-bit programs)
*/

#include "arch.h"
#include "syscall_table.h"
#include "tracee.h"

    #define USER32_CS 0x23

/* bonus/src/syscall_table_i386.c, generated */
extern const syscall_table_t SYSCALLS_I386;

static void i386_args(uint64_t args[SYSCALL_MAX_ARGS], uint32_t ebx,
    uint32_t ecx, uint32_t edx, uint32_t esi, uint32_t edi)
{
    args[0] = ebx;
    args[1] = ecx;
    args[2] = edx;
    args[3] = esi;
    args[4] = edi;
}

/*
** int $0x80 takes the sixth argument in ebp. sysenter and syscall are only
** used from the vDSO (__kernel_vsyscall), which pushed ebp on the stack
** before reusing the register.
*/
static uint64_t i386_sixth_arg(pid_t pid, insn_kind_t kind, uint32_t ebp,
    uint32_t esp)
{
    uint32_t saved = 0;

    if (kind == INSN_INT80 || !tracee_read(pid, esp, &saved, sizeof(saved)))
        return ebp;
    return saved;
}

#if defined(__x86_64__)

/* A 32-bit process runs with the compatibility code segment selector. */
abi_t regs_abi(const regs_t *regs, insn_kind_t kind)
{
    return kind == INSN_INT80 || regs->raw.cs == USER32_CS ? ABI_I386
        : ABI_X86_64;
}

void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS])
{
    if (regs_abi(regs, kind) != ABI_I386) {
        regs_args_64(regs, args);
        return;
    }
    i386_args(args, (uint32_t)regs->raw.rbx, (uint32_t)regs->raw.rcx,
        (uint32_t)regs->raw.rdx, (uint32_t)regs->raw.rsi,
        (uint32_t)regs->raw.rdi);
    args[5] = i386_sixth_arg(pid, kind, (uint32_t)regs->raw.rbp,
        (uint32_t)regs->raw.rsp);
}

#else

abi_t regs_abi(const regs_t *regs, insn_kind_t kind)
{
    (void)regs;
    (void)kind;
    return ABI_I386;
}

void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS])
{
    i386_args(args, (uint32_t)regs->raw.ebx, (uint32_t)regs->raw.ecx,
        (uint32_t)regs->raw.edx, (uint32_t)regs->raw.esi,
        (uint32_t)regs->raw.edi);
    args[5] = i386_sixth_arg(pid, kind, (uint32_t)regs->raw.ebp,
        (uint32_t)regs->raw.esp);
}

#endif

/* The i386 instructions that enter the kernel: int $0x80 and sysenter. */
insn_kind_t abi_kernel_entry(const uint8_t *code, size_t size)
{
    if (size < 2)
        return INSN_OTHER;
    if (code[0] == 0xcd && code[1] == 0x80)
        return INSN_INT80;
    if (code[0] == 0x0f && code[1] == 0x34)
        return INSN_SYSENTER;
    return INSN_OTHER;
}

const syscall_table_t *abi_syscalls(abi_t abi)
{
    return abi == ABI_I386 ? &SYSCALLS_I386 : &SYSCALLS_X86_64;
}
