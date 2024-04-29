import { isRuntime, signalMeaning, syscallMeaning } from "../explain/knowledge";
import { anonymousFunction, type PlacedLine } from "../explain/parse";
import type { RunSummary, TreeNode } from "../explain/summary";
import { h } from "./dom";

interface ExplainHandlers {
  run: (command: string) => void;
}

const TREE_LIMIT = 60;

function card(title: string, ...children: (Node | string | null)[]): HTMLElement {
  return h("section", { class: "explain__card" }, h("h4", {}, title), ...children);
}

function functionLabel(name: string): string {
  const anonymous = anonymousFunction(name);
  if (anonymous !== null) return `a function without a symbol, at ${anonymous.address} in ${anonymous.file}`;
  return isRuntime(name) ? `${name}, part of the C library's start up or exit` : name;
}

function treeList(nodes: TreeNode[]): HTMLElement {
  return h(
    "ul",
    { class: "tree" },
    ...nodes.map((node) =>
      h(
        "li",
        {},
        h("code", { class: isRuntime(node.name) ? "tree__name is-runtime" : "tree__name" }, node.name),
        node.syscalls.length > 0 ? h("span", { class: "tree__syscalls" }, node.syscalls.join(" ")) : null,
        node.children.length > 0 ? treeList(node.children) : null,
      ),
    ),
  );
}

export class ExplainPanel {
  readonly element: HTMLElement;
  private readonly body: HTMLElement;

  constructor(private readonly handlers: ExplainHandlers) {
    this.body = h("div", { class: "explain__body", "aria-live": "polite" });
    this.element = h(
      "section",
      { class: "explain", "aria-labelledby": "explain-title" },
      h("header", { class: "explain__head" }, h("h3", { id: "explain-title" }, "What the output means")),
      this.body,
    );
    this.showIntro();
  }

  showIntro(): void {
    this.render(
      card(
        "Nothing to explain yet",
        h("p", {}, "Trace a program and its calls are explained here, with how they nest. Pick any line of the trace for details."),
        this.nextButton("./ftrace ./putstr"),
      ),
      card(
        "Reading the lines",
        h(
          "dl",
          { class: "facts-list" },
          h("dt", {}, "Entering"),
          h("dd", {}, "a call instruction ran: the function starts, at that address"),
          h("dt", {}, "Leaving"),
          h("dd", {}, "its ret instruction ran: back to the caller"),
          h("dt", {}, "Syscall"),
          h("dd", {}, "a request to the kernel, with its registers in hexadecimal"),
          h("dt", {}, "Received"),
          h("dd", {}, "a signal the kernel delivered"),
        ),
      ),
    );
  }

  showHelp(lines: string[]): void {
    this.render(card("Commands", h("ul", { class: "commands" }, ...lines.map((line) => h("li", {}, h("code", {}, line))))));
  }

  showRun(summary: RunSummary, tree: { roots: TreeNode[]; truncated: boolean }, command: string, code: number): void {
    if (summary.entered === 0 && summary.syscalls === 0) return this.render(this.noTrace(command, code));
    const own = summary.functions.filter(([name]) => !isRuntime(name)).slice(0, 10);
    const cards = [
      card(
        `${summary.entered} function calls`,
        h("p", { class: "explain__note" }, `${summary.functions.length} different functions, nested up to ${summary.deepest} deep, and ${summary.syscalls} system calls. Pick a line in the terminal for details.`),
        h("ul", { class: "tags" }, ...own.map(([name, count]) => h("li", { class: "tag" }, count > 1 ? `${name} ×${count}` : name))),
      ),
      card(
        tree.truncated ? `How they nest (first ${TREE_LIMIT})` : "How they nest",
        h("p", { class: "explain__note" }, "This page draws the tree from ftrace's lines; ftrace itself prints none, since a call graph is a bonus of the subject."),
        treeList(tree.roots),
      ),
    ];
    if (summary.signals.length > 0)
      cards.push(card("Signals", h("ul", { class: "facts" }, ...[...new Set(summary.signals)].map((signal) => h("li", {}, h("code", {}, signal), h("span", {}, signalMeaning(signal)))))));
    if (summary.end !== null)
      cards.push(summary.end.kind === "exit" ? card(`Exited with ${summary.end.code}`, h("p", {}, summary.end.code === 0 ? "The program ended normally." : `The program ended with status ${summary.end.code}.`)) : card(`Killed by ${summary.end.signal}`, h("p", {}, signalMeaning(summary.end.signal)), h("p", { class: "explain__note" }, "The functions still open when it was stopped never print Leaving.")));
    this.render(...cards);
  }

  showLine(placed: PlacedLine): void {
    const line = placed.line;
    const caller = placed.stack[0];
    const where = caller === undefined ? "outside any traced function" : `inside ${caller}`;
    if (line.kind === "enter")
      return this.render(card(line.name, h("p", {}, `Called ${caller === undefined ? "at the top level" : `by ${caller}`}, at depth ${placed.depth + 1}.`), h("p", {}, `The function: ${functionLabel(line.name)}. It starts at ${line.address} in the process's memory.`), this.stackList(placed.stack)));
    if (line.kind === "leave")
      return this.render(card(line.name, h("p", {}, `${line.name} returns${placed.stack[1] === undefined ? "" : ` to ${placed.stack[1]}`}: its ret instruction ran.`)));
    if (line.kind === "syscall")
      return this.render(card(line.name, h("p", {}, `A system call ${where}: it ${syscallMeaning(line.name)}.`), h("p", { class: "explain__note" }, `Arguments ${line.args.join(", ") || "none"}, result ${line.result}, as raw values in hexadecimal.`), this.stackList(placed.stack)));
    if (line.kind === "signal") return this.render(card(line.signal, h("p", {}, signalMeaning(line.signal)), h("p", { class: "explain__note" }, `It arrived ${where}.`)));
    if (line.kind === "exit") return this.render(card(`Exited with ${line.code}`, h("p", {}, "The program ended; ftrace ends with the same status.")));
    if (line.kind === "killed") return this.render(card(`Killed by ${line.signal}`, h("p", {}, signalMeaning(line.signal))));
  }

  private stackList(stack: string[]): HTMLElement | null {
    if (stack.length === 0) return null;
    return h("div", {}, h("p", { class: "explain__note" }, "Open functions, innermost first:"), h("ol", { class: "stack", "aria-label": "Open functions, innermost first" }, ...stack.slice(0, 12).map((name) => h("li", {}, h("code", {}, name)))));
  }

  private noTrace(command: string, code: number): HTMLElement {
    if (code === 127) return card("Command not found", h("p", {}, `${command.split(" ")[0] ?? ""} is not a program of this system. The samples are in the current directory: start them with ./`), this.nextButton("ls"));
    return card("No call shown", h("p", {}, "This command ran without ftrace. Put ./ftrace in front to trace it."), this.nextButton("./ftrace ./putstr"));
  }

  private nextButton(command: string): HTMLElement {
    const button = h("button", { class: "explain__next", type: "button" }, h("span", {}, "Run"), h("code", {}, command));
    button.addEventListener("click", () => this.handlers.run(command));
    return button;
  }

  private render(...cards: (HTMLElement | null)[]): void {
    this.body.replaceChildren(...cards.filter((element): element is HTMLElement => element !== null));
    this.body.scrollTop = 0;
  }
}
