#!/bin/bash
# Publish the first errors found in build logs as a job annotation
logs=()
for log in "$@"; do [ -f "$log" ] && logs+=("$log"); done
[ ${#logs[@]} -gt 0 ] || exit 0
text=$(cat "${logs[@]}" | tr -d '\r' \
  | grep -aE 'error( [A-Z]+[0-9]+)? ?:|CMake Error|undefined symbol|Undefined symbols|referenced (from|by)|duplicate symbol|BUILD FAILED' \
  | sed -E 's/^[[:space:]]+//' | awk '!seen[$0]++' | head -40)
[ -n "$text" ] || text=$(tail -30 "${logs[${#logs[@]}-1]}" | tr -d '\r')
text="${text//'%'/%25}"
text="${text//$'\n'/%0A}"
echo "::error title=Build errors::${text}"
