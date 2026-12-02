/**
 * The guest's side of its two serial lines (web/guest/init): the first carries the
 * programs' output, then the byte 0x1e and the exit status of each command, and
 * "\x1eready" when a shell starts; the second carries the error output, where the tracer
 * writes, then 0x1e alone at the end of each command.
 */
export type SerialEvent =
  | { kind: "text"; text: string }
  | { kind: "done"; code: number }
  | { kind: "end" }
  | { kind: "ready" };

const MARK = 0x1e;
const NEWLINE = 0x0a;

/** Turns the bytes of the serial line into text and protocol events. Pure: unit tested. */
export class SerialDecoder {
  private readonly decoder = new TextDecoder();
  private marker: number[] | null = null;

  feed(bytes: Uint8Array): SerialEvent[] {
    const events: SerialEvent[] = [];
    let start = 0;
    for (let i = 0; i < bytes.length; i++) {
      const byte = bytes[i] as number;
      if (this.marker !== null) {
        if (byte !== NEWLINE) {
          this.marker.push(byte);
          continue;
        }
        events.push(this.markerEvent(String.fromCharCode(...this.marker)));
        this.marker = null;
        start = i + 1;
      } else if (byte === MARK) {
        this.pushText(events, bytes.subarray(start, i));
        this.marker = [];
      }
    }
    if (this.marker === null) this.pushText(events, bytes.subarray(start));
    return events;
  }

  private markerEvent(marker: string): SerialEvent {
    if (marker === "ready") return { kind: "ready" };
    if (marker === "") return { kind: "end" };
    const code = Number.parseInt(marker, 10);
    return Number.isNaN(code) ? { kind: "text", text: marker } : { kind: "done", code };
  }

  private pushText(events: SerialEvent[], bytes: Uint8Array): void {
    const text = this.decoder.decode(bytes, { stream: true });
    if (text !== "") events.push({ kind: "text", text });
  }
}
