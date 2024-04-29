# 1. Calls and returns seen one instruction at a time

## Context

ftrace must show the functions a program enters and leaves, including the functions of
shared libraries, with the system calls and the signals in between.

## Decision

The tracer single-steps the process and looks at each instruction before it runs:

- **call** (`e8`, `ff /2`, `ff /3`, with any prefix): after the step, the instruction pointer
  is the called function. It is entered with the stack pointer the call left, which keeps
  the return address.
- **ret** (`c3`, `c2`, `cb`, `ca`): it leaves every entered function whose stack pointer is
  at or below the one the `ret` pops from. One `ret` thus also closes the functions a
  `longjmp` or a jump to another function skipped, so the output always nests.
- **PLT stubs**: a call to a stub of `.plt`, `.plt.sec` or `.plt.got` goes on through one or
  more jumps, and the first time through the dynamic linker. The function is entered when a
  jump lands outside the PLT with the stack pointer the call left. It is named after the
  stub's relocation (what the program asked for: `longjmp`, not its alias `siglongjmp`).
- **Signal handlers** are entered without a call: after a handled signal, the kernel's
  handler entry stop (`SIGTRAP`, `si_code` 5) starts a function, left by the handler's `ret`.

Names come from the ELF files mapped in the process (`/proc/PID/maps`, read again after
`mmap`, `munmap` and `mremap`), `.symtab` first, `.dynsym` otherwise, and from the vDSO read
in memory. A function without a symbol is named after its link-time address and file, as
the subject asks: `func_0x401136@a.out`. The ELF reader is the bounds checked one of the
nm-objdump project.

## Consequences

- Every call is shown, including the dynamic linker's before `main`: a dynamically linked
  program prints thousands of lines before its own code.
- One ptrace round trip per instruction, like strace's single-stepping.
- Code that is not in a mapped file (generated at run time) gets `func_0x...` names without
  a file.
