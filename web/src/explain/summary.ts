import { placeLines, type TraceLine } from "./parse";

export interface RunSummary {
  entered: number;
  functions: [string, number][];
  deepest: number;
  syscalls: number;
  signals: string[];
  end: { kind: "exit"; code: number } | { kind: "killed"; signal: string } | null;
}

/** Counts what a trace shows. Pure: unit tested. */
export function summarize(lines: TraceLine[]): RunSummary {
  const counts = new Map<string, number>();
  const summary: RunSummary = { entered: 0, functions: [], deepest: 0, syscalls: 0, signals: [], end: null };
  for (const placed of placeLines(lines)) {
    const line = placed.line;
    if (line.kind === "enter") {
      summary.entered++;
      summary.deepest = Math.max(summary.deepest, placed.depth + 1);
      counts.set(line.name, (counts.get(line.name) ?? 0) + 1);
    } else if (line.kind === "syscall") {
      summary.syscalls++;
    } else if (line.kind === "signal") {
      summary.signals.push(line.signal);
    } else if (line.kind === "exit") {
      summary.end = { kind: "exit", code: line.code };
    } else if (line.kind === "killed") {
      summary.end = { kind: "killed", signal: line.signal };
    }
  }
  summary.functions = [...counts.entries()].sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]));
  return summary;
}

export interface TreeNode {
  name: string;
  children: TreeNode[];
  syscalls: string[];
}

/** The calls as a tree, at most `limit` functions, to draw the nesting. */
export function callTree(lines: TraceLine[], limit: number): { roots: TreeNode[]; truncated: boolean } {
  const roots: TreeNode[] = [];
  const stack: TreeNode[] = [];
  let count = 0;
  for (const line of lines) {
    if (line.kind === "enter") {
      if (++count > limit) return { roots, truncated: true };
      const node: TreeNode = { name: line.name, children: [], syscalls: [] };
      (stack.at(-1)?.children ?? roots).push(node);
      stack.push(node);
    } else if (line.kind === "leave") {
      stack.pop();
    } else if (line.kind === "syscall") {
      stack.at(-1)?.syscalls.push(line.name);
    }
  }
  return { roots, truncated: false };
}
