import { describe, expect, it } from "vitest";
import { complete, parseCommand } from "../../src/core/commands";
import { isRuntime, signalMeaning, syscallMeaning } from "../../src/explain/knowledge";
import { anonymousFunction, parseLine, placeLines } from "../../src/explain/parse";
import { callTree, summarize } from "../../src/explain/summary";
import { colorize } from "../../src/ui/colorize";

const TRACE = [
  "Entering function main at 0x8049775",
  "Entering function my_putstr at 0x8049745",
  "Entering function my_putchar at 0x8049725",
  "Syscall write (0x1, 0xbfb1f8a0, 0x1) = 0x1",
  "Leaving function my_putchar",
  "Leaving function my_putstr",
  "Received signal SIGUSR1",
  "Leaving function main",
  "Syscall exit_group (0) = ?",
  "+++ exited with 0 +++",
].map(parseLine);

describe("parseLine", () => {
  it("reads every kind of line", () => {
    expect(TRACE[0]).toEqual({ kind: "enter", name: "main", address: "0x8049775" });
    expect(TRACE[3]).toEqual({ kind: "syscall", name: "write", args: ["0x1", "0xbfb1f8a0", "0x1"], result: "0x1" });
    expect(TRACE[4]).toEqual({ kind: "leave", name: "my_putchar" });
    expect(TRACE[6]).toEqual({ kind: "signal", signal: "SIGUSR1" });
    expect(TRACE[9]).toEqual({ kind: "exit", code: 0 });
    expect(parseLine("Syscall getpid () = 0x2a")).toEqual({ kind: "syscall", name: "getpid", args: [], result: "0x2a" });
    expect(parseLine("+++ killed by SIGSEGV +++")).toEqual({ kind: "killed", signal: "SIGSEGV" });
    expect(parseLine("hi")).toEqual({ kind: "output", text: "hi" });
  });

  it("recognizes the names of functions without a symbol", () => {
    expect(anonymousFunction("func_0x8049745@putstr_stripped")).toEqual({ address: "0x8049745", file: "putstr_stripped" });
    expect(anonymousFunction("my_putstr")).toBeNull();
  });
});

describe("placeLines", () => {
  it("gives each line its depth and the functions around it", () => {
    const placed = placeLines(TRACE);
    expect(placed.map((line) => line.depth)).toEqual([0, 1, 2, 3, 2, 1, 1, 0, 0, 0]);
    expect(placed[3]?.stack).toEqual(["my_putchar", "my_putstr", "main"]);
    expect(placed[4]?.stack).toEqual(["my_putchar", "my_putstr", "main"]);
    expect(placed[8]?.stack).toEqual([]);
  });
});

describe("summarize and callTree", () => {
  it("counts the calls and draws their nesting", () => {
    const summary = summarize(TRACE);
    expect(summary).toMatchObject({ entered: 3, deepest: 3, syscalls: 2, signals: ["SIGUSR1"], end: { kind: "exit", code: 0 } });
    const tree = callTree(TRACE, 10);
    expect(tree.truncated).toBe(false);
    expect(tree.roots[0]?.name).toBe("main");
    expect(tree.roots[0]?.children[0]?.children[0]).toEqual({ name: "my_putchar", children: [], syscalls: ["write"] });
  });

  it("stops the tree at its limit", () => {
    expect(callTree(TRACE, 2)).toMatchObject({ truncated: true });
  });
});

describe("knowledge, commands and colors", () => {
  it("explains system calls, signals and the C library's own functions", () => {
    expect(syscallMeaning("write")).toMatch(/writes/);
    expect(syscallMeaning("nothing")).toMatch(/request/);
    expect(signalMeaning("SIGSEGV")).toMatch(/memory/);
    expect(isRuntime("__libc_start_main")).toBe(true);
    expect(isRuntime("my_putstr")).toBe(false);
  });

  it("keeps help and clear on the page", () => {
    expect(parseCommand("help")).toEqual({ kind: "help" });
    expect(parseCommand("clear")).toEqual({ kind: "clear" });
    expect(parseCommand("./ftrace ./putstr")).toEqual({ kind: "guest", line: "./ftrace ./putstr" });
    expect(complete("./ftrace ./putstr_s", ["./putstr", "./putstr_stripped"])).toEqual({ line: "./ftrace ./putstr_stripped ", candidates: ["./putstr_stripped"] });
  });

  it("styles the lines", () => {
    expect(colorize("Entering function main at 0x1")).toEqual([
      { text: "Entering function ", className: "t-enter" },
      { text: "main", className: "t-function" },
      { text: " at " },
      { text: "0x1", className: "t-number" },
    ]);
    expect(colorize("Syscall write (0x1) = 0x1").map((segment) => segment.text).join("")).toBe("Syscall write (0x1) = 0x1");
    expect(colorize("Leaving function main")[1]).toEqual({ text: "main", className: "t-function" });
  });
});
