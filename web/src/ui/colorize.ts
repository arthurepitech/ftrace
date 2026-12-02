import { parseLine } from "../explain/parse";

interface Segment {
  text: string;
  className?: string;
}

/** Splits one line of the terminal into styled pieces. Pure: unit tested. */
export function colorize(text: string): Segment[] {
  const line = parseLine(text);
  switch (line.kind) {
    case "enter":
      return [{ text: "Entering function ", className: "t-enter" }, { text: line.name, className: "t-function" }, { text: " at " }, { text: line.address, className: "t-number" }];
    case "leave":
      return [{ text: "Leaving function ", className: "t-leave" }, { text: line.name, className: "t-function" }];
    case "syscall":
      return [{ text: "Syscall ", className: "t-dim" }, { text: line.name, className: "t-call" }, { text: text.slice(8 + line.name.length) }];
    case "signal":
      return [{ text, className: "t-signal" }];
    case "exit":
      return [{ text, className: line.code === 0 ? "t-end" : "t-end t-end--failed" }];
    case "killed":
      return [{ text, className: "t-end t-end--failed" }];
    default:
      return [{ text, className: "t-output" }];
  }
}
