#!/usr/bin/env python3
"""Checks what ftrace prints for the fixture programs against their symbols.

Usage: check_traces.py ./ftrace (run from the repository root, after
`make fixtures`). Every trace must nest (each "Leaving" closes the innermost
open function), name the program's own functions at the address nm gives
them, and contain the expected calls, system calls and signals in order.
Address space randomization is turned off, so a position independent
program is loaded at 0x555555554000.
"""

from __future__ import annotations

import re
import subprocess
import sys
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

BIN = Path("tests/fixtures/bin")
PIE_BASE = 0x555555554000
ENTER = re.compile(r"^Entering function (\S+) at (0x[0-9a-f]+)$")
LEAVE = re.compile(r"^Leaving function (\S+)$")
HEX = r"(?:0x[0-9a-f]+|0)"
SYSCALL = re.compile(rf"^Syscall [a-z_0-9]+ \(({HEX}(, {HEX})*)?\) = ({HEX}|\?)$")
OTHER = re.compile(
    r"^(Received signal SIG[A-Z0-9_]+|\+\+\+ (exited with \d+|killed by \S+( \(core dumped\))?) \+\+\+)$"
)


@dataclass
class Trace:
    lines: list[str]
    stdout: bytes
    code: int


def run(ftrace: Path, program: str) -> Trace:
    done = subprocess.run(
        ["setarch", "-R", str(ftrace), f"./{program}"],
        cwd=BIN,
        capture_output=True,
        timeout=600,
        check=False,
    )
    return Trace(done.stderr.decode().splitlines(), done.stdout, done.returncode)


