import type { Completion } from "../core/commands";
import type { Stream } from "../core/guest";
import { parseLine, type TraceLine } from "../explain/parse";

/** Rows are indented by call depth up to this level; deeper ones stay there. */
const MAX_DEPTH = 16;
import { colorize } from "./colorize";
import { h } from "./dom";

interface TerminalHandlers {
  submit: (line: string) => Promise<void>;
  stop: () => void;
  complete: (line: string) => Completion;
  select: (line: TraceLine, text: string) => void;
}

function ps1(): HTMLElement {
  return h("span", { class: "terminal__ps1", "aria-hidden": "true" }, h("span", { class: "terminal__cwd" }, "/root "), "$");
}

function keyHint(keys: string[], action: string): HTMLElement {
  return h("li", {}, ...keys.map((key) => h("kbd", {}, key)), ` ${action}`);
}

/**
 * The terminal of the guest: output streams in as the guest writes it, one row per line.
 * A row of the trace can be picked to have it explained.
 */
export class TerminalView {
  readonly element: HTMLElement;
  private readonly screen: HTMLElement;
  private readonly input: HTMLInputElement;
  private readonly status: HTMLElement;
  private readonly runButton: HTMLButtonElement;
  private readonly history: string[] = [];
  private historyIndex = 0;
  private busy = false;
  private block: HTMLElement | null = null;
  /** The line each stream is still writing, and the row that shows it so far. */
  private readonly partial: Record<Stream, { text: string; row: HTMLElement | null }> = {
    output: { text: "", row: null },
    trace: { text: "", row: null },
  };
  private depth = 0;

  constructor(private readonly handlers: TerminalHandlers) {
    this.input = h("input", {
      class: "terminal__input",
      type: "text",
      autocomplete: "off",
      autocapitalize: "off",
      spellcheck: "false",
      "aria-label": "Command",
      placeholder: "Type a command",
      enterkeyhint: "go",
    });
    this.screen = h("div", { class: "terminal__screen", role: "log", "aria-live": "polite", "aria-label": "Output", tabindex: "0" });
    this.status = h("span", { class: "terminal__status" }, "starting");
    this.runButton = h("button", { class: "terminal__run", type: "submit" }, "Run");
    const prompt = h("form", { class: "terminal__prompt" }, ps1(), this.input, this.runButton);
    this.element = h(
      "section",
      { class: "terminal", "aria-label": "Terminal" },
      h(
        "header",
        { class: "terminal__bar" },
        h("span", { class: "terminal__dots", "aria-hidden": "true" }, h("i"), h("i"), h("i")),
        h("span", { class: "terminal__title" }, "Linux 6.1 · i386 · v86"),
        this.status,
        h("span", { class: "terminal__tools" }, this.toolButton("Help", "help"), this.toolButton("Clear", "clear")),
      ),
      this.screen,
      prompt,
      h(
        "ul",
        { class: "terminal__hints", "aria-label": "Keyboard shortcuts" },
        keyHint(["Tab"], "completes"),
        keyHint(["↑", "↓"], "history"),
        keyHint(["Ctrl", "C"], "stops"),
      ),
    );
    prompt.addEventListener("submit", (event) => {
      event.preventDefault();
      if (this.busy) this.handlers.stop();
      else void this.run(this.input.value);
    });
    this.input.addEventListener("keydown", (event) => this.onKey(event));
    this.screen.addEventListener("click", (event) => this.onClick(event));
  }

  focus(): void {
    this.input.focus({ preventScroll: true });
  }

  /** Types a command for the user, then runs it (the steps and the sample buttons). */
  async type(line: string): Promise<void> {
    if (this.busy) return;
    this.input.value = line;
    await this.run(line);
  }

  setReady(ready: boolean, label = ready ? "ready" : "starting"): void {
    this.input.disabled = !ready;
    this.runButton.disabled = !ready;
    this.status.textContent = label;
  }

  write(lines: { text: string; className?: string }[]): void {
    for (const line of lines) this.screen.append(h("div", { class: `t-line ${line.className ?? ""}`.trim() }, line.text));
    this.scrollToEnd();
  }

  clear(): void {
    this.screen.replaceChildren();
  }

  /** Starts the block of one command's output. */
  begin(command: string): void {
    this.screen.append(h("div", { class: "t-line t-command" }, ps1(), ` ${command}`));
    this.block = h("div", { class: "t-block" });
    this.screen.append(this.block);
    for (const stream of ["output", "trace"] as const) this.partial[stream] = { text: "", row: null };
    this.depth = 0;
  }

