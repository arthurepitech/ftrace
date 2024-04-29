import type { V86 } from "v86";
import { downloadAll, type DownloadProgress } from "./download";
import { SerialDecoder, type SerialEvent } from "./serial";
import { installTimerWorker } from "./v86-timer";

/** Where the build puts the guest: web/guest/build.sh and build-v86.sh. */
const ASSETS = {
  wasm: "guest/v86.wasm",
  bios: "guest/seabios.bin",
  vgaBios: "guest/vgabios.bin",
  kernel: "guest/bzImage",
  initrd: "guest/initrd.img",
};

/** The kernel loads the initial ram disk at 64 MiB: the guest needs more than that. */
const MEMORY = 96 * 1024 * 1024;
const BOOT_TIMEOUT_MS = 180_000;

export type BootProgress = ({ stage: "download" } & DownloadProgress) | { stage: "boot" };

interface RunResult {
  code: number;
  durationMs: number;
}

/** output: what the programs write on their standard output; trace: their error output. */
export type Stream = "output" | "trace";

interface Running {
  started: number;
  onText: (stream: Stream, text: string) => void;
  resolve: (result: RunResult) => void;
  code: number | null;
  traceEnded: boolean;
}

function assetUrl(path: string): string {
  return new URL(path, document.baseURI).href;
}

function withTimeout<T>(promise: Promise<T>, milliseconds: number, message: string): Promise<T> {
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error(message)), milliseconds);
    promise.then(
      (value) => {
        clearTimeout(timer);
        resolve(value);
      },
      (error: unknown) => {
        clearTimeout(timer);
        reject(error instanceof Error ? error : new Error(String(error)));
      },
    );
  });
}

/**
 * The emulated PC: v86 running Linux 6.1 for i386, whose serial line is a shell.
 * Commands run one at a time; their output streams to the caller as it arrives.
 */
export class Guest {
  private readonly decoders: Record<Stream, SerialDecoder> = { output: new SerialDecoder(), trace: new SerialDecoder() };
  /** Bytes of both lines in the order the guest wrote them: [port, byte] pairs. */
  private readonly pending: number[] = [];
  private running: Running | null = null;
  private readyWaiter: (() => void) | null = null;
  private flushScheduled = false;

  private constructor(private readonly emulator: V86) {}

  static async boot(onProgress: (progress: BootProgress) => void): Promise<Guest> {
    installTimerWorker();
    const urls = Object.fromEntries(Object.entries(ASSETS).map(([key, path]) => [key, assetUrl(path)])) as Record<keyof typeof ASSETS, string>;
    const [files, { V86: Emulator }] = await Promise.all([
      downloadAll(urls, (progress) => onProgress({ stage: "download", ...progress })),
      import("v86"),
    ]);
    onProgress({ stage: "boot" });
    const emulator = new Emulator({
      wasm_fn: async (imports: WebAssembly.Imports) => (await WebAssembly.instantiate(files.wasm, imports)).instance.exports,
      memory_size: MEMORY,
      vga_memory_size: 2 * 1024 * 1024,
      bios: { buffer: files.bios },
      vga_bios: { buffer: files.vgaBios },
      bzimage: { buffer: files.kernel },
      initrd: { buffer: files.initrd },
      cmdline: "console=ttyS0 quiet loglevel=3 tsc=reliable",
      autostart: true,
      disable_keyboard: true,
      disable_mouse: true,
      disable_speaker: true,
      screen_container: null,
      uart1: true,
      acpi: false,
      fastboot: true,
    });
    const guest = new Guest(emulator);
    emulator.add_listener("serial0-output-byte", (byte) => guest.receive(0, byte));
    emulator.add_listener("serial1-output-byte", (byte) => guest.receive(1, byte));
    const ready = new Promise<void>((resolve) => {
      guest.readyWaiter = resolve;
    });
    await withTimeout(ready, BOOT_TIMEOUT_MS, "Linux did not start in time");
    return guest;
  }

  get busy(): boolean {
    return this.running !== null;
  }

  /** Runs one shell command line in the guest; resolves with its exit status. */
  run(command: string, onText: (stream: Stream, text: string) => void): Promise<RunResult> {
    if (this.running !== null) return Promise.reject(new Error("a command is already running"));
    if (/[\r\n]/.test(command)) return Promise.reject(new Error("one line at a time"));
    return new Promise((resolve) => {
      this.running = { started: performance.now(), onText, resolve, code: null, traceEnded: false };
      this.emulator.serial0_send(`${command}\n`);
    });
  }

  /** Ctrl-C: the terminal of the guest sends SIGINT to the running command. */
  interrupt(): void {
    if (this.running !== null) this.emulator.serial0_send("\x03");
  }

  private receive(port: number, byte: number): void {
    this.pending.push(port, byte);
    if (this.flushScheduled) return;
    this.flushScheduled = true;
    queueMicrotask(() => this.flush());
  }

  /** Feeds each run of bytes from one line to its decoder, keeping the order across lines. */
  private flush(): void {
    this.flushScheduled = false;
    const pairs = this.pending.splice(0);
    let start = 0;
    while (start < pairs.length) {
      let end = start;
      while (end < pairs.length && pairs[end] === pairs[start]) end += 2;
      const stream: Stream = pairs[start] === 0 ? "output" : "trace";
      const bytes = Uint8Array.from(pairs.slice(start, end).filter((_, index) => index % 2 === 1));
      for (const event of this.decoders[stream].feed(bytes)) this.handle(stream, event);
      start = end;
    }
  }

  private handle(stream: Stream, event: SerialEvent): void {
    const running = this.running;
    if (event.kind === "text") {
      running?.onText(stream, event.text);
    } else if (event.kind === "ready") {
      // A new shell: the first one at boot, or after the previous one was killed.
      this.readyWaiter?.();
      this.readyWaiter = null;
      if (running !== null) this.finish(running, 130);
    } else if (running !== null) {
      if (event.kind === "end") running.traceEnded = true;
      else running.code = event.code;
      if (running.traceEnded && running.code !== null) this.finish(running, running.code);
    }
  }

  private finish(running: Running, code: number): void {
    this.running = null;
    running.resolve({ code, durationMs: performance.now() - running.started });
  }
}