def nm(program: str) -> dict[str, int]:
    out = subprocess.run(
        ["nm", "--defined-only", str(BIN / program)],
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    found: dict[str, int] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in "TtWw":
            found.setdefault(parts[2], int(parts[0], 16))
    return found


def check_format_and_nesting(trace: Trace) -> list[str]:
    errors, open_functions = [], []
    for number, line in enumerate(trace.lines, 1):
        enter, leave = ENTER.match(line), LEAVE.match(line)
        if enter:
            open_functions.append(enter.group(1))
        elif leave:
            if not open_functions or open_functions[-1] != leave.group(1):
                errors.append(
                    f"line {number}: {line!r} does not close {open_functions[-1:]}"
                )
            else:
                open_functions.pop()
        elif not SYSCALL.match(line) and not OTHER.match(line):
            errors.append(f"line {number}: unexpected line {line!r}")
    return errors


def check_addresses(trace: Trace, symbols: dict[str, int], base: int) -> list[str]:
    errors = []
    for line in trace.lines:
        enter = ENTER.match(line)
        if enter and enter.group(1) in symbols:
            expected = symbols[enter.group(1)] + base
            if int(enter.group(2), 16) != expected:
                errors.append(f"{line!r}: nm says {expected:#x}")
    return errors


def check_sequence(trace: Trace, patterns: list[str]) -> list[str]:
    """Each pattern (a regular expression) must match a later line than the previous one."""
    position = 0
    for pattern in patterns:
        regex = re.compile(pattern)
        while position < len(trace.lines) and not regex.search(trace.lines[position]):
            position += 1
        if position == len(trace.lines):
            return [f"missing, in order: {pattern!r}"]
        position += 1
    return []


def putstr_sequence(
    symbols: dict[str, int], base: int, name: str = "my_putchar"
) -> list[str]:
    char = [
        f"^Entering function {name} at ",
        r"^Syscall write \(0x1, 0x[0-9a-f]+, 0x1\) = 0x1$",
        f"^Leaving function {name}$",
    ]
    return (
        [
            f"^Entering function main at {symbols['main'] + base:#x}$",
            "^Entering function my_putstr at ",
        ]
        + char * 3
        + [
            "^Leaving function my_putstr$",
            "^Leaving function main$",
            r"^\+\+\+ exited with 0 \+\+\+$",
        ]
    )


def stripped_case(ftrace: Path) -> list[str]:
    symbols = nm("putstr")
    trace = run(ftrace, "putstr_stripped")
    putstr = f"func_0x{symbols['my_putstr']:X}@putstr_stripped"
    putchar = f"func_0x{symbols['my_putchar']:X}@putstr_stripped"
    return check_format_and_nesting(trace) + check_sequence(
        trace,
        [
            f"^Entering function {putstr} at {symbols['my_putstr'] + PIE_BASE:#x}$",
            f"^Entering function {putchar} at ",
            r"^Syscall write \(0x1",
            f"^Leaving function {putchar}$",
            f"^Leaving function {putstr}$",
        ],
    )


def program_case(
    program: str, base: int, expected: Callable[[dict[str, int], int], list[str]]
) -> Callable[[Path], list[str]]:
    def check(ftrace: Path) -> list[str]:
        symbols = nm(program)
        trace = run(ftrace, program)
        return (
            check_format_and_nesting(trace)
            + check_addresses(trace, symbols, base)
            + check_sequence(trace, expected(symbols, base))
        )

    return check


def calls_sequence(symbols: dict[str, int], base: int) -> list[str]:
    return [
        "^Entering function main at ",
        f"^Entering function factorial at {symbols['factorial'] + base:#x}$",
        "^Entering function factorial at ",
        "^Entering function factorial at ",
        "^Leaving function factorial$",
        "^Leaving function factorial$",
        "^Leaving function factorial$",
        "^Entering function apply at ",
        f"^Entering function square at {symbols['square'] + base:#x}$",
        "^Leaving function square$",
        "^Leaving function apply$",
        # stdout is a pipe: printf only buffers, the line is written at exit.
        "^Entering function printf at ",
        "^Leaving function printf$",
        "^Leaving function main$",
        r"^Syscall write \(0x1, 0x[0-9a-f]+, 0x13\) = 0x13$",
    ]


def handler_sequence(symbols: dict[str, int], base: int) -> list[str]:
    return [
        "^Entering function wait_here at ",
        r"^Syscall kill \(",
        "^Received signal SIGUSR1$",
        f"^Entering function on_signal at {symbols['on_signal'] + base:#x}$",
        r"^Syscall write \(0x1, 0x[0-9a-f]+, 0x7\) = 0x7$",
        "^Leaving function on_signal$",
        r"^Syscall rt_sigreturn \(\) = ",
        "^Leaving function wait_here$",
        "^Leaving function main$",
    ]


def jump_sequence(symbols: dict[str, int], base: int) -> list[str]:
    return [
        "^Entering function deeper at ",
        "^Entering function deepest at ",
        "^Entering function (_?_?longjmp|siglongjmp|__libc_longjmp) at ",
        "^Leaving function",
        "^Leaving function deepest$",
        "^Leaving function deeper$",
        "^Leaving function main$",
    ]


CASES: dict[str, Callable[[Path], list[str]]] = {
    "putstr_static": program_case("putstr_static", 0, putstr_sequence),
    "putstr": program_case("putstr", PIE_BASE, putstr_sequence),
    "putstr_stripped": stripped_case,
    "calls": program_case("calls", PIE_BASE, calls_sequence),
    "calls_static": program_case("calls_static", 0, calls_sequence),
    "handler": program_case("handler", PIE_BASE, handler_sequence),
    "handler_static": program_case("handler_static", 0, handler_sequence),
    "jump": program_case("jump", PIE_BASE, jump_sequence),
    "jump_static": program_case("jump_static", 0, jump_sequence),
}
# Tracing 32-bit programs is a bonus of the subject: checked on the bonus build.
CASES_32_BIT: dict[str, Callable[[Path], list[str]]] = {
    "putstr32_static": program_case("putstr32_static", 0, putstr_sequence),
}


def main() -> None:
    arguments = sys.argv[1:]
    with_32_bit = "--with-32-bit" in arguments
    if with_32_bit:
        arguments.remove("--with-32-bit")
    if len(arguments) != 1:
        sys.exit("usage: check_traces.py ./ftrace [--with-32-bit]")
    ftrace = Path(arguments[0]).resolve()
    cases = {**CASES, **(CASES_32_BIT if with_32_bit else {})}
    failed = 0
    for name, check in cases.items():
        errors = check(ftrace)
        if errors:
            failed += 1
            print(f"FAIL {name}")
            for error in errors[:8]:
                print(f"  {error}")
    print(f"traces: {len(cases) - failed} passed, {failed} failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
