#!/usr/bin/env bash
# Runs a Cortex-M4 demo .elf under QEMU for a bounded time and checks that
# specific expected log lines actually appeared at least N times each -
# i.e. that the demo actually ran and produced correct behavior, not just
# that QEMU didn't immediately crash.
#
# Usage: verify_qemu_demo.sh <elf_path> <timeout_seconds> <marker[:min_count]> [marker[:min_count]] ...
# min_count defaults to 1 if omitted.
set -uo pipefail

if [ "$#" -lt 3 ]; then
    echo "Usage: $0 <elf_path> <timeout_seconds> <marker[:min_count]> [...]" >&2
    exit 2
fi

ELF="$1"
TIMEOUT="$2"
shift 2

if [ ! -f "$ELF" ]; then
    echo "FAIL: $ELF not found (build it first)" >&2
    exit 1
fi

OUTPUT=$(timeout "$TIMEOUT" qemu-system-arm -machine lm3s6965evb -nographic -kernel "$ELF" 2>&1)

status=0
for marker_spec in "$@"; do
    marker="${marker_spec%:*}"
    mincount="${marker_spec##*:}"
    if [ "$marker" = "$marker_spec" ]; then
        mincount=1
    fi

    count=$(grep -c -F "$marker" <<< "$OUTPUT")
    if [ "$count" -lt "$mincount" ]; then
        echo "FAIL: expected >= $mincount occurrence(s) of \"$marker\", got $count"
        status=1
    else
        echo "PASS: \"$marker\" occurred $count time(s) (>= $mincount required)"
    fi
done

if [ "$status" -ne 0 ]; then
    echo "----- full captured QEMU output -----"
    echo "$OUTPUT"
fi

exit $status
