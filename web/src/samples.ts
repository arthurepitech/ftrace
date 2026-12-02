/** Programs shipped in the guest, built from web/guest/samples with musl for i386. */
export interface Sample {
  name: string;
  description: string;
  source: string;
}

export const SAMPLES: Sample[] = [
  { name: "putstr", description: "the example of the subject", source: "putstr.c" },
  { name: "calls", description: "recursion and a call through a pointer", source: "calls.c" },
  { name: "libcalls", description: "printf and strlen, from the shared C library", source: "libcalls.c" },
  { name: "handler", description: "a signal handler runs", source: "handler.c" },
  { name: "crash", description: "stopped by SIGSEGV two calls deep", source: "crash.c" },
  { name: "putstr_stripped", description: "putstr without its symbol table", source: "putstr.c" },
];

/** The guided first steps: one plain goal each, and the command that answers it. */
export const STEPS: { title: string; detail: string; command: string }[] = [
  { title: "Follow the example of the subject", detail: "main, my_putstr, then my_putchar and its write for each character.", command: "./ftrace ./putstr" },
  { title: "Watch recursion nest", detail: "factorial calls itself; square is reached through a pointer.", command: "./ftrace ./calls" },
  { title: "Step into a shared library", detail: "printf and strlen live in libc.so, loaded when the program starts.", command: "./ftrace ./libcalls" },
  { title: "See a signal handler run", detail: "The kernel enters the handler, between two calls of the program.", command: "./ftrace ./handler" },
  { title: "Trace a program without symbols", detail: "Functions are named after their address: func_0x...@putstr_stripped.", command: "./ftrace ./putstr_stripped" },
];
