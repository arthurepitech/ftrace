#!/bin/sh
# Compares ftrace's output with the expected traces and messages in
# tests/golden (cases.txt): the program without libc, whose code addresses and
# calls are the same on every machine (stack addresses, which depend on the
# kernel, are masked), and the command line, errors included. Then checks the
# traces of the libc programs (check_traces.py, which takes the arguments
# after the first: --with-32-bit for the bonus build).
set -u
ftrace=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
shift
root=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
passed=0
failed=0

# name|arguments, compared with golden/<name>.err, .out and .code
while IFS='|' read -r name arguments; do
    case "$name" in ''|'#'*) continue ;; esac
    # shellcheck disable=SC2086
    (cd "$root/fixtures/bin" && env -i setarch -R "$ftrace" $arguments > "$work/out" 2> "$work/raw" < /dev/null)
    code=$?
    # The program name in messages is shown as ./ftrace, whatever the path used.
    sed -E "s|$ftrace|./ftrace|g; s/^(Syscall execve \\().*(\\) = )/\\1ARGS\\2/; s/0x7ff[0-9a-f]{9}/STACK/g" \
        "$work/raw" > "$work/err"
    if cmp -s "$work/err" "$root/golden/$name.err" && cmp -s "$work/out" "$root/golden/$name.out" \
        && [ "$code" -eq "$(cat "$root/golden/$name.code")" ]; then
        passed=$((passed + 1))
    else
        failed=$((failed + 1))
        echo "FAIL $name, exit $code"
        diff "$root/golden/$name.err" "$work/err" | head -20
    fi
done < "$root/golden/cases.txt"
echo "golden: $passed passed, $failed failed"
cd "$root/.." && python3 tests/check_traces.py "$ftrace" "$@" && [ "$failed" -eq 0 ]