  /**
   * Text as the guest writes it, on one of its two streams. A line shows as soon as it
   * starts, and its row is completed in place: the program's output and the trace never
   * cut each other's lines.
   */
  append(stream: Stream, text: string): void {
    const partial = this.partial[stream];
    const pieces = (partial.text + text).split("\n");
    partial.text = pieces.pop() ?? "";
    for (const piece of pieces) {
      this.addRow(piece, stream, partial.row);
      partial.row = null;
    }
    if (partial.text !== "") partial.row = this.addRow(partial.text, stream, partial.row, false);
    this.scrollToEnd();
  }

  end(code: number, durationMs: number): void {
    for (const stream of ["output", "trace"] as const) {
      const partial = this.partial[stream];
      if (partial.text !== "") this.addRow(partial.text, stream, partial.row);
      this.partial[stream] = { text: "", row: null };
    }
    const status = code === 0 ? "t-status" : "t-status t-status--error";
    this.block?.append(h("div", { class: status }, `exit ${code} · ${(durationMs / 1000).toFixed(2)} s`));
    this.block = null;
    this.scrollToEnd();
  }

  /** Marks a row as the one explained. */
  highlight(row: HTMLElement | null): void {
    this.screen.querySelectorAll(".is-selected").forEach((element) => element.classList.remove("is-selected"));
    row?.classList.add("is-selected");
  }

  /** The rows of the last command, for the explanations. */
  lastRows(): HTMLElement[] {
    const blocks = this.screen.querySelectorAll<HTMLElement>(":scope > .t-block");
    return [...(blocks[blocks.length - 1]?.querySelectorAll<HTMLElement>(".t-line") ?? [])];
  }

  /**
   * Renders a line into a new row, or into the row that showed it so far. A complete line
   * of the trace moves the depth: one level in after Entering, one out at Leaving.
   */
  private addRow(text: string, stream: Stream, existing: HTMLElement | null, complete = true): HTMLElement {
    const line = stream === "trace" ? parseLine(text) : { kind: "output" as const, text };
    if (complete && line.kind === "leave") this.depth = Math.max(this.depth - 1, 0);
    const row = existing ?? h("div", { class: "t-line" });
    row.setAttribute("data-depth", String(Math.min(this.depth, MAX_DEPTH)));
    if (complete && line.kind === "enter") this.depth++;
    row.replaceChildren();
    for (const segment of line.kind === "output" ? [{ text, className: "t-output" }] : colorize(text))
      row.append(segment.className === undefined ? segment.text : h("span", { class: segment.className }, segment.text));
    row.classList.toggle("t-trace", line.kind !== "output" && complete);
    if (existing === null) (this.block ?? this.screen).append(row);
    return row;
  }

  private onClick(event: MouseEvent): void {
    const row = (event.target as HTMLElement | null)?.closest<HTMLElement>(".t-trace");
    if (row === null || row === undefined || window.getSelection()?.toString() !== "") return;
    const text = row.textContent ?? "";
    this.highlight(row);
    this.handlers.select(parseLine(text), text);
  }

  private toolButton(label: string, command: string): HTMLElement {
    const button = h("button", { class: "terminal__tool", type: "button", title: `Run ${command}` }, label);
    button.addEventListener("click", () => void this.type(command));
    return button;
  }

  private async run(raw: string): Promise<void> {
    const line = raw.trim();
    if (this.busy || line === "") return;
    this.input.value = "";
    if (this.history.at(-1) !== line) this.history.push(line);
    this.historyIndex = this.history.length;
    this.setBusy(true);
    try {
      await this.handlers.submit(line);
    } catch (error) {
      this.write([{ text: `internal error: ${String(error)}`, className: "t-error" }]);
    } finally {
      this.setBusy(false);
    }
  }

  private onKey(event: KeyboardEvent): void {
    if (event.key === "c" && event.ctrlKey && this.busy) {
      event.preventDefault();
      this.handlers.stop();
    } else if (event.key === "Tab") {
      if (event.shiftKey || this.input.value.trim() === "") return;
      event.preventDefault();
      const completion = this.handlers.complete(this.input.value);
      this.input.value = completion.line;
      if (completion.candidates.length > 1) this.write([{ text: completion.candidates.join("  "), className: "t-dim" }]);
    } else if (event.key === "ArrowUp" || event.key === "ArrowDown") {
      event.preventDefault();
      const step = event.key === "ArrowUp" ? -1 : 1;
      this.historyIndex = Math.min(Math.max(this.historyIndex + step, 0), this.history.length);
      this.input.value = this.history[this.historyIndex] ?? "";
    }
  }

  private setBusy(busy: boolean): void {
    this.busy = busy;
    this.element.classList.toggle("is-busy", busy);
    this.status.textContent = busy ? "running" : "ready";
    this.runButton.textContent = busy ? "Stop" : "Run";
    this.input.readOnly = busy;
  }

  private scrollToEnd(): void {
    this.screen.scrollTop = this.screen.scrollHeight;
  }
}
