#!/bin/sh
set -eu

binary="${1:-./_build/tests/cbzone-render-test}"
expected_file="${2:-tests/render_smoke.expected}"
test_name="${3:-render smoke test}"

actual="$(mktemp "${TMPDIR:-/tmp}/cbzone-render.XXXXXX")"
failures="$(mktemp "${TMPDIR:-/tmp}/cbzone-render-failures.XXXXXX")"
trap 'rm -f "$actual" "$failures"' EXIT HUP INT TERM

"$binary" -quiet >"$actual"
while read -r word frame component expected; do
  actual_hash="$(awk -v f="$frame" -v c="$component" \
    '$1 == "frame" && $2 == f && $3 == c { print $4 }' "$actual")"
  if [ "$actual_hash" != "$expected" ]; then
    case "$component" in
      pixels) description="drawn pixels changed" ;;
      text) description="semantic text content or placement changed" ;;
      frame) description="cabinet-frame geometry or styling changed" ;;
      tanks) description="tanks-remaining dashboard state changed" ;;
      audio) description="semantic audio event stream changed" ;;
      left-pixels) description="left-eye drawn pixels changed" ;;
      *) description="unknown checkpoint component changed" ;;
    esac
    if [ -z "$actual_hash" ]; then actual_hash="missing"; fi
    printf '  frame %s: %s\n    expected %s, got %s\n' \
      "$frame" "$description" "$expected" "$actual_hash" >>"$failures"
  fi
done < "$expected_file"

if [ -s "$failures" ]; then
  echo "$test_name failed:" >&2
  cat "$failures" >&2
  exit 1
fi
echo "$test_name passed"
