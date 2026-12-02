/** What the lines of ftrace and the calls of the samples mean, in plain words. */
const SYSCALLS: Record<string, string> = {
  write: "writes bytes to a file descriptor (1 is the screen)",
  writev: "writes several buffers at once",
  read: "reads bytes from a file descriptor",
  exit_group: "ends the program; it never returns, hence the ?",
  execve: "starts the program: the trace begins here",
  set_thread_area: "sets up thread local storage, at start up",
  set_tid_address: "registers the thread id, at start up",
  ioctl: "a device request; here, asking a terminal its size",
  kill: "sends a signal, here to itself",
  getpid: "asks for the process id",
  rt_sigaction: "sets the function that handles a signal",
  rt_sigprocmask: "blocks or unblocks signals",
  sigreturn: "returns from a signal handler",
  rt_sigreturn: "returns from a signal handler",
  mmap2: "maps memory, or a file such as a library",
  munmap: "gives memory back",
  mprotect: "changes what a memory region allows",
  open: "opens a file",
  close: "closes a file descriptor",
  brk: "moves the end of the heap",
};

export function syscallMeaning(name: string): string {
  return SYSCALLS[name] ?? "a request to the kernel";
}

const SIGNALS: Record<string, string> = {
  SIGSEGV: "The program touched memory it may not use: by default the kernel stops it.",
  SIGUSR1: "A signal with no fixed meaning, for programs to use as they wish.",
  SIGCHLD: "A child process ended.",
  SIGINT: "Ctrl-C: asks the program to stop.",
  SIGTERM: "Asks the program to end.",
  SIGABRT: "The program aborted itself.",
};

export function signalMeaning(signal: string): string {
  return SIGNALS[signal] ?? "A notification the kernel delivers to the process.";
}

/** Names of the C library's start up and exit code, which every program goes through. */
const RUNTIME = new Set(["_start", "_start_c", "__libc_start_main", "__init_libc", "__libc_start_init", "_init", "_fini", "exit", "__funcs_on_exit", "__libc_exit_fini", "__stdio_exit", "libc_start_main_stage2", "frame_dummy", "register_tm_clones", "deregister_tm_clones", "__do_global_dtors_aux", "__init_tp", "__init_ssp", "__copy_tls", "static_init_tls", "__set_thread_area", "__syscall_cp_c", "dummy", "dummy1"]);

export function isRuntime(name: string): boolean {
  return RUNTIME.has(name) || name.startsWith("__");
}
