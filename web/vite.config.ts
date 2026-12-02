import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";
import { thirdParty } from "./scripts/third-party.ts";

const root = fileURLToPath(new URL(".", import.meta.url));

/** The policy of the server, so that the browser tests see what visitors get. */
const CONTENT_SECURITY_POLICY =
  "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self'; img-src 'self' data:; font-src 'self'; " +
  "connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";

export default defineConfig({
  base: "./",
  // The lists of the subject's rules are read from subject/, at the root of the repository.
  server: { fs: { allow: [".", "../subject"] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rolldownOptions: { input: { index: "index.html", "third-party": "third-party.html" } },
  },
  plugins: [thirdParty(root, fileURLToPath(new URL("../THIRD-PARTY.md", import.meta.url)), "arthurepitech/ftrace")],
  preview: {
    headers: { "Content-Security-Policy": CONTENT_SECURITY_POLICY },
  },
  test: {
    include: ["tests/unit/**/*.test.ts"],
    environment: "node",
  },
});
