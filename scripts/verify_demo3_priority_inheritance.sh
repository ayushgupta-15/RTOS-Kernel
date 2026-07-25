#!/usr/bin/env bash
# Demo 3 prints "Priority inversion resolved" unconditionally once HIGH
# acquires the mutex - it prints that regardless of whether priority
# inheritance actually did anything, since HIGH gets the mutex eventually
# either way. Counting for that string's presence (as verify_qemu_demo.sh
# does for the other demos) would NOT catch a real regression here.
#
# What DOES distinguish "inheritance worked" from "inheritance is broken"
# in this demo's timing: LOW (holding the mutex) is only able to release it
# before MED's busy-wait finishes if LOW was boosted above MED's priority
# once HIGH blocked. Without inheritance, LOW (priority 3) cannot preempt
# MED (priority 4) and is stuck until MED's busy-wait completes on its own -
# so "LOW: Releasing mutex" would appear AFTER "MED: Finished work.", not
# before. This was verified against a real fault-injected build (priority
# boost disabled) during Phase 2 review: the order flips exactly as
# predicted.
#
# Usage: verify_demo3_priority_inheritance.sh <elf_path> [timeout_seconds]
set -uo pipefail

ELF="$1"
TIMEOUT="${2:-8}"

if [ ! -f "$ELF" ]; then
    echo "FAIL: $ELF not found (build it first)" >&2
    exit 1
fi

OUTPUT=$(timeout "$TIMEOUT" qemu-system-arm -machine lm3s6965evb -nographic -kernel "$ELF" 2>&1)

low_release_line=$(grep -n -m1 -F "LOW: Releasing mutex" <<< "$OUTPUT" | cut -d: -f1)
med_finish_line=$(grep -n -m1 -F "MED: Finished work." <<< "$OUTPUT" | cut -d: -f1)

if [ -z "$low_release_line" ] || [ -z "$med_finish_line" ]; then
    echo "FAIL: did not observe both 'LOW: Releasing mutex' and 'MED: Finished work.' within ${TIMEOUT}s"
    echo "----- full captured QEMU output -----"
    echo "$OUTPUT"
    exit 1
fi

if [ "$low_release_line" -lt "$med_finish_line" ]; then
    echo "PASS: LOW released the mutex (log line $low_release_line) before MED finished its busy-wait (log line $med_finish_line)."
    echo "PASS: this proves LOW actually ran at a boosted priority while HIGH was blocked on the mutex - priority inheritance is genuinely in effect."
    exit 0
else
    echo "FAIL: LOW did not release the mutex until AFTER MED finished (LOW at line $low_release_line, MED finished at line $med_finish_line)."
    echo "FAIL: this means LOW was never boosted above MED - priority inversion was NOT resolved, only claimed in the demo's log text."
    echo "----- full captured QEMU output -----"
    echo "$OUTPUT"
    exit 1
fi
