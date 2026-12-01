import { describe, expect, it } from "vitest";
import { SerialDecoder } from "../../src/core/serial";
import { TimerWorker, installTimerWorker } from "../../src/core/v86-timer";

const bytes = (text: string): Uint8Array => new TextEncoder().encode(text);

describe("SerialDecoder", () => {
  it("separates text, exit statuses and shell starts", () => {
    const decoder = new SerialDecoder();
    expect(decoder.feed(bytes("\x1eready\nhello\n\x1e0\n"))).toEqual([
      { kind: "ready" },
      { kind: "text", text: "hello\n" },
      { kind: "done", code: 0 },
    ]);
  });

  it("keeps a marker split across chunks", () => {
    const decoder = new SerialDecoder();
    expect(decoder.feed(bytes("out\x1e12"))).toEqual([{ kind: "text", text: "out" }]);
    expect(decoder.feed(bytes("7\n"))).toEqual([{ kind: "done", code: 127 }]);
  });

  it("decodes UTF-8 split across chunks", () => {
    const decoder = new SerialDecoder();
    const encoded = bytes("é");
    expect(decoder.feed(encoded.subarray(0, 1))).toEqual([]);
    expect(decoder.feed(encoded.subarray(1))).toEqual([{ kind: "text", text: "é" }]);
  });

  it("reads the end marker of the error output", () => {
    expect(new SerialDecoder().feed(bytes("trace\n\x1e\n"))).toEqual([{ kind: "text", text: "trace\n" }, { kind: "end" }]);
  });

  it("treats an unknown marker as text", () => {
    expect(new SerialDecoder().feed(bytes("\x1eoops\n"))).toEqual([{ kind: "text", text: "oops" }]);
  });
});

describe("TimerWorker", () => {
  it("echoes an immediate tick through a message channel", async () => {
    const worker = new TimerWorker();
    const tick = await new Promise<number>((resolve) => {
      worker.onmessage = (event) => resolve(event.data);
      worker.postMessage({ t: 0, tick: 7 });
    });
    expect(tick).toBe(7);
    worker.terminate();
  });

  it("echoes a delayed tick, and a new request replaces the pending one", async () => {
    const worker = new TimerWorker();
    const ticks: number[] = [];
    worker.onmessage = (event) => ticks.push(event.data);
    worker.postMessage({ t: 5, tick: 1 });
    worker.postMessage({ t: 10, tick: 2 });
    await new Promise((resolve) => setTimeout(resolve, 40));
    expect(ticks).toEqual([2]);
    worker.terminate();
  });

  it("replaces the Worker constructor of a scope", () => {
    const scope: { Worker?: unknown } = {};
    installTimerWorker(scope);
    expect(scope.Worker).toBe(TimerWorker);
  });
});
