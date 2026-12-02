/**
 * What the page does itself: help and clear. Every other line goes to the shell of the
 * guest. Pure: unit tested.
 */
type PageCommand = { kind: "help" } | { kind: "clear" } | { kind: "guest"; line: string };

export function parseCommand(raw: string): PageCommand {
  const line = raw.trim();
  const word = line.split(/\s+/)[0];
  if (word === "help") return { kind: "help" };
  if (word === "clear") return { kind: "clear" };
  return { kind: "guest", line };
}

export const HELP = [
  "./ftrace ./PROGRAM   the functions it enters and leaves, its system calls and signals",
  "ls, cat FILE.c       the samples and their sources",
  "clear                empty the screen",
];

export interface Completion {
  line: string;
  candidates: string[];
}

/** Completes the last word against the commands and the files of the guest's directory. */
export function complete(line: string, words: string[]): Completion {
  const start = line.lastIndexOf(" ") + 1;
  const prefix = line.slice(start);
  const candidates = words.filter((word) => word.startsWith(prefix));
  if (candidates.length === 0) return { line, candidates };
  let common = candidates[0] as string;
  for (const candidate of candidates) while (!candidate.startsWith(common)) common = common.slice(0, -1);
  const suffix = candidates.length === 1 ? " " : "";
  return { line: line.slice(0, start) + common + suffix, candidates };
}
