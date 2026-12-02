/** One line of ftrace's output, read back. Pure: unit tested. */
export type TraceLine =
  | { kind: "enter"; name: string; address: string }
  | { kind: "leave"; name: string }
  | { kind: "syscall"; name: string; args: string[]; result: string }
  | { kind: "signal"; signal: string }
  | { kind: "exit"; code: number }
  | { kind: "killed"; signal: string }
  | { kind: "output"; text: string };

export function parseLine(text: string): TraceLine {
  let match = /^Entering function (\S+) at (0x[0-9a-f]+)$/.exec(text);
  if (match !== null) return { kind: "enter", name: match[1] as string, address: match[2] as string };
  match = /^Leaving function (\S+)$/.exec(text);
  if (match !== null) return { kind: "leave", name: match[1] as string };
  match = /^Syscall ([a-z_0-9]+) \((.*)\) = (\S+)$/.exec(text);
  if (match !== null) {
    const args = match[2] === "" ? [] : (match[2] as string).split(", ");
    return { kind: "syscall", name: match[1] as string, args, result: match[3] as string };
  }
  match = /^Received signal (SIG[A-Z0-9_]+)$/.exec(text);
  if (match !== null) return { kind: "signal", signal: match[1] as string };
  match = /^\+\+\+ exited with (\d+) \+\+\+$/.exec(text);
  if (match !== null) return { kind: "exit", code: Number(match[1]) };
  match = /^\+\+\+ killed by (SIG[A-Z0-9_]+)( \(core dumped\))? \+\+\+$/.exec(text);
  if (match !== null) return { kind: "killed", signal: match[1] as string };
  return { kind: "output", text };
}

export interface PlacedLine {
  line: TraceLine;
  depth: number;
  /** The function the line happens in, innermost first. */
  stack: string[];
}

/** Each line with its nesting depth: entering goes one deeper, leaving one back. */
export function placeLines(lines: TraceLine[]): PlacedLine[] {
  const stack: string[] = [];
  return lines.map((line) => {
    if (line.kind === "leave") {
      const depth = Math.max(stack.length - 1, 0);
      const placed = { line, depth, stack: [...stack].reverse() };
      stack.pop();
      return placed;
    }
    const placed = { line, depth: stack.length, stack: [...stack].reverse() };
    if (line.kind === "enter") stack.push(line.name);
    return placed;
  });
}

/** A name ftrace made up because the function has no symbol: func_0xADDR@file. */
export function anonymousFunction(name: string): { address: string; file: string } | null {
  const match = /^func_(0x[0-9A-F]+)@(.+)$/.exec(name);
  return match === null ? null : { address: match[1] as string, file: match[2] as string };
}
