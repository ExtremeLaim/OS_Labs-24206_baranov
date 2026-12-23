#!/usr/bin/env bash

set -euo pipefail

PROC_NAME="${1:-task_a}"

PID=$(pgrep -o "$PROC_NAME" || true)

if [[ -z "${PID:-}" ]]; then
    echo "Процесс '$PROC_NAME' не найден" >&2
    exit 1
fi

echo "Threads of $PROC_NAME (PID=$PID)"
ls "/proc/$PID/task/"

for TID in /proc/"$PID"/task/*; do
    TID=$(basename "$TID")
    echo -e "\nThread $TID"
    grep -E "SigBlk|SigIgn|SigCgt|SigPnd" "/proc/$PID/task/$TID/status"
done
