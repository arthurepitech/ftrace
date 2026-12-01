import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { mkdirSync, mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import {
  escapeHtml,
  licenceText,
  packageOf,
  parseSources,
  releaseUrl,
  renderHtml,
  renderMarkdown,
  repositoryUrl,
  ships,
  staleEntries,
  withStylesheetsOf,
  type Component,
} from "../../scripts/third-party";

const modules = fileURLToPath(new URL("../../node_modules/", import.meta.url));

const component = (changes: Partial<Component> = {}): Component => ({
  source: "declared",
  name: "musl libc",
  part: "The C library",
  version: "1.2.6",
  licence: "MIT",
  url: "https://musl.libc.org",
  text: "Copyright © 2005-2020 Rich Felker, et al.",
  ...changes,
});

describe("packageOf", () => {
  it("names the npm package of a module or an asset", () => {
    expect(packageOf("/repo/web/node_modules/@fontsource/jetbrains-mono/latin-400.css")).toBe("@fontsource/jetbrains-mono");
    expect(packageOf("node_modules/@fontsource-variable/inter/files/inter-latin-wght-normal.woff2")).toBe("@fontsource-variable/inter");
    expect(packageOf("/repo/node_modules/a/node_modules/b/index.js")).toBe("b");
  });

  it("knows the helpers the bundler writes into the page", () => {
    expect(packageOf("\0vite/preload-helper.js")).toBe("vite");
    expect(packageOf("__vite-browser-external")).toBe("vite");
    expect(packageOf("\0rolldown/runtime.js")).toBe("rolldown");
  });

  it("leaves the project's own files out", () => {
    expect(packageOf("/repo/web/src/main.ts")).toBeNull();
    expect(packageOf("/repo/subject/forbidden-functions.txt?raw")).toBeNull();
    expect(packageOf("src/core/guest.ts")).toBeNull();
  });
});

describe("licenceText", () => {
  it("reads the licence of a package", () => {
    expect(licenceText(`${modules}@fontsource/jetbrains-mono`)).toContain("SIL OPEN FONT LICENSE");
  });

  it("keeps only the package's own licence when it appends those it bundles for itself", () => {
    const vite = licenceText(`${modules}vite`);
    expect(vite).toContain("Permission is hereby granted");
    expect(vite).not.toContain("Licenses of bundled dependencies");
  });

  it("says which package has no licence file", () => {
    expect(() => licenceText(fileURLToPath(new URL(".", import.meta.url)))).toThrow(/no licence file/);
  });
});

describe("rendering", () => {
  it("escapes every text that reaches the page", () => {
    expect(escapeHtml(`<a href="x">&</a>`)).toBe("&lt;a href=&quot;x&quot;&gt;&amp;&lt;/a&gt;");
    const html = renderHtml([component({ text: "<script>alert(1)</script>" })]);
    expect(html).not.toContain("<script>");
    expect(html).toContain("&lt;script&gt;");
  });

  it("links an https upstream only, and explains a missing text", () => {
    const html = renderHtml([component(), component({ name: "dlmalloc", url: "javascript:alert(1)", text: null, note: "Public domain." })]);
    expect(html).toContain('<a href="https://musl.libc.org">');
    expect(html).not.toContain('href="javascript:');
    expect(html).toContain("<p>Public domain.</p>");
    expect(html).toContain('id="musl-libc"');
  });

  it("writes one row of THIRD-PARTY.md per component, without the npm versions", () => {
    const markdown = renderMarkdown([component(), npm()]);
    expect(markdown).toContain("| musl libc | 1.2.6 | MIT | https://musl.libc.org | The C library |");
    expect(markdown).toContain("| vite | MIT | https://github.com/vitejs/vite | Code bundled into the page's JavaScript |");
    expect(markdown).not.toContain("8.4.0");
  });
});

const npm = (changes: Partial<Component> = {}): Component =>
  component({ source: "npm", name: "vite", version: "8.4.0", url: "https://github.com/vitejs/vite", part: "Code bundled into the page's JavaScript", ...changes });

describe("staleEntries", () => {
  const committed = renderMarkdown([component(), npm()]);

  it("lets an npm version bump through", () => {
    expect(staleEntries(committed, [component(), npm({ version: "8.5.0" })])).toEqual([]);
  });

  it("stops a new package, a licence change and a package no longer shipped", () => {
    expect(staleEntries(committed, [component(), npm(), npm({ name: "left-pad", url: "https://github.com/left-pad/left-pad" })])).toEqual([
      "missing | left-pad | MIT | https://github.com/left-pad/left-pad | Code bundled into the page's JavaScript |",
    ]);
    expect(staleEntries(committed, [component(), npm({ licence: "ISC" })])).toEqual([
      "missing | vite | ISC | https://github.com/vitejs/vite | Code bundled into the page's JavaScript |",
      "no longer shipped | vite | MIT | https://github.com/vitejs/vite | Code bundled into the page's JavaScript |",
    ]);
    expect(staleEntries(committed, [component()])).toHaveLength(1);
  });

  it("keeps checking the versions kept by hand", () => {
    expect(staleEntries(committed, [component({ version: "1.2.7" }), npm()])).toHaveLength(2);
  });

  it("stops a file whose table is right but whose text changed", () => {
    expect(staleEntries(committed.replace("Third-party software", "Software"), [component(), npm()])).toEqual(["the text around the tables"]);
  });
});

describe("withStylesheetsOf", () => {
  const home = `<head>
    <link rel="stylesheet" crossorigin href="./assets/index-a.css">
    <link rel="stylesheet" crossorigin href="./assets/main-b.css">
  </head>`;

  it("gives the page the home page's stylesheets, in their order, where its own was", () => {
    const page = `<head>
    <link rel="icon" href="./favicon.svg" />
    <link rel="stylesheet" crossorigin href="./assets/main-b.css">
  </head>`;
    expect(withStylesheetsOf(home, page)).toBe(`<head>
    <link rel="icon" href="./favicon.svg" />
    <link rel="stylesheet" crossorigin href="./assets/index-a.css">
    <link rel="stylesheet" crossorigin href="./assets/main-b.css">
  </head>`);
  });

  it("adds them before the end of the head when the page links none", () => {
    expect(withStylesheetsOf(home, "<head>\n  </head>")).toContain('href="./assets/index-a.css">\n    <link rel="stylesheet" crossorigin href="./assets/main-b.css">\n  </head>');
  });

  it("never adds a script", () => {
    expect(withStylesheetsOf(home, "<head></head>")).not.toContain("<script");
  });
});

describe("the guest", () => {
  const LINUX = "linux-6.1.193.tar.xz e47276bbbc8aa191c5421ff2f6e0da87e25073042bc242e4afb1e53ab4ddcd80 https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.1.193.tar.xz";

  it("ships a file of public/ when the build copies it, any other when the bundle holds it", () => {
    const root = mkdtempSync(join(tmpdir(), "third-party-"));
    mkdirSync(join(root, "public", "guest"), { recursive: true });
    writeFileSync(join(root, "public", "guest", "bzImage"), "");
    expect(ships(root, [], "public/guest/bzImage")).toBe(true);
    expect(ships(root, [], "public/guest/initrd.img")).toBe(false);
    expect(ships(root, ["/repo/web/node_modules/v86/build/libv86.mjs"], "node_modules/v86/")).toBe(true);
    expect(ships(root, ["/repo/web/src/main.ts"], "node_modules/v86/")).toBe(false);
  });

  it("reads the archives of sources.txt, and refuses a line without a sum or an https source", () => {
    expect(parseSources(`# comment\n${LINUX}\n\n`)).toEqual([
      { file: "linux-6.1.193.tar.xz", sha256: "e47276bbbc8aa191c5421ff2f6e0da87e25073042bc242e4afb1e53ab4ddcd80", url: "https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.1.193.tar.xz" },
    ]);
    expect(() => parseSources("linux.tar.xz 1234 https://kernel.org")).toThrow(/malformed/);
    expect(() => parseSources(LINUX.replace("https://", "http://"))).toThrow(/malformed/);
  });

  it("links the release of the commit CI built, or the list of releases", () => {
    expect(releaseUrl({ repository: "arthurepitech/ftrace", commit: "0123456789abcdef" })).toBe("https://github.com/arthurepitech/ftrace/releases/tag/site-0123456789abcdef");
    expect(releaseUrl({ repository: "arthurepitech/ftrace", commit: undefined })).toBe("https://github.com/arthurepitech/ftrace/releases");
    expect(releaseUrl({ repository: "arthurepitech/ftrace", commit: "" })).toBe("https://github.com/arthurepitech/ftrace/releases");
  });

  it("offers the corresponding sources on the page and in THIRD-PARTY.md", () => {
    const sources = parseSources(LINUX);
    const html = renderHtml([component()], sources, { repository: "arthurepitech/ftrace", commit: "0123456789abcdef" });
    expect(html).toContain('id="sources"');
    expect(html).toContain('href="https://github.com/arthurepitech/ftrace/releases/tag/site-0123456789abcdef"');
    expect(html).toContain("commit 0123456");
    expect(html).toContain("SHA-256 e47276bbbc8aa191c5421ff2f6e0da87e25073042bc242e4afb1e53ab4ddcd80");
    const markdown = renderMarkdown([component()], sources, "arthurepitech/ftrace");
    expect(markdown).toContain("| linux-6.1.193.tar.xz | e47276bbbc8aa191c5421ff2f6e0da87e25073042bc242e4afb1e53ab4ddcd80 |");
    expect(staleEntries(markdown, [component()], sources, "arthurepitech/ftrace")).toEqual([]);
    expect(staleEntries(markdown, [component()], [], "arthurepitech/ftrace")).not.toEqual([]);
  });

  it("turns npm's shorthand for GitHub into an address", () => {
    expect(repositoryUrl({ repository: "github:copy/v86" })).toBe("https://github.com/copy/v86");
    expect(repositoryUrl({ repository: { url: "git+https://github.com/vitejs/vite.git" } })).toBe("https://github.com/vitejs/vite");
    expect(repositoryUrl({ homepage: "https://musl.libc.org" })).toBe("https://musl.libc.org");
  });
});
