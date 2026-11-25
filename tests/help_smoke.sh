#!/bin/sh
set -eu

program=${1:-./cbzone-terminal}

short_output=$("$program" -h)
long_output=$("$program" --help)

test "$short_output" = "$long_output"
printf '%s\n' "$long_output" | grep -q "Usage: cbzone-terminal \[options\]"
printf '%s\n' "$long_output" | grep -q "Backend: interactive UTF-8 terminal"
printf '%s\n' "$long_output" | grep -q -- "-blocks N"
printf '%s\n' "$long_output" | grep -q "Controls:"
printf '%s\n' "$long_output" | grep -q "Original cabinet player instructions"

narrow_output=$(COLUMNS=48 "$program" --help)
test "$(printf '%s\n' "$narrow_output" | awk 'length > 48 { print; exit }')" = ""
printf '%s\n' "$narrow_output" | grep -q '^                    custom scheduler$'
printf '%s\n' "help smoke test passed"
