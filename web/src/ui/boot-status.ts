import type { BootProgress } from "../core/guest";
import { h } from "./dom";

function megabytes(bytes: number): string {
  return (bytes / 1e6).toFixed(1);
}

/** What the visitor sees while the PC downloads and Linux starts. */
export class BootStatus {
  readonly element: HTMLElement;
  private readonly bar: HTMLProgressElement;
  private readonly label: HTMLElement;

  constructor() {
    this.bar = h("progress", { class: "boot__bar", max: "1", value: "0", "aria-label": "Starting the emulated PC" });
    this.label = h("p", { class: "boot__label" }, "Downloading the emulated PC…");
    this.element = h("div", { class: "boot", role: "status" }, this.label, this.bar);
  }

  update(progress: BootProgress): void {
    if (progress.stage === "boot") {
      this.bar.removeAttribute("value");
      this.label.textContent = "Starting Linux…";
      return;
    }
    this.bar.value = progress.done / progress.files;
    this.label.textContent = `Downloading the emulated PC: ${megabytes(progress.bytes)} MB, ${progress.done} of ${progress.files} files`;
  }

  done(milliseconds: number): void {
    this.element.classList.add("is-done");
    this.label.textContent = `Linux started in ${(milliseconds / 1000).toFixed(1)} s`;
    this.bar.value = 1;
  }

  failed(message: string): void {
    this.element.classList.add("is-error");
    this.element.setAttribute("role", "alert");
    this.label.textContent = message;
  }
}
