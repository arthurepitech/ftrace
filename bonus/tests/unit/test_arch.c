/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Recognition of calls, returns, jumps and system calls, i386 included (bonus)
*/

#include <criterion/criterion.h>
#include "arch.h"

static insn_kind_t kind(const char *bytes, size_t size)
{
    return insn_classify((const uint8_t *)bytes, size);
}

Test(arch, system_calls)
{
    cr_assert_eq(kind("\x0f\x05", 2), INSN_SYSCALL);
    cr_assert_eq(kind("\xcd\x80", 2), INSN_INT80);
    cr_assert_eq(kind("\x0f\x34", 2), INSN_SYSENTER);
    cr_assert_eq(kind("\xcd\x03", 2), INSN_OTHER);
}

Test(arch, calls)
{
    cr_assert_eq(kind("\xe8\x00\x00\x00\x00", 5), INSN_CALL);
    cr_assert_eq(kind("\xff\xd0", 2), INSN_CALL);
    cr_assert_eq(kind("\xff\x15\x00\x00\x00\x00", 6), INSN_CALL);
    cr_assert_eq(kind("\x3e\xff\xd0", 3), INSN_CALL);
    cr_assert_eq(kind("\xf2\xe8\x00\x00\x00\x00", 6), INSN_CALL);
}

Test(arch, returns)
{
    cr_assert_eq(kind("\xc3", 1), INSN_RET);
    cr_assert_eq(kind("\xf3\xc3", 2), INSN_RET);
    cr_assert_eq(kind("\xf2\xc3", 2), INSN_RET);
    cr_assert_eq(kind("\xc2\x08\x00", 3), INSN_RET);
}

Test(arch, jumps)
{
    cr_assert_eq(kind("\xe9\x00\x00\x00\x00", 5), INSN_JUMP);
    cr_assert_eq(kind("\xeb\xfe", 2), INSN_JUMP);
    cr_assert_eq(kind("\xff\x25\x00\x00\x00\x00", 6), INSN_JUMP);
    cr_assert_eq(kind("\xf2\xff\x25\x00\x00\x00\x00", 7), INSN_JUMP);
    cr_assert_eq(kind("\xff\xe0", 2), INSN_JUMP);
}

Test(arch, others_and_truncated)
{
    cr_assert_eq(kind("\x66\x90", 2), INSN_OTHER);
    cr_assert_eq(kind("\xff", 1), INSN_OTHER);
    cr_assert_eq(kind("\xff\xc0", 2), INSN_OTHER);
    cr_assert_eq(kind("\x66\x66", 2), INSN_OTHER);
    cr_assert_eq(kind("", 0), INSN_OTHER);
}

#if defined(__x86_64__)
Test(arch, rex_prefixes)
{
    cr_assert_eq(kind("\x41\xff\xd0", 3), INSN_CALL);
    cr_assert_eq(kind("\x41\xff\xe3", 3), INSN_JUMP);
}
#endif
