#!/bin/sh
set -eu

program=${1:?supply the terminal executable path}

short_output=$("$program" -h)
long_output=$("$program" --help)

test "$short_output" = "$long_output"
test "$("$program" -pqh)" = "$long_output"
test "$("$program" --play --quiet --delay=0 --help)" = "$long_output"
test "$("$program" -V)" = "$("$program" --version)"
printf '%s\n' "$long_output" | grep -Fxq "Usage: ${program##*/} [options]"
printf '%s\n' "$long_output" | grep -q "Backend: interactive UTF-8 terminal"
printf '%s\n' "$long_output" | grep -q -- "--blocks N"
printf '%s\n' "$long_output" | grep -q "Controls:"
if printf '%s\n' "$long_output" | grep -q "Original cabinet player instructions"; then exit 1; fi

narrow_output=$(COLUMNS=48 "$program" --help)
test "$(printf '%s\n' "$narrow_output" | awk 'length > 48 { print; exit }')" = ""
printf '%s\n' "$narrow_output" | grep -q '^                    custom scheduler$'
reject_option() {
    status=0
    "$program" "$@" >/dev/null 2>&1 || status=$?
    test "$status" -eq 2
}

reject_option -quiet
reject_option --unknown
reject_option --delay
reject_option --delay=11
reject_option --blocks=-1
reject_option --tanks=99999999999999999999999999
reject_option -- unexpected

printf '%s\n' "help smoke test passed"
