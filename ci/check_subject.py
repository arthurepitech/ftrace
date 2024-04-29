#!/usr/bin/env python3
"""Checks the delivered binary against the subject's rules and writes functions.json.

Usage: ci/check_subject.py OUTPUT.json

Both builds are checked: ftrace, from the Makefile at the root, and bonus/ftrace, the bonus
build of bonus/Makefile (32-bit programs).

- builds each with its Makefile, rule by rule: all must build it, clean must keep it, fclean
  must remove it, re must rebuild it;
- readelf -d: every library linked must be in subject/allowed-libraries.txt;
- nm -u: every imported function must come from an allowed library; the symbols of the
  compiler and of the C start-up code are listed apart.

Runs on x86-64 Linux, where the binary is delivered. The exit status is 1 on any violation,
so CI fails; the JSON says what was seen, for the site.
"""

from __future__ import annotations

import json
import os
import platform
import re
import subprocess
import sys
from pathlib import Path
from typing import TypedDict

ROOT = Path(__file__).resolve().parent.parent
# Each build: its directory, holding its Makefile, and the binary it makes there.
BUILDS = {"ftrace": ROOT, "bonus/ftrace": ROOT / "bonus"}
STARTUP = {
    "__libc_start_main",
    "__gmon_start__",
    "__cxa_finalize",
    "__stack_chk_fail",
    "_ITM_deregisterTMCloneTable",
    "_ITM_registerTMCloneTable",
}
VERSIONED = re.compile(r"^(?P<name>[^@\s]+)(?:@+(?P<version>\S+))?$")
LIBRARY_OF_VERSION = {"GLIBC": "libc.so.6", "ELFUTILS": "libelf.so.1"}


class Function(TypedDict):
    name: str
    library: str
    authorized: bool


class Binary(TypedDict):
    binary: str
    libraries: list[str]
    functions: list[Function]
    startup: list[str]


def run(command: list[str]) -> str:
    return subprocess.run(
        command, cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout


def read_list(name: str) -> list[str]:
    """One entry per line of subject/<name>; # starts a comment."""
    lines = (ROOT / "subject" / name).read_text().splitlines()
    return [line.strip() for line in lines if line.strip() and not line.startswith("#")]


def make(directory: Path, rule: str, built: bool) -> bool:
    """Runs one rule and tells whether the binary exists afterwards exactly when expected."""
    done = subprocess.run(
        ["make", rule], cwd=directory, capture_output=True, check=False
    )
    return done.returncode == 0 and (directory / "ftrace").is_file() == built


def check_makefile(directory: Path) -> dict[str, bool]:
    rules = {"fclean": make(directory, "fclean", False)}
    rules["all"] = make(directory, "all", True)
    rules["clean"] = make(directory, "clean", True)
    rules["fclean"] = rules["fclean"] and make(directory, "fclean", False)
    rules["re"] = make(directory, "re", True)
    return rules


def needed(binary: Path) -> list[str]:
    return re.findall(
        r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]",
        run(["readelf", "-d", str(binary)]),
    )


def imports(binary: Path) -> list[tuple[str, str]]:
    found = []
    for line in run(["nm", "-u", "--with-symbol-versions", str(binary)]).splitlines():
        parts = line.split()
        match = VERSIONED.match(parts[-1]) if parts else None
        if match is not None:
            version = match.group("version") or ""
            library = LIBRARY_OF_VERSION.get(version.split("_")[0], "")
            found.append((match.group("name"), library))
    return sorted(set(found))


def inspect(name: str, binary: Path, allowed: list[str]) -> Binary:
    functions: list[Function] = []
    startup = []
    for symbol, library in imports(binary):
        if symbol in STARTUP:
            startup.append(symbol)
            continue
        authorized = library in allowed
        functions.append({"name": symbol, "library": library, "authorized": authorized})
    return {
        "binary": name,
        "libraries": needed(binary),
        "functions": functions,
        "startup": startup,
    }


def violations(
    rules: dict[str, bool], allowed: list[str], binaries: list[Binary]
) -> list[str]:
    found = [f"Makefile rule {rule}" for rule, works in rules.items() if not works]
    for binary in binaries:
        name = binary["binary"]
        found += [
            f"{name}: library {lib}"
            for lib in binary["libraries"]
            if lib not in allowed
        ]
        found += [
            f"{name}: function {f['name']}"
            for f in binary["functions"]
            if not f["authorized"]
        ]
    return found


def environment() -> dict[str, str]:
    """Where the check ran, for the site: commit, operating system, compiler and image."""
    system = platform.freedesktop_os_release().get("PRETTY_NAME", "")
    commit = os.environ.get("GITHUB_SHA") or run(["git", "rev-parse", "HEAD"]).strip()
    return {
        "commit": commit,
        "runner": f"{platform.system()} {platform.machine()}, {system}",
        "compiler": run([os.environ.get("CC", "cc"), "--version"]).splitlines()[0],
        # The container image CI builds in, pinned by digest (.github/workflows/ci.yml).
        "image": os.environ.get("CHECK_IMAGE", ""),
    }


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("usage: check_subject.py OUTPUT.json")
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        sys.exit("check_subject.py: the binaries are delivered for x86-64 Linux")
    rules: dict[str, bool] = {}
    for directory in BUILDS.values():
        prefix = "" if directory == ROOT else "-C bonus "
        rules.update(
            {prefix + rule: works for rule, works in check_makefile(directory).items()}
        )
    allowed = read_list("allowed-libraries.txt")
    binaries = [
        inspect(name, directory / "ftrace", allowed)
        for name, directory in BUILDS.items()
    ]
    failures = violations(rules, allowed, binaries)
    report = {
        **environment(),
        "allowed_libraries": allowed,
        "makefile": rules,
        "binaries": binaries,
        "passed": not failures,
    }
    Path(sys.argv[1]).write_text(json.dumps(report, indent=2) + "\n")
    for binary in binaries:
        names = [function["name"] for function in binary["functions"]]
        print(f"{binary['binary']}: {len(names)} functions imported: {' '.join(names)}")
    for failure in failures:
        print(f"NOT ALLOWED BY THE SUBJECT: {failure}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
