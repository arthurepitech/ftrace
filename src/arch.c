/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** The registers of the traced process, and the kind of instruction it runs
*/

#include <sys/ptrace.h>
#include "arch.h"
#include "tracee.h"

bool regs_fetch(pid_t pid, regs_t *regs)
{
    return ptrace(PTRACE_GETREGS, pid, NULL, &regs->raw) == 0;
}

static bool is_legacy_prefix(uint8_t byte)
{
    switch (byte) {
    case 0xf0: case 0xf2: case 0xf3: case 0x2e: case 0x36: case 0x3e:
    case 0x26: case 0x64: case 0x65: case 0x66: case 0x67:
        return true;
    default:
        return false;
    }
}

/* REX prefixes exist in 64-bit mode only: 0x40-0x4f are inc and dec on i386. */
static bool is_rex_prefix(uint8_t byte)
{
    return ABI_NATIVE == ABI_X86_64 && (byte & 0xf0) == 0x40;
}

/* Group 5 (opcode 0xff): the reg field of ModRM picks the operation. */
static insn_kind_t classify_group5(const uint8_t *code, size_t size)
{
    uint8_t reg = 0;

    if (size < 2)
        return INSN_OTHER;
    reg = (code[1] >> 3) & 7;
    if (reg == 2 || reg == 3)
        return INSN_CALL;
    return reg == 4 || reg == 5 ? INSN_JUMP : INSN_OTHER;
}

static insn_kind_t classify_opcode(const uint8_t *code, size_t size)
{
    switch (code[0]) {
    case 0xe8: case 0x9a:
        return INSN_CALL;
    case 0xc3: case 0xc2: case 0xcb: case 0xca:
        return INSN_RET;
    case 0xe9: case 0xeb: case 0xea:
        return INSN_JUMP;
    case 0xff:
        return classify_group5(code, size);
    case 0x0f:
        if (size >= 2 && code[1] == 0x05)
            return INSN_SYSCALL;
        return abi_kernel_entry(code, size);
    default:
        return abi_kernel_entry(code, size);
    }
}

insn_kind_t insn_classify(const uint8_t *code, size_t size)
{
    size_t index = 0;

    while (index < size && is_legacy_prefix(code[index]))
        index++;
    while (index < size && is_rex_prefix(code[index]))
        index++;
    if (index >= size)
        return INSN_OTHER;
    return classify_opcode(code + index, size - index);
}

size_t insn_fetch(pid_t pid, uint64_t pc, uint8_t code[INSN_PEEK_SIZE])
{
    return tracee_read_partial(pid, pc, code, INSN_PEEK_SIZE);
}
