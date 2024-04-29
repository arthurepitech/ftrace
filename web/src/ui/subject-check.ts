import { imageLabel, shortSha, summary, type ImportedFunction, type Recording, type SubjectCheck } from "../subject/recording";
import { h } from "./dom";

const ACTIONS_URL = "https://github.com/arthurepitech/ftrace/actions/workflows/ci.yml";

/** glibc imports some calls under the name of their implementation. */
const STANDS_FOR: Record<string, string> = {
  __errno_location: "errno",
  __isoc99_sscanf: "sscanf",
};

const BADGES: Record<SubjectCheck["state"], string> = {
  verified: "Verified",
  failed: "Check failed",
  "other-commit": "Not this version",
  "unknown-build": "Not verified",
  missing: "Not recorded",
};

function reason(check: SubjectCheck): string {
  switch (check.state) {
    case "verified":
      return `Recorded by CI on commit ${shortSha(check.recording.commit)}, the commit this site is built from.`;
    case "failed":
      return "The last recording found a library, a function or a Makefile rule the subject does not allow.";
    case "other-commit":
      return `This recording comes from commit ${shortSha(check.recording.commit)}, the site from commit ${shortSha(check.buildCommit)}: it does not prove this version.`;
    case "unknown-build":
      return `This site was built outside CI, so it cannot tell whether the recording of commit ${shortSha(check.recording.commit)} matches its code.`;
    case "missing":
      return "This build carries no recording of the check: it was built outside CI, or the recording could not be read.";
  }
}

function verdictItem(name: string, allowed: boolean, verdict: [string, string], alias?: string, only?: string): HTMLElement {
  return h(
    "li",
    { class: `fn ${allowed ? "fn--allowed" : "fn--refused"}` },
    h("code", { class: "fn__name" }, name),
    alias === undefined ? null : h("span", { class: "fn__alias" }, `(${alias})`),
    only === undefined ? null : h("span", { class: "fn__only" }, `${only} only`),
    h("span", { class: "fn__verdict" }, allowed ? verdict[0] : verdict[1]),
  );
}

/** A function both builds import is listed once; one only one of them imports says which. */
const functionItem = (entry: ImportedFunction, binaries: number): HTMLElement =>
  verdictItem(entry.name, entry.authorized, ["authorized", "not authorized"], STANDS_FOR[entry.name], entry.binaries.length < binaries ? entry.binaries.join(" ") : undefined);

function details(recording: Recording): HTMLElement[] {
  return [
    h("p", { class: "check__meta" }, `${recording.binaries.join(" and ")}, built with their Makefiles${recording.image === "" ? "" : ` in the ${imageLabel(recording.image)} image`} on ${recording.runner}, ${recording.compiler}.`),
    h("p", { class: "check__summary" }, `${summary(recording)}.`),
    h("ul", { class: "check__functions", "aria-label": "Imported functions" }, ...recording.functions.map((entry) => functionItem(entry, recording.binaries.length))),
    h("h4", {}, "Libraries linked"),
    h("ul", { class: "check__rules", "aria-label": "Libraries linked" }, ...recording.libraries.map((entry) => verdictItem(entry.name, entry.authorized, ["allowed", "not allowed"]))),
    h("h4", {}, "Makefile rules, each run in CI"),
    h("ul", { class: "check__rules", "aria-label": "Makefile rules" }, ...recording.makefile.map((rule) => verdictItem(rule.rule, rule.works, ["works", "fails"]))),
    h("h4", {}, "Added by the compiler and the C start-up code"),
    h("p", { class: "check__note" }, "The code that starts and stops every C program imports these: they are not calls made by the code of the project."),
    h("ul", { class: "tags", "aria-label": "Start-up symbols" }, ...recording.startup.map((name) => h("li", { class: "tag" }, name))),
  ];
}

/** One of the lists of subject/, as tags: what the check accepts or refuses. */
export function renderList(entries: string[], label: string, refused: boolean): HTMLElement {
  return h("ul", { class: "tags", "aria-label": label }, ...entries.map((entry) => h("li", { class: refused ? "tag tag--refused" : "tag" }, entry)));
}

/** The "Checked on every push" card: what CI saw in the compiled binary, and how far it proves this page. */
export function renderSubjectCheck(check: SubjectCheck): HTMLElement {
  const tone = check.state === "verified" ? "ok" : check.state === "failed" ? "error" : "warn";
  return h(
    "div",
    { class: `check check--${tone}`, "data-state": check.state },
    h("p", { class: "check__status" }, h("span", { class: "check__badge" }, BADGES[check.state]), h("span", {}, reason(check))),
    ...(check.state === "missing" ? [] : details(check.recording)),
    check.state === "verified" ? null : h("a", { class: "check__link", href: ACTIONS_URL, target: "_blank", rel: "noopener noreferrer" }, "See the checks of the latest commits"),
  );
}
