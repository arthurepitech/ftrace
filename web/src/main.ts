import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import allowedText from "../../subject/allowed-libraries.txt?raw";
import { complete, HELP, parseCommand } from "./core/commands";
import { Guest } from "./core/guest";
import { parseLine, placeLines, type TraceLine } from "./explain/parse";
import { callTree, summarize } from "./explain/summary";
import { SAMPLES, STEPS } from "./samples";
import { parsePatterns, subjectCheck } from "./subject/recording";
import { BootStatus } from "./ui/boot-status";
import { h } from "./ui/dom";
import { ExplainPanel } from "./ui/explain-panel";
import { SamplesPanel } from "./ui/samples-panel";
import { GuidedSteps } from "./ui/steps";
import { renderList, renderSubjectCheck } from "./ui/subject-check";
import { TerminalView } from "./ui/terminal";

/** What CI recorded on the compiled ftrace, embedded by the build of the same run when there is one. */
const recordings = import.meta.glob<unknown>("./generated/functions.json", { eager: true, import: "default" });

function showSubjectRules(): void {
  document.querySelector("#subject-libraries")?.replaceChildren(renderList(parsePatterns(allowedText), "Libraries the check accepts", false));
  const check = subjectCheck(recordings["./generated/functions.json"], import.meta.env.VITE_COMMIT);
  document.querySelector("#subject-check")?.replaceChildren(renderSubjectCheck(check));
}

const TREE_LIMIT = 60;
const WORDS = ["./ftrace", "help", "clear", "ls", "cat", ...SAMPLES.flatMap((sample) => [`./${sample.name}`, sample.source])];

async function start(): Promise<void> {
  const mount = document.querySelector<HTMLElement>("#app");
  if (mount === null) return;
  const boot = new BootStatus();
  let guest: Guest | null = null;
  let terminal: TerminalView;
  let lastTrace: TraceLine[] = [];
  const run = (command: string): void => void terminal.type(command);
  const steps = new GuidedSteps(STEPS, run);
  const explain = new ExplainPanel({ run });

  async function submit(line: string): Promise<void> {
    steps.mark(line);
    const command = parseCommand(line);
    if (command.kind === "help") {
      terminal.write(HELP.map((text) => ({ text, className: "t-dim" })));
      explain.showHelp(HELP);
      return;
    }
    if (command.kind === "clear") {
      terminal.clear();
      explain.showIntro();
      return;
    }
    if (guest === null) return;
    let text = "";
    terminal.begin(command.line);
    const result = await guest.run(command.line, (stream, chunk) => {
      if (stream === "trace") text += chunk;
      terminal.append(stream, chunk);
    });
    terminal.end(result.code, result.durationMs);
    lastTrace = text.split("\n").map(parseLine).filter((parsed) => parsed.kind !== "output");
    explain.showRun(summarize(lastTrace), callTree(lastTrace, TREE_LIMIT), command.line, result.code);
  }

  terminal = new TerminalView({
    submit,
    stop: () => guest?.interrupt(),
    complete: (line) => complete(line, WORDS),
    select: () => {
      // The row's place in the last trace gives its depth and the functions around it.
      const rows = terminal.lastRows().filter((row) => row.classList.contains("t-trace"));
      const placed = placeLines(lastTrace)[rows.findIndex((row) => row.classList.contains("is-selected"))];
      if (placed !== undefined) explain.showLine(placed);
    },
  });
  terminal.setReady(false);
  const samples = new SamplesPanel(SAMPLES, run);
  mount.replaceChildren(boot.element, steps.element, terminal.element, explain.element, samples.element);
  mount.removeAttribute("aria-busy");
  terminal.write([{ text: "Starting a PC emulated in this tab (v86), then Linux 6.1 on it…", className: "t-info" }]);
  const started = performance.now();
  try {
    guest = await Guest.boot((progress) => boot.update(progress));
  } catch (error) {
    const message = "The emulated PC could not start. Check your connection, then reload the page.";
    boot.failed(message);
    terminal.write([{ text: message, className: "t-error" }, { text: `Details: ${error instanceof Error ? error.message : String(error)}`, className: "t-dim" }]);
    return;
  }
  boot.done(performance.now() - started);
  terminal.setReady(true);
  terminal.write([{ text: "Linux is running. The samples are in this directory; trace one with ./ftrace.", className: "t-info" }]);
  await terminal.type(STEPS[0]?.command ?? "help");
}

function showStartError(error: unknown): void {
  const mount = document.querySelector<HTMLElement>("#app");
  mount?.removeAttribute("aria-busy");
  mount?.replaceChildren(
    h(
      "div",
      { class: "loading loading--error", role: "alert" },
      h("p", {}, "The demo could not start in this browser."),
      h("p", { class: "loading__detail" }, `Reload the page to try again. Details: ${error instanceof Error ? error.message : String(error)}`),
    ),
  );
}

showSubjectRules();
start().catch(showStartError);
