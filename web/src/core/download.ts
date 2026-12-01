export interface DownloadProgress {
  files: number;
  done: number;
  bytes: number;
}

async function download(url: string, signal: AbortSignal, onBytes: (count: number) => void): Promise<ArrayBuffer> {
  const response = await fetch(url, { signal });
  if (!response.ok || response.body === null) throw new Error(`${url}: HTTP ${response.status}`);
  const reader = response.body.getReader();
  const chunks: Uint8Array[] = [];
  let size = 0;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    chunks.push(value);
    size += value.length;
    onBytes(value.length);
  }
  const bytes = new Uint8Array(size);
  let offset = 0;
  for (const chunk of chunks) {
    bytes.set(chunk, offset);
    offset += chunk.length;
  }
  return bytes.buffer;
}

/**
 * Downloads every file at once. The first failure rejects, with the file it was, and cancels
 * the others: no progress is reported after it, so the error stays on screen.
 */
export async function downloadAll<K extends string>(
  urls: Record<K, string>,
  onProgress: (progress: DownloadProgress) => void,
): Promise<Record<K, ArrayBuffer>> {
  const entries = Object.entries(urls) as [K, string][];
  const progress: DownloadProgress = { files: entries.length, done: 0, bytes: 0 };
  const cancel = new AbortController();
  const report = (): void => {
    if (!cancel.signal.aborted) onProgress(progress);
  };
  try {
    const buffers = await Promise.all(
      entries.map(async ([key, url]) => {
        const buffer = await download(url, cancel.signal, (count) => {
          progress.bytes += count;
          report();
        });
        progress.done++;
        report();
        return [key, buffer] as const;
      }),
    );
    return Object.fromEntries(buffers) as Record<K, ArrayBuffer>;
  } catch (error) {
    cancel.abort();
    throw error;
  }
}
