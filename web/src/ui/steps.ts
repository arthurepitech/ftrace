import { h } from "./dom";

interface Step {
  title: string;
  detail: string;
  command: string;
}

/** The guided first steps: one button per plain goal, each running the command that answers it. */
export class GuidedSteps {
  readonly element: HTMLElement;
  private readonly buttons = new Map<string, HTMLButtonElement>();

  constructor(steps: readonly Step[], run: (command: string) => void) {
    const items = steps.map((step, index) => {
      // Named by its goal and command; the longer detail is read as a description.
      const id = `step-${index + 1}`;
      const button = h(
        "button",
        { class: "step", type: "button", "aria-labelledby": `${id}-title ${id}-command`, "aria-describedby": `${id}-detail` },
        h("span", { class: "step__index", "aria-hidden": "true" }, String(index + 1).padStart(2, "0")),
        h("span", { class: "step__title", id: `${id}-title` }, step.title),
        h("span", { class: "step__detail", id: `${id}-detail` }, step.detail),
        h("code", { class: "step__command" }, h("span", { class: "step__prompt", "aria-hidden": "true" }, "$ "), h("span", { id: `${id}-command` }, step.command)),
      );
      button.addEventListener("click", () => run(step.command));
      this.buttons.set(step.command, button);
      return h("li", {}, button);
    });
    this.element = h(
      "section",
      { class: "start", "aria-labelledby": "start-title" },
      h(
        "div",
        { class: "start__head" },
        h("h3", { id: "start-title" }, "Start here"),
        h("p", {}, "Four one-click examples. Each one runs the real tool in the terminal and explains the result next to it."),
      ),
      h("ol", { class: "steps" }, ...items),
    );
  }

  /** Marks the step whose command just ran as current, and every step run so far as done. */
  mark(command: string): void {
    for (const [stepCommand, button] of this.buttons) {
      const current = stepCommand === command;
      if (current) button.setAttribute("aria-current", "step");
      else button.removeAttribute("aria-current");
      if (current) button.classList.add("is-done");
    }
  }
}
