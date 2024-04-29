/**
 * v86 paces its main loop with a tiny Blob worker that sends a tick back after t ms. The
 * Content Security Policy of the site does not allow Blob workers, so the same echo runs on
 * the main thread, where the emulator runs anyway: a MessageChannel for t < 1 (no 4 ms
 * clamping, unlike setTimeout), setTimeout otherwise. Installed before v86 is loaded.
 */
interface TickRequest {
  t: number;
  tick: number;
}

export class TimerWorker {
  onmessage: ((event: { data: number }) => void) | null = null;
  private timeout: ReturnType<typeof setTimeout> | undefined;
  private readonly channel = new MessageChannel();

  constructor() {
    this.channel.port1.onmessage = (event: MessageEvent<number>) => this.onmessage?.({ data: event.data });
  }

  postMessage(request: TickRequest): void {
    clearTimeout(this.timeout);
    if (request.t < 1) this.channel.port2.postMessage(request.tick);
    else this.timeout = setTimeout(() => this.onmessage?.({ data: request.tick }), request.t);
  }

  terminate(): void {
    clearTimeout(this.timeout);
    this.channel.port1.close();
  }
}

/** The page has no other worker: v86's is the only one replaced. */
export function installTimerWorker(scope: { Worker?: unknown } = globalThis): void {
  scope.Worker = TimerWorker;
}
