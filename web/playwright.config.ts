import { defineConfig, devices } from "@playwright/test";

export default defineConfig({
  testDir: "tests/e2e",
  // Each test boots Linux in the emulated PC: a few seconds, longer on a busy machine.
  timeout: 120_000,
  expect: { timeout: 60_000 },
  use: { baseURL: "http://localhost:4173" },
  webServer: {
    command: "npm run preview",
    port: 4173,
    reuseExistingServer: !process.env.CI,
  },
  projects: [
    { name: "desktop", use: { ...devices["Desktop Chrome"] } },
    { name: "mobile", use: { ...devices["Pixel 7"] } },
  ],
});
