#!/bin/sh
# PreToolUse guard: refuses any shell command that names the arm service. Exit 2 blocks the call.

payload=$(cat)

# Fail closed: with nothing to inspect, the command is not let through.
if [ -z "$payload" ]; then
    echo "arm-guard: no hook input to inspect; command blocked" >&2
    exit 2
fi

# Matches /car/arm but not /car/armed or /car/armed_telemetry, which are read-only topics.
if printf '%s' "$payload" | grep -Eq '/car/arm([^e]|e[^d]|$)'; then
    echo "arm-guard: the operator arms; the agent never calls /car/arm (AGENTS.md)" >&2
    exit 2
fi

exit 0
