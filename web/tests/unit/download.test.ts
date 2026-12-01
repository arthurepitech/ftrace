import { afterEach, describe, expect, it, vi } from "vitest";
import { downloadAll, type DownloadProgress } from "../../src/core/download";

function respond(chunks: string[], status = 200): Response {
  const stream = new ReadableStream<Uint8Array>({
    start(controller) {
      for (const chunk of chunks) controller.enqueue(new TextEncoder().encode(chunk));
      controller.close();
    },
  });
  return new Response(stream, { status });
}

afterEach(() => vi.unstubAllGlobals());

describe("downloadAll", () => {
  it("joins the chunks of every file and reports the progress", async () => {
    vi.stubGlobal("fetch", (url: string) => Promise.resolve(respond(url === "a" ? ["he", "llo"] : ["!"])));
    const seen: DownloadProgress[] = [];
    const files = await downloadAll({ first: "a", second: "b" }, (progress) => seen.push({ ...progress }));
    expect(new TextDecoder().decode(files.first)).toBe("hello");
    expect(new TextDecoder().decode(files.second)).toBe("!");
    expect(seen.at(-1)).toEqual({ files: 2, done: 2, bytes: 6 });
  });

  it("rejects with the file that failed", async () => {
    vi.stubGlobal("fetch", (url: string) => Promise.resolve(respond([], url === "b" ? 404 : 200)));
    await expect(downloadAll({ first: "a", second: "b" }, () => undefined)).rejects.toThrow("b: HTTP 404");
  });

  it("cancels the other files after a failure and stops reporting, so the error stays shown", async () => {
    const signals: AbortSignal[] = [];
    let finishFirst = (): void => undefined;
    vi.stubGlobal("fetch", (url: string, init?: RequestInit) => {
      if (init?.signal) signals.push(init.signal);
      if (url === "b") return Promise.resolve(respond([], 404));
      return new Promise<Response>((resolve) => {
        finishFirst = () => resolve(respond(["late"]));
      });
    });
    const seen: DownloadProgress[] = [];
    await expect(downloadAll({ first: "a", second: "b" }, (progress) => seen.push({ ...progress }))).rejects.toThrow("b: HTTP 404");
    expect(signals.map((signal) => signal.aborted)).toEqual([true, true]);
    finishFirst();
    await new Promise((resolve) => setTimeout(resolve, 0));
    expect(seen).toEqual([]);
  });
});
